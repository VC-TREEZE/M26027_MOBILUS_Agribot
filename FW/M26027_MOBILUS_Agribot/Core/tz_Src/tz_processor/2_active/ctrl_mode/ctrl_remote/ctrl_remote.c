#include "ctrl_remote.h"

/*
 * 리모컨 제어 (M26016 VCU ctrl_remote.c Proc_Remote_Ctrl_Mode 구조, 명령 API 사용)
 *  처리 순서 : 조향 모드 -> 차량 기어 -> 조향 (STR_SYNC) -> P · 정지 -> SE 모드 전환 -> 정렬 -> 바퀴별 기어 -> 구동 명령
 *  설명 · 상수 : ctrl_remote.h
 */

static st_timer _timer_stop_Remote_Ctrl;
static void Set_Wait_Time_Stop_Remote_Ctrl(uint32_t delay)
{
	_timer_stop_Remote_Ctrl.delay_ms = delay;
	_timer_stop_Remote_Ctrl.start_tick = HAL_GetTick();
}
static uint8_t Check_Wait_Time_Stop_Remote_Ctrl(void)
{
	uint32_t diff_time = CAL_DIFF_TIMER_TICK(_timer_stop_Remote_Ctrl.start_tick, HAL_GetTick());

	if(diff_time < _timer_stop_Remote_Ctrl.delay_ms)	{return TIMER_WAIT;}
	return TIMER_END;
}

static uint8_t _drv_md_Remote_Ctrl = 0xFF;				// 적용 중 구동 모드 (rmt.drv_md_cmd 0 속도 / 1 토크, 0xFF = 없음)
static uint8_t _is_md_wait_Remote_Ctrl = true;			// 가속 스틱 0 대기 (SE 모드 전환 / 제어권 얻음)
static uint8_t _is_align_wait_Remote_Ctrl = true;		// 조향 정렬 대기 (조향 모드 바뀜 / 제어권 얻음)
static int8_t _zt_dir_Remote_Ctrl = 0;					// 적용 중 제로턴 방향 (ZERO_TURN_DIR_*, 0 없음)
static uint8_t _is_stop_run_Remote_Ctrl = false;		// P · 정지 브레이크 증가 중
static float _stop_brk_pct_Remote_Ctrl = 0.0f;			// P · 정지 브레이크 %


// 제어권이 리모컨이 아니거나 EMS · 정지 시퀀스 중 : 다시 리모컨 제어를 시작할 때 가속 0 · 정렬부터
void Reset_Remote_Ctrl_Mode(void)
{
	_drv_md_Remote_Ctrl = 0xFF;
	_is_md_wait_Remote_Ctrl = true;
	_is_align_wait_Remote_Ctrl = true;
	_zt_dir_Remote_Ctrl = 0;
	_is_stop_run_Remote_Ctrl = false;
	_stop_brk_pct_Remote_Ctrl = 0.0f;
}


// 조향 모드 (VCU 와 같음) : 정지 = 모든 모드, 주행 중 = 대표각 작을 때 0 ~ 3 끼리
static uint8_t Steer_Mode_Remote_Ctrl(pst_proc_rmt rmt, uint8_t is_stopped)
{
	uint8_t mode = proc_comm.vcu_steer_mode;
	float rep_deg = rmt->steer_pct_cmd * Get_Max_Deg_STR_SYNC(mode) / 100.0f;

	if(rep_deg < 0.0f)	{rep_deg = -rep_deg;}

	if(is_stopped == true)
	{
		mode = (rmt->steer_md_cmd <= STEER_MD_SELF_PARKING) ? rmt->steer_md_cmd : STEER_MD_FRONT;
	}
	else if((rep_deg <= RMT_CTRL_STEER_MD_CHG_DEG) && (rmt->steer_md_cmd <= STEER_MD_OPPOSITE))
	{
		mode = rmt->steer_md_cmd;
	}
	return mode;
}

// P · 정지 브레이크 (SB (1) P / (3) 정지 + 셀프 파킹) : 주행 중이면 순차 증가, 정지하면 0 (기어 P 가 위치 고정)
static float Stop_Brake_Remote_Ctrl(pst_proc_rmt rmt, uint8_t is_stopped)
{
	if(((rmt->parking_cmd == 0U) && (rmt->stop_cmd == 0U)) || (is_stopped == true))
	{
		_is_stop_run_Remote_Ctrl = false;
		_stop_brk_pct_Remote_Ctrl = 0.0f;
		return 0.0f;
	}

	if(_is_stop_run_Remote_Ctrl != true)
	{
		_is_stop_run_Remote_Ctrl = true;
		_stop_brk_pct_Remote_Ctrl = 0.0f;
		Set_Wait_Time_Stop_Remote_Ctrl(0U);
	}
	if(TIMER_END == Check_Wait_Time_Stop_Remote_Ctrl())
	{
		_stop_brk_pct_Remote_Ctrl += CTRL_STOP_BRK_STEP_PCT;
		if(_stop_brk_pct_Remote_Ctrl > 100.0f)	{_stop_brk_pct_Remote_Ctrl = 100.0f;}
		Set_Wait_Time_Stop_Remote_Ctrl(CTRL_STOP_BRK_PERIOD_MS);
	}
	return _stop_brk_pct_Remote_Ctrl;
}

