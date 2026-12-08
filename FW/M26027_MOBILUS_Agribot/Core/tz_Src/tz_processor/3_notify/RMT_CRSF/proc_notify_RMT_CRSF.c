#include "proc_notify_RMT_CRSF.h"

#if(TASK_ENABLE_LPUART1 != ENABLE)
#error "RMT_CRSF notify : LPUART1 (TASK_ENABLE_LPUART1) 필요"
#endif

/*
 * RMT_CRSF : 텔레메트리 순환 송신 (LPUART1 TX DMA)
 *  참고 : M26016_01_HL_Mando_ECM_ECU_CTRL 3_notify/dash_board (UART DMA 송신, is_busy)
 *
 *  매 호출 흐름
 *   1) 송신 완료 대기 중 : is_busy 해제(TxCplt) -> 순번 +1, 다음 단계
 *                          RMT_CRSF_TX_DONE_TIMEOUT_MS 초과 -> 실패, 같은 단계 다시
 *   2) 마지막 송신 시작 후 RMT_CRSF_TX_INTERVAL_MS 경과 확인
 *   3) switch(단계) : 송신 값 채움 + CRSF_Generate_Packet 으로 송신 버퍼 생성
 *   4) DMA 시작 : 실패하면 같은 단계 (다음 호출에서 다시)
 */


static un_CRSF_UART_PK _rmt_crsf_tx_buf;		// DMA 송신 버퍼 (송신 완료 전에는 다시 만들지 않음)
static uint8_t _rmt_crsf_tx_size = 0;

static uint8_t _STEP_NOTIFY_RMT_CRSF = RMT_CRSF_TX_STEP_AGRIBOT;
static uint8_t _rmt_crsf_tx_wait_done = false;	// 1: DMA 송신 중 (완료 대기)
static uint32_t _rmt_crsf_tx_tick = 0;			// 마지막 송신 시작 시각 1ms
static uint8_t _rmt_crsf_tx_seq = 0;			// AGRIBOT 순번 (송신 완료마다 +1, Lua 에서 누락 확인)

// 진단 카운터
uint32_t g_rmt_crsf_tx_ok_cnt = 0;				// 송신 완료
uint32_t g_rmt_crsf_tx_start_fail_cnt = 0;		// DMA 시작 실패 (HAL_BUSY / HAL_ERROR)
uint32_t g_rmt_crsf_tx_done_fail_cnt = 0;		// 송신 완료 시간 초과


void Initialize_Notify_RMT_CRSF(void)
{
	memset(&CRSF_SND_DATA, 0, sizeof(CRSF_SND_DATA));
	CRSF_SND_DATA.GPS.ALTITUDE = 1000U;			// 초기값 0 m (O -1000), 표준 타입 사용 시
	memset(&_rmt_crsf_tx_buf, 0, sizeof(_rmt_crsf_tx_buf));
	_rmt_crsf_tx_size = 0;

	_STEP_NOTIFY_RMT_CRSF = RMT_CRSF_TX_STEP_AGRIBOT;
	_rmt_crsf_tx_wait_done = false;
	_rmt_crsf_tx_tick = HAL_GetTick();
	_rmt_crsf_tx_seq = 0;
}


// 0x7F AGRIBOT 송신 값 채움 (MOBILUS_MON_SEND -> CRSF_SND_DATA.AGRIBOT)
//  J1939 모니터링 송신 버퍼를 바이트 그대로 복사 : 값 채우기는 3_notify/MOBILUS_MON 에서 (CAN 과 같은 값)
//  같은 메인 루프에서 MOBILUS_MON 이 먼저 갱신하므로 복사 중 값이 바뀌지 않음
static void Update_Data_AGRIBOT_RMT_CRSF(void)
{
	pst_CRSF_SND_AGRIBOT agri = &CRSF_SND_DATA.AGRIBOT;

	agri->FORMAT = CRSF_AGRIBOT_FORMAT;
	agri->SEQ = _rmt_crsf_tx_seq;
	memcpy(agri->VCU_SYS_ST, MOBILUS_MON_SEND.VCU_SYS_ST_0x0CFF3080.b8, 8);
	memcpy(agri->VCU_BULK_DRV_ST, MOBILUS_MON_SEND.VCU_BULK_DRV_ST_0x0CFF3580.b8, 8);
	memcpy(agri->VCU_BULK_STR_ST, MOBILUS_MON_SEND.VCU_BULK_STR_ST_0x0CFF3680.b8, 8);
	memcpy(agri->VCU_DRV_MOT_ST, MOBILUS_MON_SEND.VCU_DRV_MOT_ST_0x18FF3A80.b8, 8);
	memcpy(agri->VCU_DRV_MOT_ST3, MOBILUS_MON_SEND.VCU_DRV_MOT_ST3_0x18FF3C80.b8, 8);
	memcpy(agri->VCU_STEER_MOT_ST, MOBILUS_MON_SEND.VCU_STEER_MOT_ST_0x18FF4080.b8, 8);
	memcpy(agri->VCU_BAT_ST, MOBILUS_MON_SEND.VCU_BAT_ST_0x18FF4580.b8, 8);
	memset(agri->RESERVED, CRSF_AGRIBOT_RESERVED_FILL, sizeof(agri->RESERVED));
}


