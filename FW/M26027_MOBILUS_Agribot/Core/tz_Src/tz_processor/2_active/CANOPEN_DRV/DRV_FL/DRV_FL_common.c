#include "DRV_FL_common.h"


st_CANOPEN_DRV_PROC CANOPEN_DRV_FL_PROC_DATA;

static uint32_t _bootup_tick_CANOPEN_DRV_FL = 0;


st_timer _timer_active_CANOPEN_DRV_FL;
void Set_Wait_Time_Active_CANOPEN_DRV_FL(uint32_t delay)
{
	_timer_active_CANOPEN_DRV_FL.delay_ms = delay;
	_timer_active_CANOPEN_DRV_FL.start_tick = HAL_GetTick();
}
uint8_t Check_Wait_Time_Active_CANOPEN_DRV_FL(void)
{
	uint32_t get_tick = HAL_GetTick();
	uint32_t diff_time = CAL_DIFF_TIMER_TICK(_timer_active_CANOPEN_DRV_FL.start_tick, get_tick);

	if(diff_time < _timer_active_CANOPEN_DRV_FL.delay_ms)
	{
		return TIMER_WAIT;
	}
	return TIMER_END;
}


// 부팅 / 통신 단절 시 채널 상태 전체 초기화 (제한값 포함 기본값 복귀, 처음 부팅과 동일)
//  -> 통신 확인(Heartbeat/Boot-up) -> Init -> 기본값 지령(속도 0) 순으로 다시 진행한다.
//  상위에서 바꾼 제한값은 재연결 후 IS_Ready 시점에 다시 설정해야 한다.
void Reset_Active_CANOPEN_DRV_FL(void)
{
	pst_CANOPEN_DRV_PROC p = &CANOPEN_DRV_FL_PROC_DATA;

	memset(p, 0, sizeof(st_CANOPEN_DRV_PROC));

	p->set_limit.MaxSpeed = Drv_Limit_U16(Drv_Mps_To_01Hz(CANOPEN_DRV_DEF_MAX_SPEED_MPS));
	p->set_limit.Acc = Drv_Limit_U16(Drv_Mps2_To_01Hz_S(CANOPEN_DRV_DEF_ACC_MPS2));
	p->set_limit.Dec = Drv_Limit_U16(Drv_Mps2_To_01Hz_S(CANOPEN_DRV_DEF_DEC_MPS2));
	p->set_limit.CurrentLimit = CANOPEN_DRV_DEF_CURRENT_LIMIT;
	p->set_limit.CurrentRate = CANOPEN_DRV_DEF_CURRENT_RATE;
	p->set_limit.IS_SET_RPDO2 = false;
	p->set_limit.IS_SET_CURRENT_LIMIT = false;
	p->IS_DEFAULT_SENT = false;

	p->IS_SET_MOT_INIT = false;
	p->IS_SET_COMM = false;
	p->mot_mode_comm = DRV_MOT_MODE_NONE;
	p->mot_mode_state = DRV_MOT_MODE_NONE;
	p->mot_mode_run = DRV_MOT_MODE_NONE;
	p->mot_state = DRV_MOT_STATE_IDLE;
	p->test_step = STEP0;
	p->set_stop.STOP_Mode = DRV_HW_MODE_STOP;
	p->sdo_owner = DRV_SDO_OWNER_NONE;
	CANOPEN_DRV_SDO_Reset(&p->sdo);

	Reset_Initialize_CANOPEN_DRV_FL();
	Reset_Velocity_State_CANOPEN_DRV_FL();
	Reset_Torque_State_CANOPEN_DRV_FL();
	Reset_Stop_State_CANOPEN_DRV_FL();
	Reset_Position_State_CANOPEN_DRV_FL();
	Reset_Emg_Stop_State_CANOPEN_DRV_FL();

	Set_Wait_Time_Active_CANOPEN_DRV_FL(CANOPEN_DRV_INIT_DELAY_MS);
}


/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// RPDO1

// value : 차량 기준 부호 -> 바퀴 장착 방향(CANOPEN_DRV_DIR_FL)을 곱해 드라이버 기준으로 송신
// 속도/토크 모드는 0x2002/0x2003을 사용하지 않으므로 0으로 고정 (같은 지령 반복 송신 생략 비교용)
void RPDO1_Make_CANOPEN_DRV_FL(un_DRV_RPDO1 *pdo, uint8_t hw_mode, int16_t value)
{
	int32_t v = (int32_t)value * CANOPEN_DRV_DIR_FL;

	if(v > INT16_MAX)			{v = INT16_MAX;}
	else if(v < -INT16_MAX)		{v = -INT16_MAX;}

	pdo->CMD.mode = hw_mode;
	pdo->CMD.value = (int16_t)v;
	pdo->CMD.pos_ref = DRV_HW_POS_REF_ABS;
	pdo->CMD.target_pos = 0;
}

