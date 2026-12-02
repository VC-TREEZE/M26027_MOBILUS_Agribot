#ifndef __PROC_NOTIFY_MOBILUS_MON_H_
#define __PROC_NOTIFY_MOBILUS_MON_H_

#include "common_ot_util.h"

// MOBILUS_MON : VCU -> 모니터링 송신 (J1939 확장 ID, SA 0x80) - CAN1 (채널 변경 시 여기만 수정)
#define TXCAN_MOBILUS_MON_HANDLE			hfdcan1
#define TXCAN_MOBILUS_MON(ID, LEN, DT)		TXCAN1_EXT(ID, LEN, DT)


void Initialize_Notify_MOBILUS_MON(void);
uint8_t Notify_Data_MOBILUS_MON(void);


#endif // __PROC_NOTIFY_MOBILUS_MON_H_
