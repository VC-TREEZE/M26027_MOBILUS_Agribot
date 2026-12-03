#include "PAR_USER_CMD.h"

// USER_CMD : 데모(시험용) 명령 패킷 파싱 (CAN1 0x010 조향 / 0x011 구동) ※ 검증 후 삭제 예정


void Initialize_USER_CMD(void)
{
	uint32_t irq_state = __get_PRIMASK();
	__disable_irq();
	memset((void *)&USER_CMD_RCV_DATA, 0, sizeof(st_USER_CMD_RCV));
	__set_PRIMASK(irq_state);

	memset(&USER_CMD_PARSING_DATA, 0, sizeof(st_USER_CMD_RCV));
}


// 새 패킷 복사 (8byte : ISR 과 동시 접근 방지), 일정 시간 미수신 시 수신 끊김 처리
static uint8_t Receive_Data_Parsing_USER_CMD_0x010(void)
{
	if(USER_CMD_PARSING_DATA.ALIVE_cmd_0x010 != USER_CMD_RCV_DATA.ALIVE_cmd_0x010)
	{
		uint32_t irq_state = __get_PRIMASK();
		__disable_irq();
		USER_CMD_PARSING_DATA.cmd_0x010 = USER_CMD_RCV_DATA.cmd_0x010;
		USER_CMD_PARSING_DATA.ALIVE_cmd_0x010 = USER_CMD_RCV_DATA.ALIVE_cmd_0x010;
		__set_PRIMASK(irq_state);

		USER_CMD_PARSING_DATA.IS_RD_cmd_0x010 = true;
		USER_CMD_PARSING_DATA.TIMER_cmd_0x010 = HAL_GetTick();
	}
	else if(USER_CMD_PARSING_DATA.IS_RD_cmd_0x010 == true)
	{
		uint32_t diff_time = CAL_DIFF_TIMER_TICK(USER_CMD_PARSING_DATA.TIMER_cmd_0x010, HAL_GetTick());

		if(diff_time > USER_CMD_PARSING_TIMEOUT_MS)
		{
			memset(USER_CMD_PARSING_DATA.cmd_0x010.b8, 0, sizeof(USER_CMD_PARSING_DATA.cmd_0x010.b8));
			USER_CMD_PARSING_DATA.IS_RD_cmd_0x010 = false;
		}
	}
	return USER_CMD_PARSING_DATA.IS_RD_cmd_0x010;
}

static uint8_t Receive_Data_Parsing_USER_CMD_0x011(void)
{
	if(USER_CMD_PARSING_DATA.ALIVE_cmd_0x011 != USER_CMD_RCV_DATA.ALIVE_cmd_0x011)
	{
		uint32_t irq_state = __get_PRIMASK();
		__disable_irq();
		USER_CMD_PARSING_DATA.cmd_0x011 = USER_CMD_RCV_DATA.cmd_0x011;
		USER_CMD_PARSING_DATA.ALIVE_cmd_0x011 = USER_CMD_RCV_DATA.ALIVE_cmd_0x011;
		__set_PRIMASK(irq_state);

		USER_CMD_PARSING_DATA.IS_RD_cmd_0x011 = true;
		USER_CMD_PARSING_DATA.TIMER_cmd_0x011 = HAL_GetTick();
	}
	else if(USER_CMD_PARSING_DATA.IS_RD_cmd_0x011 == true)
	{
		uint32_t diff_time = CAL_DIFF_TIMER_TICK(USER_CMD_PARSING_DATA.TIMER_cmd_0x011, HAL_GetTick());

		if(diff_time > USER_CMD_PARSING_TIMEOUT_MS)
		{
			memset(USER_CMD_PARSING_DATA.cmd_0x011.b8, 0, sizeof(USER_CMD_PARSING_DATA.cmd_0x011.b8));
			USER_CMD_PARSING_DATA.IS_RD_cmd_0x011 = false;
		}
	}
	return USER_CMD_PARSING_DATA.IS_RD_cmd_0x011;
}


uint8_t Data_Parsing_USER_CMD(void)
{
	uint8_t rcv_state_0x010 = Receive_Data_Parsing_USER_CMD_0x010();
	uint8_t rcv_state_0x011 = Receive_Data_Parsing_USER_CMD_0x011();

	Proc_Parsing_Data_USER_CMD_STR(rcv_state_0x010);
	Proc_Parsing_Data_USER_CMD_DRV(rcv_state_0x011);

	return ((rcv_state_0x010 == true) || (rcv_state_0x011 == true)) ? true : false;
}
