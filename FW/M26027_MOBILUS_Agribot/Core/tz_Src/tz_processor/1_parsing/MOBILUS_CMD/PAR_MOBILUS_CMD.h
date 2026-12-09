#ifndef __PROC_PARSING_MOBILUS_CMD_H_
#define __PROC_PARSING_MOBILUS_CMD_H_

#include "common_ot_util.h"

// MOBILUS_CMD : 명령제어 -> VCU 명령 파싱 (J1939, SA 0x81)

#define MOBILUS_CMD_PARSING_TIMEOUT_MS		(1000U)		// 메시지별 미수신 시 그 메시지 0 / 전체 미수신 시 Initialize (값 미정, 고객사 확인 후 수정)

// 명령 값 정리 (PAR_MOBILUS_CMD_PROC.c -> proc_comm.cmd)
#define MOBILUS_CMD_RAW_INVALID				(0xFE00U)	// 16bit 값 이 이상 = Error / N/A (0 으로 처리)
#define MOBILUS_CMD_MAX_SPD_MPS				(10.0f)		// 최대 속도 m/s, VCU 고정 상한 (DBC DrvMot_Speed · DrvMot_Speed_Limit 0 ~ 10, N/A · 끊김 = 10, 리모컨 최대 속도와 같음)
#define MOBILUS_CMD_STEER_DIR				(1.0f)		// Steering_Cmd 부호 (+1 : + = 오른쪽, 차량 조향각 · MON Steering_Applied · Steer_Deg 와 같음)
#define MOBILUS_CMD_ZERO_TURN_DEADBAND_PCT	(10.0f)		// 제로턴 방향 불감대 % (리모컨과 같음)


void Initialize_MOBILUS_CMD(void);
uint8_t Data_Parsing_MOBILUS_CMD(void);
uint8_t Proc_Parsing_Data_MOBILUS_CMD(uint8_t rcv_state);


#endif // __PROC_PARSING_MOBILUS_CMD_H_
