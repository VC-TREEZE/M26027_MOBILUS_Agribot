
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#include "tz_serial.h"




UART_HandleTypeDef *g_current_uart = 0x00;
UART_HandleTypeDef *g_uart1 = 0x00;
UART_HandleTypeDef *g_uart2 = 0x00;
UART_HandleTypeDef *g_uart3 = 0x00;
UART_HandleTypeDef *g_uart4 = 0x00;
UART_HandleTypeDef *g_uart5 = 0x00;
UART_HandleTypeDef *g_uart6 = 0x00;
UART_HandleTypeDef *g_lpuart1 = 0x00;


#if(TASK_ENABLE_UART1 == ENABLE)
volatile st_uart_get_data g_uart1_get_data;
#endif

#if(TASK_ENABLE_UART2 == ENABLE)
volatile st_uart_get_data g_uart2_get_data;
#endif

#if(TASK_ENABLE_UART3 == ENABLE)
volatile st_uart_get_data g_uart3_get_data;
#endif

#if(TASK_ENABLE_UART4 == ENABLE)
volatile st_uart_get_data g_uart4_get_data;
#endif

#if(TASK_ENABLE_UART5 == ENABLE)
volatile st_uart_get_data g_uart5_get_data;
#endif

#if(TASK_ENABLE_UART6 == ENABLE)
volatile st_uart_get_data g_uart6_get_data;
#endif

#if(TASK_ENABLE_LPUART1 == ENABLE)
volatile st_uart_get_data g_lpuart1_get_data;
#endif



void set_uart_printf(UART_HandleTypeDef * p_uart)
{
	g_current_uart = p_uart;
}

uint8_t _received_data[OT_UART_USED_MAX_NUM][5];

// 채널별 프로토콜 파서 연결 (수신 방식 BYTE/IDLE 과 무관하게 1byte 씩 전달)
void uart_rx_proc(uint8_t uart_id, uint8_t data)
{
	switch(uart_id)
	{
	case OT_UART1_ID:		// RS232 (MAX232) : 프로토콜 미정
		//IMU_WT61C_Received_data(data);
		break;
	case OT_LPUART1_ID:	// CRSF 수신기
		CRSF_Received_data(data);
		break;
	default:
		break;
	}
}

void uart_rx_reset(uint8_t uart_id)
{
	switch(uart_id)
	{
	case OT_LPUART1_ID:
		CRSF_Reset_Receiver();
		break;
	default:
		break;
	}
}

#if(UART_RCV_TYPE == OT_UART_TYPE_DMA)
static uint8_t _uart_rx_idle_buf[OT_UART_USED_MAX_NUM][UART_IDLE_RX_DMA_SIZE];
static uint16_t _uart_rx_idle_pos[OT_UART_USED_MAX_NUM];
volatile uint32_t g_uart_error_count[OT_UART_USED_MAX_NUM];
volatile uint32_t g_uart_last_error[OT_UART_USED_MAX_NUM];
volatile uint32_t g_uart_restart_fail_count[OT_UART_USED_MAX_NUM];

static UART_HandleTypeDef *get_uart_handle(uint8_t uart_id)
{
	switch(uart_id)
	{
	case OT_UART1_ID: return g_uart1;
	case OT_UART2_ID: return g_uart2;
	case OT_UART3_ID: return g_uart3;
	case OT_UART4_ID: return g_uart4;
	case OT_UART5_ID: return g_uart5;
	case OT_UART6_ID: return g_uart6;
	case OT_LPUART1_ID: return g_lpuart1;
	default: break;
	}
	return 0x00;
}

static uint8_t get_uart_rx_mode(uint8_t uart_id)
{
	switch(uart_id)
	{
	case OT_UART1_ID: return UART1_RX_MODE;
	case OT_UART2_ID: return UART2_RX_MODE;
	case OT_UART3_ID: return UART3_RX_MODE;
	case OT_UART4_ID: return UART4_RX_MODE;
	case OT_UART5_ID: return UART5_RX_MODE;
	case OT_UART6_ID: return UART6_RX_MODE;
	case OT_LPUART1_ID: return LPUART1_RX_MODE;
	default: break;
	}
	return OT_UART_MODE_BYTE;
}

