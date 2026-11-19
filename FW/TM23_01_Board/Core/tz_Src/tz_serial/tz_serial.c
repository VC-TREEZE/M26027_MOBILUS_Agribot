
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



void set_uart_printf(UART_HandleTypeDef * p_uart)
{
	g_current_uart = p_uart;
}

uint8_t _received_data[OT_UART_USED_MAX_NUM][5];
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
		HAL_UART_Receive_DMA(g_uart1, &_received_data[OT_UART1_ID][0] ,1);
#endif
		break;
#endif

#if(TASK_ENABLE_UART2 == ENABLE)
	case OT_UART2_ID:
		g_uart2 = p_uart;
#if(UART_RCV_TYPE == OT_UART_TYPE_INT)
		__HAL_UART_ENABLE_IT(g_uart2, UART_IT_RXNE);
#elif(UART_RCV_TYPE == OT_UART_TYPE_DMA)
		HAL_UART_Receive_DMA(g_uart2, &_received_data[OT_UART2_ID][0] ,1);
#endif
		break;
#endif

#if(TASK_ENABLE_UART3 == ENABLE)
	case OT_UART3_ID:
		g_uart3 = p_uart;
#if(UART_RCV_TYPE == OT_UART_TYPE_INT)
		__HAL_UART_ENABLE_IT(g_uart3, UART_IT_RXNE);
#elif(UART_RCV_TYPE == OT_UART_TYPE_DMA)
		HAL_UART_Receive_DMA(g_uart3, &_received_data[OT_UART3_ID][0] ,1);
#endif
		break;
#endif

#if(TASK_ENABLE_UART4 == ENABLE)
	case OT_UART4_ID:
		g_uart4 = p_uart;
#if(UART_RCV_TYPE == OT_UART_TYPE_INT)
		__HAL_UART_ENABLE_IT(g_uart4, UART_IT_RXNE);
#elif(UART_RCV_TYPE == OT_UART_TYPE_DMA)
		HAL_UART_Receive_DMA(g_uart4, &_received_data[OT_UART4_ID][0] ,1);
#endif
		break;
#endif

#if(TASK_ENABLE_UART5 == ENABLE)
	case OT_UART5_ID:
		g_uart5 = p_uart;
#if(UART_RCV_TYPE == OT_UART_TYPE_INT)
		__HAL_UART_ENABLE_IT(g_uart5, UART_IT_RXNE);
#elif(UART_RCV_TYPE == OT_UART_TYPE_DMA)
		HAL_UART_Receive_DMA(g_uart5, &_received_data[OT_UART5_ID][0] ,1);
#endif
		break;
#endif

#if(TASK_ENABLE_UART6 == ENABLE)
	case OT_UART6_ID:
		g_uart6 = p_uart;
#if(UART_RCV_TYPE == OT_UART_TYPE_INT)
		__HAL_UART_ENABLE_IT(g_uart6, UART_IT_RXNE);
#elif(UART_RCV_TYPE == OT_UART_TYPE_DMA)
		HAL_UART_Receive_DMA(g_uart6, &_received_data[OT_UART6_ID][0] ,1);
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
	}
}

int _write (int fd, char *ptr, int len)
{
	/*
		linker flag�� ������ �߰� �ؾ���. : -u _printf_float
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
		linker flag�� ������ �߰� �ؾ���. : -u _printf_float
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

		IMU_WT61C_Received_data(_received_data[OT_UART1_ID][0]);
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

	//__enable_irq();
}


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
	
}

void OT_UART_IRQHandler(UART_HandleTypeDef *huart)
{
	uint32_t tmp_flag = 0, tmp_it_source = 0;
	uint8_t pivot;

	/* ?��?�� ?��벤트 조사 */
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
	}
	__HAL_UART_CLEAR_PEFLAG(huart);
}




