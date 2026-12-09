#include "ctrl_drv_motor_comm.h"


st_DRV_CTRL_CMD DRV_CTRL_CMD;

#define DRVC_STOP_REFRESH_MS		(100U)		// 정지 지령 재송신 주기 (같은 정지 지령 반복 호출 억제)

st_timer _timer_active_Ctrl_CANOPEN_DRV;
void Set_Wait_Time_Active_Ctrl_CANOPEN_DRV(uint32_t delay)
{
	_timer_active_Ctrl_CANOPEN_DRV.delay_ms = delay;
	_timer_active_Ctrl_CANOPEN_DRV.start_tick = HAL_GetTick();
}
uint8_t Check_Wait_Time_Active_Ctrl_CANOPEN_DRV(void)
{
	uint32_t get_tick = HAL_GetTick();
	uint32_t diff_time = CAL_DIFF_TIMER_TICK(_timer_active_Ctrl_CANOPEN_DRV.start_tick, get_tick);

	if(diff_time < _timer_active_Ctrl_CANOPEN_DRV.delay_ms)
	{
		return TIMER_WAIT;
	}
	return TIMER_END;
}
uint8_t _STEP_Active_Ctrl_CANOPEN_DRV = 0;

static uint8_t _enable_prev_CANOPEN_DRV = false;
static uint8_t _last_cmd_CANOPEN_DRV[DRVC_WHEEL_CNT];
static uint32_t _stop_tick_CANOPEN_DRV[DRVC_WHEEL_CNT];


/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// 채널 함수 테이블 (DRVC_W_FL / FR / RL / RR 순서)

typedef struct
{
	uint8_t (*IS_Ready)(void);
	uint8_t (*IS_Fault)(void);
	int32_t (*Get_Speed)(void);
	int32_t (*Get_Position)(void);
	uint16_t (*Get_Current)(void);
	uint8_t (*Velocity)(int16_t);
	uint8_t (*Torque)(int16_t);
	uint8_t (*Stop)(uint8_t);
	pst_CANOPEN_DRV_PROC proc;
}st_DRV_CH_FUNC;

static const st_DRV_CH_FUNC DRV_CH_CANOPEN_DRV[DRVC_WHEEL_CNT] =
{
	{IS_Ready_CANOPEN_DRV_FL, IS_Fault_CANOPEN_DRV_FL, Get_Speed_01Hz_CANOPEN_DRV_FL, Get_Position_CANOPEN_DRV_FL, Get_Phase_Current_CANOPEN_DRV_FL,
	 Ctrl_Velocity_Mode_CANOPEN_DRV_FL, Ctrl_Torque_Mode_CANOPEN_DRV_FL, Ctrl_Stop_CANOPEN_DRV_FL, &CANOPEN_DRV_FL_PROC_DATA},
	{IS_Ready_CANOPEN_DRV_FR, IS_Fault_CANOPEN_DRV_FR, Get_Speed_01Hz_CANOPEN_DRV_FR, Get_Position_CANOPEN_DRV_FR, Get_Phase_Current_CANOPEN_DRV_FR,
	 Ctrl_Velocity_Mode_CANOPEN_DRV_FR, Ctrl_Torque_Mode_CANOPEN_DRV_FR, Ctrl_Stop_CANOPEN_DRV_FR, &CANOPEN_DRV_FR_PROC_DATA},
	{IS_Ready_CANOPEN_DRV_RL, IS_Fault_CANOPEN_DRV_RL, Get_Speed_01Hz_CANOPEN_DRV_RL, Get_Position_CANOPEN_DRV_RL, Get_Phase_Current_CANOPEN_DRV_RL,
	 Ctrl_Velocity_Mode_CANOPEN_DRV_RL, Ctrl_Torque_Mode_CANOPEN_DRV_RL, Ctrl_Stop_CANOPEN_DRV_RL, &CANOPEN_DRV_RL_PROC_DATA},
	{IS_Ready_CANOPEN_DRV_RR, IS_Fault_CANOPEN_DRV_RR, Get_Speed_01Hz_CANOPEN_DRV_RR, Get_Position_CANOPEN_DRV_RR, Get_Phase_Current_CANOPEN_DRV_RR,
	 Ctrl_Velocity_Mode_CANOPEN_DRV_RR, Ctrl_Torque_Mode_CANOPEN_DRV_RR, Ctrl_Stop_CANOPEN_DRV_RR, &CANOPEN_DRV_RR_PROC_DATA},
};


/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// 명령 입력 API

void Ctrl_Drive_Enable(uint8_t enable)
{
	DRV_CTRL_CMD.enable = (enable != 0) ? true : false;
}

