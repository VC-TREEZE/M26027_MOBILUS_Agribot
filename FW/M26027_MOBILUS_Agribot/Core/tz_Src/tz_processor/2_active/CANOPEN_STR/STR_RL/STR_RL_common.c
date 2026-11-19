#include "STR_RL_common.h"


st_CANOPEN_STR_PROC CANOPEN_STR_RL_PROC_DATA;

static uint8_t _limit_set_done_CANOPEN_STR_RL = false;
static uint32_t _bootup_tick_CANOPEN_STR_RL = 0;


st_timer _timer_active_CANOPEN_STR_RL;
void Set_Wait_Time_Active_CANOPEN_STR_RL(uint32_t delay)
{
	_timer_active_CANOPEN_STR_RL.delay_ms = delay;
	_timer_active_CANOPEN_STR_RL.start_tick = HAL_GetTick();
}
uint8_t Check_Wait_Time_Active_CANOPEN_STR_RL(void)
{
	uint32_t get_tick = HAL_GetTick();
	uint32_t diff_time = CAL_DIFF_TIMER_TICK(_timer_active_CANOPEN_STR_RL.start_tick, get_tick);

	if(diff_time < _timer_active_CANOPEN_STR_RL.delay_ms)
	{
		return TIMER_WAIT;
	}
	return TIMER_END;
}


// 통신 단절/재연결 시 채널 상태 초기화. 제한값은 유지하고 Init에서 다시 송신한다.
void Reset_Active_CANOPEN_STR_RL(void)
{
	pst_CANOPEN_STR_PROC p = &CANOPEN_STR_RL_PROC_DATA;
	st_STR_limit_comm limit = p->set_limit;

	memset(p, 0, sizeof(st_CANOPEN_STR_PROC));

	if(_limit_set_done_CANOPEN_STR_RL == false)
	{
		limit.MaxSpeed = CANOPEN_STR_DEF_MAX_SPEED_RPM;
		limit.Acc = CANOPEN_STR_DEF_ACC_RPM_S;
		limit.Dec = CANOPEN_STR_DEF_DEC_RPM_S;
		limit.CurrentLimit = CANOPEN_STR_DEF_CURRENT_LIMIT;
		limit.CurrentRate = CANOPEN_STR_DEF_CURRENT_RATE;
		_limit_set_done_CANOPEN_STR_RL = true;
	}
	limit.IS_SET_RPDO2 = false;
	limit.IS_SET_CURRENT_LIMIT = false;
	p->set_limit = limit;

	p->IS_SET_MOT_INIT = false;
	p->IS_HOMED = false;
	p->IS_SET_COMM = false;
	p->mot_mode_comm = STR_MOT_MODE_NONE;
	p->mot_mode_state = STR_MOT_MODE_NONE;
	p->mot_state = STR_MOT_STATE_IDLE;
	p->test_step = STEP0;
	p->set_stop.STOP_Mode = STR_DRV_MODE_STOP;
	p->set_position.PP_Speed = 0;
	p->sdo_owner = STR_SDO_OWNER_NONE;
	CANOPEN_STR_SDO_Reset(&p->sdo);

	Reset_Initialize_CANOPEN_STR_RL();
	Reset_Position_State_CANOPEN_STR_RL();
	Reset_Velocity_State_CANOPEN_STR_RL();
	Reset_Torque_State_CANOPEN_STR_RL();
	Reset_Home_State_CANOPEN_STR_RL();
	Reset_Stop_State_CANOPEN_STR_RL();

	Set_Wait_Time_Active_CANOPEN_STR_RL(CANOPEN_STR_INIT_DELAY_MS);
}


/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// RPDO1

// 위치 모드 외에는 0x2003을 사용하지 않으므로 0으로 고정 (같은 지령 반복 송신 생략 비교용)
void RPDO1_Make_CANOPEN_STR_RL(un_STR_RPDO1 *pdo, uint8_t drv_mode, int16_t value)
{
	pdo->CMD.mode = drv_mode;
	pdo->CMD.value = value;
	pdo->CMD.pos_ref = STR_DRV_POS_REF_ABS;
	pdo->CMD.target_pos = 0;
}

