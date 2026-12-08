#include "PAR_CANOPEN_DRV.h"

/*
 * 구동 모터 수신 값 가공 -> proc_comm.drv_motor[ch] (XXX_st)
 *  - 드라이버 원시값(CANOPEN_DRV_XX_PARSING_DATA)을 펌웨어 기준 값으로 바꾼다.
 *      부호   : 바퀴 장착 방향(CANOPEN_DRV_DIR_XX)을 곱해 차량 전진 = +
 *               -> 그 모터의 기어(gear_cmd)를 곱해 기어 진행 방향 = + (D/N/P = +1, R = -1)
 *               (position_raw_st 는 부호 연산 전 드라이버 원시 절대 위치 : 위치 고정 캡처용)
 *      속도   : 0.1Hz 정류주파수 -> m/s (Drv_01Hz_To_Mps, 바퀴 외경 기준)
 *      전류   : 0.01A -> A
 *  - 통신 단절 / Init 미완료(rcv_state = false 또는 Ready 아님) 이면 0으로 초기화
 *  - 고장 코드(fault_st) / 피드백 끊김(fb_lost_st) 은 상태 알림만 한다. (구동 프로세스는 정지하지 않음)
 *  - Active(구동 프로세스)와 모니터링은 이 값을 읽어서 사용한다.
 */


// 채널 수신 설정
typedef struct
{
	pst_proc_drv_motor drv;					// 가공 결과 (proc_comm.drv_motor[ch])
	const st_CANOPEN_DRV_RCV *rcv;			// 수신 원시값
	const volatile st_CANOPEN_DRV_RCV *rcv_isr;		// ISR 수신 버퍼 (IS_READY)
	const st_CANOPEN_DRV_PROC *proc;		// Init 완료 여부
	int8_t dir;								// 바퀴 장착 방향 (CANOPEN_DRV_DIR_XX)
}st_PAR_DRV_CH;

static const st_PAR_DRV_CH PAR_DRV_CH[PROC_CH_CNT] =
{
	{&proc_comm.drv_motor[PROC_CH_FL], &CANOPEN_DRV_FL_PARSING_DATA, &CANOPEN_DRV_FL_RCV_DATA, &CANOPEN_DRV_FL_PROC_DATA, CANOPEN_DRV_DIR_FL},
	{&proc_comm.drv_motor[PROC_CH_FR], &CANOPEN_DRV_FR_PARSING_DATA, &CANOPEN_DRV_FR_RCV_DATA, &CANOPEN_DRV_FR_PROC_DATA, CANOPEN_DRV_DIR_FR},
	{&proc_comm.drv_motor[PROC_CH_RL], &CANOPEN_DRV_RL_PARSING_DATA, &CANOPEN_DRV_RL_RCV_DATA, &CANOPEN_DRV_RL_PROC_DATA, CANOPEN_DRV_DIR_RL},
	{&proc_comm.drv_motor[PROC_CH_RR], &CANOPEN_DRV_RR_PARSING_DATA, &CANOPEN_DRV_RR_RCV_DATA, &CANOPEN_DRV_RR_PROC_DATA, CANOPEN_DRV_DIR_RR},
};


// 채널 수신 값 가공 (채널 설정 포인터 하나로 처리)
static uint8_t Proc_Parsing_State_CANOPEN_DRV(const st_PAR_DRV_CH *ch, uint8_t rcv_state)
{
	pst_proc_drv_motor drv = ch->drv;
	const st_CANOPEN_DRV_RCV *rcv = ch->rcv;
	uint32_t get_tick = HAL_GetTick();
	int32_t dir_gear;

	drv->ready_st = ((rcv_state == true) && (ch->rcv_isr->IS_READY == true) && (ch->proc->IS_SET_MOT_INIT == true)) ? true : false;

	if(drv->ready_st != true)
	{
		drv->fault_st = 0;
		drv->fb_lost_st = false;
		drv->lock_st = false;
		drv->speed_01hz_st = 0;
		drv->speed_mps_st = 0.0f;
		drv->position_st = 0;
		drv->position_raw_st = 0;
		drv->phase_curr_a_st = 0.0f;
		drv->bus_curr_a_st = 0.0f;
		drv->pwm_pct_st = 0.0f;
		drv->temp_c_st = 0.0f;
		return false;
	}

	// 기어 부호 : R = -1 (뒤로 이동 = +), D / N / P = +1 (앞으로 이동 = +, N 은 D 와 같음)
	dir_gear = (drv->gear_cmd == DRV_CH_GEAR_R) ? -1 : 1;

	drv->fault_st = rcv->tpdo3.CMD.fault;
	drv->fb_lost_st = ((rcv->IS_RD_tpdo1 != true) || (rcv->IS_RD_tpdo3 != true) ||
		(CAL_DIFF_TIMER_TICK(rcv->TIMER_tpdo1, get_tick) > DRV_POS_FB_TIMEOUT_MS) ||
		(CAL_DIFF_TIMER_TICK(rcv->TIMER_tpdo3, get_tick) > DRV_POS_FB_TIMEOUT_MS)) ? true : false;
	drv->lock_st = ((ch->proc->mot_mode_comm == DRV_MOT_MODE_POSITION) && (ch->proc->mot_mode_run == DRV_MOT_MODE_POSITION) &&
		(rcv->tpdo3.CMD.mode == DRV_HW_MODE_POSITION)) ? true : false;
	drv->speed_01hz_st = rcv->tpdo1.CMD.speed_01hz * ch->dir * dir_gear;
	drv->speed_mps_st = Drv_01Hz_To_Mps(drv->speed_01hz_st);
	drv->position_st = rcv->tpdo1.CMD.position * ch->dir * dir_gear;
	drv->position_raw_st = rcv->tpdo1.CMD.position;
	drv->phase_curr_a_st = (float)rcv->tpdo2.CMD.phase_curr_001a * 0.01f;
	drv->bus_curr_a_st = (float)rcv->tpdo2.CMD.bus_curr_001a * 0.01f;
	drv->pwm_pct_st = (float)((int32_t)rcv->tpdo2.CMD.pwm_01pct * ch->dir * dir_gear) * 0.1f;
	drv->temp_c_st = (float)rcv->tpdo2.CMD.temp_01c * 0.1f;
	return true;
}


// 채널별 수신 상태 후처리 (Data_Parsing_CANOPEN_DRV_XX 에서 매 루프 호출)
uint8_t Proc_Parsing_Data_CANOPEN_DRV_FL(uint8_t rcv_state)
{
	return Proc_Parsing_State_CANOPEN_DRV(&PAR_DRV_CH[PROC_CH_FL], rcv_state);
}

uint8_t Proc_Parsing_Data_CANOPEN_DRV_FR(uint8_t rcv_state)
{
	return Proc_Parsing_State_CANOPEN_DRV(&PAR_DRV_CH[PROC_CH_FR], rcv_state);
}

uint8_t Proc_Parsing_Data_CANOPEN_DRV_RL(uint8_t rcv_state)
{
	return Proc_Parsing_State_CANOPEN_DRV(&PAR_DRV_CH[PROC_CH_RL], rcv_state);
}

uint8_t Proc_Parsing_Data_CANOPEN_DRV_RR(uint8_t rcv_state)
{
	return Proc_Parsing_State_CANOPEN_DRV(&PAR_DRV_CH[PROC_CH_RR], rcv_state);
}
