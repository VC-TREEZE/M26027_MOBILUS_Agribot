/*
 *  tz_io_input.h
 *
 *  Created on: 2024. 11. 11.
 *      Author: PJJ
 */

#ifndef OT_GPIO_INPUT_H_
#define OT_GPIO_INPUT_H_

#include "tz_gpio_common.h"

#define IO_INPUT_MAX_CHATTERING    20  // x1 (ms)

#define IO_INPUT_INDEX_MAX_COUNT		28

#define _IO_INPUT_INDEX_0		0
#define _IO_INPUT_INDEX_1		1
#define _IO_INPUT_INDEX_2		2
#define _IO_INPUT_INDEX_3		3
#define _IO_INPUT_INDEX_4		4
#define _IO_INPUT_INDEX_5		5
#define _IO_INPUT_INDEX_6		6
#define _IO_INPUT_INDEX_7		7
#define _IO_INPUT_INDEX_8		8
#define _IO_INPUT_INDEX_9		9
#define _IO_INPUT_INDEX_10		10
#define _IO_INPUT_INDEX_11		11
#define _IO_INPUT_INDEX_12		12
#define _IO_INPUT_INDEX_13		13
#define _IO_INPUT_INDEX_14		14
#define _IO_INPUT_INDEX_15		15
#define _IO_INPUT_INDEX_16		16
#define _IO_INPUT_INDEX_17		17
#define _IO_INPUT_INDEX_18		18
#define _IO_INPUT_INDEX_19		19
#define _IO_INPUT_INDEX_20		20
#define _IO_INPUT_INDEX_21		21
#define _IO_INPUT_INDEX_22		22
#define _IO_INPUT_INDEX_23		23
#define _IO_INPUT_INDEX_24		24
#define _IO_INPUT_INDEX_25		25
#define _IO_INPUT_INDEX_26		26
#define _IO_INPUT_INDEX_27		27
#define _IO_INPUT_INDEX_28		28
#define _IO_INPUT_INDEX_29		29

#define	DI_SENS1_1					_IO_INPUT_INDEX_0
#define	DI_SENS1_2					_IO_INPUT_INDEX_1
#define	DI_SENS2_1					_IO_INPUT_INDEX_2
#define	DI_SENS2_2					_IO_INPUT_INDEX_3
#define	DI_SENS3_1					_IO_INPUT_INDEX_4
#define	DI_SENS3_2					_IO_INPUT_INDEX_5
#define	DI_SENS4_1					_IO_INPUT_INDEX_6
#define	DI_SENS4_2					_IO_INPUT_INDEX_7
#define	DI_PT_1						_IO_INPUT_INDEX_8
#define	DI_PT_2						_IO_INPUT_INDEX_9
#define	DI_PT_3						_IO_INPUT_INDEX_10
#define	DI_PT_4						_IO_INPUT_INDEX_11
#define	DI_PT_5						_IO_INPUT_INDEX_12
#define	DI_PT_6						_IO_INPUT_INDEX_13
#define	DI_PT_7						_IO_INPUT_INDEX_14
#define	DI_PT_8						_IO_INPUT_INDEX_15
#define	EXT_RCV_1					_IO_INPUT_INDEX_16
#define	EXT_RCV_2					_IO_INPUT_INDEX_17
#define	EXT_RCV_3					_IO_INPUT_INDEX_18
#define	EXT_RCV_4					_IO_INPUT_INDEX_19
#define	EXT_RCV_5					_IO_INPUT_INDEX_20
#define	EXT_RCV_6					_IO_INPUT_INDEX_21
#define	DIO_SP_1					_IO_INPUT_INDEX_22
#define	DIO_SP_2					_IO_INPUT_INDEX_23
#define	DIO_SP_3					_IO_INPUT_INDEX_24
#define	DIO_SP_4					_IO_INPUT_INDEX_25
#define	DIO_SP_5					_IO_INPUT_INDEX_26
#define	DIO_SP_6					_IO_INPUT_INDEX_27