// 드라이버 현재 제어 모드 확인 (TPDO2 0x2000 에코)
uint8_t IS_Drv_Mode_CANOPEN_STR_RL(uint8_t drv_mode)
{
#if (CANOPEN_STR_MODE_ECHO_CHECK == 1)
	return (CANOPEN_STR_RL_PARSING_DATA.tpdo2.CMD.mode == drv_mode) ? true : false;
#else
	return true;
#endif
}

// force = false : 마지막 송신과 같고 REFRESH 시간 이내면 송신 생략 (true 반환)
uint8_t RPDO1_Send_CANOPEN_STR_RL(const un_STR_RPDO1 *pdo, uint8_t force)
{
	pst_CANOPEN_STR_PROC p = &CANOPEN_STR_RL_PROC_DATA;
	uint32_t get_tick = HAL_GetTick();

	if((force != true) &&
	   (memcmp(pdo->b8, p->rpdo1_last.b8, sizeof(pdo->b8)) == 0) &&
	   (CAL_DIFF_TIMER_TICK(p->rpdo1_tick, get_tick) < CANOPEN_STR_RPDO_REFRESH_MS))
	{
		return true;
	}

	if(CANOPEN_STR_RPDO1_Write(CANOPEN_STR_RL, pdo) != true)
	{
		return false;
	}
	p->rpdo1_last = *pdo;
	p->rpdo1_tick = get_tick;
	return true;
}


/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// 제한값 (RPDO2 : 가속/감속/최대속도, SDO : 전류 제한)

static void Proc_Limit_CANOPEN_STR_RL(void)
{
	pst_CANOPEN_STR_PROC p = &CANOPEN_STR_RL_PROC_DATA;
	st_STR_limit_comm *l = &p->set_limit;

	if(l->IS_SET_RPDO2 == true)
	{
		un_STR_RPDO2 pdo;
		pdo.CMD.acc = l->Acc;
		pdo.CMD.dec = l->Dec;
		pdo.CMD.max_speed = l->MaxSpeed;
		if(CANOPEN_STR_RPDO2_Write(CANOPEN_STR_RL, &pdo) == true)
		{
			l->IS_SET_RPDO2 = false;
		}
	}

	if(l->IS_SET_CURRENT_LIMIT == true)
	{
		if((p->sdo_owner != STR_SDO_OWNER_NONE) && (p->sdo_owner != STR_SDO_OWNER_LIMIT))	{return;}
		p->sdo_owner = STR_SDO_OWNER_LIMIT;

		un_STR_SDO req;
		CANOPEN_STR_SDO_Make(&req, CANOPEN_STR_SDO_WRITE_2, STR_OBJ_REG_WORK_CURRENT, 0x00, l->CurrentLimit);

		uint8_t result = CANOPEN_STR_SDO_Transfer(CANOPEN_STR_RL, &p->sdo, &req, &CANOPEN_STR_RL_PARSING_DATA);
		if(result == CANOPEN_STR_SDO_BUSY)	{return;}

		p->sdo_owner = STR_SDO_OWNER_NONE;
		l->IS_SET_CURRENT_LIMIT = false;
		if(result != CANOPEN_STR_SDO_DONE)
		{
			p->err_code = STR_MOT_ERR_LIMIT_SDO;
			p->sdo_err_index = req.CMD.index;
			p->sdo_err_sub = req.CMD.sub;
			p->sdo_err_abort = (result == CANOPEN_STR_SDO_ABORT) ? p->sdo.abort_code : 0;
		}
	}
}


/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// Processor

void Processor_Active_CANOPEN_STR_RL(void)
{
	pst_CANOPEN_STR_PROC p = &CANOPEN_STR_RL_PROC_DATA;

	// Communication Check
	if(CANOPEN_STR_RL_RCV_DATA.IS_READY == false)
	{
		p->test_step = STEP0;
		Set_Wait_Time_Active_CANOPEN_STR_RL(CANOPEN_STR_INIT_DELAY_MS);		// Heartbeat 수신 시점부터 Init 지연

		// Heartbeat 미설정(0x1017=0) + Boot-up 놓친 경우 대비 : Boot-up 재요청
		uint32_t get_tick = HAL_GetTick();
		if(CAL_DIFF_TIMER_TICK(_bootup_tick_CANOPEN_STR_RL, get_tick) >= CANOPEN_STR_BOOTUP_RETRY_MS)
		{
			if(CANOPEN_STR_NMT_Write(CANOPEN_STR_RL, CANOPEN_STR_NMT_RESET_COMM) == true)
			{
				_bootup_tick_CANOPEN_STR_RL = get_tick;
			}
		}
		return;
	}
	if(p->IS_SET_MOT_INIT != true)
	{
		Proc_Initialize_CANOPEN_STR_RL();
		return;
	}

	// Limit Set Processor
	Proc_Limit_CANOPEN_STR_RL();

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
		case STR_MOT_MODE_POSITION:	Proc_Position_CANOPEN_STR_RL();	break;
		case STR_MOT_MODE_VELOCITY:	Proc_Velocity_CANOPEN_STR_RL();	break;
		case STR_MOT_MODE_TORQUE:	Proc_Torque_CANOPEN_STR_RL();	break;
		case STR_MOT_MODE_HOME:		Proc_Home_CANOPEN_STR_RL();		break;
		case STR_MOT_MODE_STOP:		Proc_Stop_CANOPEN_STR_RL();		break;
		default:
			{
				p->IS_SET_COMM = false;
			}
			break;
	}
}


