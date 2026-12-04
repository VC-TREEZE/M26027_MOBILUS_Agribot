#include "DRV_RR_common.h"


st_CANOPEN_DRV_PROC CANOPEN_DRV_RR_PROC_DATA;

static uint32_t _bootup_tick_CANOPEN_DRV_RR = 0;


st_timer _timer_active_CANOPEN_DRV_RR;
void Set_Wait_Time_Active_CANOPEN_DRV_RR(uint32_t delay)
{
	_timer_active_CANOPEN_DRV_RR.delay_ms = delay;
	_timer_active_CANOPEN_DRV_RR.start_tick = HAL_GetTick();
}
uint8_t Check_Wait_Time_Active_CANOPEN_DRV_RR(void)
{
	uint32_t get_tick = HAL_GetTick();
	uint32_t diff_time = CAL_DIFF_TIMER_TICK(_timer_active_CANOPEN_DRV_RR.start_tick, get_tick);

	if(diff_time < _timer_active_CANOPEN_DRV_RR.delay_ms)
	{
		return TIMER_WAIT;
	}
	return TIMER_END;
}


// 부팅 / 통신 단절 시 채널 상태 전체 초기화 (제한값 포함 기본값 복귀, 처음 부팅과 동일)
//  -> 통신 확인(Heartbeat/Boot-up) -> Init -> 기본값 지령(속도 0) 순으로 다시 진행한다.
//  상위에서 바꾼 제한값은 재연결 후 IS_Ready 시점에 다시 설정해야 한다.
void Reset_Active_CANOPEN_DRV_RR(void)
{
	pst_CANOPEN_DRV_PROC p = &CANOPEN_DRV_RR_PROC_DATA;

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

	Reset_Initialize_CANOPEN_DRV_RR();
	Reset_Velocity_State_CANOPEN_DRV_RR();
	Reset_Torque_State_CANOPEN_DRV_RR();
	Reset_Stop_State_CANOPEN_DRV_RR();

	Set_Wait_Time_Active_CANOPEN_DRV_RR(CANOPEN_DRV_INIT_DELAY_MS);
}


/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// RPDO1

// value : 차량 기준 부호 -> 바퀴 장착 방향(CANOPEN_DRV_DIR_RR)을 곱해 드라이버 기준으로 송신
// 속도/토크 모드는 0x2002/0x2003을 사용하지 않으므로 0으로 고정 (같은 지령 반복 송신 생략 비교용)
void RPDO1_Make_CANOPEN_DRV_RR(un_DRV_RPDO1 *pdo, uint8_t hw_mode, int16_t value)
{
	int32_t v = (int32_t)value * CANOPEN_DRV_DIR_RR;

	if(v > INT16_MAX)			{v = INT16_MAX;}
	else if(v < -INT16_MAX)		{v = -INT16_MAX;}

	pdo->CMD.mode = hw_mode;
	pdo->CMD.value = (int16_t)v;
	pdo->CMD.pos_ref = DRV_HW_POS_REF_ABS;
	pdo->CMD.target_pos = 0;
}

// 드라이버 현재 제어 모드 확인 (TPDO3 0x2000 에코)
uint8_t IS_Drv_Mode_CANOPEN_DRV_RR(uint8_t hw_mode)
{
#if (CANOPEN_DRV_MODE_ECHO_CHECK == 1)
	return (CANOPEN_DRV_RR_PARSING_DATA.tpdo3.CMD.mode == hw_mode) ? true : false;
#else
	return true;
#endif
}

// force = false : 마지막 송신과 같고 REFRESH 시간 이내면 송신 생략 (true 반환)
uint8_t RPDO1_Send_CANOPEN_DRV_RR(const un_DRV_RPDO1 *pdo, uint8_t force)
{
	pst_CANOPEN_DRV_PROC p = &CANOPEN_DRV_RR_PROC_DATA;
	uint32_t get_tick = HAL_GetTick();

	if((force != true) &&
	   (memcmp(pdo->b8, p->rpdo1_last.b8, sizeof(pdo->b8)) == 0) &&
	   (CAL_DIFF_TIMER_TICK(p->rpdo1_tick, get_tick) < CANOPEN_DRV_RPDO_REFRESH_MS))
	{
		return true;
	}

	if(CANOPEN_DRV_RPDO1_Write(CANOPEN_DRV_RR, pdo) != true)
	{
		return false;
	}
	p->rpdo1_last = *pdo;
	p->rpdo1_tick = get_tick;
	return true;
}


