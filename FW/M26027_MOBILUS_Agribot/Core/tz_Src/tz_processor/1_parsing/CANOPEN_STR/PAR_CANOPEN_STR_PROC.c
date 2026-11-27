#include "PAR_CANOPEN_STR.h"

/*
 * 조향 모터 수신 값 가공 -> proc_comm.str_motor[ch] (XXX_st)
 *  - 드라이버 원시값(CANOPEN_STR_XX_PARSING_DATA)을 펌웨어 기준 값으로 바꾼다.
 *      위치 -> 각도 : 원점 완료 + 스트로크 확인 시에만 유효 (angle_valid_st)
 *          K    = 스트로크 / CANOPEN_STR_STROKE_DEG   (count/deg)
 *          중앙 = 스트로크 / 2 + CANOPEN_STR_CENTER_OFS_XX
 *          각도 = (위치 - 중앙) x CANOPEN_STR_ANGLE_DIR_XX / K   (직진 = 0)
 *      모터 RPM -> 각속도 deg/s : Str_Rpm_To_Dps (부호 = CANOPEN_STR_ANGLE_DIR_XX)
 *  - 통신 단절 / Init 미완료(rcv_state = false 또는 Ready 아님) 이면 0으로 초기화
 *  - Active(조향 프로세스)와 모니터링은 이 값을 읽어서 사용한다.
 */


// 채널 수신 설정
typedef struct
{
	pst_proc_str_motor str;					// 가공 결과 (proc_comm.str_motor[ch])
	const st_CANOPEN_STR_RCV *rcv;			// 수신 원시값
	const volatile st_CANOPEN_STR_RCV *rcv_isr;		// ISR 수신 버퍼 (IS_READY)
	const st_CANOPEN_STR_PROC *proc;		// Init / 원점 / 스트로크
	int32_t center_ofs;						// 중앙(직진) 보정 count (CANOPEN_STR_CENTER_OFS_XX)
	int8_t angle_dir;						// +각도 방향 (CANOPEN_STR_ANGLE_DIR_XX)
}st_PAR_STR_CH;

static const st_PAR_STR_CH PAR_STR_CH[PROC_CH_CNT] =
{
	{&proc_comm.str_motor[PROC_CH_FL], &CANOPEN_STR_FL_PARSING_DATA, &CANOPEN_STR_FL_RCV_DATA, &CANOPEN_STR_FL_PROC_DATA, CANOPEN_STR_CENTER_OFS_FL, CANOPEN_STR_ANGLE_DIR_FL},
	{&proc_comm.str_motor[PROC_CH_FR], &CANOPEN_STR_FR_PARSING_DATA, &CANOPEN_STR_FR_RCV_DATA, &CANOPEN_STR_FR_PROC_DATA, CANOPEN_STR_CENTER_OFS_FR, CANOPEN_STR_ANGLE_DIR_FR},
	{&proc_comm.str_motor[PROC_CH_RL], &CANOPEN_STR_RL_PARSING_DATA, &CANOPEN_STR_RL_RCV_DATA, &CANOPEN_STR_RL_PROC_DATA, CANOPEN_STR_CENTER_OFS_RL, CANOPEN_STR_ANGLE_DIR_RL},
	{&proc_comm.str_motor[PROC_CH_RR], &CANOPEN_STR_RR_PARSING_DATA, &CANOPEN_STR_RR_RCV_DATA, &CANOPEN_STR_RR_PROC_DATA, CANOPEN_STR_CENTER_OFS_RR, CANOPEN_STR_ANGLE_DIR_RR},
};


// 채널 수신 값 가공 (채널 설정 포인터 하나로 처리)
static uint8_t Proc_Parsing_State_CANOPEN_STR(const st_PAR_STR_CH *ch, uint8_t rcv_state)
{
	pst_proc_str_motor str = ch->str;
	const st_CANOPEN_STR_RCV *rcv = ch->rcv;
	const st_CANOPEN_STR_PROC *proc = ch->proc;

	str->ready_st = ((rcv_state == true) && (ch->rcv_isr->IS_READY == true) && (proc->IS_SET_MOT_INIT == true)) ? true : false;
	str->homed_st = proc->IS_HOMED;
	str->err_st = proc->err_code;
	str->stroke_st = proc->stroke;

	if(str->ready_st != true)
	{
		str->position_st = 0;
		str->speed_rpm_st = 0;
		str->speed_dps_st = 0.0f;
		str->angle_valid_st = false;
		str->angle_deg_st = 0.0f;
		return false;
	}

	str->position_st = rcv->tpdo1.CMD.position;
	str->speed_rpm_st = rcv->tpdo1.CMD.speed_rpm;
	str->speed_dps_st = Str_Rpm_To_Dps(proc->stroke, (float)str->speed_rpm_st) * (float)ch->angle_dir;

	// 원점 완료 + 스트로크 확인 시 각도 표기
	if((proc->IS_HOMED == true) && (proc->IS_HOME_ACTIVE != true) && (proc->stroke > 0U))
	{
		str->angle_deg_st = Str_Position_To_Angle(proc->stroke, ch->center_ofs, ch->angle_dir, str->position_st);
		str->angle_valid_st = true;
	}
	else
	{
		str->angle_deg_st = 0.0f;
		str->angle_valid_st = false;
	}
	return true;
}


// 채널별 수신 상태 후처리 (Data_Parsing_CANOPEN_STR_XX 에서 매 루프 호출)
uint8_t Proc_Parsing_Data_CANOPEN_STR_FL(uint8_t rcv_state)
{
	return Proc_Parsing_State_CANOPEN_STR(&PAR_STR_CH[PROC_CH_FL], rcv_state);
}

uint8_t Proc_Parsing_Data_CANOPEN_STR_FR(uint8_t rcv_state)
{
	return Proc_Parsing_State_CANOPEN_STR(&PAR_STR_CH[PROC_CH_FR], rcv_state);
}

uint8_t Proc_Parsing_Data_CANOPEN_STR_RL(uint8_t rcv_state)
{
	return Proc_Parsing_State_CANOPEN_STR(&PAR_STR_CH[PROC_CH_RL], rcv_state);
}

uint8_t Proc_Parsing_Data_CANOPEN_STR_RR(uint8_t rcv_state)
{
	return Proc_Parsing_State_CANOPEN_STR(&PAR_STR_CH[PROC_CH_RR], rcv_state);
}