static int8_t find_uart_id(UART_HandleTypeDef *huart)
{
	uint8_t uart_id;
	UART_HandleTypeDef *p_uart;

	for(uart_id = 0; uart_id < OT_UART_USED_MAX_NUM; uart_id++)
	{
		p_uart = get_uart_handle(uart_id);
		if((p_uart != 0x00) && (p_uart->Instance == huart->Instance))
		{
			return (int8_t)uart_id;
		}
	}
	return -1;
}

static void push_get_data(uint8_t uart_id, uint8_t data)
{
	volatile st_uart_get_data *p_get = 0x00;

	switch(uart_id)
	{
#if(TASK_ENABLE_UART1 == ENABLE)
	case OT_UART1_ID: p_get = &g_uart1_get_data; break;
#endif
#if(TASK_ENABLE_UART2 == ENABLE)
	case OT_UART2_ID: p_get = &g_uart2_get_data; break;
#endif
#if(TASK_ENABLE_UART3 == ENABLE)
	case OT_UART3_ID: p_get = &g_uart3_get_data; break;
#endif
#if(TASK_ENABLE_UART4 == ENABLE)
	case OT_UART4_ID: p_get = &g_uart4_get_data; break;
#endif
#if(TASK_ENABLE_UART5 == ENABLE)
	case OT_UART5_ID: p_get = &g_uart5_get_data; break;
#endif
#if(TASK_ENABLE_UART6 == ENABLE)
	case OT_UART6_ID: p_get = &g_uart6_get_data; break;
#endif
#if(TASK_ENABLE_LPUART1 == ENABLE)
	case OT_LPUART1_ID: p_get = &g_lpuart1_get_data; break;
#endif
	default: break;
	}

	if(p_get == 0x00) { return; }
	if(p_get->count+1>=_UART_GET_DATA_MAX_LENGTH) {p_get->count = 0;}
	p_get->data[p_get->count++] = data;
}

static HAL_StatusTypeDef start_uart_rx_dma(uint8_t uart_id)
{
	UART_HandleTypeDef *huart = get_uart_handle(uart_id);

	if(huart == 0x00) { return HAL_ERROR; }

	if(OT_UART_MODE_IDLE == get_uart_rx_mode(uart_id))
	{
		_uart_rx_idle_pos[uart_id] = 0;
		return HAL_UARTEx_ReceiveToIdle_DMA(huart, _uart_rx_idle_buf[uart_id], UART_IDLE_RX_DMA_SIZE);
	}
	return HAL_UART_Receive_DMA(huart, &_received_data[uart_id][0], 1);
}

// 무수신 감시 : 정상 프레임 카운트가 UART_RX_WATCHDOG_MS 동안 늘지 않으면 수신 DMA 재시작
//  (HAL 상태는 BUSY_RX 인데 오류 콜백 없이 수신이 멈춘 경우 복구, 송신기 꺼짐 시에는 주기적으로 재시작만 반복)
volatile uint32_t g_uart_watchdog_count[OT_UART_USED_MAX_NUM];
static uint32_t _uart_rx_watch_tick[OT_UART_USED_MAX_NUM];
static uint32_t _uart_rx_watch_alive[OT_UART_USED_MAX_NUM];

// UART 오류 / 무수신 / 수신 시작 시 해당 채널의 DMA 수신을 중단 -> 플러시 -> 재시작
static void restart_uart_rx_dma(uint8_t uart_id)
{
	UART_HandleTypeDef *huart = get_uart_handle(uart_id);
	uint32_t primask;

	if(huart == 0x00) { return; }

	primask = __get_PRIMASK();
	__disable_irq();
	(void)HAL_UART_AbortReceive(huart);
	__HAL_UART_SEND_REQ(huart, UART_RXDATA_FLUSH_REQUEST);
	__HAL_UART_CLEAR_FLAG(huart, UART_CLEAR_PEF | UART_CLEAR_FEF | UART_CLEAR_NEF | UART_CLEAR_OREF | UART_CLEAR_IDLEF);
	uart_rx_reset(uart_id);
	if(start_uart_rx_dma(uart_id) != HAL_OK)
	{
		g_uart_restart_fail_count[uart_id]++;
	}
	_uart_rx_watch_tick[uart_id] = HAL_GetTick();
	__set_PRIMASK(primask);
}

