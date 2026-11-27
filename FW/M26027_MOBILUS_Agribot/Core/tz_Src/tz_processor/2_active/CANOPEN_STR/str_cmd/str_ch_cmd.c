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
	void (*Set_Limit)(float, float, float);			// 채널 제한값 API (deg/s, deg/s^2)
}st_STR_CH_CMD;

static const st_STR_CH_CMD STR_CH_CMD[PROC_CH_CNT] =
{
	{&proc_comm.str_motor[PROC_CH_FL], CANOPEN_STR_CENTER_OFS_FL, CANOPEN_STR_ANGLE_DIR_FL, Ctrl_Position_Mode_CANOPEN_STR_FL, Ctrl_Set_Limit_CANOPEN_STR_FL},
	{&proc_comm.str_motor[PROC_CH_FR], CANOPEN_STR_CENTER_OFS_FR, CANOPEN_STR_ANGLE_DIR_FR, Ctrl_Position_Mode_CANOPEN_STR_FR, Ctrl_Set_Limit_CANOPEN_STR_FR},
	{&proc_comm.str_motor[PROC_CH_RL], CANOPEN_STR_CENTER_OFS_RL, CANOPEN_STR_ANGLE_DIR_RL, Ctrl_Position_Mode_CANOPEN_STR_RL, Ctrl_Set_Limit_CANOPEN_STR_RL},
	{&proc_comm.str_motor[PROC_CH_RR], CANOPEN_STR_CENTER_OFS_RR, CANOPEN_STR_ANGLE_DIR_RR, Ctrl_Position_Mode_CANOPEN_STR_RR, Ctrl_Set_Limit_CANOPEN_STR_RR},
};

static uint32_t _proc_tick_CANOPEN_STR = 0;		// 처리 주기 시각


void Initialize_Ch_Cmd_CANOPEN_STR(void)
{
	uint8_t w;

	for(w = 0; w < PROC_CH_CNT; w++)
	{
		proc_comm.str_motor[w].angle_deg_cmd = 0.0f;		// 기본값 : 직진
		proc_comm.str_motor[w].speed_dps_cmd = 0.0f;
		proc_comm.str_motor[w].acc_dps2_cmd = 0.0f;
		proc_comm.str_motor[w].dec_dps2_cmd = 0.0f;
		proc_comm.str_motor[w].position_cmd = 0;
	}
	_proc_tick_CANOPEN_STR = HAL_GetTick();
}

// ch : 채널 설정 (채널 데이터 포인터 포함)
static void Proc_Ch_CANOPEN_STR(const st_STR_CH_CMD *ch)
{
	pst_proc_str_motor str = ch->str;
	float speed_dps;
	uint16_t speed_rpm_cmd;
	int32_t position_cmd;

	if(str->ready_st != true)	{return;}

	// 각가감속도 : 0 이면 기본값 (채널에서 값이 바뀔 때만 RPDO2 송신, 재연결 후에도 다시 적용)
	ch->Set_Limit(CANOPEN_STR_DEF_MAX_SPEED_DPS,
				  (str->acc_dps2_cmd > 0.0f) ? str->acc_dps2_cmd : CANOPEN_STR_DEF_ACC_DPS2,
				  (str->dec_dps2_cmd > 0.0f) ? str->dec_dps2_cmd : CANOPEN_STR_DEF_DEC_DPS2);

	// 원점 완료 + 스트로크 확인 후에만 각도 지령 (그 전에는 기본값 처리가 원점 진행)
	if((str->homed_st != true) || (str->stroke_st == 0U))	{return;}

	// 각속도 : 0 이면 기본값, 최대 각속도로 제한 -> 모터 RPM
	speed_dps = (str->speed_dps_cmd > 0.0f) ? str->speed_dps_cmd : CANOPEN_STR_DEF_SPEED_DPS;
	if(speed_dps > CANOPEN_STR_DEF_MAX_SPEED_DPS)	{speed_dps = CANOPEN_STR_DEF_MAX_SPEED_DPS;}
	speed_rpm_cmd = Str_Rpm_To_U16(Str_Dps_To_Rpm(str->stroke_st, speed_dps));
	position_cmd = Str_Angle_To_Position(str->stroke_st, ch->center_ofs, ch->angle_dir, str->angle_deg_cmd);

	// 같은 목표는 채널에서 송신 생략 (REFRESH 100ms), 원점 중 / 정지 처리 중에는 채널에서 거부
	if(ch->Position(position_cmd, speed_rpm_cmd) == true)
	{
		str->position_cmd = position_cmd;
	}
}

