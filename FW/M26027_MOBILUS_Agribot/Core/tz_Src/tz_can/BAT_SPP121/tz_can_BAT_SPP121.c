#include "tz_can_BAT_SPP121.h"

// BAT_SPP121 : 배터리 BMS -> VCU 수신 (CAN1, Standard ID)

volatile st_BAT_SPP121_RCV BAT_SPP121_RCV_DATA;
st_BAT_SPP121_RCV BAT_SPP121_PARSING_DATA;


// 받은 DLC 길이만큼 복사, 나머지 0 (0x504 실제 DLC 7 대비)
#define RXCAN_BAT_SPP121_COPY(KEY)																	\
	fast_memory_set_zero((uint8_t *)BAT_SPP121_RCV_DATA.KEY.b8, sizeof(BAT_SPP121_RCV_DATA.KEY.b8));		\
	fast_memory_copy(receive, (uint8_t *)BAT_SPP121_RCV_DATA.KEY.b8, len);									\
	BAT_SPP121_RCV_DATA.IS_RD_##KEY = true;																\
	BAT_SPP121_RCV_DATA.ALIVE_##KEY++;


void RXCAN_BAT_SPP121(FDCAN_RxHeaderTypeDef *head, uint8_t *receive)
{
	/* Function Description : Rx CAN Data (CAN1, Standard ID) */
	if(head->IdType != FDCAN_STANDARD_ID)	{return;}

	uint32_t len = head->DataLength;
	if((len == FDCAN_DLC_BYTES_0) || (len > FDCAN_DLC_BYTES_8))	{return;}

	switch(head->Identifier)
	{
		case BAT_SPP121_ID_BMS_Info1_PackStatus:	{RXCAN_BAT_SPP121_COPY(BMS_Info1_PackStatus_0x501)}	break;
		case BAT_SPP121_ID_BMS_Info2_PowerControl:	{RXCAN_BAT_SPP121_COPY(BMS_Info2_PowerControl_0x502)}	break;
		case BAT_SPP121_ID_BMS_Info3_CellTempMinMax:	{RXCAN_BAT_SPP121_COPY(BMS_Info3_CellTempMinMax_0x503)}	break;
		case BAT_SPP121_ID_BMS_Info4_FlagStatus:	{RXCAN_BAT_SPP121_COPY(BMS_Info4_FlagStatus_0x504)}	break;
		case BAT_SPP121_ID_BMS_Info5_Capacity:	{RXCAN_BAT_SPP121_COPY(BMS_Info5_Capacity_0x507)}	break;
		case BAT_SPP121_ID_BMS_Info6_CellVolt01_04:	{RXCAN_BAT_SPP121_COPY(BMS_Info6_CellVolt01_04_0x511)}	break;
		case BAT_SPP121_ID_BMS_Info7_CellVolt05_08:	{RXCAN_BAT_SPP121_COPY(BMS_Info7_CellVolt05_08_0x512)}	break;
		case BAT_SPP121_ID_BMS_Info8_CellVolt09_12:	{RXCAN_BAT_SPP121_COPY(BMS_Info8_CellVolt09_12_0x513)}	break;
		case BAT_SPP121_ID_BMS_Info9_CellVolt13_14:	{RXCAN_BAT_SPP121_COPY(BMS_Info9_CellVolt13_14_0x514)}	break;
		case BAT_SPP121_ID_BMS_Info10_Temp1_3:	{RXCAN_BAT_SPP121_COPY(BMS_Info10_Temp1_3_0x517)}	break;
		case BAT_SPP121_ID_BMS_Info11_Temp4_6:	{RXCAN_BAT_SPP121_COPY(BMS_Info11_Temp4_6_0x518)}	break;
		case BAT_SPP121_ID_BMS_Info12_Temp7_8:	{RXCAN_BAT_SPP121_COPY(BMS_Info12_Temp7_8_0x519)}	break;
		default:	return;
	}

	BAT_SPP121_RCV_DATA.IS_READY = true;
	BAT_SPP121_RCV_DATA.live_count++;
}
