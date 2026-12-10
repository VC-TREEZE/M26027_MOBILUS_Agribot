#include "tz_can.h"

// 수신 인터럽트 1회에 FIFO 에서 읽는 최대 건수 (STM32G4 FDCAN Rx FIFO 깊이 3)
#define CAN_RX_FIFO_READ_MAX	(3U)

//Can_Tx_Header_Set
FDCAN_TxHeaderTypeDef Can_Tx_Header;
FDCAN_TxHeaderTypeDef Can_Tx_Header_can1;
FDCAN_TxHeaderTypeDef Can_Tx_Header_can2;
FDCAN_TxHeaderTypeDef Can_Tx_Header_can3;

//Can_Rx_Header_Set
FDCAN_RxHeaderTypeDef  Can_Rx_Header;
FDCAN_RxHeaderTypeDef  Can_Rx_Header_can1;
FDCAN_RxHeaderTypeDef  Can_Rx_Header_can2;
FDCAN_RxHeaderTypeDef  Can_Rx_Header_can3;

//Can_Filter_Set
FDCAN_FilterTypeDef can1_filter;
FDCAN_FilterTypeDef can2_filter;
FDCAN_FilterTypeDef can3_filter;

uint8_t rxdata1[8];
uint8_t rxdata2[8];
uint8_t rxdata3[8];

uint8_t txdata1[8];
uint8_t txdata2[8];
uint8_t txdata3[8];

uint8_t test_data1[8];
uint8_t test_data2[8];
uint8_t test_data3[8];

uint8_t Auto_On_OFF;

st_CanReceiveData can_rx;


////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// CAN Filter Set

// 수신 인터럽트 라인 선택 : NVIC에 켜진 라인(IT0/IT1)으로 RX FIFO 인터럽트를 보냄
//  - HAL 기본값은 라인0. CubeMX에서 IT1만 켠 채널(CAN2, CAN3)은 라인0으로 보내면 인터럽트가 안 들어옴
static void FDCAN_RxIT_Line_Config(FDCAN_HandleTypeDef *hfdcan, uint32_t it_group)
{
	IRQn_Type it0_irq = FDCAN1_IT0_IRQn;
	if(hfdcan->Instance == FDCAN2)		{ it0_irq = FDCAN2_IT0_IRQn; }
	else if(hfdcan->Instance == FDCAN3)	{ it0_irq = FDCAN3_IT0_IRQn; }

	uint32_t it_line = (NVIC_GetEnableIRQ(it0_irq) != 0U) ? FDCAN_INTERRUPT_LINE0 : FDCAN_INTERRUPT_LINE1;
	if(HAL_FDCAN_ConfigInterruptLines(hfdcan, it_group, it_line) != HAL_OK)
	{
		Error_Handler();
	}
}

