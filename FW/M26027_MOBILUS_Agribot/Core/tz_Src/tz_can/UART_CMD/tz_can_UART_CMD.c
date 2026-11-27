#include "tz_can_UART_CMD.h"

// UART_CMD : 데모(시험용) 명령 패킷 수신 (CAN1 0x010) ※ 검증 후 삭제 예정

volatile st_UART_CMD_RCV UART_CMD_RCV_DATA;
st_UART_CMD_RCV UART_CMD_PARSING_DATA;

void RXCAN_UART_CMD(FDCAN_RxHeaderTypeDef *head, uint8_t *receive)
{
	/* Function Description : Rx CAN Data (CAN1) */
	if((head->Identifier != UART_CMD_CAN_ID) || (head->DataLength != FDCAN_DLC_BYTES_8))	{return;}

	fast_memory_copy(receive, (uint8_t *)UART_CMD_RCV_DATA.cmd_0x010.b8, sizeof(UART_CMD_RCV_DATA.cmd_0x010.b8));
	UART_CMD_RCV_DATA.IS_RD_cmd_0x010 = true;
	UART_CMD_RCV_DATA.ALIVE_cmd_0x010++;

	UART_CMD_RCV_DATA.IS_READY = true;
	UART_CMD_RCV_DATA.live_count++;
}
