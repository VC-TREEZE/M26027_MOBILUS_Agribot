#include "proc_active.h"



void Active_Data_Initialize(void)
{
	Initialize_Active_CANOPEN_STR();
}


void Active_Processor(void)
{
	Processor_ERR_CODE();
	Processor_ERR_FAIL_SAFE();

	Processor_Ctrl_Mode();
	/* Use the latest parsed inverter data before the monitoring CAN is sent. */
	Processor_Sys_Control();

	// 조향 모터 CANopen (CAN1, FL/FR/RL/RR)
	Processor_Active_CANOPEN_STR();
}


