static void uart_rx_watch(uint8_t uart_id, uint32_t alive, uint32_t now)
{
	if(get_uart_handle(uart_id) == 0x00) { return; }

	if(alive != _uart_rx_watch_alive[uart_id])
	{
		_uart_rx_watch_alive[uart_id] = alive;
		_uart_rx_watch_tick[uart_id] = now;
		return;
	}
	if(CAL_DIFF_TIMER_TICK(_uart_rx_watch_tick[uart_id], now) >= UART_RX_WATCHDOG_MS)
	{
		g_uart_watchdog_count[uart_id]++;
		restart_uart_rx_dma(uart_id);
	}
}
#endif

// 메인 루프에서 호출 : 채널별 무수신 감시 (감시할 채널과 정상 프레임 카운트를 여기에 등록)
void service_uart_rx_watchdog(void)
{
#if(UART_RCV_TYPE == OT_UART_TYPE_DMA)
	uint32_t now = HAL_GetTick();

#if(TASK_ENABLE_LPUART1 == ENABLE)
	uart_rx_watch(OT_LPUART1_ID, CRSF_RCV_DATA.SYS_ALIVE_CNT, now);		// CRSF : 유효 RC 프레임 수
#endif
#endif
}
void set_uart_target(int UART_ID, UART_HandleTypeDef * p_uart)
{
	switch(UART_ID)
	{
#if(TASK_ENABLE_UART1 == ENABLE)
	case OT_UART1_ID:
		g_uart1 = p_uart;
#if(UART_RCV_TYPE == OT_UART_TYPE_INT)
		__HAL_UART_ENABLE_IT(g_uart1, UART_IT_RXNE);
#elif(UART_RCV_TYPE == OT_UART_TYPE_DMA)
		restart_uart_rx_dma(OT_UART1_ID);		// 부팅 중 쌓인 데이터 · 오류 플래그 비우고 시작
#endif
		break;
#endif

#if(TASK_ENABLE_UART2 == ENABLE)
	case OT_UART2_ID:
		g_uart2 = p_uart;
#if(UART_RCV_TYPE == OT_UART_TYPE_INT)
		__HAL_UART_ENABLE_IT(g_uart2, UART_IT_RXNE);
#elif(UART_RCV_TYPE == OT_UART_TYPE_DMA)
		restart_uart_rx_dma(OT_UART2_ID);		// 부팅 중 쌓인 데이터 · 오류 플래그 비우고 시작
#endif
		break;
#endif

#if(TASK_ENABLE_UART3 == ENABLE)
	case OT_UART3_ID:
		g_uart3 = p_uart;
#if(UART_RCV_TYPE == OT_UART_TYPE_INT)
		__HAL_UART_ENABLE_IT(g_uart3, UART_IT_RXNE);
#elif(UART_RCV_TYPE == OT_UART_TYPE_DMA)
		restart_uart_rx_dma(OT_UART3_ID);		// 부팅 중 쌓인 데이터 · 오류 플래그 비우고 시작
#endif
		break;
#endif

#if(TASK_ENABLE_UART4 == ENABLE)
	case OT_UART4_ID:
		g_uart4 = p_uart;
#if(UART_RCV_TYPE == OT_UART_TYPE_INT)
		__HAL_UART_ENABLE_IT(g_uart4, UART_IT_RXNE);
#elif(UART_RCV_TYPE == OT_UART_TYPE_DMA)
		restart_uart_rx_dma(OT_UART4_ID);		// 부팅 중 쌓인 데이터 · 오류 플래그 비우고 시작
#endif
		break;
#endif

#if(TASK_ENABLE_UART5 == ENABLE)
	case OT_UART5_ID:
		g_uart5 = p_uart;
#if(UART_RCV_TYPE == OT_UART_TYPE_INT)
		__HAL_UART_ENABLE_IT(g_uart5, UART_IT_RXNE);
#elif(UART_RCV_TYPE == OT_UART_TYPE_DMA)
		restart_uart_rx_dma(OT_UART5_ID);		// 부팅 중 쌓인 데이터 · 오류 플래그 비우고 시작
#endif
		break;
#endif

#if(TASK_ENABLE_UART6 == ENABLE)
	case OT_UART6_ID:
		g_uart6 = p_uart;
#if(UART_RCV_TYPE == OT_UART_TYPE_INT)
		__HAL_UART_ENABLE_IT(g_uart6, UART_IT_RXNE);
#elif(UART_RCV_TYPE == OT_UART_TYPE_DMA)
		restart_uart_rx_dma(OT_UART6_ID);		// 부팅 중 쌓인 데이터 · 오류 플래그 비우고 시작
#endif
		break;
#endif

#if(TASK_ENABLE_LPUART1 == ENABLE)
	case OT_LPUART1_ID:
		g_lpuart1 = p_uart;
#if(UART_RCV_TYPE == OT_UART_TYPE_INT)
		__HAL_UART_ENABLE_IT(g_lpuart1, UART_IT_RXNE);
#elif(UART_RCV_TYPE == OT_UART_TYPE_DMA)
		restart_uart_rx_dma(OT_LPUART1_ID);		// 부팅 중 쌓인 데이터 · 오류 플래그 비우고 시작
#endif
		break;
#endif
	}
}

