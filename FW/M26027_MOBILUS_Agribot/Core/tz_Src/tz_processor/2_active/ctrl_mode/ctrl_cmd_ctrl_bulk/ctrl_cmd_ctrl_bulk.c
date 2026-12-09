#include "ctrl_cmd_ctrl_bulk.h"

/*
 * 명령 제어 Bulk (M26016 VCU ctrl_cmd_ctrl_bulk.c Proc_Command_Ctrl_Mode_Bulk 자리, 흐름은 리모컨 ctrl_remote.c 와 같음)
 *  처리 순서 : 조향 모드 -> 차량 기어 -> 조향 (STR_SYNC) -> P · 정지 -> 구동 모드 전환 -> 정렬 -> 바퀴별 기어 -> 구동 명령
 *  설명 · 상수 : ctrl_cmd_ctrl_bulk.h
 */

static st_timer _timer_stop_Bulk_Ctrl;
static void Set_Wait_Time_Stop_Bulk_Ctrl(uint32_t delay)
{
	_timer_stop_Bulk_Ctrl.delay_ms = delay;
	_timer_stop_Bulk_Ctrl.start_tick = HAL_GetTick();
}
static uint8_t Check_Wait_Time_Stop_Bulk_Ctrl(void)
{
	uint32_t diff_time = CAL_DIFF_TIMER_TICK(_timer_stop_Bulk_Ctrl.start_tick, HAL_GetTick());

	if(diff_time < _timer_stop_Bulk_Ctrl.delay_ms)	{return TIMER_WAIT;}
	return TIMER_END;
}

static uint8_t _is_md_wait_Bulk_Ctrl = true;			// 가속 · 목표 속도 0 대기 (구동 모드 전환 / 제어권 얻음)
static uint8_t _is_align_wait_Bulk_Ctrl = true;			// 조향 정렬 대기 (조향 모드 바뀜 / 제어권 얻음)
static int8_t _zt_dir_Bulk_Ctrl = 0;					// 적용 중 제로턴 방향 (0 없음)
static uint8_t _is_stop_run_Bulk_Ctrl = false;			// P · 정지 브레이크 증가 중
static float _stop_brk_pct_Bulk_Ctrl = 0.0f;			// P · 정지 브레이크 %


// 제어권이 명령 제어 Bulk 가 아니거나 EMS · 정지 시퀀스 중 : 다시 시작할 때 구동 0 · 정렬부터, 조향 각속도 기본값
void Reset_Command_Ctrl_Mode_Bulk(void)
{
	_is_md_wait_Bulk_Ctrl = true;
	_is_align_wait_Bulk_Ctrl = true;
	_zt_dir_Bulk_Ctrl = 0;
	_is_stop_run_Bulk_Ctrl = false;
	_stop_brk_pct_Bulk_Ctrl = 0.0f;
	Ctrl_Set_Limit_STR_SYNC(0.0f, 0.0f, 0.0f);
}


// 조향 모드 (리모컨과 같음) : 정지 = 모든 모드, 주행 중 = 대표각 작을 때 0 ~ 3 끼리
static uint8_t Steer_Mode_Bulk_Ctrl(pst_proc_cmd cmd, uint8_t is_stopped)
{
	uint8_t mode = proc_comm.vcu_steer_mode;
	float rep_deg = cmd->steer_pct_cmd * Get_Max_Deg_STR_SYNC(mode) / 100.0f;

	if(rep_deg < 0.0f)	{rep_deg = -rep_deg;}

	if(is_stopped == true)
	{
		mode = (cmd->steer_md_cmd <= STEER_MD_SELF_PARKING) ? cmd->steer_md_cmd : STEER_MD_FRONT;
	}
	else if((rep_deg <= BULK_CTRL_STEER_MD_CHG_DEG) && (cmd->steer_md_cmd <= STEER_MD_OPPOSITE))
	{
		mode = cmd->steer_md_cmd;
	}
	return mode;
}