// gear : DRVC_GEAR_P/R/N/D, drive_mode : DRVC_MODE_SPEED/TORQUE, throttle/brake : 0~100 %
void Ctrl_Drive_Command(uint8_t gear, uint8_t drive_mode, float throttle_pct, float brake_pct)
{
	if(gear > DRVC_GEAR_D)	{gear = DRVC_GEAR_P;}

	DRV_CTRL_CMD.gear = gear;
	DRV_CTRL_CMD.drive_mode = (drive_mode == DRVC_MODE_TORQUE) ? DRVC_MODE_TORQUE : DRVC_MODE_SPEED;
	DRV_CTRL_CMD.throttle_pct = throttle_pct;
	DRV_CTRL_CMD.brake_pct = brake_pct;
	DRV_CTRL_CMD.cmd_tick = HAL_GetTick();
	DRV_CTRL_CMD.IS_CMD_TIMEOUT = false;
}

// emg = 0 : 정지 요청 (역토크 감속 후 유지), 1 : 비상 정지
void Ctrl_Drive_Stop(uint8_t emg)
{
	if(emg)	{DRV_CTRL_CMD.emg_req = true;}
	else	{DRV_CTRL_CMD.stop_req = true;}
}

void Ctrl_Drive_Stop_Release(void)
{
	DRV_CTRL_CMD.stop_req = false;
	DRV_CTRL_CMD.emg_req = false;
}

// IMU 피치 (deg, + = 전진 방향 오르막). valid = 0 이면 경사 보상 미사용 (HOLD 적분으로 학습)
void Ctrl_Drive_Set_Slope(float pitch_deg, uint8_t valid)
{
	DRV_CTRL_CMD.slope_deg = pitch_deg;
	DRV_CTRL_CMD.slope_valid = (valid != 0) ? true : false;
}


/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// Processor

void Initialize_Ctrl_CANOPEN_DRV(void)
{
	uint8_t w;

	memset(&DRV_CTRL_CMD, 0, sizeof(DRV_CTRL_CMD));
	DRV_CTRL_CMD.enable = DRVC_DEFAULT_ENABLE;
	DRV_CTRL_CMD.gear = DRVC_GEAR_P;
	DRV_CTRL_CMD.drive_mode = DRVC_MODE_SPEED;
	DRV_CTRL_CMD.IS_CMD_TIMEOUT = true;

	for(w = 0; w < DRVC_WHEEL_CNT; w++)
	{
		_last_cmd_CANOPEN_DRV[w] = DRVC_CMD_NONE;
		_stop_tick_CANOPEN_DRV[w] = 0;
	}
	_enable_prev_CANOPEN_DRV = false;
	_STEP_Active_Ctrl_CANOPEN_DRV = STEP0;
	Set_Wait_Time_Active_Ctrl_CANOPEN_DRV(DRVC_PERIOD_MS);

	memset(&drvc_in, 0, sizeof(drvc_in));
	Drv_Ctrl_Reset();
}

// 정지 계열 지령 : 바뀔 때 + DRVC_STOP_REFRESH_MS 마다 재송신
static uint8_t Send_Stop_CANOPEN_DRV(uint8_t w, uint8_t hw_mode, uint8_t cmd, uint32_t get_tick)
{
	if((_last_cmd_CANOPEN_DRV[w] == cmd) &&
	   (CAL_DIFF_TIMER_TICK(_stop_tick_CANOPEN_DRV[w], get_tick) < DRVC_STOP_REFRESH_MS))
	{
		return true;
	}
	if(DRV_CH_CANOPEN_DRV[w].Stop(hw_mode) != true)	{return false;}
	_stop_tick_CANOPEN_DRV[w] = get_tick;
	return true;
}

static void Dispatch_CANOPEN_DRV(const DrvCtrlOutput_t *out, uint32_t get_tick)
{
	uint8_t w;

	for(w = 0; w < DRVC_WHEEL_CNT; w++)
	{
		const st_DRV_CH_FUNC *ch = &DRV_CH_CANOPEN_DRV[w];
		uint8_t ok = false;

		switch(out->cmd[w])
		{
			case DRVC_CMD_SPEED:		ok = ch->Velocity(out->value[w]);	break;
			case DRVC_CMD_TORQUE:		ok = ch->Torque(out->value[w]);		break;
			case DRVC_CMD_STOP:			ok = Send_Stop_CANOPEN_DRV(w, DRV_HW_MODE_STOP, DRVC_CMD_STOP, get_tick);			break;
			case DRVC_CMD_EMG_STOP:		ok = Send_Stop_CANOPEN_DRV(w, DRV_HW_MODE_EMG_STOP, DRVC_CMD_EMG_STOP, get_tick);	break;
			case DRVC_CMD_FREE_STOP:	ok = Send_Stop_CANOPEN_DRV(w, DRV_HW_MODE_FREE_STOP, DRVC_CMD_FREE_STOP, get_tick);	break;
			default:					break;
		}
		_last_cmd_CANOPEN_DRV[w] = (ok == true) ? out->cmd[w] : DRVC_CMD_NONE;
	}
}

