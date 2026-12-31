#include "STR_FL_common.h"


st_CANOPEN_STR_PROC CANOPEN_STR_FL_PROC_DATA;

static uint32_t _bootup_tick_CANOPEN_STR_FL = 0;


st_timer _timer_active_CANOPEN_STR_FL;
void Set_Wait_Time_Active_CANOPEN_STR_FL(uint32_t delay)
{
	_timer_active_CANOPEN_STR_FL.delay_ms = delay;
	_timer_active_CANOPEN_STR_FL.start_tick = HAL_GetTick();
}
uint8_t Check_Wait_Time_Active_CANOPEN_STR_FL(void)
{
	uint32_t get_tick = HAL_GetTick();
	uint32_t diff_time = CAL_DIFF_TIMER_TICK(_timer_active_CANOPEN_STR_FL.start_tick, get_tick);

	if(diff_time < _timer_active_CANOPEN_STR_FL.delay_ms)
	{
		return TIMER_WAIT;
	}
	return TIMER_END;
}


// 부팅 / 통신 단절 시 채널 상태 전체 초기화 (제한값 포함 기본값 복귀, 처음 부팅과 동일)
//  -> 통신 확인(Heartbeat/Boot-up) -> Init -> 기본값 지령(Proc_Default) 순으로 다시 진행한다.
//  상위에서 바꾼 제한값은 재연결 후 IS_Ready 시점에 다시 설정해야 한다.
void Reset_Active_CANOPEN_STR_FL(void)
{
	pst_CANOPEN_STR_PROC p = &CANOPEN_STR_FL_PROC_DATA;

	memset(p, 0, sizeof(st_CANOPEN_STR_PROC));

	p->set_limit.MaxSpeed = Str_Rpm_To_U16(Str_Dps_To_Rpm(0, CANOPEN_STR_DEF_MAX_SPEED_DPS));
	p->set_limit.Acc = Str_Rpm_To_U16(Str_Dps2_To_Rpm_S(0, CANOPEN_STR_DEF_ACC_DPS2));
	p->set_limit.Dec = Str_Rpm_To_U16(Str_Dps2_To_Rpm_S(0, CANOPEN_STR_DEF_DEC_DPS2));
	p->set_limit.CurrentLimit = CANOPEN_STR_DEF_CURRENT_LIMIT;
	p->set_limit.CurrentRate = CANOPEN_STR_DEF_CURRENT_RATE;
	p->set_limit.IS_SET_RPDO2 = false;
	p->set_limit.IS_SET_CURRENT_LIMIT = false;
	p->default_step = STR_DEF_STEP_START;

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

	Reset_Initialize_CANOPEN_STR_FL();
	Reset_Position_State_CANOPEN_STR_FL();
	Reset_Velocity_State_CANOPEN_STR_FL();
	Reset_Torque_State_CANOPEN_STR_FL();
	Reset_Home_State_CANOPEN_STR_FL();
	Reset_Stroke_State_CANOPEN_STR_FL();
	Reset_Stop_State_CANOPEN_STR_FL();

	Set_Wait_Time_Active_CANOPEN_STR_FL(CANOPEN_STR_INIT_DELAY_MS);
}


/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// RPDO1

// 위치 모드 외에는 0x2003을 사용하지 않으므로 0으로 고정 (같은 지령 반복 송신 생략 비교용)
void RPDO1_Make_CANOPEN_STR_FL(un_STR_RPDO1 *pdo, uint8_t drv_mode, int16_t value)
{
	pdo->CMD.mode = drv_mode;
	pdo->CMD.value = value;
	pdo->CMD.pos_ref = STR_DRV_POS_REF_ABS;
	pdo->CMD.target_pos = 0;
}

// 드라이버 현재 제어 모드 확인 (TPDO2 0x2000 에코)
uint8_t IS_Drv_Mode_CANOPEN_STR_FL(uint8_t drv_mode)
{
#if (CANOPEN_STR_MODE_ECHO_CHECK == 1)
	return (CANOPEN_STR_FL_PARSING_DATA.tpdo2.CMD.mode == drv_mode) ? true : false;
#else
	return true;
#endif
}