void FDCAN_Filter_FIFO0_Init(FDCAN_HandleTypeDef *hfdcan, FDCAN_FilterTypeDef *sFtCfg, uint32_t ft_idx, uint32_t ft_ty, uint32_t ft1, uint32_t ft2)
{
	//Can_filter
	sFtCfg->IdType = FDCAN_STANDARD_ID;
	sFtCfg->FilterIndex = ft_idx;
	sFtCfg->FilterType = ft_ty;
	sFtCfg->FilterConfig = FDCAN_FILTER_TO_RXFIFO0;
	sFtCfg->FilterID1 = ft1;
	sFtCfg->FilterID2 = ft2;

	//Can_Start
	if(HAL_FDCAN_ConfigFilter(hfdcan, sFtCfg) != HAL_OK)
	{
		Error_Handler();
	}

	if(HAL_FDCAN_ConfigGlobalFilter(hfdcan, FDCAN_REJECT, FDCAN_REJECT, FDCAN_FILTER_REMOTE, FDCAN_FILTER_REMOTE) != HAL_OK)
	{
		Error_Handler();
	}

	FDCAN_RxIT_Line_Config(hfdcan, FDCAN_IT_GROUP_RX_FIFO0);

	if(HAL_FDCAN_ActivateNotification(hfdcan, FDCAN_IT_RX_FIFO0_NEW_MESSAGE|FDCAN_IT_RX_FIFO0_FULL|FDCAN_IT_RX_FIFO0_MESSAGE_LOST, 0) != HAL_OK)
	{
		Error_Handler();
	}

	if(HAL_FDCAN_Start(hfdcan) != HAL_OK)
	{
		Error_Handler();
	}
}
// 확장 ID(29-bit) 필터 추가 : FDCAN_Filter_FIFOx_Init(Start) 보다 먼저 호출
//  - 필터 수는 MX_FDCANx_Init 의 ExtFiltersNbr 이내 (ft_idx 0 부터)
void FDCAN_Filter_EXT_FIFO0_Add(FDCAN_HandleTypeDef *hfdcan, FDCAN_FilterTypeDef *sFtCfg, uint32_t ft_idx, uint32_t ft_ty, uint32_t ft1, uint32_t ft2)
{
	sFtCfg->IdType = FDCAN_EXTENDED_ID;
	sFtCfg->FilterIndex = ft_idx;
	sFtCfg->FilterType = ft_ty;
	sFtCfg->FilterConfig = FDCAN_FILTER_TO_RXFIFO0;
	sFtCfg->FilterID1 = ft1;
	sFtCfg->FilterID2 = ft2;

	if(HAL_FDCAN_ConfigFilter(hfdcan, sFtCfg) != HAL_OK)
	{
		Error_Handler();
	}
}
void FDCAN_Filter_FIFO1_Init(FDCAN_HandleTypeDef *hfdcan, FDCAN_FilterTypeDef *sFtCfg, uint32_t ft_idx, uint32_t ft_ty, uint32_t ft1, uint32_t ft2)
{
	//Can_filter
	sFtCfg->IdType = FDCAN_STANDARD_ID;
	sFtCfg->FilterIndex = ft_idx;
	sFtCfg->FilterType = ft_ty;
	sFtCfg->FilterConfig = FDCAN_FILTER_TO_RXFIFO1;
	sFtCfg->FilterID1 = ft1;
	sFtCfg->FilterID2 = ft2;

	//Can_Start
	if(HAL_FDCAN_ConfigFilter(hfdcan, sFtCfg) != HAL_OK)
	{
		Error_Handler();
	}

	if(HAL_FDCAN_ConfigGlobalFilter(hfdcan, FDCAN_REJECT, FDCAN_REJECT, FDCAN_FILTER_REMOTE, FDCAN_FILTER_REMOTE) != HAL_OK)
	{
		Error_Handler();
	}

	FDCAN_RxIT_Line_Config(hfdcan, FDCAN_IT_GROUP_RX_FIFO1);

	if(HAL_FDCAN_ActivateNotification(hfdcan, FDCAN_IT_RX_FIFO1_NEW_MESSAGE|FDCAN_IT_RX_FIFO1_FULL|FDCAN_IT_RX_FIFO1_MESSAGE_LOST, 0) != HAL_OK)
	{
		Error_Handler();
	}

	if(HAL_FDCAN_Start(hfdcan) != HAL_OK)
	{
		Error_Handler();
	}
}


////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// CAN Tx Header Set

void FDCAN1_Classic_Header_Init()
{
	Can_Tx_Header_can1.IdType = FDCAN_STANDARD_ID;
	Can_Tx_Header_can1.TxFrameType = FDCAN_DATA_FRAME;
	Can_Tx_Header_can1.FDFormat =FDCAN_CLASSIC_CAN;
}
void FDCAN2_Classic_Header_Init()
{
	Can_Tx_Header_can2.IdType = FDCAN_STANDARD_ID;
	Can_Tx_Header_can2.TxFrameType = FDCAN_DATA_FRAME;
	Can_Tx_Header_can2.FDFormat =FDCAN_CLASSIC_CAN;
}
void FDCAN3_Classic_Header_Init()
{
	Can_Tx_Header_can3.IdType = FDCAN_STANDARD_ID;
	Can_Tx_Header_can3.TxFrameType = FDCAN_DATA_FRAME;
	Can_Tx_Header_can3.FDFormat =FDCAN_CLASSIC_CAN;
}

