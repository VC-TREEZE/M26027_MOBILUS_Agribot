#ifndef __PROC_PARSING_UART_CMD_H_
#define __PROC_PARSING_UART_CMD_H_

#include "common_ot_util.h"

// UART_CMD : 데모(시험용) 명령 패킷 파싱 (CAN1 0x010) ※ 검증 후 삭제 예정

#define UART_CMD_PARSING_TIMEOUT_MS		(1000U)		// 이 시간 동안 미수신 시 수신 끊김 (마지막 지령 유지)


void Initialize_UART_CMD(void);
uint8_t Data_Parsing_UART_CMD(void);
uint8_t Proc_Parsing_Data_UART_CMD(uint8_t rcv_state);


#endif // __PROC_PARSING_UART_CMD_H_
