#include "tz_can_BAT_SPP121.h"

volatile st_BAT_SPP121_RCV BAT_SPP121_RCV_DATA;
st_BAT_SPP121_RCV BAT_SPP121_PAR_DATA;

void RXCAN_BAT_SPP121(FDCAN_RxHeaderTypeDef *head, uint8_t *receive)
{
	// Assumes FDCAN routing has already selected Standard ID frames.
	switch(head->Identifier)
	{
		case 0x501:
			{
				fast_memory_copy(receive, BAT_SPP121_RCV_DATA.BMS_Info1_PackStatus_0x501.b8, sizeof(BAT_SPP121_RCV_DATA.BMS_Info1_PackStatus_0x501.CMD));
				BAT_SPP121_RCV_DATA.IS_RD_BMS_Info1_PackStatus_0x501 = true;
				BAT_SPP121_RCV_DATA.ALIVE_BMS_Info1_PackStatus_0x501++;
				BAT_SPP121_RCV_DATA.IS_READY = true;
				BAT_SPP121_RCV_DATA.SYS_ALIVE_CNT++;
			}
			break;

		case 0x502:
			{
				fast_memory_copy(receive, BAT_SPP121_RCV_DATA.BMS_Info2_PowerControl_0x502.b8, sizeof(BAT_SPP121_RCV_DATA.BMS_Info2_PowerControl_0x502.CMD));
				BAT_SPP121_RCV_DATA.IS_RD_BMS_Info2_PowerControl_0x502 = true;
				BAT_SPP121_RCV_DATA.ALIVE_BMS_Info2_PowerControl_0x502++;
				BAT_SPP121_RCV_DATA.IS_READY = true;
				BAT_SPP121_RCV_DATA.SYS_ALIVE_CNT++;
			}
			break;

		case 0x503:
			{
				fast_memory_copy(receive, BAT_SPP121_RCV_DATA.BMS_Info3_CellTempMinMax_0x503.b8, sizeof(BAT_SPP121_RCV_DATA.BMS_Info3_CellTempMinMax_0x503.CMD));
				BAT_SPP121_RCV_DATA.IS_RD_BMS_Info3_CellTempMinMax_0x503 = true;
				BAT_SPP121_RCV_DATA.ALIVE_BMS_Info3_CellTempMinMax_0x503++;
				BAT_SPP121_RCV_DATA.IS_READY = true;
				BAT_SPP121_RCV_DATA.SYS_ALIVE_CNT++;
			}
			break;

		case 0x504:
			{
				fast_memory_copy(receive, BAT_SPP121_RCV_DATA.BMS_Info4_FlagStatus_0x504.b8, sizeof(BAT_SPP121_RCV_DATA.BMS_Info4_FlagStatus_0x504.CMD));
				BAT_SPP121_RCV_DATA.IS_RD_BMS_Info4_FlagStatus_0x504 = true;
				BAT_SPP121_RCV_DATA.ALIVE_BMS_Info4_FlagStatus_0x504++;
				BAT_SPP121_RCV_DATA.IS_READY = true;
				BAT_SPP121_RCV_DATA.SYS_ALIVE_CNT++;
			}
			break;

		case 0x507:
			{
				fast_memory_copy(receive, BAT_SPP121_RCV_DATA.BMS_Info5_Capacity_0x507.b8, sizeof(BAT_SPP121_RCV_DATA.BMS_Info5_Capacity_0x507.CMD));
				BAT_SPP121_RCV_DATA.IS_RD_BMS_Info5_Capacity_0x507 = true;
				BAT_SPP121_RCV_DATA.ALIVE_BMS_Info5_Capacity_0x507++;
				BAT_SPP121_RCV_DATA.IS_READY = true;
				BAT_SPP121_RCV_DATA.SYS_ALIVE_CNT++;
			}
			break;

		case 0x511:
			{
				fast_memory_copy(receive, BAT_SPP121_RCV_DATA.BMS_Info6_CellVolt01_04_0x511.b8, sizeof(BAT_SPP121_RCV_DATA.BMS_Info6_CellVolt01_04_0x511.CMD));
				BAT_SPP121_RCV_DATA.IS_RD_BMS_Info6_CellVolt01_04_0x511 = true;
				BAT_SPP121_RCV_DATA.ALIVE_BMS_Info6_CellVolt01_04_0x511++;
				BAT_SPP121_RCV_DATA.IS_READY = true;
				BAT_SPP121_RCV_DATA.SYS_ALIVE_CNT++;
			}
			break;

		case 0x512:
			{
				fast_memory_copy(receive, BAT_SPP121_RCV_DATA.BMS_Info7_CellVolt05_08_0x512.b8, sizeof(BAT_SPP121_RCV_DATA.BMS_Info7_CellVolt05_08_0x512.CMD));
				BAT_SPP121_RCV_DATA.IS_RD_BMS_Info7_CellVolt05_08_0x512 = true;
				BAT_SPP121_RCV_DATA.ALIVE_BMS_Info7_CellVolt05_08_0x512++;
				BAT_SPP121_RCV_DATA.IS_READY = true;
				BAT_SPP121_RCV_DATA.SYS_ALIVE_CNT++;
			}
			break;

		case 0x513:
			{
				fast_memory_copy(receive, BAT_SPP121_RCV_DATA.BMS_Info8_CellVolt09_12_0x513.b8, sizeof(BAT_SPP121_RCV_DATA.BMS_Info8_CellVolt09_12_0x513.CMD));
				BAT_SPP121_RCV_DATA.IS_RD_BMS_Info8_CellVolt09_12_0x513 = true;
				BAT_SPP121_RCV_DATA.ALIVE_BMS_Info8_CellVolt09_12_0x513++;
				BAT_SPP121_RCV_DATA.IS_READY = true;
				BAT_SPP121_RCV_DATA.SYS_ALIVE_CNT++;
			}
			break;

		case 0x514:
			{
				fast_memory_copy(receive, BAT_SPP121_RCV_DATA.BMS_Info9_CellVolt13_14_0x514.b8, sizeof(BAT_SPP121_RCV_DATA.BMS_Info9_CellVolt13_14_0x514.CMD));
				BAT_SPP121_RCV_DATA.IS_RD_BMS_Info9_CellVolt13_14_0x514 = true;
				BAT_SPP121_RCV_DATA.ALIVE_BMS_Info9_CellVolt13_14_0x514++;
				BAT_SPP121_RCV_DATA.IS_READY = true;
				BAT_SPP121_RCV_DATA.SYS_ALIVE_CNT++;
			}
			break;

		case 0x517:
			{
				fast_memory_copy(receive, BAT_SPP121_RCV_DATA.BMS_Info10_Temp1_3_0x517.b8, sizeof(BAT_SPP121_RCV_DATA.BMS_Info10_Temp1_3_0x517.CMD));
				BAT_SPP121_RCV_DATA.IS_RD_BMS_Info10_Temp1_3_0x517 = true;
				BAT_SPP121_RCV_DATA.ALIVE_BMS_Info10_Temp1_3_0x517++;
				BAT_SPP121_RCV_DATA.IS_READY = true;
				BAT_SPP121_RCV_DATA.SYS_ALIVE_CNT++;
			}
			break;

		case 0x518:
			{
				fast_memory_copy(receive, BAT_SPP121_RCV_DATA.BMS_Info11_Temp4_6_0x518.b8, sizeof(BAT_SPP121_RCV_DATA.BMS_Info11_Temp4_6_0x518.CMD));
				BAT_SPP121_RCV_DATA.IS_RD_BMS_Info11_Temp4_6_0x518 = true;
				BAT_SPP121_RCV_DATA.ALIVE_BMS_Info11_Temp4_6_0x518++;
				BAT_SPP121_RCV_DATA.IS_READY = true;
				BAT_SPP121_RCV_DATA.SYS_ALIVE_CNT++;
			}
			break;

		case 0x519:
			{
				fast_memory_copy(receive, BAT_SPP121_RCV_DATA.BMS_Info12_Temp7_8_0x519.b8, sizeof(BAT_SPP121_RCV_DATA.BMS_Info12_Temp7_8_0x519.CMD));
				BAT_SPP121_RCV_DATA.IS_RD_BMS_Info12_Temp7_8_0x519 = true;
				BAT_SPP121_RCV_DATA.ALIVE_BMS_Info12_Temp7_8_0x519++;
				BAT_SPP121_RCV_DATA.IS_READY = true;
				BAT_SPP121_RCV_DATA.SYS_ALIVE_CNT++;
			}
			break;

		default:
			break;
	}
}