#define GPIO_PORT_IO_IN_0		DI_SENS1_1_GPIO_Port
#define GPIO_PORT_IO_IN_1		DI_SENS1_2_GPIO_Port
#define GPIO_PORT_IO_IN_2		DI_SENS2_1_GPIO_Port
#define GPIO_PORT_IO_IN_3		DI_SENS2_2_GPIO_Port
#define GPIO_PORT_IO_IN_4		DI_SENS3_1_GPIO_Port
#define GPIO_PORT_IO_IN_5		DI_SENS3_2_GPIO_Port
#define GPIO_PORT_IO_IN_6		DI_SENS4_1_GPIO_Port
#define GPIO_PORT_IO_IN_7		DI_SENS4_2_GPIO_Port
#define GPIO_PORT_IO_IN_8		DI_PT_1_GPIO_Port
#define GPIO_PORT_IO_IN_9		DI_PT_2_GPIO_Port
#define GPIO_PORT_IO_IN_10		DI_PT_3_GPIO_Port
#define GPIO_PORT_IO_IN_11		DI_PT_4_GPIO_Port
#define GPIO_PORT_IO_IN_12		DI_PT_5_GPIO_Port
#define GPIO_PORT_IO_IN_13		DI_PT_6_GPIO_Port
#define GPIO_PORT_IO_IN_14		DI_PT_7_GPIO_Port
#define GPIO_PORT_IO_IN_15		DI_PT_8_GPIO_Port
#define	GPIO_PORT_IO_IN_16		EXT_RCV_1_GPIO_Port
#define	GPIO_PORT_IO_IN_17		EXT_RCV_2_GPIO_Port
#define	GPIO_PORT_IO_IN_18		EXT_RCV_3_GPIO_Port
#define	GPIO_PORT_IO_IN_19		EXT_RCV_4_GPIO_Port
#define	GPIO_PORT_IO_IN_20		EXT_RCV_5_GPIO_Port
#define	GPIO_PORT_IO_IN_21		EXT_RCV_6_GPIO_Port
#define	GPIO_PORT_IO_IN_22		GPIOC				// PC0 : LPUART1_RX (CRSF) 로 사용 -> 입력 미사용
#define	GPIO_PORT_IO_IN_23		GPIOC				// PC1 : LPUART1_TX (CRSF) 로 사용 -> 입력 미사용
#define	GPIO_PORT_IO_IN_24		DIO_SP_3_GPIO_Port
#define	GPIO_PORT_IO_IN_25		DIO_SP_4_GPIO_Port
#define	GPIO_PORT_IO_IN_26		DIO_SP_5_GPIO_Port
#define	GPIO_PORT_IO_IN_27		DIO_SP_6_GPIO_Port
#define	GPIO_PORT_IO_IN_28		0x00
#define	GPIO_PORT_IO_IN_29		0x00

#define PIN_IO_IN_0			DI_SENS1_1_Pin
#define PIN_IO_IN_1			DI_SENS1_2_Pin
#define PIN_IO_IN_2			DI_SENS2_1_Pin
#define PIN_IO_IN_3			DI_SENS2_2_Pin
#define PIN_IO_IN_4			DI_SENS3_1_Pin
#define PIN_IO_IN_5			DI_SENS3_2_Pin
#define PIN_IO_IN_6			DI_SENS4_1_Pin
#define PIN_IO_IN_7			DI_SENS4_2_Pin
#define PIN_IO_IN_8			DI_PT_1_Pin
#define PIN_IO_IN_9			DI_PT_2_Pin
#define PIN_IO_IN_10		DI_PT_3_Pin
#define PIN_IO_IN_11		DI_PT_4_Pin
#define PIN_IO_IN_12		DI_PT_5_Pin
#define PIN_IO_IN_13		DI_PT_6_Pin
#define PIN_IO_IN_14		DI_PT_7_Pin
#define PIN_IO_IN_15		DI_PT_8_Pin
#define	PIN_IO_IN_16		EXT_RCV_1_Pin
#define	PIN_IO_IN_17		EXT_RCV_2_Pin
#define	PIN_IO_IN_18		EXT_RCV_3_Pin
#define	PIN_IO_IN_19		EXT_RCV_4_Pin
#define	PIN_IO_IN_20		EXT_RCV_5_Pin
#define	PIN_IO_IN_21		EXT_RCV_6_Pin
#define	PIN_IO_IN_22		GPIO_PIN_0
#define	PIN_IO_IN_23		GPIO_PIN_1
#define	PIN_IO_IN_24		DIO_SP_3_Pin
#define	PIN_IO_IN_25		DIO_SP_4_Pin
#define	PIN_IO_IN_26		DIO_SP_5_Pin
#define	PIN_IO_IN_27		DIO_SP_6_Pin
#define	PIN_IO_IN_28		0x00
#define	PIN_IO_IN_29		0x00