void change_uart_target(int UART_ID)
{
	switch(UART_ID)
	{
	case OT_UART1_ID:
		g_current_uart = g_uart1;
		break;
	case OT_UART2_ID:
		g_current_uart = g_uart2;
		break;
	case OT_UART3_ID:
		g_current_uart = g_uart3;
		break;
	case OT_UART4_ID:
		g_current_uart = g_uart4;
		break;
	case OT_UART5_ID:
		g_current_uart = g_uart5;
		break;
	case OT_UART6_ID:
		g_current_uart = g_uart6;
		break;
	case OT_LPUART1_ID:
		g_current_uart = g_lpuart1;
		break;
	}
}

int _write (int fd, char *ptr, int len)
{
	/*
		linker flag에 다음을 추가 해야함. : -u _printf_float
	 */
	if(0x00 == g_current_uart )
	{
		return 0;
	}
	else
	{
		HAL_UART_Transmit(g_current_uart, (uint8_t*) ptr, len, 0xFFFF);
		//Log_data_record(ptr, len);
	}


return len;
}


void put_binary( uint16_t len, uint8_t *ptr)
{
	/*
		linker flag에 다음을 추가 해야함. : -u _printf_float
	 */
	if(0x00 == g_current_uart )
	{
		return ;
	}
	HAL_UART_Transmit(g_current_uart, ptr, len, 0xFFFF);

}
void put_char(uint8_t data)
{
	if(0x00 == g_current_uart )
	{
		return ;
	}
	HAL_UART_Transmit(g_current_uart, &data, 1, 0xFFFF);
}
void put_hexa(uint8_t data)
{
    const char * hex = "0123456789ABCDEF";
    char pivot;
	if(0x00 == g_current_uart )
	{
		return ;
	}
	pivot = hex[(data>>4)&0xF];
	HAL_UART_Transmit(g_current_uart, (uint8_t*) &pivot , 1, 0xFFFF);
	pivot = hex[(data)&0xF];
	HAL_UART_Transmit(g_current_uart, (uint8_t*) &pivot, 1, 0xFFFF);
}




void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    //__disable_irq();
#if(TASK_ENABLE_UART1 == ENABLE)
	if (huart->Instance == g_uart1->Instance)
	{
		if(g_uart1_get_data.count+1>=_UART_GET_DATA_MAX_LENGTH) {g_uart1_get_data.count = 0;}
		g_uart1_get_data.data[g_uart1_get_data.count++] = _received_data[OT_UART1_ID][0];

		//IMU_WT61C_Received_data(_received_data[OT_UART1_ID][0]);		// 예제용 (미사용)
		uart_rx_proc(OT_UART1_ID, _received_data[OT_UART1_ID][0]);
		return;
	}
#endif

#if(TASK_ENABLE_UART2 == ENABLE)
	if (huart->Instance == g_uart2->Instance)
	{
		if(g_uart2_get_data.count+1>=_UART_GET_DATA_MAX_LENGTH) {g_uart2_get_data.count = 0;}
		g_uart2_get_data.data[g_uart2_get_data.count++] = _received_data[OT_UART2_ID][0];

		return;
	}
#endif


#if(TASK_ENABLE_UART3 == ENABLE)
	if (huart->Instance == g_uart3->Instance)
	{
		if(g_uart3_get_data.count+1>=_UART_GET_DATA_MAX_LENGTH) {g_uart3_get_data.count = 0;}
		g_uart3_get_data.data[g_uart3_get_data.count++] = _received_data[OT_UART3_ID][0];

		return;
	}
#endif


