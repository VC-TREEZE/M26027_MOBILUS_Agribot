#ifndef __PROC_PARSING_CANOPEN_DRV_H_
#define __PROC_PARSING_CANOPEN_DRV_H_

#include "common_ot_util.h"


#define CANOPEN_DRV_PARSING_TIMEOUT_MS		(1000U)		// Init 완료 후 TPDO 미수신 허용 시간


void Initialize_CANOPEN_DRV_FL(void);
uint8_t Data_Parsing_CANOPEN_DRV_FL(void);
uint8_t Proc_Parsing_Data_CANOPEN_DRV_FL(uint8_t rcv_state);

void Initialize_CANOPEN_DRV_FR(void);
uint8_t Data_Parsing_CANOPEN_DRV_FR(void);
uint8_t Proc_Parsing_Data_CANOPEN_DRV_FR(uint8_t rcv_state);

void Initialize_CANOPEN_DRV_RL(void);
uint8_t Data_Parsing_CANOPEN_DRV_RL(void);
uint8_t Proc_Parsing_Data_CANOPEN_DRV_RL(uint8_t rcv_state);

void Initialize_CANOPEN_DRV_RR(void);
uint8_t Data_Parsing_CANOPEN_DRV_RR(void);
uint8_t Proc_Parsing_Data_CANOPEN_DRV_RR(uint8_t rcv_state);


#endif // __PROC_PARSING_CANOPEN_DRV_H_
