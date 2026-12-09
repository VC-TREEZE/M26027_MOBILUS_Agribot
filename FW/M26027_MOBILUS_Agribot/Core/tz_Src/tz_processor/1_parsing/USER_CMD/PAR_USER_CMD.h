#ifndef __PROC_PARSING_USER_CMD_H_
#define __PROC_PARSING_USER_CMD_H_

#include "common_ot_util.h"

// USER_CMD : 데모(시험용) 명령 패킷 파싱 (CAN2 0x010 조향 / 0x011 구동) ※ 검증 후 삭제 예정

#define USER_CMD_PARSING_TIMEOUT_MS		(1000U)		// 이 시간 동안 미수신 시 수신 끊김 (조향 : 마지막 지령 유지 / 구동 : 명령 API 끊김 -> 제동 -> 위치 고정)

// [0x011] 토크 스로틀 100 % = DRV_TORQUE_100PCT_001A (drv_ch_api.h, 명령 API 가 환산)


void Initialize_USER_CMD(void);
uint8_t Data_Parsing_USER_CMD(void);
uint8_t Proc_Parsing_Data_USER_CMD_STR(uint8_t rcv_state);
uint8_t Proc_Parsing_Data_USER_CMD_DRV(uint8_t rcv_state);


#endif // __PROC_PARSING_USER_CMD_H_
