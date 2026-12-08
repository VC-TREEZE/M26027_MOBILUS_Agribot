#ifndef __COMM_SERIAL_H_
#define __COMM_SERIAL_H_

#include "common_ot_util.h"


#define TASK_ENABLE_UART1		ENABLE			// USART1 : RS232 (MAX232), 115200bps
#define UART1_Tx_PORT			GPIOA
#define UART1_Tx_PIN			GPIO_PIN_9
#define UART1_Rx_PORT			GPIOA
#define UART1_Rx_PIN			GPIO_PIN_10

#define TASK_ENABLE_UART2		ENABLE
#define UART2_Tx_PORT			GPIOD
#define UART2_Tx_PIN			GPIO_PIN_5
#define UART2_Rx_PORT			GPIOD
#define UART2_Rx_PIN			GPIO_PIN_6

#define TASK_ENABLE_UART3		DISABLE			//
#define UART3_Tx_PORT			0x00
#define UART3_Tx_PIN			0x00
#define UART3_Rx_PORT			0x00
#define UART3_Rx_PIN			0x00

#define TASK_ENABLE_UART4		DISABLE
#define UART4_Tx_PORT			0x00
#define UART4_Tx_PIN			0x00
#define UART4_Rx_PORT			0x00
#define UART4_Rx_PIN			0x00

#define TASK_ENABLE_UART5		DISABLE
#define UART5_Tx_PORT			0x00
#define UART5_Tx_PIN			0x00
#define UART5_Rx_PORT			0x00
#define UART5_Rx_PIN			0x00

#define TASK_ENABLE_UART6		DISABLE
#define UART6_Tx_PORT			0x00
#define UART6_Tx_PIN			0x00
#define UART6_Rx_PORT			0x00
#define UART6_Rx_PIN			0x00

#define TASK_ENABLE_LPUART1		ENABLE			// LPUART1 : CRSF 수신기 (ER8GV), 420000bps
#define LPUART1_Tx_PORT			GPIOC
#define LPUART1_Tx_PIN			GPIO_PIN_1
#define LPUART1_Rx_PORT			GPIOC
#define LPUART1_Rx_PIN			GPIO_PIN_0


#define ISP_UART_CH		huart1
#define UART_RCV_TYPE	OT_UART_TYPE_DMA




#define OT_UART_TYPE_NONE	0
#define OT_UART_TYPE_INT	1
#define OT_UART_TYPE_DMA	2

extern UART_HandleTypeDef *g_uart1 ;
extern UART_HandleTypeDef *g_uart2 ;
extern UART_HandleTypeDef *g_uart3 ;
extern UART_HandleTypeDef *g_uart4 ;
extern UART_HandleTypeDef *g_uart5 ;
extern UART_HandleTypeDef *g_uart6 ;
extern UART_HandleTypeDef *g_lpuart1 ;

#define OT_UART1_ID		0
#define OT_UART2_ID		1
#define OT_UART3_ID		2
#define OT_UART4_ID		3
#define OT_UART5_ID		4
#define OT_UART6_ID		5
#define OT_LPUART1_ID	6		// 채널 번호 = 배열 인덱스 (0 부터)

#define OT_UART_USED_MAX_NUM		7

// UART_RCV_TYPE == DMA 일 때 채널별 수신 방식
// OT_UART_MODE_BYTE : DMA 1byte 수신, 1byte 마다 HAL_UART_RxCpltCallback
// OT_UART_MODE_IDLE : DMA 원형버퍼 + IDLE, HAL_UARTEx_RxEventCallback 에서 모아서 처리 (고속 통신용)
//                     (DMA RX Mode 는 Circular 로 설정 해야 함)
#define OT_UART_MODE_BYTE			0
#define OT_UART_MODE_IDLE			1

#define UART1_RX_MODE				OT_UART_MODE_BYTE
#define UART2_RX_MODE				OT_UART_MODE_BYTE
#define UART3_RX_MODE				OT_UART_MODE_BYTE
#define UART4_RX_MODE				OT_UART_MODE_BYTE
#define UART5_RX_MODE				OT_UART_MODE_BYTE
#define UART6_RX_MODE				OT_UART_MODE_BYTE
#define LPUART1_RX_MODE				OT_UART_MODE_IDLE	// CRSF 420000bps

#define UART_IDLE_RX_DMA_SIZE		256U

extern uint8_t _received_data[OT_UART_USED_MAX_NUM][5];

void put_binary( uint16_t len, uint8_t *ptr);
void put_char(uint8_t data);
void put_hexa(uint8_t data);


void set_uart_printf(UART_HandleTypeDef * p_uart);
void printf_test(uint8_t b_loop);
void set_uart_target(int UART_ID, UART_HandleTypeDef * p_uart);
void change_uart_target(int UART_ID);

void OT_UART_IRQHandler(UART_HandleTypeDef *huart);

void uart_rx_proc(uint8_t uart_id, uint8_t data);		// 채널별 프로토콜 파서 연결
void uart_rx_reset(uint8_t uart_id);					// UART 수신 재시작 시 파서 초기화
void service_uart_rx_watchdog(void);					// 메인 루프 : 무수신 시 수신 DMA 재시작
#define UART_RX_WATCHDOG_MS			(1000U)			// 이 시간 동안 정상 프레임 없으면 수신 DMA 재시작

#define _UART_GET_DATA_MAX_LENGTH		0x1000

#pragma pack(1)
typedef struct tag_st_uart_get_data
{
	uint8_t data[_UART_GET_DATA_MAX_LENGTH+1];
	uint32_t count;
	uint8_t is_busy;
}st_uart_get_data, *pst_uart_get_data;

#pragma pack(8)

#if(TASK_ENABLE_UART1 == ENABLE)
extern UART_HandleTypeDef huart1;
extern volatile st_uart_get_data g_uart1_get_data;
#endif

#if(TASK_ENABLE_UART2 == ENABLE)
extern UART_HandleTypeDef huart2;
extern volatile st_uart_get_data g_uart2_get_data;
#endif

#if(TASK_ENABLE_UART3 == ENABLE)
extern UART_HandleTypeDef huart3;
extern volatile st_uart_get_data g_uart3_get_data;
#endif

#if(TASK_ENABLE_UART4 == ENABLE)
extern UART_HandleTypeDef huart4;
extern volatile st_uart_get_data g_uart4_get_data;
#endif

#if(TASK_ENABLE_UART5 == ENABLE)
extern UART_HandleTypeDef huart5;
extern volatile st_uart_get_data g_uart5_get_data;
#endif

#if(TASK_ENABLE_UART6 == ENABLE)
extern UART_HandleTypeDef huart6;
extern volatile st_uart_get_data g_uart6_get_data;
#endif

#if(TASK_ENABLE_LPUART1 == ENABLE)
extern UART_HandleTypeDef hlpuart1;
extern volatile st_uart_get_data g_lpuart1_get_data;
#endif


#include "tz_serial_IMU/tz_serial_IMU.h"
#include "tz_serial_CRSF/tz_serial_CRSF.h"


#endif // __COMM_SERIAL_H_