/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// 제한값 (RPDO2 : 가속/감속/최대속도, SDO : 전류 제한)

static void Proc_Limit_CANOPEN_DRV_RR(void)
{
	pst_CANOPEN_DRV_PROC p = &CANOPEN_DRV_RR_PROC_DATA;
	st_DRV_limit_comm *l = &p->set_limit;

	if(l->IS_SET_RPDO2 == true)
	{
		un_DRV_RPDO2 pdo;
		pdo.CMD.acc = l->Acc;
		pdo.CMD.dec = l->Dec;
		pdo.CMD.max_speed = l->MaxSpeed;
		if(CANOPEN_DRV_RPDO2_Write(CANOPEN_DRV_RR, &pdo) == true)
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

		uint8_t result = CANOPEN_DRV_SDO_Transfer(CANOPEN_DRV_RR, &p->sdo, &req, &CANOPEN_DRV_RR_PARSING_DATA);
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
static void Proc_Fault_Check_CANOPEN_DRV_RR(void)
{
	pst_CANOPEN_DRV_PROC p = &CANOPEN_DRV_RR_PROC_DATA;
	uint8_t fault = CANOPEN_DRV_RR_PARSING_DATA.tpdo3.CMD.fault;

	if(CANOPEN_DRV_RR_PARSING_DATA.IS_RD_tpdo3 != true)	{return;}

	if(fault != DRV_HW_FAULT_NONE)
	{
		if(p->fault_code != fault)
		{
			p->fault_code = fault;
			p->err_code = DRV_MOT_ERR_DRV_FAULT;
#if (CANOPEN_DRV_LOG_ENABLE == 1)
			printf("[CANOPEN_DRV_RR] FAULT %u\r\n", fault);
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

// 위치 제어는 상대 명령을 한 번만 송신한다. 재송신은 이동 누적/유지 기준 재설정을 유발할 수 있다.
static uint8_t Position_Feedback_Valid_CANOPEN_DRV_RR(void)
{
	const st_CANOPEN_DRV_RCV *r = &CANOPEN_DRV_RR_PARSING_DATA;
	return ((r->IS_RD_tpdo1 == true) && (r->IS_RD_tpdo3 == true) &&
		(CAL_DIFF_TIMER_TICK(r->TIMER_tpdo1, HAL_GetTick()) <= CANOPEN_DRV_POSITION_FEEDBACK_MS) &&
		(CAL_DIFF_TIMER_TICK(r->TIMER_tpdo3, HAL_GetTick()) <= CANOPEN_DRV_POSITION_FEEDBACK_MS)) ? true : false;
}

static void Position_Fail_CANOPEN_DRV_RR(uint8_t error)
{
	pst_CANOPEN_DRV_PROC p = &CANOPEN_DRV_RR_PROC_DATA;
	p->err_code = error;
	// 상대 명령은 재시도하지 않는다. 정지 모드는 기존 상태기계에서 송신/확인한다.
	Ctrl_Stop_CANOPEN_DRV_RR(DRV_HW_MODE_STOP);
}

static void Proc_Relative_Position_CANOPEN_DRV_RR(void)
{
	pst_CANOPEN_DRV_PROC p = &CANOPEN_DRV_RR_PROC_DATA;
	const st_CANOPEN_DRV_RCV *r = &CANOPEN_DRV_RR_PARSING_DATA;
	un_DRV_RPDO1 pdo;

	if((r->tpdo3.CMD.fault != DRV_HW_FAULT_NONE) || (r->tpdo3.CMD.err_register != 0))
	{
		Position_Fail_CANOPEN_DRV_RR(DRV_MOT_ERR_DRV_FAULT);
		return;
	}
	if(Position_Feedback_Valid_CANOPEN_DRV_RR() != true)
	{
		Position_Fail_CANOPEN_DRV_RR(DRV_MOT_ERR_POSITION_FEEDBACK);
		return;
	}

	switch(p->test_step)
	{
		case STEP0:
			// 접수 후 FIFO 대기 중 움직이기 시작한 경우에도 위치 명령을 보내지 않는다.
			if((r->tpdo1.CMD.speed_01hz > Drv_Mps_To_01Hz(CANOPEN_DRV_POSITION_STOP_MPS)) ||
			   (r->tpdo1.CMD.speed_01hz < -Drv_Mps_To_01Hz(CANOPEN_DRV_POSITION_STOP_MPS)))
			{
				Position_Fail_CANOPEN_DRV_RR(DRV_MOT_ERR_POSITION_FEEDBACK);
				break;
			}
			if(CAL_DIFF_TIMER_TICK(p->rpdo1_tick, HAL_GetTick()) < CANOPEN_DRV_RPDO_MIN_PERIOD_MS) {break;}
			pdo.CMD.mode = DRV_HW_MODE_POSITION;
			pdo.CMD.value = (int16_t)p->set_position.Speed;
			pdo.CMD.pos_ref = DRV_HW_POS_REF_REL;
			pdo.CMD.target_pos = (int32_t)((int64_t)p->set_position.RelativePosition * CANOPEN_DRV_DIR_RR);
			p->set_position.mode_alive = r->ALIVE_tpdo3;
			if(RPDO1_Send_CANOPEN_DRV_RR(&pdo, true) != true) {break;}
			Set_Wait_Time_Active_CANOPEN_DRV_RR(CANOPEN_DRV_MODE_SET_WAIT_MS);
			p->test_step = STEP1;
			break;
		case STEP1:
			// 이전 위치 모드 에코로 완료하지 않는다. 송신 이후 새 TPDO3가 필요하다.
			if((p->set_position.mode_alive != r->ALIVE_tpdo3) && (r->tpdo3.CMD.mode == DRV_HW_MODE_POSITION))
			{
				p->mot_mode_run = DRV_MOT_MODE_POSITION;
				p->mot_state = DRV_MOT_STATE_OPERATION;
				p->test_step = STEP2;
			}
			else if(Check_Wait_Time_Active_CANOPEN_DRV_RR() == TIMER_END)
			{
				Position_Fail_CANOPEN_DRV_RR(DRV_MOT_ERR_MODE_SET);
			}
			break;
		case STEP2:
			// 드라이버에 설정된 목표 유지. 0도 재송신하지 않는다.
			if(r->tpdo3.CMD.mode != DRV_HW_MODE_POSITION)
			{
				Position_Fail_CANOPEN_DRV_RR(DRV_MOT_ERR_POSITION_FEEDBACK);
			}
			break;
		default:
			Position_Fail_CANOPEN_DRV_RR(DRV_MOT_ERR_POSITION_FEEDBACK);
			break;
	}
}


void Processor_Active_CANOPEN_DRV_RR(void)
{
	pst_CANOPEN_DRV_PROC p = &CANOPEN_DRV_RR_PROC_DATA;

	// Communication Check
	if(CANOPEN_DRV_RR_RCV_DATA.IS_READY == false)
	{
		p->test_step = STEP0;
		Set_Wait_Time_Active_CANOPEN_DRV_RR(CANOPEN_DRV_INIT_DELAY_MS);		// Heartbeat 수신 시점부터 Init 지연

		// Boot-up 놓친 경우 대비 : Boot-up 재요청
		uint32_t get_tick = HAL_GetTick();
		if(CAL_DIFF_TIMER_TICK(_bootup_tick_CANOPEN_DRV_RR, get_tick) >= CANOPEN_DRV_BOOTUP_RETRY_MS)
		{
			if(CANOPEN_DRV_NMT_Write(CANOPEN_DRV_RR, CANOPEN_DRV_NMT_RESET_COMM) == true)
			{
				_bootup_tick_CANOPEN_DRV_RR = get_tick;
			}
		}
		return;
	}
	if(p->IS_SET_MOT_INIT != true)
	{
		Proc_Initialize_CANOPEN_DRV_RR();
		return;
	}

	// Default Command (Init 완료 후 1회)
	//  정지 상태 : 속도 0 (정지 유지) / 주행 중(proc_comm.is_vehicle_driving) : 토크 0 (급제동 방지)
	//  주행 제어기 사용 중이면 다음 제어 주기부터 제어기 지령으로 바뀐다.
	if(p->IS_DEFAULT_SENT != true)
	{
		uint8_t ok;
		if(proc_comm.is_vehicle_driving != 0)	{ok = Ctrl_Torque_Mode_CANOPEN_DRV_RR(0);}
		else									{ok = Ctrl_Velocity_Mode_CANOPEN_DRV_RR(0);}
		if(ok == true)	{p->IS_DEFAULT_SENT = true;}
	}

	// Fault / Limit Set Processor
	Proc_Fault_Check_CANOPEN_DRV_RR();
	Proc_Limit_CANOPEN_DRV_RR();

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
		case DRV_MOT_MODE_VELOCITY:	Proc_Velocity_CANOPEN_DRV_RR();	break;
		case DRV_MOT_MODE_TORQUE:	Proc_Torque_CANOPEN_DRV_RR();	break;
		case DRV_MOT_MODE_POSITION:	Proc_Relative_Position_CANOPEN_DRV_RR();	break;
		case DRV_MOT_MODE_STOP:		Proc_Stop_CANOPEN_DRV_RR();		break;
		default:
			{
				p->IS_SET_COMM = false;
			}
			break;
	}
}


/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// 명령 입력 API

uint8_t IS_Ready_CANOPEN_DRV_RR(void)
{
	return ((CANOPEN_DRV_RR_RCV_DATA.IS_READY == true) && (CANOPEN_DRV_RR_PROC_DATA.IS_SET_MOT_INIT == true)) ? true : false;
}

uint8_t IS_Busy_CANOPEN_DRV_RR(void)
{
	uint8_t st = CANOPEN_DRV_RR_PROC_DATA.mot_state;
	return ((st == DRV_MOT_STATE_START) || (st == DRV_MOT_STATE_OPERATION)) ? true : false;
}

uint8_t IS_Fault_CANOPEN_DRV_RR(void)
{
	return (CANOPEN_DRV_RR_PROC_DATA.fault_code != DRV_HW_FAULT_NONE) ? true : false;
}

static void Cmd_Start_CANOPEN_DRV_RR(uint8_t mode)
{
	CANOPEN_DRV_RR_PROC_DATA.mot_mode_comm = mode;
	CANOPEN_DRV_RR_PROC_DATA.mot_state = DRV_MOT_STATE_START;
	CANOPEN_DRV_RR_PROC_DATA.IS_SET_COMM = true;
}

// velocity_01hz : 목표 속도 0.1Hz (차량 전진 = +, 50 = 바퀴 1RPM)
uint8_t Ctrl_Velocity_Mode_CANOPEN_DRV_RR(int16_t velocity_01hz)
{
	if(IS_Ready_CANOPEN_DRV_RR() != true)	{return false;}

	CANOPEN_DRV_RR_PROC_DATA.set_velocity.PV_Velocity = velocity_01hz;
	Cmd_Start_CANOPEN_DRV_RR(DRV_MOT_MODE_VELOCITY);
	return true;
}

// current_001A : 목표 전류 0.01A (차량 전진 방향 토크 = +, 주행 중 역방향 = 회생/역토크 제동)
uint8_t Ctrl_Torque_Mode_CANOPEN_DRV_RR(int16_t current_001A)
{
	if(IS_Ready_CANOPEN_DRV_RR() != true)	{return false;}

	if(current_001A > CANOPEN_DRV_TORQUE_CMD_MAX)			{current_001A = CANOPEN_DRV_TORQUE_CMD_MAX;}
	else if(current_001A < -CANOPEN_DRV_TORQUE_CMD_MAX)		{current_001A = -CANOPEN_DRV_TORQUE_CMD_MAX;}

	CANOPEN_DRV_RR_PROC_DATA.set_torque.PT_Current = current_001A;
	Cmd_Start_CANOPEN_DRV_RR(DRV_MOT_MODE_TORQUE);
	return true;
}

// 1회성 명령: relative_position 홀 카운트 (차량 전진 = +), 0 = 현재 위치 유지.
// speed_01hz는 양수 이동속도. true는 접수이며 완료/잠금 성립을 뜻하지 않는다.
// 같은 이동을 다시 요청하려면 이전 전환 완료 후 명시적으로 다시 호출한다. 주기 호출 금지.
uint8_t Ctrl_Relative_Position_Mode_CANOPEN_DRV_RR(int32_t relative_position, uint16_t speed_01hz)
{
	pst_CANOPEN_DRV_PROC p = &CANOPEN_DRV_RR_PROC_DATA;
	const st_CANOPEN_DRV_RCV *r = &CANOPEN_DRV_RR_PARSING_DATA;
	int64_t target = (int64_t)relative_position * CANOPEN_DRV_DIR_RR;
	int32_t stop_speed = Drv_Mps_To_01Hz(CANOPEN_DRV_POSITION_STOP_MPS);

	if((IS_Ready_CANOPEN_DRV_RR() != true) || (Position_Feedback_Valid_CANOPEN_DRV_RR() != true)) {return false;}
	if((r->tpdo3.CMD.fault != DRV_HW_FAULT_NONE) || (r->tpdo3.CMD.err_register != 0)) {return false;}
	if((r->tpdo1.CMD.speed_01hz > stop_speed) || (r->tpdo1.CMD.speed_01hz < -stop_speed)) {return false;}
	if((speed_01hz == 0) || (speed_01hz > INT16_MAX) || (target > INT32_MAX) || (target < INT32_MIN)) {return false;}
	if((p->mot_mode_comm == DRV_MOT_MODE_POSITION) && (p->IS_SET_COMM == true) && (p->test_step != STEP2)) {return false;}

	p->set_position.RelativePosition = relative_position;
	p->set_position.Speed = speed_01hz;
	p->test_step = STEP0;
	p->retry = 0;
	p->IS_DEFAULT_SENT = true; // Init 직후의 기본 속도 0 지령이 위치 요청을 덮어쓰지 않도록 한다.
	Cmd_Start_CANOPEN_DRV_RR(DRV_MOT_MODE_POSITION);
	return true;
}

// stop_mode : DRV_HW_MODE_STOP(정상) / DRV_HW_MODE_EMG_STOP(비상제동) / DRV_HW_MODE_FREE_STOP(자유)
uint8_t Ctrl_Stop_CANOPEN_DRV_RR(uint8_t stop_mode)
{
	if(IS_Ready_CANOPEN_DRV_RR() != true)	{return false;}

	if((stop_mode != DRV_HW_MODE_STOP) && (stop_mode != DRV_HW_MODE_EMG_STOP) && (stop_mode != DRV_HW_MODE_FREE_STOP))
	{
		stop_mode = DRV_HW_MODE_STOP;
	}

	// 정지 방식이 바뀌거나 정지 완료 후 다시 명령하면 처음부터 다시 송신
	if((CANOPEN_DRV_RR_PROC_DATA.mot_mode_comm == DRV_MOT_MODE_STOP) &&
	   ((CANOPEN_DRV_RR_PROC_DATA.set_stop.STOP_Mode != stop_mode) || (CANOPEN_DRV_RR_PROC_DATA.IS_SET_COMM != true)))
	{
		CANOPEN_DRV_RR_PROC_DATA.test_step = STEP0;
		CANOPEN_DRV_RR_PROC_DATA.retry = 0;
	}
	CANOPEN_DRV_RR_PROC_DATA.set_stop.STOP_Mode = stop_mode;
	Cmd_Start_CANOPEN_DRV_RR(DRV_MOT_MODE_STOP);
	return true;
}

// RPDO2 : 최대 속도 m/s / 가속 m/s^2 / 감속 m/s^2 -> 0.1Hz 변환 (드라이버 범위 1~65535 로 제한)
void Ctrl_Set_Limit_CANOPEN_DRV_RR(float max_speed_mps, float acc_mps2, float dec_mps2)
{
	st_DRV_limit_comm *l = &CANOPEN_DRV_RR_PROC_DATA.set_limit;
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
void Ctrl_Set_Current_Limit_CANOPEN_DRV_RR(uint16_t current_limit_001A, uint16_t current_rate_001A_s)
{
	st_DRV_limit_comm *l = &CANOPEN_DRV_RR_PROC_DATA.set_limit;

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
int32_t Get_Speed_01Hz_CANOPEN_DRV_RR(void)
{
	return CANOPEN_DRV_RR_PARSING_DATA.tpdo1.CMD.speed_01hz * CANOPEN_DRV_DIR_RR;
}

// 홀 위치 카운트
int32_t Get_Position_CANOPEN_DRV_RR(void)
{
	return CANOPEN_DRV_RR_PARSING_DATA.tpdo1.CMD.position * CANOPEN_DRV_DIR_RR;
}

// 상전류 0.01A (부호 없음)
uint16_t Get_Phase_Current_CANOPEN_DRV_RR(void)
{
	return CANOPEN_DRV_RR_PARSING_DATA.tpdo2.CMD.phase_curr_001a;
}

// 전원(배터리) 전류 0.01A (부호 없음)
uint16_t Get_Bus_Current_CANOPEN_DRV_RR(void)
{
	return CANOPEN_DRV_RR_PARSING_DATA.tpdo2.CMD.bus_curr_001a;
}