// 드라이버 현재 제어 모드 확인 (TPDO3 0x2000 에코)
uint8_t IS_Drv_Mode_CANOPEN_DRV_FL(uint8_t hw_mode)
{
#if (CANOPEN_DRV_MODE_ECHO_CHECK == 1)
	return (CANOPEN_DRV_FL_PARSING_DATA.tpdo3.CMD.mode == hw_mode) ? true : false;
#else
	return true;
#endif
}

// force = false : 마지막 송신과 같고 REFRESH 시간 이내면 송신 생략 (true 반환)
uint8_t RPDO1_Send_CANOPEN_DRV_FL(const un_DRV_RPDO1 *pdo, uint8_t force)
{
	pst_CANOPEN_DRV_PROC p = &CANOPEN_DRV_FL_PROC_DATA;
	uint32_t get_tick = HAL_GetTick();

	if((force != true) &&
	   (memcmp(pdo->b8, p->rpdo1_last.b8, sizeof(pdo->b8)) == 0) &&
	   (CAL_DIFF_TIMER_TICK(p->rpdo1_tick, get_tick) < CANOPEN_DRV_RPDO_REFRESH_MS))
	{
		return true;
	}

	if(CANOPEN_DRV_RPDO1_Write(CANOPEN_DRV_FL, pdo) != true)
	{
		return false;
	}
	p->rpdo1_last = *pdo;
	p->rpdo1_tick = get_tick;
	return true;
}


/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// 제한값 (RPDO2 : 가속/감속/최대속도, SDO : 전류 제한)

static void Proc_Limit_CANOPEN_DRV_FL(void)
{
	pst_CANOPEN_DRV_PROC p = &CANOPEN_DRV_FL_PROC_DATA;
	st_DRV_limit_comm *l = &p->set_limit;

	if(l->IS_SET_RPDO2 == true)
	{
		un_DRV_RPDO2 pdo;
		pdo.CMD.acc = l->Acc;
		pdo.CMD.dec = l->Dec;
		pdo.CMD.max_speed = l->MaxSpeed;
		if(CANOPEN_DRV_RPDO2_Write(CANOPEN_DRV_FL, &pdo) == true)
		{
			l->IS_SET_RPDO2 = false;
		}
	}

	if(l->IS_SET_CURRENT_LIMIT == true)
	{
		if((p->sdo_owner != DRV_SDO_OWNER_NONE) && (p->sdo_owner != DRV_SDO_OWNER_LIMIT))	{return;}
		p->sdo_owner = DRV_SDO_OWNER_LIMIT;

		un_DRV_SDO req;
		CANOPEN_DRV_SDO_Make(&req, CANOPEN_DRV_SDO_WRITE_2, DRV_OBJ_REG_MAX_CURRENT, 0x00, l->CurrentLimit);

		uint8_t result = CANOPEN_DRV_SDO_Transfer(CANOPEN_DRV_FL, &p->sdo, &req, &CANOPEN_DRV_FL_PARSING_DATA);
		if(result == CANOPEN_DRV_SDO_BUSY)	{return;}

		p->sdo_owner = DRV_SDO_OWNER_NONE;
		l->IS_SET_CURRENT_LIMIT = false;
		if(result != CANOPEN_DRV_SDO_DONE)
		{
			p->err_code = DRV_MOT_ERR_LIMIT_SDO;
			p->sdo_err_index = req.CMD.index;
			p->sdo_err_sub = req.CMD.sub;
			p->sdo_err_abort = (result == CANOPEN_DRV_SDO_ABORT) ? p->sdo.abort_code : 0;
		}
	}
}

// 드라이버 고장 (TPDO3 B0) 기록 : 지령 처리는 상위(주행 제어기)에서 판단한다.
static void Proc_Fault_Check_CANOPEN_DRV_FL(void)
{
	pst_CANOPEN_DRV_PROC p = &CANOPEN_DRV_FL_PROC_DATA;
	uint8_t fault = CANOPEN_DRV_FL_PARSING_DATA.tpdo3.CMD.fault;

	if(CANOPEN_DRV_FL_PARSING_DATA.IS_RD_tpdo3 != true)	{return;}

	if(fault != DRV_HW_FAULT_NONE)
	{
		if(p->fault_code != fault)
		{
			p->fault_code = fault;
			p->err_code = DRV_MOT_ERR_DRV_FAULT;
#if (CANOPEN_DRV_LOG_ENABLE == 1)
			printf("[CANOPEN_DRV_FL] FAULT %u\r\n", fault);
#endif
		}
	}
	else
	{
		p->fault_code = DRV_HW_FAULT_NONE;
	}
}


