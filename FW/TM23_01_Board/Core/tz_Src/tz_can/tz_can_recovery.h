#ifndef TZ_CAN_RECOVERY_H
#define TZ_CAN_RECOVERY_H

#include "common_ot_util.h"

void CAN_Recovery_OnTxError(FDCAN_HandleTypeDef *hfdcan);
void CAN_Recovery_Process(void);
uint8_t CAN_Recovery_CanTransmit(FDCAN_HandleTypeDef *hfdcan);

#endif