// LPUART1 TX DMA 시작 (완료는 HAL_UART_TxCpltCallback 에서 g_lpuart1_get_data.is_busy = false)
static uint8_t Try_Transmit_RMT_CRSF(uint8_t *data, uint16_t size)
{
	if((g_lpuart1_get_data.is_busy != false) || (size == 0U))	{return false;}

	g_lpuart1_get_data.is_busy = true;
	if(HAL_UART_Transmit_DMA(&hlpuart1, data, size) != HAL_OK)
	{
		g_lpuart1_get_data.is_busy = false;
		return false;
	}
	return true;
}


// 송신 완료 확인 : true = 대기 끝 (완료 또는 실패), false = 아직 송신 중
static uint8_t Check_Transmit_Done_RMT_CRSF(uint32_t now)
{
	if(_rmt_crsf_tx_wait_done == false)	{return true;}

	// 송신 완료 -> 순번 +1, 다음 단계
	if(g_lpuart1_get_data.is_busy == false)
	{
		_rmt_crsf_tx_wait_done = false;
		g_rmt_crsf_tx_ok_cnt++;
		_rmt_crsf_tx_seq++;

		_STEP_NOTIFY_RMT_CRSF++;
		if(_STEP_NOTIFY_RMT_CRSF >= RMT_CRSF_TX_STEP_CNT)	{_STEP_NOTIFY_RMT_CRSF = RMT_CRSF_TX_STEP_AGRIBOT;}
		return true;
	}

	// 완료 안 됨 (DMA 오류로 TxCplt 미호출 등) -> 같은 단계 다시
	if(CAL_DIFF_TIMER_TICK(_rmt_crsf_tx_tick, now) > RMT_CRSF_TX_DONE_TIMEOUT_MS)
	{
		(void)HAL_UART_AbortTransmit(&hlpuart1);		// 송신만 중단 (CRSF 수신 DMA 유지)
		g_lpuart1_get_data.is_busy = false;
		_rmt_crsf_tx_wait_done = false;
		g_rmt_crsf_tx_done_fail_cnt++;
		return true;
	}
	return false;
}


uint8_t Notify_Data_RMT_CRSF(void)
{
	uint32_t now = HAL_GetTick();

	if(Check_Transmit_Done_RMT_CRSF(now) != true)	{return true;}		// 송신 중 : 버퍼 건드리지 않음

	if(CAL_DIFF_TIMER_TICK(_rmt_crsf_tx_tick, now) < RMT_CRSF_TX_INTERVAL_MS)	{return true;}

	switch(_STEP_NOTIFY_RMT_CRSF)
	{
		case RMT_CRSF_TX_STEP_AGRIBOT:
			{
				Update_Data_AGRIBOT_RMT_CRSF();
				_rmt_crsf_tx_size = CRSF_Generate_Packet(CRSF_UART_TYPE_AGRIBOT, &CRSF_SND_DATA, &_rmt_crsf_tx_buf);
			}
			break;
		default:
			{
				_STEP_NOTIFY_RMT_CRSF = RMT_CRSF_TX_STEP_AGRIBOT;
			}
			return false;
	}

	// DMA 시작 실패 : 단계 유지, 다음 호출에서 같은 단계 다시
	if(Try_Transmit_RMT_CRSF(_rmt_crsf_tx_buf.b8, _rmt_crsf_tx_size) != true)
	{
		g_rmt_crsf_tx_start_fail_cnt++;
		return false;
	}

	_rmt_crsf_tx_tick = now;
	_rmt_crsf_tx_wait_done = true;
	return true;
}