#if(TASK_ENABLE_UART4 == ENABLE)
	if (huart->Instance == g_uart4->Instance)
	{
		if(g_uart4_get_data.count+1>=_UART_GET_DATA_MAX_LENGTH) {g_uart4_get_data.count = 0;}
		g_uart4_get_data.data[g_uart4_get_data.count++] = _received_data[OT_UART4_ID][0];

		return;
	}
#endif

#if(TASK_ENABLE_UART5 == ENABLE)
	if (huart->Instance == g_uart5->Instance)
	{
		if(g_uart5_get_data.count+1>=_UART_GET_DATA_MAX_LENGTH) {g_uart5_get_data.count = 0;}
		g_uart5_get_data.data[g_uart5_get_data.count++] = _received_data[OT_UART5_ID][0];

		return;
	}
#endif

#if(TASK_ENABLE_UART6 == ENABLE)
	if (huart->Instance == g_uart6->Instance)
	{
		if(g_uart6_get_data.count+1>=_UART_GET_DATA_MAX_LENGTH) {g_uart6_get_data.count = 0;}
		g_uart6_get_data.data[g_uart6_get_data.count++] = _received_data[OT_UART6_ID][0];

		return;
	}
#endif

#if(TASK_ENABLE_LPUART1 == ENABLE)
	if (huart->Instance == g_lpuart1->Instance)
	{
		if(g_lpuart1_get_data.count+1>=_UART_GET_DATA_MAX_LENGTH) {g_lpuart1_get_data.count = 0;}
		g_lpuart1_get_data.data[g_lpuart1_get_data.count++] = _received_data[OT_LPUART1_ID][0];
		uart_rx_proc(OT_LPUART1_ID, _received_data[OT_LPUART1_ID][0]);
		return;
	}
#endif

	//__enable_irq();
}


#if(UART_RCV_TYPE == OT_UART_TYPE_DMA)
// DMA 수신 오류(Overrun, Framing 등) 시 중단된 수신을 재시작 (활성화된 모든 채널)
void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
{
	int8_t uart_id = find_uart_id(huart);

	if(uart_id >= 0)
	{
		g_uart_error_count[uart_id]++;
		g_uart_last_error[uart_id] = huart->ErrorCode;
		restart_uart_rx_dma((uint8_t)uart_id);
	}
}

// RX_MODE 가 IDLE 인 채널 : IDLE / Half / Full 이벤트에서 원형버퍼의 새 데이터를 1byte 씩 처리
void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *huart, uint16_t Size)
{
	int8_t uart_id = find_uart_id(huart);
	uint16_t write_pos;
	uint8_t data;

	(void)Size;

	if((uart_id < 0) || (OT_UART_MODE_IDLE != get_uart_rx_mode((uint8_t)uart_id)))
	{
		return;
	}

	// IDLE 직후 지연된 HT/TC 이벤트가 올 수 있으므로 콜백 인자 대신 DMA 현재 위치를 사용
	write_pos = (UART_IDLE_RX_DMA_SIZE - __HAL_DMA_GET_COUNTER(huart->hdmarx)) % UART_IDLE_RX_DMA_SIZE;
	while(_uart_rx_idle_pos[uart_id] != write_pos)
	{
		data = _uart_rx_idle_buf[uart_id][_uart_rx_idle_pos[uart_id]];
		_uart_rx_idle_pos[uart_id] = (_uart_rx_idle_pos[uart_id] + 1) % UART_IDLE_RX_DMA_SIZE;

		push_get_data((uint8_t)uart_id, data);
		uart_rx_proc((uint8_t)uart_id, data);
	}
}
#endif

