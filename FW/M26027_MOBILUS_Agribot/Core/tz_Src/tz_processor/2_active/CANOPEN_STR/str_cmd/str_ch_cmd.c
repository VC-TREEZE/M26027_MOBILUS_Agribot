#include "../CANOPEN_STR_common.h"

/*
 * 채널 데이터 : proc_comm.str_motor[ch] (st_proc_str_motor) 를 채널 설정 포인터로 넘겨 처리한다.
 * 변수 이름 규칙 : XXX_cmd 송신 / XXX_st 수신 / XXX_prev 이전 값 / XXX_tick 1ms 시각
 */


typedef struct
{
	pst_proc_str_motor str;							// 채널 데이터 (proc_comm.str_motor[ch])
	int32_t center_ofs;								// 중앙(직진) 보정 count (CANOPEN_STR_CENTER_OFS_XX)
	int8_t angle_dir;								// +각도 방향 (CANOPEN_STR_ANGLE_DIR_XX)
	uint8_t (*Position)(int32_t, uint16_t);			// 채널 위치 API
	uint8_t (*Home)(void);							// 채널 원점 API
	uint8_t (*Stroke)(void);						// 채널 스트로크 측정 API
	void (*Set_Limit)(float, float, float);			// 채널 제한값 API (deg/s, deg/s^2)
	const st_CANOPEN_STR_PROC *proc;				// 채널 처리 상태 (원점/스트로크 진행 확인)
}st_STR_CH_CMD;

static const st_STR_CH_CMD STR_CH_CMD[PROC_CH_CNT] =
{
	{&proc_comm.str_motor[PROC_CH_FL], CANOPEN_STR_CENTER_OFS_FL, CANOPEN_STR_ANGLE_DIR_FL, Ctrl_Position_Mode_CANOPEN_STR_FL, Ctrl_Home_CANOPEN_STR_FL, Ctrl_Stroke_CANOPEN_STR_FL, Ctrl_Set_Limit_CANOPEN_STR_FL, &CANOPEN_STR_FL_PROC_DATA},
	{&proc_comm.str_motor[PROC_CH_FR], CANOPEN_STR_CENTER_OFS_FR, CANOPEN_STR_ANGLE_DIR_FR, Ctrl_Position_Mode_CANOPEN_STR_FR, Ctrl_Home_CANOPEN_STR_FR, Ctrl_Stroke_CANOPEN_STR_FR, Ctrl_Set_Limit_CANOPEN_STR_FR, &CANOPEN_STR_FR_PROC_DATA},
	{&proc_comm.str_motor[PROC_CH_RL], CANOPEN_STR_CENTER_OFS_RL, CANOPEN_STR_ANGLE_DIR_RL, Ctrl_Position_Mode_CANOPEN_STR_RL, Ctrl_Home_CANOPEN_STR_RL, Ctrl_Stroke_CANOPEN_STR_RL, Ctrl_Set_Limit_CANOPEN_STR_RL, &CANOPEN_STR_RL_PROC_DATA},
	{&proc_comm.str_motor[PROC_CH_RR], CANOPEN_STR_CENTER_OFS_RR, CANOPEN_STR_ANGLE_DIR_RR, Ctrl_Position_Mode_CANOPEN_STR_RR, Ctrl_Home_CANOPEN_STR_RR, Ctrl_Stroke_CANOPEN_STR_RR, Ctrl_Set_Limit_CANOPEN_STR_RR, &CANOPEN_STR_RR_PROC_DATA},
};


st_timer _timer_active_Ch_Cmd_CANOPEN_STR;
void Set_Wait_Time_Active_Ch_Cmd_CANOPEN_STR(uint32_t delay)
{
	_timer_active_Ch_Cmd_CANOPEN_STR.delay_ms = delay;
	_timer_active_Ch_Cmd_CANOPEN_STR.start_tick = HAL_GetTick();
}
uint8_t Check_Wait_Time_Active_Ch_Cmd_CANOPEN_STR(void)
{
	uint32_t get_tick = HAL_GetTick();
	uint32_t diff_time = CAL_DIFF_TIMER_TICK(_timer_active_Ch_Cmd_CANOPEN_STR.start_tick, get_tick);

	if(diff_time < _timer_active_Ch_Cmd_CANOPEN_STR.delay_ms)
	{
		return TIMER_WAIT;
	}
	return TIMER_END;
}
uint8_t _STEP_Active_Ch_Cmd_CANOPEN_STR = 0;