/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// Processor

void Processor_Active_CANOPEN_DRV_FL(void)
{
	pst_CANOPEN_DRV_PROC p = &CANOPEN_DRV_FL_PROC_DATA;

	// Communication Check
	if(CANOPEN_DRV_FL_RCV_DATA.IS_READY == false)
	{
		p->test_step = STEP0;
		Set_Wait_Time_Active_CANOPEN_DRV_FL(CANOPEN_DRV_INIT_DELAY_MS);		// Heartbeat 수신 시점부터 Init 지연

		// Boot-up 놓친 경우 대비 : Boot-up 재요청
		uint32_t get_tick = HAL_GetTick();
		if(CAL_DIFF_TIMER_TICK(_bootup_tick_CANOPEN_DRV_FL, get_tick) >= CANOPEN_DRV_BOOTUP_RETRY_MS)
		{
			if(CANOPEN_DRV_NMT_Write(CANOPEN_DRV_FL, CANOPEN_DRV_NMT_RESET_COMM) == true)
			{
				_bootup_tick_CANOPEN_DRV_FL = get_tick;
			}
		}
		return;
	}
	if(p->IS_SET_MOT_INIT != true)
	{
		Proc_Initialize_CANOPEN_DRV_FL();
		return;
	}

	// Default Command (Init 완료 후 1회)
	//  정지 상태 : 속도 0 (정지 유지) / 주행 중(proc_comm.is_vehicle_driving) : 토크 0 (급제동 방지)
	//  주행 제어기 사용 중이면 다음 제어 주기부터 제어기 지령으로 바뀐다.
	if(p->IS_DEFAULT_SENT != true)
	{
		uint8_t ok;
		if(proc_comm.is_vehicle_driving != 0)	{ok = Ctrl_Torque_Mode_CANOPEN_DRV_FL(0);}
		else									{ok = Ctrl_Velocity_Mode_CANOPEN_DRV_FL(0);}
		if(ok == true)	{p->IS_DEFAULT_SENT = true;}
	}

	// Fault / Limit Set Processor
	Proc_Fault_Check_CANOPEN_DRV_FL();
	Proc_Limit_CANOPEN_DRV_FL();

	// Command Input Check
	if(!p->IS_SET_COMM)	{	return;	}

	// When the mode changes, the steps are reset.
	if(p->mot_mode_comm != p->mot_mode_state)
	{
		p->mot_mode_state = p->mot_mode_comm;
		p->test_step = STEP0;
		p->retry = 0;
	}

	switch(p->mot_mode_comm)
	{
		case DRV_MOT_MODE_VELOCITY:	Proc_Velocity_CANOPEN_DRV_FL();	break;
		case DRV_MOT_MODE_TORQUE:	Proc_Torque_CANOPEN_DRV_FL();	break;
		case DRV_MOT_MODE_POSITION:	Proc_Position_CANOPEN_DRV_FL();	break;
		case DRV_MOT_MODE_STOP:		Proc_Stop_CANOPEN_DRV_FL();		break;
		case DRV_MOT_MODE_EMG_STOP:	Proc_Emg_Stop_CANOPEN_DRV_FL();	break;
		default:
			{
				p->IS_SET_COMM = false;
			}
			break;
	}
}


/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// 명령 입력 API

uint8_t IS_Ready_CANOPEN_DRV_FL(void)
{
	return ((CANOPEN_DRV_FL_RCV_DATA.IS_READY == true) && (CANOPEN_DRV_FL_PROC_DATA.IS_SET_MOT_INIT == true)) ? true : false;
}

uint8_t IS_Busy_CANOPEN_DRV_FL(void)
{
	uint8_t st = CANOPEN_DRV_FL_PROC_DATA.mot_state;
	return ((st == DRV_MOT_STATE_START) || (st == DRV_MOT_STATE_OPERATION)) ? true : false;
}

uint8_t IS_Fault_CANOPEN_DRV_FL(void)
{
	return (CANOPEN_DRV_FL_PROC_DATA.fault_code != DRV_HW_FAULT_NONE) ? true : false;
}

static void Cmd_Start_CANOPEN_DRV_FL(uint8_t mode)
{
	CANOPEN_DRV_FL_PROC_DATA.mot_mode_comm = mode;
	CANOPEN_DRV_FL_PROC_DATA.mot_state = DRV_MOT_STATE_START;
	CANOPEN_DRV_FL_PROC_DATA.IS_SET_COMM = true;
}