void HAL_UART_TxCpltCallback(UART_HandleTypeDef *huart)
{
/*
	Interrupt : Enable
	DMA_Rx,Tx : Enable
	if(g_uart1_get_data.is_busy == false)
	{
		g_uart1_get_data.is_busy = true;
		HAL_UART_Transmit_DMA(&huart1, _dash_board_data_w, _dash_board_data_sz);
	}
	else
	{
		return false;
	}
*/
#if(TASK_ENABLE_UART1 == ENABLE)
	if (huart->Instance == g_uart1->Instance)
	{
		g_uart1_get_data.is_busy = false;
		return;
	}
#endif

#if(TASK_ENABLE_UART2 == ENABLE)
	if (huart->Instance == g_uart2->Instance)
	{
		g_uart2_get_data.is_busy = false;
		return;
	}
#endif


#if(TASK_ENABLE_UART3 == ENABLE)
	if (huart->Instance == g_uart3->Instance)
	{
		g_uart3_get_data.is_busy = false;
		return;
	}
#endif


#if(TASK_ENABLE_UART4 == ENABLE)
	if (huart->Instance == g_uart4->Instance)
	{
		g_uart4_get_data.is_busy = false;
		return;
	}
#endif

#if(TASK_ENABLE_UART5 == ENABLE)
	if (huart->Instance == g_uart5->Instance)
	{
		g_uart5_get_data.is_busy = false;
		return;
	}
#endif

#if(TASK_ENABLE_UART6 == ENABLE)
	if (huart->Instance == g_uart6->Instance)
	{
		g_uart6_get_data.is_busy = false;
		return;
	}
#endif

#if(TASK_ENABLE_LPUART1 == ENABLE)
	if (huart->Instance == g_lpuart1->Instance)
	{
		g_lpuart1_get_data.is_busy = false;
		return;
	}
#endif
	
}

void OT_UART_IRQHandler(UART_HandleTypeDef *huart)
{
	uint32_t tmp_flag = 0, tmp_it_source = 0;
	uint8_t pivot;

	/* 수신 이벤트 조사 */
	tmp_flag = __HAL_UART_GET_FLAG(huart, UART_FLAG_RXNE);
	tmp_it_source = __HAL_UART_GET_IT_SOURCE(huart, UART_IT_RXNE);

	/* UART in mode Receiver ---------------------------------------------------*/
	if ((tmp_flag != RESET) && (tmp_it_source != RESET))
	{
		pivot = (uint8_t)(huart->Instance->RDR & (uint8_t)0x00FF);

#if(TASK_ENABLE_UART1 == ENABLE)
		if(huart->Instance == g_uart1->Instance)
		{
			if(g_uart1_get_data.count+1>=_UART_GET_DATA_MAX_LENGTH) {g_uart1_get_data.count = 0;}
			g_uart1_get_data.data[g_uart1_get_data.count++] = pivot;
		}
#endif
#if(TASK_ENABLE_UART2 == ENABLE)
		if(huart->Instance == g_uart2->Instance)
		{
			if(g_uart2_get_data.count+1>=_UART_GET_DATA_MAX_LENGTH) {g_uart2_get_data.count = 0;}
			g_uart2_get_data.data[g_uart2_get_data.count++] = pivot;
		}
#endif
#if(TASK_ENABLE_UART3 == ENABLE)
		if(huart->Instance == g_uart3->Instance)
		{
			if(g_uart3_get_data.count+1>=_UART_GET_DATA_MAX_LENGTH) {g_uart3_get_data.count = 0;}
			g_uart3_get_data.data[g_uart3_get_data.count++] = pivot;
		}
#endif
#if(TASK_ENABLE_UART4 == ENABLE)
		if(huart->Instance == g_uart4->Instance)
		{
			if(g_uart4_get_data.count+1>=_UART_GET_DATA_MAX_LENGTH) {g_uart4_get_data.count = 0;}
			g_uart4_get_data.data[g_uart4_get_data.count++] = pivot;
		}
#endif
#if(TASK_ENABLE_UART5 == ENABLE)
		if(huart->Instance == g_uart5->Instance)
		{
			if(g_uart5_get_data.count+1>=_UART_GET_DATA_MAX_LENGTH) {g_uart5_get_data.count = 0;}
			g_uart5_get_data.data[g_uart5_get_data.count++] = pivot;
		}
#endif
#if(TASK_ENABLE_UART6 == ENABLE)
		if(huart->Instance == g_uart6->Instance)
		{
			if(g_uart6_get_data.count+1>=_UART_GET_DATA_MAX_LENGTH) {g_uart6_get_data.count = 0;}
			g_uart6_get_data.data[g_uart6_get_data.count++] = pivot;
		}
#endif
#if(TASK_ENABLE_LPUART1 == ENABLE)
		if(huart->Instance == g_lpuart1->Instance)
		{
			if(g_lpuart1_get_data.count+1>=_UART_GET_DATA_MAX_LENGTH) {g_lpuart1_get_data.count = 0;}
			g_lpuart1_get_data.data[g_lpuart1_get_data.count++] = pivot;
		}
#endif
	}
	__HAL_UART_CLEAR_PEFLAG(huart);
}