/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// 명령 입력 API

uint8_t IS_Ready_CANOPEN_STR_RL(void)
{
	return ((CANOPEN_STR_RL_RCV_DATA.IS_READY == true) && (CANOPEN_STR_RL_PROC_DATA.IS_SET_MOT_INIT == true)) ? true : false;
}

uint8_t IS_Busy_CANOPEN_STR_RL(void)
{
	uint8_t st = CANOPEN_STR_RL_PROC_DATA.mot_state;
	return ((st == STR_MOT_STATE_START) || (st == STR_MOT_STATE_OPERATION)) ? true : false;
}

// 원점 동작 중에는 정지/원점 명령만 받는다.
static uint8_t Cmd_Accept_CANOPEN_STR_RL(uint8_t mode)
{
	pst_CANOPEN_STR_PROC p = &CANOPEN_STR_RL_PROC_DATA;

	if(IS_Ready_CANOPEN_STR_RL() != true)	{return false;}

	if((p->mot_mode_comm == STR_MOT_MODE_HOME) && (p->IS_SET_COMM == true) &&
	   (mode != STR_MOT_MODE_STOP) && (mode != STR_MOT_MODE_HOME))
	{
		return false;
	}
	return true;
}

static void Cmd_Start_CANOPEN_STR_RL(uint8_t mode)
{
	CANOPEN_STR_RL_PROC_DATA.mot_mode_comm = mode;
	CANOPEN_STR_RL_PROC_DATA.mot_state = STR_MOT_STATE_START;
	CANOPEN_STR_RL_PROC_DATA.IS_SET_COMM = true;
}

// pos : 목표 위치 count (절대, 0 = SQ2 원점), speed_rpm : 이동 속도
uint8_t Ctrl_Position_Mode_CANOPEN_STR_RL(int32_t pos, uint16_t speed_rpm)
{
	if(Cmd_Accept_CANOPEN_STR_RL(STR_MOT_MODE_POSITION) != true)	{return false;}
#if (CANOPEN_STR_POS_REQUIRE_HOME == 1)
	if(CANOPEN_STR_RL_PROC_DATA.IS_HOMED != true)	{return false;}
#endif
	if(speed_rpm > INT16_MAX)	{speed_rpm = INT16_MAX;}

	CANOPEN_STR_RL_PROC_DATA.set_position.PP_Position = pos;
	CANOPEN_STR_RL_PROC_DATA.set_position.PP_Speed = speed_rpm;
	Cmd_Start_CANOPEN_STR_RL(STR_MOT_MODE_POSITION);
	return true;
}

// velocity_rpm : 목표 속도 RPM (부호 = 방향)
uint8_t Ctrl_Velocity_Mode_CANOPEN_STR_RL(int16_t velocity_rpm)
{
	if(Cmd_Accept_CANOPEN_STR_RL(STR_MOT_MODE_VELOCITY) != true)	{return false;}

	CANOPEN_STR_RL_PROC_DATA.set_velocity.PV_Velocity = velocity_rpm;
	Cmd_Start_CANOPEN_STR_RL(STR_MOT_MODE_VELOCITY);
	return true;
}

// current_001A : 목표 전류 0.01A (토크 = 전류 제어, 부호 = 방향)
uint8_t Ctrl_Torque_Mode_CANOPEN_STR_RL(int16_t current_001A)
{
	if(Cmd_Accept_CANOPEN_STR_RL(STR_MOT_MODE_TORQUE) != true)	{return false;}

	CANOPEN_STR_RL_PROC_DATA.set_torque.PT_Current = current_001A;
	Cmd_Start_CANOPEN_STR_RL(STR_MOT_MODE_TORQUE);
	return true;
}

