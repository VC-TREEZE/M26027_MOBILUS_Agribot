#ifndef __PROC_NOTIFY_MOBILUS_MON_H_
#define __PROC_NOTIFY_MOBILUS_MON_H_

#include "common_ot_util.h"

// MOBILUS_MON : VCU -> 모니터링 송신 (J1939 확장 ID, SA 0x80) - CAN1 (채널 변경 시 여기만 수정)
#define TXCAN_MOBILUS_MON(ID, LEN, DT)		TXCAN1_EXT(ID, LEN, DT)

#define MOBILUS_MON_DRV_GEAR_RATIO			(5.0f)		// 구동 감속비 G (모터 RPM = 바퀴 RPM x G, CANOPEN_DRV_01HZ_PER_WHEEL_RPM 주석 기준)
#define MOBILUS_MON_STR_IN_TARGET_DEG		STEER_ALIGN_TOL_DEG	// 조향 목표 도착 |각 - 명령 각| deg (StrMotX_In_Target, Steer_State Aligned)


void Initialize_Notify_MOBILUS_MON(void);
uint8_t Notify_Data_MOBILUS_MON(void);


#endif // __PROC_NOTIFY_MOBILUS_MON_H_