#define PIN_DEFAULT_IO_IN_0		GPIO_PIN_RESET
#define PIN_DEFAULT_IO_IN_1		GPIO_PIN_RESET
#define PIN_DEFAULT_IO_IN_2		GPIO_PIN_RESET
#define PIN_DEFAULT_IO_IN_3		GPIO_PIN_RESET
#define PIN_DEFAULT_IO_IN_4		GPIO_PIN_RESET
#define PIN_DEFAULT_IO_IN_5		GPIO_PIN_RESET
#define PIN_DEFAULT_IO_IN_6		GPIO_PIN_RESET
#define PIN_DEFAULT_IO_IN_7		GPIO_PIN_RESET
#define PIN_DEFAULT_IO_IN_8		GPIO_PIN_RESET
#define PIN_DEFAULT_IO_IN_9		GPIO_PIN_RESET
#define PIN_DEFAULT_IO_IN_10		GPIO_PIN_RESET
#define PIN_DEFAULT_IO_IN_11		GPIO_PIN_RESET
#define PIN_DEFAULT_IO_IN_12		GPIO_PIN_RESET
#define PIN_DEFAULT_IO_IN_13		GPIO_PIN_RESET
#define PIN_DEFAULT_IO_IN_14		GPIO_PIN_RESET
#define PIN_DEFAULT_IO_IN_15		GPIO_PIN_RESET
#define PIN_DEFAULT_IO_IN_16		GPIO_PIN_RESET
#define PIN_DEFAULT_IO_IN_17		GPIO_PIN_RESET
#define PIN_DEFAULT_IO_IN_18		GPIO_PIN_RESET
#define PIN_DEFAULT_IO_IN_19		GPIO_PIN_RESET
#define PIN_DEFAULT_IO_IN_20		GPIO_PIN_RESET
#define PIN_DEFAULT_IO_IN_21		GPIO_PIN_RESET
#define PIN_DEFAULT_IO_IN_22		GPIO_PIN_RESET
#define PIN_DEFAULT_IO_IN_23		GPIO_PIN_RESET
#define PIN_DEFAULT_IO_IN_24		GPIO_PIN_RESET
#define PIN_DEFAULT_IO_IN_25		GPIO_PIN_RESET
#define PIN_DEFAULT_IO_IN_26		GPIO_PIN_RESET
#define PIN_DEFAULT_IO_IN_27		GPIO_PIN_RESET
#define PIN_DEFAULT_IO_IN_28		GPIO_PIN_RESET
#define PIN_DEFAULT_IO_IN_29		GPIO_PIN_RESET




#define _IO_INPUT_INDEX_MAX_COUNT		IO_INPUT_INDEX_MAX_COUNT
#define _IO_INPUT_INDEX_USED_PIN_in_BYTE		((_IO_INPUT_INDEX_MAX_COUNT % 8 == 0) ? (_IO_INPUT_INDEX_MAX_COUNT / 8) :	(_IO_INPUT_INDEX_MAX_COUNT / 8)+1)




void isr_io_output_initialize(void);
void isr_io_input_key(void);
void initialize_switch_key(void);

void IO_input_signal_bulk(uint8_t *signal);
void IO_input_signal_unit(uint8_t pin, uint8_t *signal);
void IO_input_signal_enable(uint8_t pin, uint8_t is_done);

#pragma pack(1)
typedef struct tag_st_io_input_port
{
	GPIO_TypeDef* GPIO;
	uint16_t Pin;
	GPIO_PinState pin_default;
	uint8_t is_done;
}tag_st_io_input_port, *ptag_st_io_input_port;
extern tag_st_io_input_port g_io_input[];
#pragma pack(0)

extern volatile unsigned char g_io_input_chattering_count[_IO_INPUT_INDEX_MAX_COUNT];
extern volatile unsigned char g_io_input_pressed_info[_IO_INPUT_INDEX_MAX_COUNT];
extern volatile unsigned char g_io_input_event_initialize;


extern un_st_bitfield g_io_input_pin[_IO_INPUT_INDEX_USED_PIN_in_BYTE];

#define GPIO_ReadPin(P)			(g_io_input_pressed_info[(P)] == KEY_PRESSED ? GPIO_PIN_SET : GPIO_PIN_RESET)



#endif /* OT_GPIO_INPUT_H_ */
