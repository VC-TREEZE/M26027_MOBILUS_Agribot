#ifndef __PROC_PARSING_CANOPEN_STR_H_
#define __PROC_PARSING_CANOPEN_STR_H_

#include "common_ot_util.h"


#define CANOPEN_STR_PARSING_TIMEOUT_MS		(1000U)		// Init 완료 후 TPDO 미수신 허용 시간


void Initialize_CANOPEN_STR_FL(void);
uint8_t Data_Parsing_CANOPEN_STR_FL(void);
uint8_t Proc_Parsing_Data_CANOPEN_STR_FL(uint8_t rcv_state);

void Initialize_CANOPEN_STR_FR(void);
uint8_t Data_Parsing_CANOPEN_STR_FR(void);
uint8_t Proc_Parsing_Data_CANOPEN_STR_FR(uint8_t rcv_state);

void Initialize_CANOPEN_STR_RL(void);
uint8_t Data_Parsing_CANOPEN_STR_RL(void);
uint8_t Proc_Parsing_Data_CANOPEN_STR_RL(uint8_t rcv_state);

void Initialize_CANOPEN_STR_RR(void);
uint8_t Data_Parsing_CANOPEN_STR_RR(void);
uint8_t Proc_Parsing_Data_CANOPEN_STR_RR(uint8_t rcv_state);


#endif // __PROC_PARSING_CANOPEN_STR_H_