void Initialize_Ch_Cmd_CANOPEN_STR(void)
{
	uint8_t w;

	for(w = 0; w < PROC_CH_CNT; w++)
	{
		proc_comm.str_motor[w].angle_deg_cmd = 0.0f;		// 기본값 : 직진
		proc_comm.str_motor[w].speed_dps_cmd = 0.0f;
		proc_comm.str_motor[w].acc_dps2_cmd = 0.0f;
		proc_comm.str_motor[w].dec_dps2_cmd = 0.0f;
		proc_comm.str_motor[w].home_cmd = false;
		proc_comm.str_motor[w].stroke_cmd = false;
		proc_comm.str_motor[w].act_cmd = STR_ACT_NONE;
		proc_comm.str_motor[w].position_cmd = 0;
	}
	_STEP_Active_Ch_Cmd_CANOPEN_STR = STEP0;
	Set_Wait_Time_Active_Ch_Cmd_CANOPEN_STR(STR_CH_CMD_PERIOD_MS);
}

// 원점 / 스트로크 측정 진행 중 (채널이 각도 지령을 거부하는 구간)
static uint8_t Home_Active_CANOPEN_STR(const st_CANOPEN_STR_PROC *proc)
{
	return (((proc->mot_mode_comm == STR_MOT_MODE_HOME) || (proc->mot_mode_comm == STR_MOT_MODE_STROKE)) &&
			(proc->IS_SET_COMM == true)) ? true : false;
}

// ch : 채널 설정 (채널 데이터 포인터 포함)
static void Proc_Ch_CANOPEN_STR(const st_STR_CH_CMD *ch)
{
	pst_proc_str_motor str = ch->str;
	float speed_dps;
	uint16_t speed_rpm_cmd;
	int32_t position_cmd;

	if(str->ready_st != true)
	{
		str->act_cmd = STR_ACT_NONE;
		return;
	}

	// 각가감속도 : 0 이면 기본값 (채널에서 값이 바뀔 때만 RPDO2 송신, 재연결 후에도 다시 적용)
	ch->Set_Limit(CANOPEN_STR_DEF_MAX_SPEED_DPS,
				  (str->acc_dps2_cmd > 0.0f) ? str->acc_dps2_cmd : CANOPEN_STR_DEF_ACC_DPS2,
				  (str->dec_dps2_cmd > 0.0f) ? str->dec_dps2_cmd : CANOPEN_STR_DEF_DEC_DPS2);

	// 1. 스트로크 / 원점 요청 : 접수되면 요청 0, 진행 중에는 각도 지령 안 보냄
	if(str->stroke_cmd != 0)
	{
		if(ch->Stroke() == true)	{str->stroke_cmd = false;	str->home_cmd = false;}
		str->act_cmd = STR_ACT_HOME;
		return;
	}
	if(str->home_cmd != 0)
	{
		if(ch->Home() == true)		{str->home_cmd = false;}
		str->act_cmd = STR_ACT_HOME;
		return;
	}
	if(Home_Active_CANOPEN_STR(ch->proc) == true)
	{
		str->act_cmd = STR_ACT_HOME;
		return;
	}

	// 2. 원점 완료 + 스트로크 확인 후에만 각도 지령 (그 전에는 기본값 처리가 원점 진행)
	if((str->homed_st != true) || (str->stroke_st == 0U))
	{
		str->act_cmd = STR_ACT_WAIT;
		return;
	}

	// 각속도 : 0 이면 기본값, 최대 각속도로 제한 -> 모터 RPM
	speed_dps = (str->speed_dps_cmd > 0.0f) ? str->speed_dps_cmd : CANOPEN_STR_DEF_SPEED_DPS;
	if(speed_dps > CANOPEN_STR_DEF_MAX_SPEED_DPS)	{speed_dps = CANOPEN_STR_DEF_MAX_SPEED_DPS;}
	speed_rpm_cmd = Str_Rpm_To_U16(Str_Dps_To_Rpm(str->stroke_st, speed_dps));
	position_cmd = Str_Angle_To_Position(str->stroke_st, ch->center_ofs, ch->angle_dir, str->angle_deg_cmd);

	// 위치 유지 불감대 : 마지막 접수 목표에서 CANOPEN_STR_POS_HOLD_DB 이하 변화는 무시 (정지 유지 잔진동 방지)
	if((str->act_cmd == STR_ACT_ANGLE) &&
	   ((position_cmd - str->position_cmd) <= CANOPEN_STR_POS_HOLD_DB) &&
	   ((str->position_cmd - position_cmd) <= CANOPEN_STR_POS_HOLD_DB))
	{
		position_cmd = str->position_cmd;
	}

	// 3. 각도 : 같은 목표는 채널에서 송신 생략 (REFRESH 100ms)
	if(ch->Position(position_cmd, speed_rpm_cmd) == true)
	{
		str->position_cmd = position_cmd;
	}
	str->act_cmd = STR_ACT_ANGLE;
}

