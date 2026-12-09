#ifndef __PROC_PARSING_BAT_SPP121_H_
#define __PROC_PARSING_BAT_SPP121_H_

#include "common_ot_util.h"

// BAT_SPP121 : 배터리 BMS 수신 파싱 (CAN1)

#define BAT_SPP121_MSG_TIMEOUT_MS			(1000U)		// 메시지별 미수신 시 그 메시지 0
#define BAT_SPP121_PARSING_TIMEOUT_MS		(2000U)		// 전체 미수신 시 Initialize (M26016 VCU ECU_BAT 2000ms)


void Initialize_BAT_SPP121(void);
uint8_t Data_Parsing_BAT_SPP121(void);
uint8_t Proc_Parsing_Data_BAT_SPP121(uint8_t rcv_state);


#endif // __PROC_PARSING_BAT_SPP121_H_
