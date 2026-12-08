#include "proc_notify_MOBILUS_MON.h"

/*
 * MOBILUS_MON : VCU -> 모니터링 송신
 *  - 메시지마다 DBC 주기(GenMsgCycleTime)로 송신
 *  - 신호 값 채우기(proc_comm -> MOBILUS_MON_SEND)는 설계 확정 후 Update_Data_MOBILUS_MON() 에 작성
 */

typedef struct tag_st_notify_MOBILUS_MON_item
{
	uint32_t id;
	uint8_t *data;
	uint32_t cycle_ms;
}st_notify_MOBILUS_MON_item;

static const st_notify_MOBILUS_MON_item _tbl_notify_MOBILUS_MON[] =
{
	{MOBILUS_MON_ID_VCU_SYS_ST, MOBILUS_MON_SEND.VCU_SYS_ST_0x0CFF3080.b8, 20U},
	{MOBILUS_MON_ID_VCU_BULK_DRV_ST, MOBILUS_MON_SEND.VCU_BULK_DRV_ST_0x0CFF3580.b8, 20U},
	{MOBILUS_MON_ID_VCU_BULK_STR_ST, MOBILUS_MON_SEND.VCU_BULK_STR_ST_0x0CFF3680.b8, 20U},
	{MOBILUS_MON_ID_VCU_COMMUNICATION_ST, MOBILUS_MON_SEND.VCU_COMMUNICATION_ST_0x18FF3180.b8, 100U},
	{MOBILUS_MON_ID_VCU_DRV_MOT_ST, MOBILUS_MON_SEND.VCU_DRV_MOT_ST_0x18FF3A80.b8, 50U},
	{MOBILUS_MON_ID_VCU_DRV_MOT_ST2, MOBILUS_MON_SEND.VCU_DRV_MOT_ST2_0x18FF3B80.b8, 50U},
	{MOBILUS_MON_ID_VCU_DRV_MOT_ST3, MOBILUS_MON_SEND.VCU_DRV_MOT_ST3_0x18FF3C80.b8, 50U},
	{MOBILUS_MON_ID_VCU_DRV_MOT_ST4, MOBILUS_MON_SEND.VCU_DRV_MOT_ST4_0x18FF3D80.b8, 50U},
	{MOBILUS_MON_ID_VCU_STEER_MOT_ST, MOBILUS_MON_SEND.VCU_STEER_MOT_ST_0x18FF4080.b8, 50U},
	{MOBILUS_MON_ID_VCU_STEER_MOT_ST2, MOBILUS_MON_SEND.VCU_STEER_MOT_ST2_0x18FF4180.b8, 100U},
	{MOBILUS_MON_ID_VCU_BAT_ST, MOBILUS_MON_SEND.VCU_BAT_ST_0x18FF4580.b8, 100U},
};
#define NOTIFY_MOBILUS_MON_CNT		(sizeof(_tbl_notify_MOBILUS_MON) / sizeof(_tbl_notify_MOBILUS_MON[0]))

static uint32_t _tick_notify_MOBILUS_MON[NOTIFY_MOBILUS_MON_CNT];


void Initialize_Notify_MOBILUS_MON(void)
{
	memset(&MOBILUS_MON_SEND, 0, sizeof(MOBILUS_MON_SEND));
	memset(_tick_notify_MOBILUS_MON, 0, sizeof(_tick_notify_MOBILUS_MON));
}


// 송신 값 채움 (proc_comm -> MOBILUS_MON_SEND) - 설계 확정 후 작성
static void Update_Data_MOBILUS_MON(void)
{
	// IMU 사용 안함 : VCU_COMMUNICATION_ST 의 IMU_Comm_St 주석 처리 (Known_IMU 자리 유지), IMU_ST1~3 송신 안함
	// MOBILUS_MON_SEND.VCU_COMMUNICATION_ST.CMD.IMU_Comm_St = ...;
}


uint8_t Notify_Data_MOBILUS_MON(void)
{
	uint8_t comm_result = true;
	uint32_t get_tick = HAL_GetTick();

	Update_Data_MOBILUS_MON();

	for(uint32_t i = 0; i < NOTIFY_MOBILUS_MON_CNT; i++)
	{
		if(CAL_DIFF_TIMER_TICK(_tick_notify_MOBILUS_MON[i], get_tick) < _tbl_notify_MOBILUS_MON[i].cycle_ms)	{continue;}

		// Tx FIFO 3개 : 여유 없으면 다음 호출에서 재시도 (FIFO Full 실패 -> CAN 복구 동작 방지)
		if(HAL_FDCAN_GetTxFifoFreeLevel(&TXCAN_MOBILUS_MON_HANDLE) == 0U)
		{
			comm_result = false;
			break;
		}

		if(TXCAN_MOBILUS_MON(_tbl_notify_MOBILUS_MON[i].id, FDCAN_DLC_BYTES_8, _tbl_notify_MOBILUS_MON[i].data) != true)
		{
			comm_result = false;		// 송신 실패 : 다음 호출에서 재시도
			continue;
		}
		_tick_notify_MOBILUS_MON[i] = get_tick;
	}
	return comm_result;
}