void FDCAN1_FD_Header_Init()
{
	Can_Tx_Header_can1.IdType = FDCAN_STANDARD_ID;
	Can_Tx_Header_can1.TxFrameType = FDCAN_DATA_FRAME;
	Can_Tx_Header_can1.FDFormat =FDCAN_FD_CAN;
	Can_Tx_Header_can1.BitRateSwitch = FDCAN_BRS_OFF;
	Can_Tx_Header_can1.TxEventFifoControl = FDCAN_STORE_TX_EVENTS;
	Can_Tx_Header_can1.ErrorStateIndicator = FDCAN_ESI_ACTIVE;
}
void FDCAN2_FD_Header_Init()
{
	Can_Tx_Header_can2.IdType = FDCAN_STANDARD_ID;
	Can_Tx_Header_can2.TxFrameType = FDCAN_DATA_FRAME;
	Can_Tx_Header_can2.FDFormat =FDCAN_FD_CAN;
	Can_Tx_Header_can2.BitRateSwitch = FDCAN_BRS_OFF;
	Can_Tx_Header_can2.TxEventFifoControl = FDCAN_STORE_TX_EVENTS;
	Can_Tx_Header_can2.ErrorStateIndicator = FDCAN_ESI_ACTIVE;
}
void FDCAN3_FD_Header_Init()
{
	Can_Tx_Header_can3.IdType = FDCAN_STANDARD_ID;
	Can_Tx_Header_can3.TxFrameType = FDCAN_DATA_FRAME;
	Can_Tx_Header_can3.FDFormat =FDCAN_FD_CAN;
	Can_Tx_Header_can3.BitRateSwitch = FDCAN_BRS_OFF;
	Can_Tx_Header_can3.TxEventFifoControl = FDCAN_STORE_TX_EVENTS;
	Can_Tx_Header_can3.ErrorStateIndicator = FDCAN_ESI_ACTIVE;
}

