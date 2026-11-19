#include "proc_parsing.h"



void Porsing_Data_Initialize(void)
{
	Initialize_W7_EPB_FRONT();
	Initialize_W7_EPB_REAR();

	Initialize_CANOPEN_STR_FL();
	Initialize_CANOPEN_STR_FR();
	Initialize_CANOPEN_STR_RL();
	Initialize_CANOPEN_STR_RR();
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

	
// 	// Uart - PC(Tera_Term)
// 	if(true != Data_Parsing_Uart_Keyboard())
// 	{
// 		//Data Parsing Error//
// 	}
}
