#include "proc_notify_RMT_CRSF.h"

#if(TASK_ENABLE_LPUART1 != ENABLE)
#error "RMT_CRSF notify : LPUART1 (TASK_ENABLE_LPUART1) 필요"
#endif

/*
 * RMT_CRSF : 텔레메트리 송신 (LPUART1 TX DMA)
 *  참고 : M26016_01_HL_Mando_ECM_ECU_CTRL 3_notify/ioniq5_sbw (UART DMA 송신, is_busy)
 *  STEP0 : 송신 (0x7F AGRIBOT) -> RMT_CRSF_TX_INTERVAL_MS 대기
 *  STEP1 : 대기 끝 -> STEP0
 */


st_timer _timer_notify_RMT_CRSF;
void Set_Wait_Time_Notify_RMT_CRSF(uint32_t delay)
{
	_timer_notify_RMT_CRSF.delay_ms = delay;
	_timer_notify_RMT_CRSF.start_tick = HAL_GetTick();
}
uint8_t Check_Wait_Time_Notify_RMT_CRSF(void)
{
	uint32_t get_tick = HAL_GetTick();
	uint32_t diff_time = CAL_DIFF_TIMER_TICK(_timer_notify_RMT_CRSF.start_tick, get_tick);

	if(diff_time < _timer_notify_RMT_CRSF.delay_ms)
	{
		return TIMER_WAIT;
	}
	return TIMER_END;
}


un_CRSF_UART_PK _tx_buf_RMT_CRSF;				// DMA 송신 버퍼 (송신 완료 전에는 다시 만들지 않음)
uint8_t _tx_seq_RMT_CRSF = 0;					// AGRIBOT 순번 (송신 시작마다 +1, Lua 에서 누락 확인)

// 진단 카운터
uint32_t _tx_ok_cnt_RMT_CRSF = 0;				// 송신 시작
uint32_t _tx_fail_cnt_RMT_CRSF = 0;			// 송신 실패 (이전 송신 미완료 / DMA 시작 실패)


uint8_t _STEP_NOTIFY_RMT_CRSF = 0;

void Initialize_Notify_RMT_CRSF(void)
{
	memset(&CRSF_SND_DATA, 0, sizeof(CRSF_SND_DATA));
	CRSF_SND_DATA.GPS.ALTITUDE = 1000U;			// 초기값 0 m (O -1000), 표준 타입 사용 시
	memset(&_tx_buf_RMT_CRSF, 0, sizeof(_tx_buf_RMT_CRSF));
	_tx_seq_RMT_CRSF = 0;

	_STEP_NOTIFY_RMT_CRSF = STEP0;
	_timer_notify_RMT_CRSF.start_tick = 0;
	_timer_notify_RMT_CRSF.delay_ms = 0;
}


// 0x7F AGRIBOT 송신 값 채움 (MOBILUS_MON_SEND -> CRSF_SND_DATA.AGRIBOT)
//  J1939 모니터링 송신 버퍼를 바이트 그대로 복사 : 값 채우기는 3_notify/MOBILUS_MON 에서 (CAN 과 같은 값)
void RMT_CRSF_Send_AGRIBOT_Generate(void)
{
	pst_CRSF_SND_AGRIBOT agri = &CRSF_SND_DATA.AGRIBOT;

	agri->FORMAT = CRSF_AGRIBOT_FORMAT;
	agri->SEQ = _tx_seq_RMT_CRSF;
	memcpy(agri->VCU_SYS_ST, MOBILUS_MON_SEND.VCU_SYS_ST_0x0CFF3080.b8, 8);
	memcpy(agri->VCU_BULK_DRV_ST, MOBILUS_MON_SEND.VCU_BULK_DRV_ST_0x0CFF3580.b8, 8);
	memcpy(agri->VCU_BULK_STR_ST, MOBILUS_MON_SEND.VCU_BULK_STR_ST_0x0CFF3680.b8, 8);
	memcpy(agri->VCU_DRV_MOT_ST, MOBILUS_MON_SEND.VCU_DRV_MOT_ST_0x18FF3A80.b8, 8);
	memcpy(agri->VCU_DRV_MOT_ST3, MOBILUS_MON_SEND.VCU_DRV_MOT_ST3_0x18FF3C80.b8, 8);
	memcpy(agri->VCU_STEER_MOT_ST, MOBILUS_MON_SEND.VCU_STEER_MOT_ST_0x18FF4080.b8, 8);
	memcpy(agri->VCU_BAT_ST, MOBILUS_MON_SEND.VCU_BAT_ST_0x18FF4580.b8, 8);
	memset(agri->RESERVED, CRSF_AGRIBOT_RESERVED_FILL, sizeof(agri->RESERVED));
}


// 0x7F AGRIBOT 송신 (LPUART1 TX DMA, 완료는 HAL_UART_TxCpltCallback 에서 g_lpuart1_get_data.is_busy = false)
uint8_t Proc_Notify_Data_RMT_CRSF_AGRIBOT(void)
{
	uint8_t tx_size = 0;

	// 이전 송신이 RMT_CRSF_TX_INTERVAL_MS 동안 끝나지 않음 (64byte = 약 1.5ms) -> 송신만 중단 (CRSF 수신 DMA 유지), 다음 주기에 송신
	if(g_lpuart1_get_data.is_busy != false)
	{
		(void)HAL_UART_AbortTransmit(&hlpuart1);
		g_lpuart1_get_data.is_busy = false;
		_tx_fail_cnt_RMT_CRSF++;
		return false;
	}

	RMT_CRSF_Send_AGRIBOT_Generate();
	tx_size = CRSF_Generate_Packet(CRSF_UART_TYPE_AGRIBOT, &CRSF_SND_DATA, &_tx_buf_RMT_CRSF);
	if(tx_size == 0U)	{return false;}

	g_lpuart1_get_data.is_busy = true;
	if(HAL_UART_Transmit_DMA(&hlpuart1, _tx_buf_RMT_CRSF.b8, tx_size) != HAL_OK)
	{
		g_lpuart1_get_data.is_busy = false;
		_tx_fail_cnt_RMT_CRSF++;
		return false;
	}

	_tx_ok_cnt_RMT_CRSF++;
	_tx_seq_RMT_CRSF++;
	return true;
}


uint8_t Notify_Data_RMT_CRSF(void)
{
	uint8_t comm_result = true;

	switch(_STEP_NOTIFY_RMT_CRSF)
	{
		case STEP0:
			{
				//Tiemer Waite//
				if(TIMER_END != Check_Wait_Time_Notify_RMT_CRSF())	{	break;	}

				//Data Inform//
				comm_result = Proc_Notify_Data_RMT_CRSF_AGRIBOT();

				Set_Wait_Time_Notify_RMT_CRSF(RMT_CRSF_TX_INTERVAL_MS);
				_STEP_NOTIFY_RMT_CRSF++;
			}
			break;
		case STEP1:
			{
				//Tiemer Waite//
				if(TIMER_END != Check_Wait_Time_Notify_RMT_CRSF())	{	break;	}
				_STEP_NOTIFY_RMT_CRSF = STEP0;
			}
			break;
	}
	return comm_result;
}