void FDCAN1_FD_BRS_Header_Init()
{
	Can_Tx_Header_can1.IdType = FDCAN_STANDARD_ID;
	Can_Tx_Header_can1.TxFrameType = FDCAN_DATA_FRAME;
	Can_Tx_Header_can1.FDFormat =FDCAN_FD_CAN;
	Can_Tx_Header_can1.BitRateSwitch = FDCAN_BRS_ON;
	Can_Tx_Header_can1.TxEventFifoControl = FDCAN_STORE_TX_EVENTS;
	Can_Tx_Header_can1.ErrorStateIndicator = FDCAN_ESI_ACTIVE;
}
void FDCAN2_FD_BRS_Header_Init()
{
	Can_Tx_Header_can2.IdType = FDCAN_STANDARD_ID;
	Can_Tx_Header_can2.TxFrameType = FDCAN_DATA_FRAME;
	Can_Tx_Header_can2.FDFormat =FDCAN_FD_CAN;
	Can_Tx_Header_can2.BitRateSwitch = FDCAN_BRS_ON;
	Can_Tx_Header_can2.TxEventFifoControl = FDCAN_STORE_TX_EVENTS;
	Can_Tx_Header_can2.ErrorStateIndicator = FDCAN_ESI_ACTIVE;
}
void FDCAN3_FD_BRS_Header_Init()
{
	Can_Tx_Header_can3.IdType = FDCAN_STANDARD_ID;
	Can_Tx_Header_can3.TxFrameType = FDCAN_DATA_FRAME;
	Can_Tx_Header_can3.FDFormat =FDCAN_FD_CAN;
	Can_Tx_Header_can3.BitRateSwitch = FDCAN_BRS_ON;
	Can_Tx_Header_can3.TxEventFifoControl = FDCAN_STORE_TX_EVENTS;
	Can_Tx_Header_can3.ErrorStateIndicator = FDCAN_ESI_ACTIVE;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// CAN
uint8_t _txcan1_err_count = 0;
uint8_t _txcan2_err_count = 0;
uint8_t _txcan3_err_count = 0;
uint8_t TXCAN1(uint32_t ID, uint32_t size, uint8_t *send)
{
	if (CAN_Recovery_CanTransmit(&hfdcan1) == 0U) { return false; }
	HAL_StatusTypeDef result;
	/* Function Description : Tx CAN Data (CAN1) */
	//FDCAN1_Classic_Header_Init();
	Can_Tx_Header_can1.Identifier = ID;
	Can_Tx_Header_can1.DataLength = size;
	result = HAL_FDCAN_AddMessageToTxFifoQ(&hfdcan1, &Can_Tx_Header_can1, send);
	if(result != HAL_OK)
	{
		CanErrorCheck(&hfdcan1, &_txcan1_err_count);
	}
	return (result == HAL_OK ? true : false);
}
// CAN1 확장 ID(29-bit) 송신 : J1939 모니터링 (헤더 복사본 사용 -> TXCAN1 표준 ID 헤더는 그대로)
uint8_t TXCAN1_EXT(uint32_t ID, uint32_t size, uint8_t *send)
{
	if (CAN_Recovery_CanTransmit(&hfdcan1) == 0U) { return false; }
	HAL_StatusTypeDef result;
	FDCAN_TxHeaderTypeDef head = Can_Tx_Header_can1;
	head.IdType = FDCAN_EXTENDED_ID;
	head.Identifier = ID & 0x1FFFFFFFUL;
	head.DataLength = size;
	result = HAL_FDCAN_AddMessageToTxFifoQ(&hfdcan1, &head, send);
	if(result != HAL_OK)
	{
		CanErrorCheck(&hfdcan1, &_txcan1_err_count);
	}
	return (result == HAL_OK ? true : false);
}
uint8_t TXCAN2(uint32_t ID, uint32_t size, uint8_t *send)
{
	if (CAN_Recovery_CanTransmit(&hfdcan2) == 0U) { return false; }
	HAL_StatusTypeDef result;
	/* Function Description : Tx CAN Data (CAN2) */
	//FDCAN2_Classic_Header_Init();
	Can_Tx_Header_can2.Identifier = ID;
	Can_Tx_Header_can2.DataLength = size;
	result = HAL_FDCAN_AddMessageToTxFifoQ(&hfdcan2, &Can_Tx_Header_can2, send);
	if(result != HAL_OK)
	{
		CanErrorCheck(&hfdcan2, &_txcan2_err_count);
	}
	return (result == HAL_OK ? true : false);
}
uint8_t TXCAN3(uint32_t ID, uint32_t size, uint8_t *send)
{
	if (CAN_Recovery_CanTransmit(&hfdcan3) == 0U) { return false; }
	HAL_StatusTypeDef result;
	/* Function Description : Tx CAN Data (CAN3) */
	//FDCAN3_Classic_Header_Init();
	Can_Tx_Header_can3.Identifier = ID;
	Can_Tx_Header_can3.DataLength = size;
	result = HAL_FDCAN_AddMessageToTxFifoQ(&hfdcan3, &Can_Tx_Header_can3, send);
	if(result != HAL_OK)
	{
		CanErrorCheck(&hfdcan3, &_txcan3_err_count);
	}
	return (result == HAL_OK ? true : false);
}

void RXCAN1(FDCAN_RxHeaderTypeDef *head, uint8_t *receive)
{	/* Function Description : Rx CAN Data (CAN1) : 모니터링 / 유저 명령 */
	// 유저 명령 J1939 (확장 ID, SA 0x81)
	RXCAN_MOBILUS_CMD(head, receive);

	// 배터리 BMS SPP121 (표준 ID 0x501~0x519)
	RXCAN_BAT_SPP121(head, receive);
}
void RXCAN2(FDCAN_RxHeaderTypeDef *head, uint8_t *receive)
{	/* Function Description : Rx CAN Data (CAN2) : 전륜 */
	// 조향 모터 CANopen (Node 1, 2)
	RXCAN_CANOPEN_STR_FL(head, receive);
	RXCAN_CANOPEN_STR_FR(head, receive);
	// 구동 모터 CANopen (Node 5, 6)
	RXCAN_CANOPEN_DRV_FL(head, receive);
	RXCAN_CANOPEN_DRV_FR(head, receive);
	// 배터리 : CAN1 (RXCAN1, 0x501~0x504 가 CANopen RPDO4 기본 COB-ID 와 같아 이동)

	RXCAN_W7_EPB_FRONT(head, receive);

	// [USER_CMD 데모] 시험 명령 0x010 조향 / 0x011 구동 : 테스트 베드 CAN2 (검증 후 삭제)
	RXCAN_USER_CMD(head, receive);
}
void RXCAN3(FDCAN_RxHeaderTypeDef *head, uint8_t *receive)
{	/* Function Description : Rx CAN Data (CAN3) : 후륜 */
	// 조향 모터 CANopen (Node 3, 4)
	RXCAN_CANOPEN_STR_RL(head, receive);
	RXCAN_CANOPEN_STR_RR(head, receive);
	// 구동 모터 CANopen (Node 7, 8)
	RXCAN_CANOPEN_DRV_RL(head, receive);
	RXCAN_CANOPEN_DRV_RR(head, receive);

	RXCAN_W7_EPB_REAR(head, receive);
}


/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

void HAL_FDCAN_RxFifo0Callback(FDCAN_HandleTypeDef *hfdcan, uint32_t RxFifo0ITs)
{
	uint32_t cnt;

    if (RxFifo0ITs & FDCAN_IT_RX_FIFO0_NEW_MESSAGE)
	{
		if(hfdcan->Instance == FDCAN1)
		{
			// FIFO 에 쌓인 것 모두 읽음 (인터럽트 1회에 1건만 읽으면 남은 건이 다음 수신까지 밀림)
			for(cnt = 0U; (cnt < CAN_RX_FIFO_READ_MAX) && (HAL_FDCAN_GetRxFifoFillLevel(hfdcan, FDCAN_RX_FIFO0) > 0U); cnt++)
			{
				if(HAL_FDCAN_GetRxMessage(hfdcan, FDCAN_RX_FIFO0, &Can_Rx_Header_can1, rxdata1) != HAL_OK)	{break;}
				RXCAN1(&Can_Rx_Header_can1, rxdata1);
			}
		}
	
		/*************************************/
		/* CAN2 Rx Interrupt  [ Shift-CAN ]  */
		/*************************************/
		if(hfdcan->Instance == FDCAN2)
		{
			// FIFO 에 쌓인 것 모두 읽음 (인터럽트 1회에 1건만 읽으면 남은 건이 다음 수신까지 밀림)
			for(cnt = 0U; (cnt < CAN_RX_FIFO_READ_MAX) && (HAL_FDCAN_GetRxFifoFillLevel(hfdcan, FDCAN_RX_FIFO0) > 0U); cnt++)
			{
				if(HAL_FDCAN_GetRxMessage(hfdcan, FDCAN_RX_FIFO0, &Can_Rx_Header_can2, rxdata2) != HAL_OK)	{break;}
				RXCAN2(&Can_Rx_Header_can2, rxdata2);
			}
		}
	
		/*************************************/
		/* CAN3 Rx Interrupt  [ Motor-CAN ]  */
		/*************************************/
		if(hfdcan->Instance == FDCAN3)
		{
			// FIFO 에 쌓인 것 모두 읽음 (인터럽트 1회에 1건만 읽으면 남은 건이 다음 수신까지 밀림)
			for(cnt = 0U; (cnt < CAN_RX_FIFO_READ_MAX) && (HAL_FDCAN_GetRxFifoFillLevel(hfdcan, FDCAN_RX_FIFO0) > 0U); cnt++)
			{
				if(HAL_FDCAN_GetRxMessage(hfdcan, FDCAN_RX_FIFO0, &Can_Rx_Header_can3, rxdata3) != HAL_OK)	{break;}
				RXCAN3(&Can_Rx_Header_can3, rxdata3);
			}
		}
	}
}
void HAL_FDCAN_RxFifo1Callback(FDCAN_HandleTypeDef *hfdcan, uint32_t RxFifo1ITs)
{
	uint32_t cnt;

    if (RxFifo1ITs & FDCAN_IT_RX_FIFO1_NEW_MESSAGE)
	{
		/*************************************/
		/* CAN1 Rx Interrupt  [ AD-CAN ]     */
		/*************************************/
		if(hfdcan->Instance == FDCAN1)
		{
			// FIFO 에 쌓인 것 모두 읽음 (인터럽트 1회에 1건만 읽으면 남은 건이 다음 수신까지 밀림)
			for(cnt = 0U; (cnt < CAN_RX_FIFO_READ_MAX) && (HAL_FDCAN_GetRxFifoFillLevel(hfdcan, FDCAN_RX_FIFO1) > 0U); cnt++)
			{
				if(HAL_FDCAN_GetRxMessage(hfdcan, FDCAN_RX_FIFO1, &Can_Rx_Header_can1, rxdata1) != HAL_OK)	{break;}
				RXCAN1(&Can_Rx_Header_can1, rxdata1);
			}
		}
		/*************************************/
		/* CAN2 Rx Interrupt  [ Shift-CAN ]  */
		/*************************************/
		if(hfdcan->Instance == FDCAN2)
		{
			// FIFO 에 쌓인 것 모두 읽음 (인터럽트 1회에 1건만 읽으면 남은 건이 다음 수신까지 밀림)
			for(cnt = 0U; (cnt < CAN_RX_FIFO_READ_MAX) && (HAL_FDCAN_GetRxFifoFillLevel(hfdcan, FDCAN_RX_FIFO1) > 0U); cnt++)
			{
				if(HAL_FDCAN_GetRxMessage(hfdcan, FDCAN_RX_FIFO1, &Can_Rx_Header_can2, rxdata2) != HAL_OK)	{break;}
				RXCAN2(&Can_Rx_Header_can2, rxdata2);
			}
		}
	
		/*************************************/
		/* CAN3 Rx Interrupt  [ Motor-CAN ]  */
		/*************************************/
		if(hfdcan->Instance == FDCAN3)
		{
			// FIFO 에 쌓인 것 모두 읽음 (인터럽트 1회에 1건만 읽으면 남은 건이 다음 수신까지 밀림)
			for(cnt = 0U; (cnt < CAN_RX_FIFO_READ_MAX) && (HAL_FDCAN_GetRxFifoFillLevel(hfdcan, FDCAN_RX_FIFO1) > 0U); cnt++)
			{
				if(HAL_FDCAN_GetRxMessage(hfdcan, FDCAN_RX_FIFO1, &Can_Rx_Header_can3, rxdata3) != HAL_OK)	{break;}
				RXCAN3(&Can_Rx_Header_can3, rxdata3);
			}
		}
	}
}



void CanErrorCheck(FDCAN_HandleTypeDef *hfdcan, uint8_t *error_count)
{
	(void)error_count;
	CAN_Recovery_OnTxError(hfdcan);
}

