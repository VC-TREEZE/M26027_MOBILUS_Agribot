#include "ctrl_cmd_ctrl_individual.h"

/*
 * 명령 제어 Individual (M26016 VCU ctrl_cmd_ctrl_unit.c Proc_Command_Ctrl_Mode_Single 자리)
 *  처리 순서 : 조향 동기화 멈춤 -> 바퀴별 조향 (원점 · 각) -> 바퀴별 구동 (P · 정지 -> 구동 모드 전환 -> 구동 명령)
 *  설명 : ctrl_cmd_ctrl_individual.h
 */

static st_timer _timer_stop_Ind_Ctrl;
static void Set_Wait_Time_Stop_Ind_Ctrl(uint32_t delay)
{
	_timer_stop_Ind_Ctrl.delay_ms = delay;
	_timer_stop_Ind_Ctrl.start_tick = HAL_GetTick();
}
static uint8_t Check_Wait_Time_Stop_Ind_Ctrl(void)
{
	uint32_t diff_time = CAL_DIFF_TIMER_TICK(_timer_stop_Ind_Ctrl.start_tick, HAL_GetTick());

	if(diff_time < _timer_stop_Ind_Ctrl.delay_ms)	{return TIMER_WAIT;}
	return TIMER_END;
}

static uint8_t _is_md_wait_Ind_Ctrl[PROC_CH_CNT];		// 가속 · 목표 속도 0 대기 (구동 모드 전환 / 제어권 얻음)
static uint8_t _drv_md_Ind_Ctrl[PROC_CH_CNT];			// 적용 중 구동 모드 (0 속도, 1 토크)
static float _stop_brk_pct_Ind_Ctrl[PROC_CH_CNT];		// P 브레이크 %
static uint8_t _is_home_prev_Ind_Ctrl[PROC_CH_CNT];		// 이전 원점 요청 (0 -> 1 바뀐 순간만 원점)


// 제어권이 명령 제어 Individual 이 아니거나 EMS · 정지 시퀀스 중 : 다시 시작할 때 구동 0 부터
//  원점 요청은 1 로 두어 들어올 때 이미 1 이면 원점하지 않음 (0 -> 1 을 다시 받아야 함)
void Reset_Command_Ctrl_Mode_Individual(void)
{
	uint8_t ch;

	for(ch = 0; ch < PROC_CH_CNT; ch++)
	{
		_is_md_wait_Ind_Ctrl[ch] = true;
		_drv_md_Ind_Ctrl[ch] = proc_comm.cmd.ind_drv_md_cmd[ch];
		_stop_brk_pct_Ind_Ctrl[ch] = 0.0f;
		_is_home_prev_Ind_Ctrl[ch] = true;
	}
	Set_Wait_Time_Stop_Ind_Ctrl(0U);
}


// 바퀴 조향 : 원점 (0 -> 1, 4륜 정지 중) · 목표 각 (유효할 때만, 아니면 마지막 각 유지)
static void Steer_Ind_Ctrl(pst_proc_cmd cmd, uint8_t ch, uint8_t is_stopped)
{
	float deg, dps, acc;

	if((cmd->ind_str_home_req_cmd[ch] == 1U) && (_is_home_prev_Ind_Ctrl[ch] != true) && (is_stopped == true))
	{
		(void)Ctrl_Home_STR_CH(ch);
	}
	_is_home_prev_Ind_Ctrl[ch] = (cmd->ind_str_home_req_cmd[ch] == 1U) ? true : false;

	if(cmd->ind_str_valid_st[ch] != true)	{return;}

	deg = cmd->ind_str_deg_cmd[ch];
	if(deg > STEER_ANGLE_MAX_DEG)			{deg = STEER_ANGLE_MAX_DEG;}
	else if(deg < -STEER_ANGLE_MAX_DEG)		{deg = -STEER_ANGLE_MAX_DEG;}

	dps = 0.0f;
	acc = 0.0f;
	if(cmd->ind_str_angvel_en_cmd[ch] == 1U)
	{
		dps = cmd->ind_str_dps_cmd[ch];
		acc = cmd->ind_str_acc_dps2_cmd[ch];
		if(dps > STR_SYNC_WHL_MAX_DPS)	{dps = STR_SYNC_WHL_MAX_DPS;}
	}

	proc_comm.steer.whl_deg_target[ch] = deg;
	(void)Ctrl_Set_Limit_STR_CH(ch, acc, acc);
	(void)Ctrl_Steer_STR_CH(ch, deg, dps);
}