void Proc_Ch_Cmd_CANOPEN_STR(void)
{
#if (CANOPEN_STR_CH_CMD_ENABLE == 1)
	uint8_t w;

	switch(_STEP_Active_Ch_Cmd_CANOPEN_STR)
	{
		case STEP0:
			{
				//Tiemer Waite//
				if(TIMER_END != Check_Wait_Time_Active_Ch_Cmd_CANOPEN_STR())	{	break;	}

				for(w = 0; w < PROC_CH_CNT; w++)
				{
					Proc_Ch_CANOPEN_STR(&STR_CH_CMD[w]);
				}

				Set_Wait_Time_Active_Ch_Cmd_CANOPEN_STR(STR_CH_CMD_PERIOD_MS);
			}
			break;
	}
#endif
}


/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// 사용 예제 (빌드 제외 : CANOPEN_STR_EXAMPLE_ENABLE = 1, Active_Processor 에서 주기 호출)
//  명령 API(str_ch_api.h)만 사용한다. (proc_comm.str_motor[] 직접 입력 / 채널 API 직접 호출 금지)
//  원점 대기 -> 4륜 10도 -> -10도 -> 30도 (도착 확인) -> 직진 -> FL 스트로크 측정 -> 원점 완료 후 직진
//  - 각속도 15 deg/s, 각가감속 100 deg/s^2
//  - 확인 : Get_Act_STR_CH(ch) / Get_Angle_Deg_STR_CH(ch) / IS_Angle_Reached_STR_CH(ch, 0.5f)

#ifndef CANOPEN_STR_EXAMPLE_ENABLE
#define CANOPEN_STR_EXAMPLE_ENABLE		0
#endif

#if (CANOPEN_STR_EXAMPLE_ENABLE == 1)

// 4륜 모두 목표 각도 도착
static uint8_t EX_All_Reached_CANOPEN_STR(float tol_deg)
{
	uint8_t w;
	for(w = 0; w < PROC_CH_CNT; w++)
	{
		if(IS_Angle_Reached_STR_CH(w, tol_deg) != true)	{return false;}
	}
	return true;
}

// 예제 시퀀스 대기 타이머
st_timer _timer_active_EX_CANOPEN_STR;
void Set_Wait_Time_Active_EX_CANOPEN_STR(uint32_t delay)
{
	_timer_active_EX_CANOPEN_STR.delay_ms = delay;
	_timer_active_EX_CANOPEN_STR.start_tick = HAL_GetTick();
}
uint8_t Check_Wait_Time_Active_EX_CANOPEN_STR(void)
{
	uint32_t get_tick = HAL_GetTick();
	uint32_t diff_time = CAL_DIFF_TIMER_TICK(_timer_active_EX_CANOPEN_STR.start_tick, get_tick);

	if(diff_time < _timer_active_EX_CANOPEN_STR.delay_ms)
	{
		return TIMER_WAIT;
	}
	return TIMER_END;
}


