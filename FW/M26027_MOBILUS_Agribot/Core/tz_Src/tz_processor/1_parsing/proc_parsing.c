#include "proc_parsing.h"



void Porsing_Data_Initialize(void)
{
	Initialize_W7_EPB_FRONT();
	Initialize_W7_EPB_REAR();

	Initialize_CANOPEN_STR_FL();
	Initialize_CANOPEN_STR_FR();
	Initialize_CANOPEN_STR_RL();
	Initialize_CANOPEN_STR_RR();

	Initialize_CANOPEN_DRV_FL();
	Initialize_CANOPEN_DRV_FR();
	Initialize_CANOPEN_DRV_RL();
	Initialize_CANOPEN_DRV_RR();

	Initialize_USER_CMD();						// [USER_CMD 데모] 검증 후 삭제

	Initialize_MOBILUS_CMD();

	Initialize_RMT_CRSF();

	Initialize_BAT_SPP121();
}


// Data Parsing & Command Set 	(데이터 파싱 & 명령어 설정)
void Parsing_Communication_Data(void)
{

	// W7_EPB (CAN2)
	if(true != Data_Parsing_W7_EPB_FRONT())
	{
		//Data Parsing Error//
	}
	// W7_EPB (CAN3)
	if(true != Data_Parsing_W7_EPB_REAR())
	{
		//Data Parsing Error//
	}

	// CANOPEN_STR - 조향 모터 (CAN1)
	if(true != Data_Parsing_CANOPEN_STR_FL())
	{
		//Data Parsing Error//
	}
	if(true != Data_Parsing_CANOPEN_STR_FR())
	{
		//Data Parsing Error//
	}
	if(true != Data_Parsing_CANOPEN_STR_RL())
	{
		//Data Parsing Error//
	}
	if(true != Data_Parsing_CANOPEN_STR_RR())
	{
		//Data Parsing Error//
	}

	// CANOPEN_DRV - 구동 모터 (CAN1, Node 5~8)
	if(true != Data_Parsing_CANOPEN_DRV_FL())
	{
		//Data Parsing Error//
	}
	if(true != Data_Parsing_CANOPEN_DRV_FR())
	{
		//Data Parsing Error//
	}
	if(true != Data_Parsing_CANOPEN_DRV_RL())
	{
		//Data Parsing Error//
	}
	if(true != Data_Parsing_CANOPEN_DRV_RR())
	{
		//Data Parsing Error//
	}

	// [USER_CMD 데모] 시험 명령 0x010 : 조향 FL 원점 / 조향 값, 0x011 : 구동 최대속도 / 속도 / 토크 (검증 후 삭제)
	if(true != Data_Parsing_USER_CMD())
	{
		//Data Parsing Error//
	}

	// MOBILUS_CMD - J1939 명령제어 -> VCU (CAN1)
	if(true != Data_Parsing_MOBILUS_CMD())
	{
		//Data Parsing Error//
	}

	// RMT_CRSF - 리모컨 (LPUART1, CRSF) : 500ms 무수신 시 끊김
	if(true != Data_Parsing_RMT_CRSF())
	{
		//Data Parsing Error//
	}

	// BAT_SPP121 - 배터리 BMS (CAN1) : 2000ms 무수신 시 끊김
	if(true != Data_Parsing_BAT_SPP121())
	{
		//Data Parsing Error//
	}

	
// 	// Uart - PC(Tera_Term)
// 	if(true != Data_Parsing_Uart_Keyboard())
// 	{
// 		//Data Parsing Error//
// 	}
}