// P · 정지 브레이크 (기어 P / 조향 모드 5) : 주행 중이면 순차 증가, 정지하면 0 (기어 P 가 위치 고정)
static float Stop_Brake_Bulk_Ctrl(pst_proc_cmd cmd, uint8_t is_stopped)
{
	if(((cmd->parking_cmd == 0U) && (cmd->stop_cmd == 0U)) || (is_stopped == true))
	{
		_is_stop_run_Bulk_Ctrl = false;
		_stop_brk_pct_Bulk_Ctrl = 0.0f;
		return 0.0f;
	}

	if(_is_stop_run_Bulk_Ctrl != true)
	{
		_is_stop_run_Bulk_Ctrl = true;
		_stop_brk_pct_Bulk_Ctrl = 0.0f;
		Set_Wait_Time_Stop_Bulk_Ctrl(0U);
	}
	if(TIMER_END == Check_Wait_Time_Stop_Bulk_Ctrl())
	{
		_stop_brk_pct_Bulk_Ctrl += CTRL_STOP_BRK_STEP_PCT;
		if(_stop_brk_pct_Bulk_Ctrl > 100.0f)	{_stop_brk_pct_Bulk_Ctrl = 100.0f;}
		Set_Wait_Time_Stop_Bulk_Ctrl(CTRL_STOP_BRK_PERIOD_MS);
	}
	return _stop_brk_pct_Bulk_Ctrl;
}

// 제로턴 바퀴별 기어 : D 만 회전 (방향 바꿈은 4륜 정지 후, 그 전 구동 0), 불감대 안 = N, D 외 = N (P 는 P)
static void Zero_Turn_Gear_Bulk_Ctrl(pst_proc_cmd cmd, uint8_t is_stopped, uint8_t gear[PROC_CH_CNT], uint8_t *is_hold)
{
	int8_t dir = cmd->zero_turn_dir_cmd;
	uint8_t ch;

	if(cmd->gear_cmd != DRV_CH_GEAR_D)
	{
		for(ch = 0; ch < PROC_CH_CNT; ch++)	{gear[ch] = (cmd->gear_cmd == DRV_CH_GEAR_P) ? DRV_CH_GEAR_P : DRV_CH_GEAR_N;}
		return;
	}

	if((dir != 0) && (dir != _zt_dir_Bulk_Ctrl))
	{
		if(is_stopped == true)	{_zt_dir_Bulk_Ctrl = dir;}
		else					{*is_hold = true;}
	}

	Calc_Zero_Turn_Gear((dir == 0) ? 0 : _zt_dir_Bulk_Ctrl, gear);
}

// 바퀴별 최대 속도 제한 : BULK_CTRL_LIMIT_STEP_MPS 단위, 최소 BULK_CTRL_LIMIT_MIN_MPS
static float Limit_Mps_Bulk_Ctrl(float mps)
{
	mps = (float)((int32_t)((mps / BULK_CTRL_LIMIT_STEP_MPS) + 0.5f)) * BULK_CTRL_LIMIT_STEP_MPS;
	if(mps < BULK_CTRL_LIMIT_MIN_MPS)	{mps = BULK_CTRL_LIMIT_MIN_MPS;}
	return mps;
}