// 제어기 해제 시 1회 : 모든 바퀴 정상 정지 (이후 채널 API 직접 사용)
static void Release_CANOPEN_DRV(void)
{
	uint8_t w;
	for(w = 0; w < DRVC_WHEEL_CNT; w++)
	{
		DRV_CH_CANOPEN_DRV[w].Stop(DRV_HW_MODE_STOP);
		_last_cmd_CANOPEN_DRV[w] = DRVC_CMD_NONE;
	}
	Drv_Ctrl_Reset();
}

/*
 * 주행 제어 (Active_Processor 에서 매 루프 호출, DRVC_PERIOD_MS 마다 실행)
 *  1. 입력 세팅 : 명령(DRV_CTRL_CMD) + 바퀴 피드백(속도/위치/전류/고장)
 *  2. Drv_Ctrl_Update : 상태 판단 + 토크/방향 계산
 *  3. 채널 API 로 전달 (속도 / 토크 / 정지)
 */
void Proc_Ctrl_CANOPEN_DRV(void)
{
	uint8_t w;
	uint32_t get_tick = HAL_GetTick();
	uint32_t diff_time = CAL_DIFF_TIMER_TICK(_timer_active_Ctrl_CANOPEN_DRV.start_tick, get_tick);		// 지난 실행 후 경과 시간 (dt)

	if(DRV_CTRL_CMD.enable != true)
	{
		if(_enable_prev_CANOPEN_DRV == true)	{Release_CANOPEN_DRV();}
		_enable_prev_CANOPEN_DRV = false;
		return;
	}
	if(_enable_prev_CANOPEN_DRV != true)
	{
		Drv_Ctrl_Reset();
		_enable_prev_CANOPEN_DRV = true;
	}

	switch(_STEP_Active_Ctrl_CANOPEN_DRV)
	{
		case STEP0:
			{
				//Tiemer Waite//
				if(TIMER_END != Check_Wait_Time_Active_Ctrl_CANOPEN_DRV())	{	break;	}
				Set_Wait_Time_Active_Ctrl_CANOPEN_DRV(DRVC_PERIOD_MS);

				// 명령 미갱신 -> 정지 요청 (가속 0)
				if(CAL_DIFF_TIMER_TICK(DRV_CTRL_CMD.cmd_tick, get_tick) > DRVC_CMD_TIMEOUT_MS)
				{
					DRV_CTRL_CMD.IS_CMD_TIMEOUT = true;
				}

				// 1. 입력 세팅
				drvc_in.dt = (float)diff_time / 1000.0f;
				drvc_in.gear = DRV_CTRL_CMD.gear;
				drvc_in.drive_mode = DRV_CTRL_CMD.drive_mode;
				drvc_in.throttle_pct = (DRV_CTRL_CMD.IS_CMD_TIMEOUT == true) ? 0.0f : DRV_CTRL_CMD.throttle_pct;
				drvc_in.brake_pct = (DRV_CTRL_CMD.IS_CMD_TIMEOUT == true) ? 0.0f : DRV_CTRL_CMD.brake_pct;
				drvc_in.stop_req = ((DRV_CTRL_CMD.stop_req == true) || (DRV_CTRL_CMD.IS_CMD_TIMEOUT == true)) ? true : false;
				drvc_in.emg_req = DRV_CTRL_CMD.emg_req;
				drvc_in.slope_deg = DRV_CTRL_CMD.slope_deg;
				drvc_in.slope_valid = DRV_CTRL_CMD.slope_valid;

				for(w = 0; w < DRVC_WHEEL_CNT; w++)
				{
					const st_DRV_CH_FUNC *ch = &DRV_CH_CANOPEN_DRV[w];
					DrvCtrlWheelIn_t *wi = &drvc_in.wheel[w];

					wi->valid = ch->IS_Ready();
					wi->fault = ch->proc->fault_code;
					wi->speed_mps = Drv_01Hz_To_Mps(ch->Get_Speed());
					wi->position = ch->Get_Position();
					wi->phase_current_a = (float)ch->Get_Current() * 0.01f;
					// 통신 단절 바퀴 : 지령 이력 초기화 (재연결 시 처음부터 다시 송신)
					if(wi->valid != true)
					{
						_last_cmd_CANOPEN_DRV[w] = DRVC_CMD_NONE;
						_stop_tick_CANOPEN_DRV[w] = 0;
					}
					wi->last_cmd = _last_cmd_CANOPEN_DRV[w];
				}

				// 2. 제어 연산
				Drv_Ctrl_Update(&drvc_in, &drvc_out);

				// 3. 채널 전달
				Dispatch_CANOPEN_DRV(&drvc_out, get_tick);
			}
			break;
	}
}
