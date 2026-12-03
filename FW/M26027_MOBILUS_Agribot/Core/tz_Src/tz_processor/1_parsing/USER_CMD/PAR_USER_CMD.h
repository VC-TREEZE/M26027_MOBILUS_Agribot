#ifndef __PROC_PARSING_USER_CMD_H_
#define __PROC_PARSING_USER_CMD_H_

#include "common_ot_util.h"

// USER_CMD : 데모(시험용) 명령 패킷 파싱 (CAN1 0x010 조향 / 0x011 구동) ※ 검증 후 삭제 예정

#define USER_CMD_PARSING_TIMEOUT_MS		(1000U)		// 이 시간 동안 미수신 시 수신 끊김 (조향 : 마지막 지령 유지 / 구동 : 속도·토크 0)

// [0x011] 토크 스로틀 100 % 에 해당하는 토크 지령 0.01A (드라이버 최대 부하전류 24.50A)
#define USER_CMD_DRV_TORQUE_MAX_001A	(CANOPEN_DRV_TORQUE_CMD_MAX)


void Initialize_USER_CMD(void);
uint8_t Data_Parsing_USER_CMD(void);
uint8_t Proc_Parsing_Data_USER_CMD_STR(uint8_t rcv_state);
uint8_t Proc_Parsing_Data_USER_CMD_DRV(uint8_t rcv_state);


#endif // __PROC_PARSING_USER_CMD_H_