// 바퀴 구동 : P 브레이크 -> 구동 모드 전환 대기 -> 구동 · 브레이크 명령
static void Drive_Ind_Ctrl(pst_proc_cmd cmd, uint8_t ch, uint8_t is_brk_step)
{
	uint8_t gear = cmd->ind_gear_cmd[ch];
	uint8_t md = cmd->ind_drv_md_cmd[ch];
	float acc = cmd->ind_acc_pct_cmd[ch];
	float spd = cmd->ind_spd_mps_cmd[ch];
	float brk = cmd->ind_brk_pct_cmd[ch];
	uint8_t is_hold = false;				// true = 구동 0 (가속 0 · 목표 속도 0, 관성)

	// 1. P : 주행 중이면 브레이크 순차 증가 (명령 브레이크와 큰 값), 정지하면 0 (기어 P 가 위치 고정)
	if((gear == DRV_CH_GEAR_P) && (IS_Stopped_DRV_CH(ch) != true))
	{
		if(is_brk_step == true)
		{
			_stop_brk_pct_Ind_Ctrl[ch] += CTRL_STOP_BRK_STEP_PCT;
			if(_stop_brk_pct_Ind_Ctrl[ch] > 100.0f)	{_stop_brk_pct_Ind_Ctrl[ch] = 100.0f;}
		}
		is_hold = true;
	}
	else
	{
		_stop_brk_pct_Ind_Ctrl[ch] = 0.0f;
	}
	if(_stop_brk_pct_Ind_Ctrl[ch] > brk)	{brk = _stop_brk_pct_Ind_Ctrl[ch];}

	// 2. 구동 모드 : 바뀌면 그 바퀴의 가속 · 목표 속도 0 을 받을 때까지 구동 0
	if(md != _drv_md_Ind_Ctrl[ch])
	{
		_drv_md_Ind_Ctrl[ch] = md;
		_is_md_wait_Ind_Ctrl[ch] = true;
	}
	if(_is_md_wait_Ind_Ctrl[ch] == true)
	{
		if((acc <= 0.0f) && (spd <= 0.0f))	{_is_md_wait_Ind_Ctrl[ch] = false;}
		else								{is_hold = true;}
	}

	if(is_hold == true)
	{
		acc = 0.0f;
		spd = 0.0f;
	}

	// 3. 구동 명령 (매 주기)
	(void)Ctrl_Set_Limit_DRV_CH(ch, cmd->max_spd_mps_cmd, 0.0f, 0.0f);
	if(md == 1U)	{(void)Ctrl_Drive_Torque_DRV_CH(ch, gear, acc);}
	else			{(void)Ctrl_Drive_Speed_DRV_CH(ch, gear, spd);}
	(void)Ctrl_Brake_DRV_CH(ch, brk);
}


void Proc_Command_Ctrl_Mode_Individual(void)
{
	pst_proc_cmd cmd = &proc_comm.cmd;
	uint8_t is_stopped = IS_Drv_All_Stopped_Ctrl_Mode();
	uint8_t is_brk_step = false;
	uint8_t ch;

	// P 브레이크 증가 시점 (4 바퀴 같은 주기)
	if(TIMER_END == Check_Wait_Time_Stop_Ind_Ctrl())
	{
		is_brk_step = true;
		Set_Wait_Time_Stop_Ind_Ctrl(CTRL_STOP_BRK_PERIOD_MS);
	}

	// 1. 조향 동기화 멈춤 : 바퀴별 각을 직접 명령 (Bulk 로 돌아가면 STR_SYNC 가 현재 바퀴 각에서 다시 시작)
	Ctrl_Release_STR_SYNC();

	// 2. 바퀴별 조향 · 구동 (Node 1 FL, 2 FR, 3 RL, 4 RR)
	for(ch = 0; ch < PROC_CH_CNT; ch++)
	{
		Steer_Ind_Ctrl(cmd, ch, is_stopped);
		Drive_Ind_Ctrl(cmd, ch, is_brk_step);
	}
}
