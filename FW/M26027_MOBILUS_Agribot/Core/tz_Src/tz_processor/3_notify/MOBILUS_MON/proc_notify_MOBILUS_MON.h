#ifndef __PROC_NOTIFY_MOBILUS_MON_H_
#define __PROC_NOTIFY_MOBILUS_MON_H_

#include "common_ot_util.h"

// MOBILUS_MON : VCU -> 모니터링 송신 (J1939 확장 ID, SA 0x80) - CAN1 (채널 변경 시 여기만 수정)
#define TXCAN_MOBILUS_MON(ID, LEN, DT)		TXCAN1_EXT(ID, LEN, DT)

#define MOBILUS_MON_DRV_GEAR_RATIO			(5.0f)		// 구동 감속비 G (모터 RPM = 바퀴 RPM x G, CANOPEN_DRV_01HZ_PER_WHEEL_RPM 주석 기준)
#define MOBILUS_MON_STR_IN_TARGET_DEG		STEER_ALIGN_TOL_DEG	// 조향 목표 도착 |각 - 명령 각| deg (Steer_State Aligned)

// 송신 스케줄 : 20ms 그룹 / 50·100ms 그룹 시작 지연 (두 그룹이 같은 ms 에 송신하지 않게 1ms 차이, 대기 시간은 짝수 ms 만 사용)
#define MOBILUS_MON_20_START_MS				(0U)
#define MOBILUS_MON_50_START_MS				(1U)
#define MOBILUS_MON_RESYNC_MS				(10U)		// 송신 예정 시각보다 이만큼 넘게 늦으면 두 그룹 STEP0 부터 다시


void Initialize_Notify_MOBILUS_MON(void);
uint8_t Notify_Data_MOBILUS_MON(void);


#endif // __PROC_NOTIFY_MOBILUS_MON_H_