// velocity_01hz : 목표 속도 0.1Hz (차량 전진 = +, 50 = 바퀴 1RPM)
uint8_t Ctrl_Velocity_Mode_CANOPEN_DRV_FL(int16_t velocity_01hz)
{
	if(IS_Ready_CANOPEN_DRV_FL() != true)	{return false;}

	CANOPEN_DRV_FL_PROC_DATA.set_velocity.PV_Velocity = velocity_01hz;
	Cmd_Start_CANOPEN_DRV_FL(DRV_MOT_MODE_VELOCITY);
	return true;
}

// current_001A : 목표 전류 0.01A (차량 전진 방향 토크 = +, 주행 중 역방향 = 회생/역토크 제동)
uint8_t Ctrl_Torque_Mode_CANOPEN_DRV_FL(int16_t current_001A)
{
	if(IS_Ready_CANOPEN_DRV_FL() != true)	{return false;}

	if(current_001A > CANOPEN_DRV_TORQUE_CMD_MAX)			{current_001A = CANOPEN_DRV_TORQUE_CMD_MAX;}
	else if(current_001A < -CANOPEN_DRV_TORQUE_CMD_MAX)		{current_001A = -CANOPEN_DRV_TORQUE_CMD_MAX;}

	CANOPEN_DRV_FL_PROC_DATA.set_torque.PT_Current = current_001A;
	Cmd_Start_CANOPEN_DRV_FL(DRV_MOT_MODE_TORQUE);
	return true;
}

// 위치 고정 (모드 0x03, 절대 위치) : lock_position = 드라이버 원시 절대 위치 (부호 변환 없음, TPDO1 0x2105 값 그대로)
//  speed_01hz : 위치 복귀 속도 0.1Hz 양수 (0 = CANOPEN_DRV_POSITION_SPEED_01HZ)
//  - 고정 중 같은 위치로 주기 호출 가능 (같은 값은 100ms 이후 호출 시 재송신, 목표가 같으므로 이동 누적 없음)
//  - 고정 위치는 부르는 쪽(채널 명령)이 고정 진입 시 1회 캡처해서 넘긴다. (기어가 바뀌어도 목표 불변)
uint8_t Ctrl_Position_Lock_CANOPEN_DRV_FL(int32_t lock_position, uint16_t speed_01hz)
{
	if(IS_Ready_CANOPEN_DRV_FL() != true)	{return false;}

	if((speed_01hz == 0) || (speed_01hz > INT16_MAX))	{speed_01hz = CANOPEN_DRV_POSITION_SPEED_01HZ;}

	CANOPEN_DRV_FL_PROC_DATA.set_position.LockPosition = lock_position;
	CANOPEN_DRV_FL_PROC_DATA.set_position.Speed = speed_01hz;
	CANOPEN_DRV_FL_PROC_DATA.IS_DEFAULT_SENT = true;		// Init 직후 기본 지령(속도 0)이 위치 고정을 덮어쓰지 않도록
	Cmd_Start_CANOPEN_DRV_FL(DRV_MOT_MODE_POSITION);
	return true;
}

// 정상정지 : stop_mode = DRV_HW_MODE_STOP(정상) / DRV_HW_MODE_FREE_STOP(자유)
//  DRV_HW_MODE_EMG_STOP(비상제동)은 긴급정지 시퀀스(Ctrl_Emg_Stop_CANOPEN_DRV_FL)로 넘긴다.
uint8_t Ctrl_Stop_CANOPEN_DRV_FL(uint8_t stop_mode)
{
	if(IS_Ready_CANOPEN_DRV_FL() != true)	{return false;}

	if(stop_mode == DRV_HW_MODE_EMG_STOP)	{return Ctrl_Emg_Stop_CANOPEN_DRV_FL();}
	if((stop_mode != DRV_HW_MODE_STOP) && (stop_mode != DRV_HW_MODE_FREE_STOP))
	{
		stop_mode = DRV_HW_MODE_STOP;
	}

	// 정지 방식이 바뀌거나 정지 완료 후 다시 명령하면 처음부터 다시 송신
	if((CANOPEN_DRV_FL_PROC_DATA.mot_mode_comm == DRV_MOT_MODE_STOP) &&
	   ((CANOPEN_DRV_FL_PROC_DATA.set_stop.STOP_Mode != stop_mode) || (CANOPEN_DRV_FL_PROC_DATA.IS_SET_COMM != true)))
	{
		CANOPEN_DRV_FL_PROC_DATA.test_step = STEP0;
		CANOPEN_DRV_FL_PROC_DATA.retry = 0;
	}
	CANOPEN_DRV_FL_PROC_DATA.set_stop.STOP_Mode = stop_mode;
	Cmd_Start_CANOPEN_DRV_FL(DRV_MOT_MODE_STOP);
	return true;
}