// force = false : 마지막 송신과 같고 REFRESH 시간 이내면 송신 생략 (true 반환)
uint8_t RPDO1_Send_CANOPEN_STR_FL(const un_STR_RPDO1 *pdo, uint8_t force)
{
	pst_CANOPEN_STR_PROC p = &CANOPEN_STR_FL_PROC_DATA;
	uint32_t get_tick = HAL_GetTick();

	if((force != true) &&
	   (memcmp(pdo->b8, p->rpdo1_last.b8, sizeof(pdo->b8)) == 0) &&
	   (CAL_DIFF_TIMER_TICK(p->rpdo1_tick, get_tick) < CANOPEN_STR_RPDO_REFRESH_MS))
	{
		return true;
	}

	if(CANOPEN_STR_RPDO1_Write(CANOPEN_STR_FL, pdo) != true)
	{
		return false;
	}
	p->rpdo1_last = *pdo;
	p->rpdo1_tick = get_tick;
	return true;
}


/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// 제한값 (RPDO2 : 가속/감속/최대속도, SDO : 전류 제한)

static void Proc_Limit_CANOPEN_STR_FL(void)
{
	pst_CANOPEN_STR_PROC p = &CANOPEN_STR_FL_PROC_DATA;
	st_STR_limit_comm *l = &p->set_limit;

	if(l->IS_SET_RPDO2 == true)
	{
		un_STR_RPDO2 pdo;
		pdo.CMD.acc = l->Acc;
		pdo.CMD.dec = l->Dec;
		pdo.CMD.max_speed = l->MaxSpeed;
		if(CANOPEN_STR_RPDO2_Write(CANOPEN_STR_FL, &pdo) == true)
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

		uint8_t result = CANOPEN_STR_SDO_Transfer(CANOPEN_STR_FL, &p->sdo, &req, &CANOPEN_STR_FL_PARSING_DATA);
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
// 기본값 지령 (Init 완료 후 1회 : 부팅 / 통신 단절 후 재연결)
//  1. 단절 전 원점 완료 + 재연결 후 위치가 같으면 원점 유지 (드라이버 재부팅 없음)
//  2. 주행 중(proc_comm.is_vehicle_driving)이면 현재 위치 유지 (Init에서 정지 모드), 상위 명령 대기
//  3. 정지 상태 : 원점(필요 시) -> 중앙(직진 = 스트로크/2 + OFS) 위치 이동
//  상위 명령이 들어오면 기본값 처리를 끝낸다. 주행 상태는 proc_comm 변수만 사용한다.

static int32_t _resume_pos_CANOPEN_STR_FL = 0;			// 원점 완료 상태의 마지막 위치 (단절 시에도 유지)
static uint8_t _resume_valid_CANOPEN_STR_FL = false;

static void Proc_Resume_Pos_CANOPEN_STR_FL(void)
{
	pst_CANOPEN_STR_PROC p = &CANOPEN_STR_FL_PROC_DATA;

	if((p->IS_HOMED == true) && (p->IS_HOME_ACTIVE != true) && (CANOPEN_STR_FL_PARSING_DATA.IS_RD_tpdo1 == true))
	{
		_resume_pos_CANOPEN_STR_FL = CANOPEN_STR_FL_PARSING_DATA.tpdo1.CMD.position;
		_resume_valid_CANOPEN_STR_FL = true;
	}
	else if(p->IS_HOMED != true)
	{
		_resume_valid_CANOPEN_STR_FL = false;
	}
}

static void Proc_Default_CANOPEN_STR_FL(void)
{
	pst_CANOPEN_STR_PROC p = &CANOPEN_STR_FL_PROC_DATA;
	uint8_t driving = (proc_comm.is_vehicle_driving != 0) ? true : false;

	switch(p->default_step)
	{
		case STR_DEF_STEP_RESUME_CHECK:
			{
				if(_resume_valid_CANOPEN_STR_FL == true)
				{
					int32_t diff = CANOPEN_STR_FL_PARSING_DATA.tpdo1.CMD.position - _resume_pos_CANOPEN_STR_FL;
					if(diff < 0)	{diff = -diff;}
					if(diff <= CANOPEN_STR_RESUME_POS_TOL)	{p->IS_HOMED = true;}
				}
				_resume_valid_CANOPEN_STR_FL = false;
				p->default_step = STR_DEF_STEP_START;
			}
			break;
		case STR_DEF_STEP_START:
			{
				// 상위 명령 접수 -> 종료
				if((p->mot_mode_comm != STR_MOT_MODE_NONE) && (p->default_hold != true))
				{
					p->default_step = STR_DEF_STEP_DONE;
					break;
				}
#if (CANOPEN_STR_DEFAULT_CENTER == 1)
				// 주행 중 : 현재 위치 유지
				if(driving == true)	{break;}

				if(p->IS_HOMED == true)
				{
					if(p->stroke == 0)
					{
						if(Ctrl_Stop_CANOPEN_STR_FL(STR_DRV_MODE_STOP) == true)	{p->default_step = STR_DEF_STEP_DONE;}
						break;
					}
					int32_t center = (int32_t)(p->stroke / 2U) + CANOPEN_STR_CENTER_OFS_FL;
					if(Ctrl_Position_Mode_CANOPEN_STR_FL(center, Str_Rpm_To_U16(Str_Dps_To_Rpm(p->stroke, CANOPEN_STR_DEF_SPEED_DPS))) == true)
					{
						p->default_step = STR_DEF_STEP_DONE;
					}
					break;
				}
				// 원점 허가 대기 (ctrl_mode 원점 순서 : 구동 위치 고정 + 묶음 A FL·FR / B RL·RR 차례, 261231)
				if(proc_comm.str_motor[PROC_CH_FL].home_permit_cmd != true)	{break;}
				if(Ctrl_Home_CANOPEN_STR_FL() == true)
				{
					p->default_hold = false;
					p->default_step = STR_DEF_STEP_HOME_WAIT;
				}
#else
				(void)driving;
				if(Ctrl_Stop_CANOPEN_STR_FL(STR_DRV_MODE_STOP) == true)	{p->default_step = STR_DEF_STEP_DONE;}
#endif
			}
			break;
		case STR_DEF_STEP_HOME_WAIT:
			{
				// 상위 정지 명령으로 원점 중단
				if(p->mot_mode_comm != STR_MOT_MODE_HOME)	{p->default_step = STR_DEF_STEP_DONE;	break;}

				// 원점 중 주행 시작 -> 원점 취소(정지) 후 차량 정지까지 대기
				if(driving == true)
				{
					if(Ctrl_Stop_CANOPEN_STR_FL(STR_DRV_MODE_STOP) == true)
					{
						p->default_hold = true;
						p->default_step = STR_DEF_STEP_START;
					}
					break;
				}
				// 원점 진행 중
				if(p->IS_SET_COMM == true)	{break;}

				// 원점 완료 -> START에서 중앙 이동, 실패(err_code 참조) -> 정지
				if(p->IS_HOMED == true)
				{
					p->default_step = STR_DEF_STEP_START;
					break;
				}
				if(Ctrl_Stop_CANOPEN_STR_FL(STR_DRV_MODE_STOP) == true)	{p->default_step = STR_DEF_STEP_DONE;}
			}
			break;
		default:
			break;
	}
}


/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// Processor

void Processor_Active_CANOPEN_STR_FL(void)
{
	pst_CANOPEN_STR_PROC p = &CANOPEN_STR_FL_PROC_DATA;

	// Communication Check
	if(CANOPEN_STR_FL_RCV_DATA.IS_READY == false)
	{
		p->test_step = STEP0;
		Set_Wait_Time_Active_CANOPEN_STR_FL(CANOPEN_STR_INIT_DELAY_MS);		// Heartbeat 수신 시점부터 Init 지연

		// Heartbeat 미설정(0x1017=0) + Boot-up 놓친 경우 대비 : Boot-up 재요청
		uint32_t get_tick = HAL_GetTick();
		if(CAL_DIFF_TIMER_TICK(_bootup_tick_CANOPEN_STR_FL, get_tick) >= CANOPEN_STR_BOOTUP_RETRY_MS)
		{
			if(CANOPEN_STR_NMT_Write(CANOPEN_STR_FL, CANOPEN_STR_NMT_RESET_COMM) == true)
			{
				_bootup_tick_CANOPEN_STR_FL = get_tick;
			}
		}
		return;
	}
	if(p->IS_SET_MOT_INIT != true)
	{
		Proc_Initialize_CANOPEN_STR_FL();
		return;
	}

	// Default Command (Init 완료 후 1회)
	if(p->default_step != STR_DEF_STEP_DONE)
	{
		Proc_Default_CANOPEN_STR_FL();
	}
	Proc_Resume_Pos_CANOPEN_STR_FL();

	// Limit Set Processor
	Proc_Limit_CANOPEN_STR_FL();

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
		case STR_MOT_MODE_POSITION:	Proc_Position_CANOPEN_STR_FL();	break;
		case STR_MOT_MODE_VELOCITY:	Proc_Velocity_CANOPEN_STR_FL();	break;
		case STR_MOT_MODE_TORQUE:	Proc_Torque_CANOPEN_STR_FL();	break;
		case STR_MOT_MODE_HOME:		Proc_Home_CANOPEN_STR_FL();		break;
		case STR_MOT_MODE_STROKE:	Proc_Stroke_CANOPEN_STR_FL();	break;
		case STR_MOT_MODE_STOP:		Proc_Stop_CANOPEN_STR_FL();		break;
		default:
			{
				p->IS_SET_COMM = false;
			}
			break;
	}
}


/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// 명령 입력 API

uint8_t IS_Ready_CANOPEN_STR_FL(void)
{
	return ((CANOPEN_STR_FL_RCV_DATA.IS_READY == true) && (CANOPEN_STR_FL_PROC_DATA.IS_SET_MOT_INIT == true)) ? true : false;
}

uint8_t IS_Busy_CANOPEN_STR_FL(void)
{
	uint8_t st = CANOPEN_STR_FL_PROC_DATA.mot_state;
	return ((st == STR_MOT_STATE_START) || (st == STR_MOT_STATE_OPERATION)) ? true : false;
}

// 원점 / 스트로크 측정 중에는 정지 / 원점 / 스트로크 명령만 받는다.
static uint8_t Cmd_Accept_CANOPEN_STR_FL(uint8_t mode)
{
	pst_CANOPEN_STR_PROC p = &CANOPEN_STR_FL_PROC_DATA;

	if(IS_Ready_CANOPEN_STR_FL() != true)	{return false;}

	if(((p->mot_mode_comm == STR_MOT_MODE_HOME) || (p->mot_mode_comm == STR_MOT_MODE_STROKE)) && (p->IS_SET_COMM == true) &&
	   (mode != STR_MOT_MODE_STOP) && (mode != STR_MOT_MODE_HOME) && (mode != STR_MOT_MODE_STROKE))
	{
		return false;
	}
	return true;
}

static void Cmd_Start_CANOPEN_STR_FL(uint8_t mode)
{
	CANOPEN_STR_FL_PROC_DATA.mot_mode_comm = mode;
	CANOPEN_STR_FL_PROC_DATA.mot_state = STR_MOT_STATE_START;
	CANOPEN_STR_FL_PROC_DATA.IS_SET_COMM = true;
}

// pos : 목표 위치 count (절대, 0 = SQ2 원점), speed_rpm : 이동 속도
uint8_t Ctrl_Position_Mode_CANOPEN_STR_FL(int32_t pos, uint16_t speed_rpm)
{
	if(Cmd_Accept_CANOPEN_STR_FL(STR_MOT_MODE_POSITION) != true)	{return false;}
#if (CANOPEN_STR_POS_REQUIRE_HOME == 1)
	if(CANOPEN_STR_FL_PROC_DATA.IS_HOMED != true)	{return false;}
#endif
	if(speed_rpm > INT16_MAX)	{speed_rpm = INT16_MAX;}

	CANOPEN_STR_FL_PROC_DATA.set_position.PP_Position = pos;
	CANOPEN_STR_FL_PROC_DATA.set_position.PP_Speed = speed_rpm;
	Cmd_Start_CANOPEN_STR_FL(STR_MOT_MODE_POSITION);
	return true;
}

// velocity_rpm : 목표 속도 RPM (부호 = 방향)
uint8_t Ctrl_Velocity_Mode_CANOPEN_STR_FL(int16_t velocity_rpm)
{
	if(Cmd_Accept_CANOPEN_STR_FL(STR_MOT_MODE_VELOCITY) != true)	{return false;}

	CANOPEN_STR_FL_PROC_DATA.set_velocity.PV_Velocity = velocity_rpm;
	Cmd_Start_CANOPEN_STR_FL(STR_MOT_MODE_VELOCITY);
	return true;
}

// current_001A : 목표 전류 0.01A (토크 = 전류 제어, 부호 = 방향)
uint8_t Ctrl_Torque_Mode_CANOPEN_STR_FL(int16_t current_001A)
{
	if(Cmd_Accept_CANOPEN_STR_FL(STR_MOT_MODE_TORQUE) != true)	{return false;}

	CANOPEN_STR_FL_PROC_DATA.set_torque.PT_Current = current_001A;
	Cmd_Start_CANOPEN_STR_FL(STR_MOT_MODE_TORQUE);
	return true;
}

// stop_mode : STR_DRV_MODE_STOP(정상) / STR_DRV_MODE_EMG_STOP(비상) / STR_DRV_MODE_FREE_STOP(자유)
uint8_t Ctrl_Stop_CANOPEN_STR_FL(uint8_t stop_mode)
{
	if(IS_Ready_CANOPEN_STR_FL() != true)	{return false;}

	if((stop_mode != STR_DRV_MODE_STOP) && (stop_mode != STR_DRV_MODE_EMG_STOP) && (stop_mode != STR_DRV_MODE_FREE_STOP))
	{
		stop_mode = STR_DRV_MODE_STOP;
	}

	// 정지 명령은 진행 중인 정지 처리도 다시 시작한다.
	if((CANOPEN_STR_FL_PROC_DATA.mot_mode_comm == STR_MOT_MODE_STOP) &&
	   ((CANOPEN_STR_FL_PROC_DATA.set_stop.STOP_Mode != stop_mode) || (CANOPEN_STR_FL_PROC_DATA.IS_SET_COMM != true)))
	{
		CANOPEN_STR_FL_PROC_DATA.test_step = STEP0;
		CANOPEN_STR_FL_PROC_DATA.retry = 0;
	}
	CANOPEN_STR_FL_PROC_DATA.set_stop.STOP_Mode = stop_mode;
	Cmd_Start_CANOPEN_STR_FL(STR_MOT_MODE_STOP);
	return true;
}

// 원점 (CANOPEN_STR_HOME_SQ_FL : SQ2 끝 = 위치 0 / SQ1 끝 = 위치 스트로크)
uint8_t Ctrl_Home_CANOPEN_STR_FL(void)
{
	if(Cmd_Accept_CANOPEN_STR_FL(STR_MOT_MODE_HOME) != true)	{return false;}

	Reset_Home_State_CANOPEN_STR_FL();		// 원점 거부 재시도 횟수 등 초기화
	CANOPEN_STR_FL_PROC_DATA.test_step = STEP0;
	CANOPEN_STR_FL_PROC_DATA.retry = 0;
	Cmd_Start_CANOPEN_STR_FL(STR_MOT_MODE_HOME);
	return true;
}

// 스트로크 측정 (0x40CF = 4 -> 0x40C2 읽기 -> stroke 갱신) -> 원점(SQ2) 모드로 이어서 진행
//  완료 시 IS_HOMED = true (mot_mode_comm = HOME), 실패 시 err_code = STR_MOT_ERR_STROKE_*
uint8_t Ctrl_Stroke_CANOPEN_STR_FL(void)
{
	if(Cmd_Accept_CANOPEN_STR_FL(STR_MOT_MODE_STROKE) != true)	{return false;}

	CANOPEN_STR_FL_PROC_DATA.test_step = STEP0;
	CANOPEN_STR_FL_PROC_DATA.retry = 0;
	Cmd_Start_CANOPEN_STR_FL(STR_MOT_MODE_STROKE);
	return true;
}

// RPDO2 : 최대 각속도 deg/s / 각가속도 deg/s^2 / 각감속도 deg/s^2 -> 모터 RPM, RPM/s 변환 (드라이버 범위 제한)
void Ctrl_Set_Limit_CANOPEN_STR_FL(float max_speed_dps, float acc_dps2, float dec_dps2)
{
	st_STR_limit_comm *l = &CANOPEN_STR_FL_PROC_DATA.set_limit;
	uint32_t stroke = CANOPEN_STR_FL_PROC_DATA.stroke;
	uint16_t max_speed_rpm = Str_Rpm_To_U16(Str_Dps_To_Rpm(stroke, max_speed_dps));
	uint16_t acc_rpm_s = Str_Rpm_To_U16(Str_Dps2_To_Rpm_S(stroke, acc_dps2));
	uint16_t dec_rpm_s = Str_Rpm_To_U16(Str_Dps2_To_Rpm_S(stroke, dec_dps2));

	if((l->MaxSpeed == max_speed_rpm) && (l->Acc == acc_rpm_s) && (l->Dec == dec_rpm_s))	{return;}

	l->MaxSpeed = max_speed_rpm;
	l->Acc = acc_rpm_s;
	l->Dec = dec_rpm_s;
	l->IS_SET_RPDO2 = true;				// Init 완료 후 송신 (Init 중에는 파라미터 단계 SDO로도 송신됨)
}

// current_limit_001A : 작업(최대) 전류 0.01A -> SDO 0x4087 (0 = 송신 안 함)
// current_rate_001A_s : 토크(전류) 지령 변화율 제한 0.01A/s -> SW 처리 (0 = 제한 없음)
void Ctrl_Set_Current_Limit_CANOPEN_STR_FL(uint16_t current_limit_001A, uint16_t current_rate_001A_s)
{
	st_STR_limit_comm *l = &CANOPEN_STR_FL_PROC_DATA.set_limit;

	l->CurrentRate = current_rate_001A_s;

	if(l->CurrentLimit == current_limit_001A)	{return;}

	l->CurrentLimit = current_limit_001A;
	if(current_limit_001A != 0)
	{
		l->IS_SET_CURRENT_LIMIT = true;	// Init 완료 후 송신 (Init 중에는 파라미터 단계에서도 송신됨)
	}
}