void Proc_Command_Ctrl_Mode_Bulk(void)
{
	pst_proc_cmd cmd = &proc_comm.cmd;
	pst_proc_steer steer = &proc_comm.steer;
	uint8_t is_stopped = IS_Drv_All_Stopped_Ctrl_Mode();
	uint8_t is_hold = false;				// true = 구동 0 (가속 0 · 목표 속도 0, 관성)
	uint8_t gear[PROC_CH_CNT];
	float acc = cmd->acc_pct_cmd;
	float spd = cmd->spd_mps_cmd;
	float brk = cmd->brk_pct_cmd;
	float stop_brk, max_spd, ratio;
	uint8_t mode, ch;

	// 0. 조향 각속도 : Str_AngVel_En 1 = 제한 해제, 0 = 기본값
	if(cmd->str_angvel_en_cmd == 1U)	{Ctrl_Set_Limit_STR_SYNC(STR_SYNC_WHL_MAX_DPS, 0.0f, 0.0f);}
	else								{Ctrl_Set_Limit_STR_SYNC(0.0f, 0.0f, 0.0f);}

	// 1. 조향 모드 (바뀌면 정렬 대기, 제로턴이 아니면 제로턴 방향 지움)
	mode = Steer_Mode_Bulk_Ctrl(cmd, is_stopped);
	if(mode != proc_comm.vcu_steer_mode)	{_is_align_wait_Bulk_Ctrl = true;}
	if(mode != STEER_MD_ZERO_TURN)			{_zt_dir_Bulk_Ctrl = 0;}
	proc_comm.vcu_steer_mode = mode;

	// 2. 차량 기어 (크랩 R 반전 기준) : 정지 중에만 바꿈. 바퀴 기어 접수는 명령 API 가 판단
	if(is_stopped == true)	{proc_comm.vcu_gear_mode = cmd->gear_cmd;}

	// 3. 조향 : 입력 % -> 대표각 · 바퀴 목표 각 -> STR_SYNC
	Calc_Steer_Target_Deg(mode, proc_comm.vcu_gear_mode, cmd->steer_pct_cmd, steer);
	Ctrl_Steer_STR_SYNC(mode, steer->deg_target);

	// 4. P · 정지 : 구동 0, 주행 중이면 브레이크 순차 증가 (명령 브레이크와 큰 값)
	stop_brk = Stop_Brake_Bulk_Ctrl(cmd, is_stopped);
	if((cmd->parking_cmd != 0U) || (cmd->stop_cmd != 0U))	{is_hold = true;}
	if(stop_brk > brk)	{brk = stop_brk;}

	// 5. 구동 모드 (vcu_drive_mode 0 속도 / 1 토크) : 바뀌면 가속 · 목표 속도 0 을 받을 때까지 구동 0
	if(cmd->drv_md_cmd != proc_comm.vcu_drive_mode)
	{
		proc_comm.vcu_drive_mode = cmd->drv_md_cmd;
		_is_md_wait_Bulk_Ctrl = true;
	}
	if(_is_md_wait_Bulk_Ctrl == true)
	{
		if((cmd->acc_pct_cmd <= 0.0f) && (cmd->spd_mps_cmd <= 0.0f))	{_is_md_wait_Bulk_Ctrl = false;}
		else															{is_hold = true;}
	}

	// 6. 정렬 : 조향 모드가 바뀐 뒤 4 바퀴가 목표 ±STEER_ALIGN_TOL_DEG 안에 들어올 때까지 구동 0 (관성)
	if(_is_align_wait_Bulk_Ctrl == true)
	{
		if(IS_Steer_Aligned(steer) == true)	{_is_align_wait_Bulk_Ctrl = false;}
		else								{is_hold = true;}
	}

	// 7. 바퀴별 기어 · 최대 속도
	if(mode == STEER_MD_ZERO_TURN)
	{
		Zero_Turn_Gear_Bulk_Ctrl(cmd, is_stopped, gear, &is_hold);
		max_spd = ZERO_TURN_MAX_SPD_MPS;
		if(spd > max_spd)	{spd = max_spd;}
	}
	else
	{
		for(ch = 0; ch < PROC_CH_CNT; ch++)	{gear[ch] = cmd->gear_cmd;}
		max_spd = cmd->max_spd_mps_cmd;
	}

	if(is_hold == true)
	{
		acc = 0.0f;
		spd = 0.0f;
	}

	// 8. 구동 명령 (매 주기, 바퀴 속도 비율 = 선회 반경 비율). 적용 가속 (MON) : 속도 모드 = 목표 속도 / 최대 속도 %
	if(proc_comm.vcu_drive_mode == 1U)	{proc_comm.vcu_acc_pct_cmd = acc;}
	else								{proc_comm.vcu_acc_pct_cmd = (max_spd > 0.0f) ? (spd * 100.0f / max_spd) : 0.0f;}
	proc_comm.vcu_brk_pct_cmd = brk;
	for(ch = 0; ch < PROC_CH_CNT; ch++)
	{
		ratio = steer->whl_spd_ratio[ch];

		(void)Ctrl_Set_Limit_DRV_CH(ch, Limit_Mps_Bulk_Ctrl(max_spd * ratio), 0.0f, 0.0f);
		if(proc_comm.vcu_drive_mode == 1U)	{(void)Ctrl_Drive_Torque_DRV_CH(ch, gear[ch], acc * ratio);}
		else								{(void)Ctrl_Drive_Speed_DRV_CH(ch, gear[ch], spd * ratio);}
		(void)Ctrl_Brake_DRV_CH(ch, brk);
	}
}