// 제로턴 바퀴별 기어 : D 만 회전 (방향 바꿈은 4륜 정지 후, 그 전 가속 0), 스틱 중앙 = N, D 외 = N (P 는 P)
static void Zero_Turn_Gear_Remote_Ctrl(pst_proc_rmt rmt, uint8_t is_stopped, uint8_t gear[PROC_CH_CNT], float *acc)
{
	int8_t dir = rmt->zero_turn_dir_cmd;
	uint8_t ch;

	if(rmt->gear_cmd != DRV_CH_GEAR_D)
	{
		for(ch = 0; ch < PROC_CH_CNT; ch++)	{gear[ch] = (rmt->gear_cmd == DRV_CH_GEAR_P) ? DRV_CH_GEAR_P : DRV_CH_GEAR_N;}
		return;
	}

	if((dir != 0) && (dir != _zt_dir_Remote_Ctrl))
	{
		if(is_stopped == true)	{_zt_dir_Remote_Ctrl = dir;}
		else					{*acc = 0.0f;}
	}

	Calc_Zero_Turn_Gear((dir == 0) ? 0 : _zt_dir_Remote_Ctrl, gear);
}

// 바퀴별 최대 속도 제한 : RMT_CTRL_LIMIT_STEP_MPS 단위, 최소 RMT_CTRL_LIMIT_MIN_MPS
static float Limit_Mps_Remote_Ctrl(float mps)
{
	mps = (float)((int32_t)((mps / RMT_CTRL_LIMIT_STEP_MPS) + 0.5f)) * RMT_CTRL_LIMIT_STEP_MPS;
	if(mps < RMT_CTRL_LIMIT_MIN_MPS)	{mps = RMT_CTRL_LIMIT_MIN_MPS;}
	return mps;
}


void Proc_Remote_Ctrl_Mode(void)
{
	pst_proc_rmt rmt = &proc_comm.rmt;
	pst_proc_steer steer = &proc_comm.steer;
	uint8_t is_stopped = IS_Drv_All_Stopped_Ctrl_Mode();
	uint8_t gear[PROC_CH_CNT];
	float acc = rmt->acc_pct_cmd;
	float brk = rmt->brk_pct_cmd;
	float stop_brk, max_spd, ratio;
	uint8_t mode, ch;

	// 1. 조향 모드 (바뀌면 정렬 대기, 제로턴이 아니면 제로턴 방향 지움)
	mode = Steer_Mode_Remote_Ctrl(rmt, is_stopped);
	if(mode != proc_comm.vcu_steer_mode)	{_is_align_wait_Remote_Ctrl = true;}
	if(mode != STEER_MD_ZERO_TURN)			{_zt_dir_Remote_Ctrl = 0;}
	proc_comm.vcu_steer_mode = mode;

	// 2. 차량 기어 (크랩 R 반전 기준) : 정지 중에만 바꿈. 바퀴 기어 접수는 명령 API 가 판단
	if(is_stopped == true)	{proc_comm.vcu_gear_mode = rmt->gear_cmd;}

	// 3. 조향 : 입력 % -> 대표각 · 바퀴 목표 각 -> STR_SYNC (전송 주기마다 아커만 · 바퀴별 각속도)
	Calc_Steer_Target_Deg(mode, proc_comm.vcu_gear_mode, rmt->steer_pct_cmd, steer);
	Ctrl_Steer_STR_SYNC(mode, steer->deg_target);

	// 4. P · 정지 : 가속 0, 주행 중이면 브레이크 순차 증가 (리모컨 브레이크와 큰 값)
	stop_brk = Stop_Brake_Remote_Ctrl(rmt, is_stopped);
	if((rmt->parking_cmd != 0U) || (rmt->stop_cmd != 0U))	{acc = 0.0f;}
	if(stop_brk > brk)	{brk = stop_brk;}

	// 5. SE 속도 <-> 토크 : 바뀌면 가속 스틱 0 을 받을 때까지 가속 0
	if(rmt->drv_md_cmd != _drv_md_Remote_Ctrl)
	{
		_drv_md_Remote_Ctrl = rmt->drv_md_cmd;
		_is_md_wait_Remote_Ctrl = true;
	}
	if(_is_md_wait_Remote_Ctrl == true)
	{
		if(rmt->acc_pct_cmd <= 0.0f)	{_is_md_wait_Remote_Ctrl = false;}
		else							{acc = 0.0f;}
	}

	// 6. 정렬 : 조향 모드가 바뀐 뒤 4 바퀴가 목표 ±STEER_ALIGN_TOL_DEG 안에 들어올 때까지 가속 0 (관성)
	if(_is_align_wait_Remote_Ctrl == true)
	{
		if(IS_Steer_Aligned(steer) == true)	{_is_align_wait_Remote_Ctrl = false;}
		else								{acc = 0.0f;}
	}

	// 7. 바퀴별 기어 · 최대 속도
	if(mode == STEER_MD_ZERO_TURN)
	{
		Zero_Turn_Gear_Remote_Ctrl(rmt, is_stopped, gear, &acc);
		max_spd = ZERO_TURN_MAX_SPD_MPS;
	}
	else
	{
		for(ch = 0; ch < PROC_CH_CNT; ch++)	{gear[ch] = rmt->gear_cmd;}
		max_spd = rmt->max_spd_mps_cmd;
	}

	// 8. 구동 명령 (매 주기, 바퀴 속도 비율 = 선회 반경 비율)
	for(ch = 0; ch < PROC_CH_CNT; ch++)
	{
		ratio = steer->whl_spd_ratio[ch];

		(void)Ctrl_Set_Limit_DRV_CH(ch, Limit_Mps_Remote_Ctrl(max_spd * ratio), 0.0f, 0.0f);
		if(_drv_md_Remote_Ctrl == 1U)	{(void)Ctrl_Drive_Torque_DRV_CH(ch, gear[ch], acc * ratio);}
		else							{(void)Ctrl_Drive_Speed_DRV_CH(ch, gear[ch], acc * 0.01f * max_spd * ratio);}
		(void)Ctrl_Brake_DRV_CH(ch, brk);
	}
}
