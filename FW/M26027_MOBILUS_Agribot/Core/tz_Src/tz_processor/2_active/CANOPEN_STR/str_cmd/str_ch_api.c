#include "../CANOPEN_STR_common.h"

/*
 * 조향 장치 명령 API : proc_comm.str_motor[ch] 입력(XXX_cmd)을 명령 조건에 맞춰 쓴다. (str_ch_api.h 명령 조건)
 * 변수 이름 규칙 : XXX_cmd 송신 / XXX_st 수신 / XXX_prev 이전 값 / XXX_tick 1ms 시각
 */


// ch 범위 : STR_CH_ALL = 0 ~ PROC_CH_CNT-1, 그 외 한 채널 (잘못된 값 = false)
static uint8_t Ch_Range_STR_CH(uint8_t ch, uint8_t *first, uint8_t *last)
{
	if(ch == STR_CH_ALL)
	{
		*first = 0;
		*last = PROC_CH_CNT - 1;
		return true;
	}
	if(ch >= PROC_CH_CNT)	{return false;}
	*first = ch;
	*last = ch;
	return true;
}


/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// 각도 / 원점 / 정지 (채널 하나 처리 -> ch 범위 반복)

// angle_deg : 목표 각도 (직진 = 0), speed_dps : 이동 각속도 (0 = CANOPEN_STR_DEF_SPEED_DPS)
static uint8_t Angle_Ch_STR_CH(pst_proc_str_motor str, float angle_deg, float speed_dps)
{
	float max_deg = CANOPEN_STR_STROKE_DEG * 0.5f;

	if(str->emg_cmd != 0)	{return false;}

	if(angle_deg > max_deg)		{angle_deg = max_deg;}
	if(angle_deg < -max_deg)	{angle_deg = -max_deg;}
	if(speed_dps < 0.0f)		{speed_dps = 0.0f;}

	str->angle_deg_cmd = angle_deg;
	str->speed_dps_cmd = speed_dps;
	str->stop_cmd = 0;
	return true;
}

static uint8_t Home_Ch_STR_CH(pst_proc_str_motor str)
{
	if(str->emg_cmd != 0)	{return false;}

	str->home_cmd = true;
	str->stop_cmd = 0;
	return true;
}

static uint8_t Stroke_Ch_STR_CH(pst_proc_str_motor str)
{
	if(str->emg_cmd != 0)	{return false;}

	str->stroke_cmd = true;
	str->stop_cmd = 0;
	return true;
}

static uint8_t Stop_Ch_STR_CH(pst_proc_str_motor str)
{
	str->home_cmd = false;
	str->stroke_cmd = false;
	str->stop_cmd = 1;
	return true;
}

static uint8_t Emg_Stop_Ch_STR_CH(pst_proc_str_motor str)
{
	str->home_cmd = false;
	str->stroke_cmd = false;
	str->emg_cmd = 1;
	return true;
}

// 해제 : 목표 각도 = 현재 각도 (각도 유효할 때), 정지 해제
static uint8_t Emg_Release_Ch_STR_CH(pst_proc_str_motor str)
{
	if(str->angle_valid_st == true)	{str->angle_deg_cmd = str->angle_deg_st;}
	str->stop_cmd = 0;
	str->emg_cmd = 0;
	return true;
}


uint8_t Ctrl_Angle_STR_CH(uint8_t ch, float angle_deg, float speed_dps)
{
	uint8_t w, first, last, ret = true;

	if(Ch_Range_STR_CH(ch, &first, &last) != true)	{return false;}
	for(w = first; w <= last; w++)
	{
		if(Angle_Ch_STR_CH(&proc_comm.str_motor[w], angle_deg, speed_dps) != true)	{ret = false;}
	}
	return ret;
}

uint8_t Ctrl_Home_STR_CH(uint8_t ch)
{
	uint8_t w, first, last, ret = true;

	if(Ch_Range_STR_CH(ch, &first, &last) != true)	{return false;}
	for(w = first; w <= last; w++)
	{
		if(Home_Ch_STR_CH(&proc_comm.str_motor[w]) != true)	{ret = false;}
	}
	return ret;
}

uint8_t Ctrl_Stroke_STR_CH(uint8_t ch)
{
	uint8_t w, first, last, ret = true;

	if(Ch_Range_STR_CH(ch, &first, &last) != true)	{return false;}
	for(w = first; w <= last; w++)
	{
		if(Stroke_Ch_STR_CH(&proc_comm.str_motor[w]) != true)	{ret = false;}
	}
	return ret;
}

uint8_t Ctrl_Stop_STR_CH(uint8_t ch)
{
	uint8_t w, first, last;

	if(Ch_Range_STR_CH(ch, &first, &last) != true)	{return false;}
	for(w = first; w <= last; w++)	{Stop_Ch_STR_CH(&proc_comm.str_motor[w]);}
	return true;
}

uint8_t Ctrl_Emg_Stop_STR_CH(uint8_t ch)
{
	uint8_t w, first, last;

	if(Ch_Range_STR_CH(ch, &first, &last) != true)	{return false;}
	for(w = first; w <= last; w++)	{Emg_Stop_Ch_STR_CH(&proc_comm.str_motor[w]);}
	return true;
}

uint8_t Ctrl_Emg_Release_STR_CH(uint8_t ch)
{
	uint8_t w, first, last;

	if(Ch_Range_STR_CH(ch, &first, &last) != true)	{return false;}
	for(w = first; w <= last; w++)	{Emg_Release_Ch_STR_CH(&proc_comm.str_motor[w]);}
	return true;
}


/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// 제한값 (0 = 기본값, 채널 명령이 주기마다 채널에 적용 : 값이 같으면 송신 생략)

// acc_dps2 / dec_dps2 : 각가속도 / 각감속도 deg/s^2 (0 = CANOPEN_STR_DEF_ACC_DPS2 / DEC_DPS2)
uint8_t Ctrl_Set_Acc_Dec_STR_CH(uint8_t ch, float acc_dps2, float dec_dps2)
{
	uint8_t w, first, last;

	if(Ch_Range_STR_CH(ch, &first, &last) != true)	{return false;}
	if(acc_dps2 < 0.0f)	{acc_dps2 = 0.0f;}
	if(dec_dps2 < 0.0f)	{dec_dps2 = 0.0f;}
	for(w = first; w <= last; w++)
	{
		proc_comm.str_motor[w].acc_dps2_cmd = acc_dps2;
		proc_comm.str_motor[w].dec_dps2_cmd = dec_dps2;
	}
	return true;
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
