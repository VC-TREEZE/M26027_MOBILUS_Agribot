#include "proc_active.h"



void Active_Data_Initialize(void)
{
	Initialize_Active_CANOPEN_STR();
	Initialize_Active_CANOPEN_DRV();
	Initialize_STR_SYNC();
}


void Active_Processor(void)
{
	Processor_ERR_CODE();
	Processor_ERR_FAIL_SAFE();

	Processor_Ctrl_Mode();
	/* Use the latest parsed inverter data before the monitoring CAN is sent. */
	Processor_Sys_Control();

	// 조향 동기화 · 아커만 (Ctrl_Steer_STR_SYNC 입력 -> 전송 주기마다 바퀴별 조향 API) : 조향 채널 처리 전에
	Processor_STR_SYNC();

	// 조향 모터 CANopen (CAN2 FL/FR, CAN3 RL/RR)
	Processor_Active_CANOPEN_STR();

	// 구동 모터 CANopen (CAN2 FL/FR, CAN3 RL/RR, Node 5~8) : 주행 제어기 -> 채널 처리
	Processor_Active_CANOPEN_DRV();
}


















