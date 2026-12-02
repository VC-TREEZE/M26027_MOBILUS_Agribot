#include "PAR_MOBILUS_CMD.h"

// MOBILUS_CMD : 명령제어 -> VCU 명령 파싱 (J1939, SA 0x81)


void Initialize_MOBILUS_CMD(void)
{
	uint32_t irq_state = __get_PRIMASK();
	__disable_irq();
	memset((void *)&MOBILUS_CMD_RCV_DATA, 0, sizeof(st_MOBILUS_CMD_RCV));
	__set_PRIMASK(irq_state);

	memset(&MOBILUS_CMD_PARSING_DATA, 0, sizeof(st_MOBILUS_CMD_RCV));
}


// 메시지별 새 패킷 복사 (8byte : ISR 과 동시 접근 방지), 일정 시간 미수신 시 0 으로 지우고 수신 끊김 처리
#define RECEIVE_PARSING_MOBILUS_CMD(KEY)															\
	if(MOBILUS_CMD_PARSING_DATA.ALIVE_##KEY != MOBILUS_CMD_RCV_DATA.ALIVE_##KEY)					\
	{																								\
		uint32_t irq_state = __get_PRIMASK();														\
		__disable_irq();																			\
		MOBILUS_CMD_PARSING_DATA.KEY = MOBILUS_CMD_RCV_DATA.KEY;									\
		MOBILUS_CMD_PARSING_DATA.ALIVE_##KEY = MOBILUS_CMD_RCV_DATA.ALIVE_##KEY;					\
		__set_PRIMASK(irq_state);																	\
																									\
		MOBILUS_CMD_PARSING_DATA.IS_RD_##KEY = true;												\
		MOBILUS_CMD_PARSING_DATA.TIMER_##KEY = HAL_GetTick();										\
	}																								\
	else if(MOBILUS_CMD_PARSING_DATA.IS_RD_##KEY == true)											\
	{																								\
		uint32_t diff_time = CAL_DIFF_TIMER_TICK(MOBILUS_CMD_PARSING_DATA.TIMER_##KEY, HAL_GetTick());	\
		if(diff_time > MOBILUS_CMD_PARSING_TIMEOUT_MS)												\
		{																							\
			memset(MOBILUS_CMD_PARSING_DATA.KEY.b8, 0, sizeof(MOBILUS_CMD_PARSING_DATA.KEY.b8));	\
			MOBILUS_CMD_PARSING_DATA.IS_RD_##KEY = false;											\
		}																							\
	}


// 반환 : VCU_SYS_CMD(제어권 요청 · EMS) 수신 상태 = 명령제어 연결 상태
static uint8_t Receive_Data_Parsing_MOBILUS_CMD(void)
{
	RECEIVE_PARSING_MOBILUS_CMD(VCU_SYS_CMD_0x0CFF0081)
	RECEIVE_PARSING_MOBILUS_CMD(VCU_BULK_DRV_CMD_0x0CFF0581)
	RECEIVE_PARSING_MOBILUS_CMD(VCU_BULK_STR_CMD_0x0CFF0681)
	RECEIVE_PARSING_MOBILUS_CMD(VCU_DRV_MOT1_CMD_0x0CFF0A81)
	RECEIVE_PARSING_MOBILUS_CMD(VCU_DRV_MOT2_CMD_0x0CFF0B81)
	RECEIVE_PARSING_MOBILUS_CMD(VCU_STEER_FL_CMD_0x0CFF1081)
	RECEIVE_PARSING_MOBILUS_CMD(VCU_STEER_FR_CMD_0x0CFF1181)
	RECEIVE_PARSING_MOBILUS_CMD(VCU_STEER_RL_CMD_0x0CFF1281)
	RECEIVE_PARSING_MOBILUS_CMD(VCU_STEER_RR_CMD_0x0CFF1381)
	RECEIVE_PARSING_MOBILUS_CMD(VCU_BULK_PARAM_CMD_0x18FF0781)

	MOBILUS_CMD_PARSING_DATA.IS_READY = MOBILUS_CMD_PARSING_DATA.IS_RD_VCU_SYS_CMD_0x0CFF0081;
	return MOBILUS_CMD_PARSING_DATA.IS_READY;
}


uint8_t Data_Parsing_MOBILUS_CMD(void)
{
	uint8_t rcv_state = Receive_Data_Parsing_MOBILUS_CMD();

	Proc_Parsing_Data_MOBILUS_CMD(rcv_state);

	return rcv_state;
}