// 긴급정지 (모드 0x11 비상 제동) : 긴급정지 명령만 송신. 정지 후 리셋 · 위치 고정 없음
//  - 진입 시 1회 호출 (정지 완료 후 다시 호출하면 처음부터 다시 송신)
uint8_t Ctrl_Emg_Stop_CANOPEN_DRV_FL(void)
{
	if(IS_Ready_CANOPEN_DRV_FL() != true)	{return false;}

	if((CANOPEN_DRV_FL_PROC_DATA.mot_mode_comm == DRV_MOT_MODE_EMG_STOP) && (CANOPEN_DRV_FL_PROC_DATA.IS_SET_COMM != true))
	{
		CANOPEN_DRV_FL_PROC_DATA.test_step = STEP0;
		CANOPEN_DRV_FL_PROC_DATA.retry = 0;
	}
	Cmd_Start_CANOPEN_DRV_FL(DRV_MOT_MODE_EMG_STOP);
	return true;
}

// RPDO2 : 최대 속도 m/s / 가속 m/s^2 / 감속 m/s^2 -> 0.1Hz 변환 (드라이버 범위 1~65535 로 제한)
void Ctrl_Set_Limit_CANOPEN_DRV_FL(float max_speed_mps, float acc_mps2, float dec_mps2)
{
	st_DRV_limit_comm *l = &CANOPEN_DRV_FL_PROC_DATA.set_limit;
	uint16_t max_speed_01hz = Drv_Limit_U16(Drv_Mps_To_01Hz(max_speed_mps));
	uint16_t acc_01hz_s = Drv_Limit_U16(Drv_Mps2_To_01Hz_S(acc_mps2));
	uint16_t dec_01hz_s = Drv_Limit_U16(Drv_Mps2_To_01Hz_S(dec_mps2));

	if((l->MaxSpeed == max_speed_01hz) && (l->Acc == acc_01hz_s) && (l->Dec == dec_01hz_s))	{return;}

	l->MaxSpeed = max_speed_01hz;
	l->Acc = acc_01hz_s;
	l->Dec = dec_01hz_s;
	l->IS_SET_RPDO2 = true;				// Init 완료 후 송신 (Init 중에는 파라미터 단계 SDO로도 송신됨)
}

// current_limit_001A : 최대 부하전류 0.01A -> SDO 0x406B (0 = 송신 안 함, PC 설정값 유지)
// current_rate_001A_s : 토크(전류) 지령 변화율 제한 0.01A/s -> 채널 SW 램프 (0 = 제한 없음)
void Ctrl_Set_Current_Limit_CANOPEN_DRV_FL(uint16_t current_limit_001A, uint16_t current_rate_001A_s)
{
	st_DRV_limit_comm *l = &CANOPEN_DRV_FL_PROC_DATA.set_limit;

	l->CurrentRate = current_rate_001A_s;

	if(l->CurrentLimit == current_limit_001A)	{return;}

	l->CurrentLimit = current_limit_001A;
	if(current_limit_001A != 0)
	{
		l->IS_SET_CURRENT_LIMIT = true;	// Init 완료 후 송신 (Init 중에는 파라미터 단계에서도 송신됨)
	}
}


/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// 피드백 (차량 전진 = +)

// 정류 주파수 0.1Hz : 바퀴 RPM = 값 * 0.02
int32_t Get_Speed_01Hz_CANOPEN_DRV_FL(void)
{
	return CANOPEN_DRV_FL_PARSING_DATA.tpdo1.CMD.speed_01hz * CANOPEN_DRV_DIR_FL;
}

// 홀 위치 카운트 (차량 전진 = +)
int32_t Get_Position_CANOPEN_DRV_FL(void)
{
	return CANOPEN_DRV_FL_PARSING_DATA.tpdo1.CMD.position * CANOPEN_DRV_DIR_FL;
}

// 상전류 0.01A (부호 없음)
uint16_t Get_Phase_Current_CANOPEN_DRV_FL(void)
{
	return CANOPEN_DRV_FL_PARSING_DATA.tpdo2.CMD.phase_curr_001a;
}

// 전원(배터리) 전류 0.01A (부호 없음)
uint16_t Get_Bus_Current_CANOPEN_DRV_FL(void)
{
	return CANOPEN_DRV_FL_PARSING_DATA.tpdo2.CMD.bus_curr_001a;
}
