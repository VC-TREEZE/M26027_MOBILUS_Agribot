#include "../CANOPEN_STR_common.h"

/*
 * 조향 장치 명령 API : proc_comm.str_motor[ch] 입력(XXX_cmd)을 명령 조건에 맞춰 쓴다. (str_ch_api.h 명령 조건)
 * 변수 이름 규칙 : XXX_cmd 송신 / XXX_st 수신 / XXX_prev 이전 값 / XXX_tick 1ms 시각
 */


// 명령 인자 (채널 반복 처리용)
typedef struct
{
	float angle_deg;
	float speed_dps;
	float acc_dps2;
	float dec_dps2;
}st_STR_CH_ARG;

typedef uint8_t (*STR_CH_FUNC)(pst_proc_str_motor, const st_STR_CH_ARG *);


// ch 범위 반복 : STR_CH_ALL = 4륜. 반환 = 첫 거부 이유 (나머지 채널도 처리)
static uint8_t Ch_Loop_STR_CH(uint8_t ch, STR_CH_FUNC func, const st_STR_CH_ARG *arg)
{
	uint8_t w, first, last, res, ret = STR_CMD_OK;

	if(ch == STR_CH_ALL)			{first = 0;		last = PROC_CH_CNT - 1;}
	else if(ch < PROC_CH_CNT)		{first = ch;	last = ch;}
	else							{return STR_CMD_REJ_CH;}

	for(w = first; w <= last; w++)
	{
		res = func(&proc_comm.str_motor[w], arg);
		if((res != STR_CMD_OK) && (ret == STR_CMD_OK))	{ret = res;}
	}
	return ret;
}


/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// 채널 하나 처리

static uint8_t Steer_Ch_STR_CH(pst_proc_str_motor str, const st_STR_CH_ARG *arg)
{
	str->angle_deg_cmd = arg->angle_deg;
	str->speed_dps_cmd = arg->speed_dps;
	return STR_CMD_OK;
}

static uint8_t Home_Ch_STR_CH(pst_proc_str_motor str, const st_STR_CH_ARG *arg)
{
	(void)arg;
	str->home_cmd = true;
	return STR_CMD_OK;
}

static uint8_t Stroke_Ch_STR_CH(pst_proc_str_motor str, const st_STR_CH_ARG *arg)
{
	(void)arg;
	str->stroke_cmd = true;
	return STR_CMD_OK;
}

static uint8_t Limit_Ch_STR_CH(pst_proc_str_motor str, const st_STR_CH_ARG *arg)
{
	str->acc_dps2_cmd = (arg->acc_dps2 > 0.0f) ? arg->acc_dps2 : 0.0f;
	str->dec_dps2_cmd = (arg->dec_dps2 > 0.0f) ? arg->dec_dps2 : 0.0f;
	return STR_CMD_OK;
}


/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// 명령

// angle_deg : 목표 각도 (직진 = 0, ±CANOPEN_STR_STROKE_DEG/2 제한), speed_dps : 각속도 (0 = CANOPEN_STR_DEF_SPEED_DPS)
uint8_t Ctrl_Steer_STR_CH(uint8_t ch, float angle_deg, float speed_dps)
{
	st_STR_CH_ARG arg = {0};
	float max_deg = CANOPEN_STR_STROKE_DEG * 0.5f;

	if(angle_deg > max_deg)		{angle_deg = max_deg;}
	if(angle_deg < -max_deg)	{angle_deg = -max_deg;}

	arg.angle_deg = angle_deg;
	arg.speed_dps = (speed_dps > 0.0f) ? speed_dps : 0.0f;
	return Ch_Loop_STR_CH(ch, Steer_Ch_STR_CH, &arg);
}

// 원점 이동 (SQ2 끝 = 위치 0) : 완료 후 마지막 목표 각도로 이동
uint8_t Ctrl_Home_STR_CH(uint8_t ch)
{
	return Ch_Loop_STR_CH(ch, Home_Ch_STR_CH, NULL);
}

// 스트로크 계산 (리미트 SQ1 / SQ2 왕복 측정) -> 원점 : 완료 후 마지막 목표 각도로 이동
uint8_t Ctrl_Stroke_STR_CH(uint8_t ch)
{
	return Ch_Loop_STR_CH(ch, Stroke_Ch_STR_CH, NULL);
}

// acc_dps2 / dec_dps2 : 각가속도 / 각감속도 deg/s^2 (0 = CANOPEN_STR_DEF_ACC_DPS2 / DEC_DPS2)
uint8_t Ctrl_Set_Limit_STR_CH(uint8_t ch, float acc_dps2, float dec_dps2)
{
	st_STR_CH_ARG arg = {0};

	arg.acc_dps2 = acc_dps2;
	arg.dec_dps2 = dec_dps2;
	return Ch_Loop_STR_CH(ch, Limit_Ch_STR_CH, &arg);
}


/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// 상태 (ch 한 채널, 잘못된 ch = 0)

uint8_t IS_Ready_STR_CH(uint8_t ch)
{
	if(ch >= PROC_CH_CNT)	{return false;}
	return proc_comm.str_motor[ch].ready_st;
}

uint8_t IS_Homed_STR_CH(uint8_t ch)
{
	if(ch >= PROC_CH_CNT)	{return false;}
	return proc_comm.str_motor[ch].homed_st;
}

// 각도 유효 (원점 완료 + 스트로크 확인)
uint8_t IS_Angle_Valid_STR_CH(uint8_t ch)
{
	if(ch >= PROC_CH_CNT)	{return false;}
	return proc_comm.str_motor[ch].angle_valid_st;
}

// 목표 각도 도착 : 각도 지령 중 + |현재 - 목표| <= tol_deg
uint8_t IS_Angle_Reached_STR_CH(uint8_t ch, float tol_deg)
{
	pst_proc_str_motor str;
	float diff;

	if(ch >= PROC_CH_CNT)	{return false;}
	str = &proc_comm.str_motor[ch];
	if((str->act_cmd != STR_ACT_ANGLE) || (str->angle_valid_st != true))	{return false;}

	diff = str->angle_deg_st - str->angle_deg_cmd;
	if(diff < 0.0f)	{diff = -diff;}
	return (diff <= tol_deg) ? true : false;
}

// 지령 종류 STR_ACT_* (str_ch_cmd.h)
uint8_t Get_Act_STR_CH(uint8_t ch)
{
	if(ch >= PROC_CH_CNT)	{return STR_ACT_NONE;}
	return proc_comm.str_motor[ch].act_cmd;
}

// 마지막 에러 STR_MOT_ERR_*
uint8_t Get_Err_STR_CH(uint8_t ch)
{
	if(ch >= PROC_CH_CNT)	{return STR_MOT_ERR_NONE;}
	return proc_comm.str_motor[ch].err_st;
}

// 현재 각도 deg (직진 = 0)
float Get_Angle_Deg_STR_CH(uint8_t ch)
{
	if(ch >= PROC_CH_CNT)	{return 0.0f;}
	return proc_comm.str_motor[ch].angle_deg_st;
}
