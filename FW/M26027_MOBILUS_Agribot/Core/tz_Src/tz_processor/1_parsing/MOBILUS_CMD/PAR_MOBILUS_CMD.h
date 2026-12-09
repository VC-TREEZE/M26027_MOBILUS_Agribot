#ifndef __PROC_PARSING_MOBILUS_CMD_H_
#define __PROC_PARSING_MOBILUS_CMD_H_

#include "common_ot_util.h"

// MOBILUS_CMD : 명령제어 -> VCU 명령 파싱 (J1939, SA 0x81)

#define MOBILUS_CMD_PARSING_TIMEOUT_MS		(1000U)		// 메시지별 미수신 시 그 메시지 0 / 전체 미수신 시 Initialize (값 미정, 고객사 확인 후 수정)


void Initialize_MOBILUS_CMD(void);
uint8_t Data_Parsing_MOBILUS_CMD(void);
uint8_t Proc_Parsing_Data_MOBILUS_CMD(uint8_t rcv_state);


#endif // __PROC_PARSING_MOBILUS_CMD_H_