// stop_mode : STR_DRV_MODE_STOP(정상) / STR_DRV_MODE_EMG_STOP(비상) / STR_DRV_MODE_FREE_STOP(자유)
uint8_t Ctrl_Stop_CANOPEN_STR_RL(uint8_t stop_mode)
{
	if(IS_Ready_CANOPEN_STR_RL() != true)	{return false;}

	if((stop_mode != STR_DRV_MODE_STOP) && (stop_mode != STR_DRV_MODE_EMG_STOP) && (stop_mode != STR_DRV_MODE_FREE_STOP))
	{
		stop_mode = STR_DRV_MODE_STOP;
	}

	// 정지 명령은 진행 중인 정지 처리도 다시 시작한다.
	if((CANOPEN_STR_RL_PROC_DATA.mot_mode_comm == STR_MOT_MODE_STOP) &&
	   ((CANOPEN_STR_RL_PROC_DATA.set_stop.STOP_Mode != stop_mode) || (CANOPEN_STR_RL_PROC_DATA.IS_SET_COMM != true)))
	{
		CANOPEN_STR_RL_PROC_DATA.test_step = STEP0;
		CANOPEN_STR_RL_PROC_DATA.retry = 0;
	}
	CANOPEN_STR_RL_PROC_DATA.set_stop.STOP_Mode = stop_mode;
	Cmd_Start_CANOPEN_STR_RL(STR_MOT_MODE_STOP);
	return true;
}

// SQ2 원점 (원점 = SQ2 끝 = 위치 0)
uint8_t Ctrl_Home_CANOPEN_STR_RL(void)
{
	if(Cmd_Accept_CANOPEN_STR_RL(STR_MOT_MODE_HOME) != true)	{return false;}

	CANOPEN_STR_RL_PROC_DATA.test_step = STEP0;
	CANOPEN_STR_RL_PROC_DATA.retry = 0;
	Cmd_Start_CANOPEN_STR_RL(STR_MOT_MODE_HOME);
	return true;
}

// RPDO2 : 최대 속도 / 가속 / 감속 (범위 1~65535, 0 입력 시 1)
void Ctrl_Set_Limit_CANOPEN_STR_RL(uint16_t max_speed_rpm, uint16_t acc_rpm_s, uint16_t dec_rpm_s)
{
	st_STR_limit_comm *l = &CANOPEN_STR_RL_PROC_DATA.set_limit;

	if(max_speed_rpm == 0)	{max_speed_rpm = 1;}
	if(acc_rpm_s == 0)		{acc_rpm_s = 1;}
	if(dec_rpm_s == 0)		{dec_rpm_s = 1;}

	if((l->MaxSpeed == max_speed_rpm) && (l->Acc == acc_rpm_s) && (l->Dec == dec_rpm_s))	{return;}

	l->MaxSpeed = max_speed_rpm;
	l->Acc = acc_rpm_s;
	l->Dec = dec_rpm_s;
	_limit_set_done_CANOPEN_STR_RL = true;
	l->IS_SET_RPDO2 = true;				// Init 완료 후 송신 (Init 중에는 파라미터 단계 SDO로도 송신됨)
}

// current_limit_001A : 작업(최대) 전류 0.01A -> SDO 0x4087 (0 = 송신 안 함)
// current_rate_001A_s : 토크(전류) 지령 변화율 제한 0.01A/s -> SW 처리 (0 = 제한 없음)
void Ctrl_Set_Current_Limit_CANOPEN_STR_RL(uint16_t current_limit_001A, uint16_t current_rate_001A_s)
{
	st_STR_limit_comm *l = &CANOPEN_STR_RL_PROC_DATA.set_limit;

	l->CurrentRate = current_rate_001A_s;
	_limit_set_done_CANOPEN_STR_RL = true;

	if(l->CurrentLimit == current_limit_001A)	{return;}

	l->CurrentLimit = current_limit_001A;
	if(current_limit_001A != 0)
	{
		l->IS_SET_CURRENT_LIMIT = true;	// Init 완료 후 송신 (Init 중에는 파라미터 단계에서도 송신됨)
	}
}
