#include "PAR_UART_CMD.h"

// UART_CMD : 데모(시험용) 명령 패킷 파싱 (CAN1 0x010) ※ 검증 후 삭제 예정


void Initialize_UART_CMD(void)
{
	uint32_t irq_state = __get_PRIMASK();
	__disable_irq();
	memset((void *)&UART_CMD_RCV_DATA, 0, sizeof(st_UART_CMD_RCV));
	__set_PRIMASK(irq_state);

	memset(&UART_CMD_PARSING_DATA, 0, sizeof(st_UART_CMD_RCV));
}


// 새 패킷 복사 (8byte : ISR 과 동시 접근 방지), 일정 시간 미수신 시 수신 끊김 처리
static uint8_t Receive_Data_Parsing_UART_CMD(void)
{
	if(UART_CMD_PARSING_DATA.ALIVE_cmd_0x010 != UART_CMD_RCV_DATA.ALIVE_cmd_0x010)
	{
		uint32_t irq_state = __get_PRIMASK();
		__disable_irq();
		UART_CMD_PARSING_DATA.cmd_0x010 = UART_CMD_RCV_DATA.cmd_0x010;
		UART_CMD_PARSING_DATA.ALIVE_cmd_0x010 = UART_CMD_RCV_DATA.ALIVE_cmd_0x010;
		__set_PRIMASK(irq_state);

		UART_CMD_PARSING_DATA.IS_RD_cmd_0x010 = true;
		UART_CMD_PARSING_DATA.TIMER_cmd_0x010 = HAL_GetTick();
	}
	else if(UART_CMD_PARSING_DATA.IS_RD_cmd_0x010 == true)
	{
		uint32_t diff_time = CAL_DIFF_TIMER_TICK(UART_CMD_PARSING_DATA.TIMER_cmd_0x010, HAL_GetTick());

		if(diff_time > UART_CMD_PARSING_TIMEOUT_MS)
		{
			memset(UART_CMD_PARSING_DATA.cmd_0x010.b8, 0, sizeof(UART_CMD_PARSING_DATA.cmd_0x010.b8));
			UART_CMD_PARSING_DATA.IS_RD_cmd_0x010 = false;
		}
	}
	return UART_CMD_PARSING_DATA.IS_RD_cmd_0x010;
}


uint8_t Data_Parsing_UART_CMD(void)
{
	uint8_t rcv_state = Receive_Data_Parsing_UART_CMD();

	Proc_Parsing_Data_UART_CMD(rcv_state);

	return rcv_state;
}