void Proc_Ch_Cmd_CANOPEN_STR(void)
{
#if (CANOPEN_STR_CH_CMD_ENABLE == 1)
	uint8_t w;
	uint32_t get_tick = HAL_GetTick();

	if(CAL_DIFF_TIMER_TICK(_proc_tick_CANOPEN_STR, get_tick) < STR_CH_CMD_PERIOD_MS)	{return;}
	_proc_tick_CANOPEN_STR = get_tick;

	for(w = 0; w < PROC_CH_CNT; w++)
	{
		Proc_Ch_CANOPEN_STR(&STR_CH_CMD[w]);
	}
#endif
}


/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// 사용 예제 (빌드 제외 : CANOPEN_STR_EXAMPLE_ENABLE = 1, Active_Processor 에서 주기 호출)
//  4륜 각도 지령 10도 3초 -> -10도 3초 -> 30도 3초 -> 직진(0도), 각속도 15 deg/s, 각가감속 100 deg/s^2
//  - 원점 완료 전에는 지령이 적용되지 않는다 (homed_st = 1 대기)
//  - 확인 : proc_comm.str_motor[ch].angle_deg_st (현재 각도), position_cmd / position_st

#ifndef CANOPEN_STR_EXAMPLE_ENABLE
#define CANOPEN_STR_EXAMPLE_ENABLE		0
#endif

#if (CANOPEN_STR_EXAMPLE_ENABLE == 1)

static void EX_Set_Angle_CANOPEN_STR(float angle_deg, float speed_dps)
{
	uint8_t w;
	for(w = 0; w < PROC_CH_CNT; w++)
	{
		pst_proc_str_motor str = &proc_comm.str_motor[w];
		str->angle_deg_cmd = angle_deg;
		str->speed_dps_cmd = speed_dps;
		str->acc_dps2_cmd = 100.0f;
		str->dec_dps2_cmd = 100.0f;
	}
}

void Example_Angle_CANOPEN_STR(void)
{
	static uint8_t step = 0;
	static uint32_t tick = 0;
	uint32_t elapsed = CAL_DIFF_TIMER_TICK(tick, HAL_GetTick());
	uint8_t w, all_homed = true;

	for(w = 0; w < PROC_CH_CNT; w++)
	{
		if(proc_comm.str_motor[w].homed_st != true)	{all_homed = false;}
	}

	switch(step)
	{
		case 0:		// 원점 완료 대기 (직진 유지)
			EX_Set_Angle_CANOPEN_STR(0.0f, 15.0f);
			if(all_homed == true)	{tick = HAL_GetTick();	step = 1;}
			break;
		case 1:		// 10도
			EX_Set_Angle_CANOPEN_STR(10.0f, 15.0f);
			if(elapsed >= 3000)	{tick = HAL_GetTick();	step = 2;}
			break;
		case 2:		// -10도
			EX_Set_Angle_CANOPEN_STR(-10.0f, 15.0f);
			if(elapsed >= 3000)	{tick = HAL_GetTick();	step = 3;}
			break;
		case 3:		// 30도
			EX_Set_Angle_CANOPEN_STR(30.0f, 15.0f);
			if(elapsed >= 3000)	{tick = HAL_GetTick();	step = 4;}
			break;
		case 4:		// 직진 복귀
			EX_Set_Angle_CANOPEN_STR(0.0f, 15.0f);
			break;
		default:
			break;
	}

	// 단일 채널 예 : FL 만 15도
	//  proc_comm.str_motor[PROC_CH_FL].angle_deg_cmd = 15.0f;
}

#endif