uint8_t _STEP_EX_Angle_CANOPEN_STR = 0;
void Example_Angle_CANOPEN_STR(void)
{
	uint8_t w, all_homed = true;

	for(w = 0; w < PROC_CH_CNT; w++)
	{
		if(IS_Homed_STR_CH(w) != true)	{all_homed = false;}
	}

	switch(_STEP_EX_Angle_CANOPEN_STR)
	{
		case STEP0:		// 원점 완료 대기 (직진 유지, 원점 전 입력은 원점 완료 후 적용)
			{
				Ctrl_Set_Limit_STR_CH(STR_CH_ALL, 100.0f, 100.0f);
				Ctrl_Steer_STR_CH(STR_CH_ALL, 0.0f, 15.0f);
				if(all_homed != true)	{	break;	}

				Set_Wait_Time_Active_EX_CANOPEN_STR(3000);
				_STEP_EX_Angle_CANOPEN_STR++;
			}
			break;
		case STEP1:		// 10도 3초
			{
				Ctrl_Steer_STR_CH(STR_CH_ALL, 10.0f, 15.0f);
				if(TIMER_END != Check_Wait_Time_Active_EX_CANOPEN_STR())	{	break;	}

				Set_Wait_Time_Active_EX_CANOPEN_STR(3000);
				_STEP_EX_Angle_CANOPEN_STR++;
			}
			break;
		case STEP2:		// -10도 3초
			{
				Ctrl_Steer_STR_CH(STR_CH_ALL, -10.0f, 15.0f);
				if(TIMER_END != Check_Wait_Time_Active_EX_CANOPEN_STR())	{	break;	}

				_STEP_EX_Angle_CANOPEN_STR++;
			}
			break;
		case STEP3:		// 30도 : 4륜 도착 확인 (±0.5도)
			{
				Ctrl_Steer_STR_CH(STR_CH_ALL, 30.0f, 15.0f);
				if(EX_All_Reached_CANOPEN_STR(0.5f) != true)	{	break;	}

				Set_Wait_Time_Active_EX_CANOPEN_STR(3000);
				_STEP_EX_Angle_CANOPEN_STR++;
			}
			break;
		case STEP4:		// 직진 3초 -> FL 스트로크 측정 시작
			{
				Ctrl_Steer_STR_CH(STR_CH_ALL, 0.0f, 15.0f);
				if(TIMER_END != Check_Wait_Time_Active_EX_CANOPEN_STR())	{	break;	}

				Ctrl_Stroke_STR_CH(PROC_CH_FL);
				Set_Wait_Time_Active_EX_CANOPEN_STR(500);
				_STEP_EX_Angle_CANOPEN_STR++;
			}
			break;
		case STEP5:		// FL 스트로크 측정 -> 원점 (진행 중 Get_Act = STR_ACT_HOME, 각도 지령 안 보냄) -> 완료 후 직진 유지
			{
				Ctrl_Steer_STR_CH(STR_CH_ALL, 0.0f, 15.0f);
				if(TIMER_END != Check_Wait_Time_Active_EX_CANOPEN_STR())	{	break;	}
				if(Get_Act_STR_CH(PROC_CH_FL) != STR_ACT_ANGLE)	{	break;	}

				_STEP_EX_Angle_CANOPEN_STR++;
			}
			break;
		default:
			break;
	}

	// 단일 채널 예
	//  Ctrl_Steer_STR_CH(PROC_CH_FL, 15.0f, 0.0f);            // FL 만 15도 (각속도 기본값)
	//  Ctrl_Home_STR_CH(PROC_CH_FL);                          // FL 원점 다시 잡기 (완료 후 마지막 목표 각도로 이동)
}

#endif
