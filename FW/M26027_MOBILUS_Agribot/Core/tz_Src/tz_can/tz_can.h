#ifndef __TZ_CAN_H_
#define __TZ_CAN_H_

#include "common_ot_util.h"

extern FDCAN_HandleTypeDef hfdcan1;
extern FDCAN_HandleTypeDef hfdcan2;
extern FDCAN_HandleTypeDef hfdcan3;

//Can_Tx_Header_Set
extern FDCAN_TxHeaderTypeDef Can_Tx_Header;
extern FDCAN_TxHeaderTypeDef Can_Tx_Header_can1;
extern FDCAN_TxHeaderTypeDef Can_Tx_Header_can2;
extern FDCAN_TxHeaderTypeDef Can_Tx_Header_can3;

//Can_Rx_Header_Set
extern FDCAN_RxHeaderTypeDef  Can_Rx_Header;
extern FDCAN_RxHeaderTypeDef  Can_Rx_Header_can1;
extern FDCAN_RxHeaderTypeDef  Can_Rx_Header_can2;
extern FDCAN_RxHeaderTypeDef  Can_Rx_Header_can3;

extern FDCAN_FilterTypeDef can1_filter;
extern FDCAN_FilterTypeDef can2_filter;
extern FDCAN_FilterTypeDef can3_filter;


extern uint8_t rxdata1[];
extern uint8_t rxdata2[];
extern uint8_t rxdata3[];

extern uint8_t txdata1[];
extern uint8_t txdata2[];
extern uint8_t txdata3[];

extern uint8_t test_data1[];
extern uint8_t test_data2[];
extern uint8_t test_data3[];

extern uint8_t Auto_On_OFF;

typedef struct tag_CanReceiveData {
	uint8_t user[8];
	uint8_t motor[8];
}st_CanReceiveData, *pst_CanReceiveData;
extern st_CanReceiveData can_rx;

uint8_t TXCAN1(uint32_t ID, uint32_t size, uint8_t *send);
uint8_t TXCAN1_EXT(uint32_t ID, uint32_t size, uint8_t *send);	// CAN1 확장 ID (J1939)
uint8_t TXCAN2(uint32_t ID, uint32_t size, uint8_t *send);
uint8_t TXCAN3(uint32_t ID, uint32_t size, uint8_t *send);

void RXCAN1(FDCAN_RxHeaderTypeDef *head, uint8_t *receive);
void RXCAN2(FDCAN_RxHeaderTypeDef *head, uint8_t *receive);
void RXCAN3(FDCAN_RxHeaderTypeDef *head, uint8_t *receive);


void FDCAN_Filter_FIFO0_Init(FDCAN_HandleTypeDef *hfdcan, FDCAN_FilterTypeDef *sFtCfg, uint32_t ft_idx, uint32_t ft_ty, uint32_t ft_min, uint32_t ft_max);
void FDCAN_Filter_EXT_FIFO0_Add(FDCAN_HandleTypeDef *hfdcan, FDCAN_FilterTypeDef *sFtCfg, uint32_t ft_idx, uint32_t ft_ty, uint32_t ft1, uint32_t ft2);
void FDCAN_Filter_FIFO1_Init(FDCAN_HandleTypeDef *hfdcan, FDCAN_FilterTypeDef *sFtCfg, uint32_t ft_idx, uint32_t ft_ty, uint32_t ft_min, uint32_t ft_max);

void HAL_FDCAN_RxFifo0Callback(FDCAN_HandleTypeDef *hfdcan, uint32_t RxFifo0ITs);
void HAL_FDCAN_RxFifo1Callback(FDCAN_HandleTypeDef *hfdcan, uint32_t RxFifo1ITs);

void FDCAN1_Classic_Header_Init();
void FDCAN2_Classic_Header_Init();
void FDCAN3_Classic_Header_Init();
void FDCAN1_FD_Header_Init();
void FDCAN2_FD_Header_Init();
void FDCAN3_FD_Header_Init();
void FDCAN1_FD_BRS_Header_Init();
void FDCAN2_FD_BRS_Header_Init();
void FDCAN3_FD_BRS_Header_Init();

void CanErrorCheck(FDCAN_HandleTypeDef *hfdcan, uint8_t *error_count);


//#include "tz_can_Fardriver_can59/tz_can_Fardriver_can59.h"
#include "tz_can_W7_EPB/tz_can_W7_EPB.h"
#include "CANOPEN_STR/tz_can_CANOPEN_STR.h"
#include "CANOPEN_DRV/tz_can_CANOPEN_DRV.h"
#include "USER_CMD/tz_can_USER_CMD.h"			// [USER_CMD 데모] 검증 후 삭제
#include "MOBILUS_CMD/tz_can_MOBILUS_CMD.h"		// J1939 명령제어 -> VCU (수신)
#include "MOBILUS_MON/tz_can_MOBILUS_MON.h"		// J1939 VCU -> 모니터링 (송신)
#include "BAT_SPP121/tz_can_BAT_SPP121.h"			// 배터리 BMS -> VCU (수신)


#include "tz_can_recovery.h"

#endif // __TZ_CAN_H_
