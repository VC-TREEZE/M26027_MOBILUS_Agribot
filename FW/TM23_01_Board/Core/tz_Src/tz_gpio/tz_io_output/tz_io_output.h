/*
 *  tz_io_output.h
 *
 *  Created on: 2024. 11. 11.
 *      Author: PJJ
 */

#ifndef OT_GPIO_OUTPUT_H_
#define OT_GPIO_OUTPUT_H_

#include "tz_gpio_common.h"

#define IO_OUTPUT_INDEX_MAX_COUNT		10

#define _IO_OUTPUT_INDEX_0 			0
#define _IO_OUTPUT_INDEX_1 			1
#define _IO_OUTPUT_INDEX_2 			2
#define _IO_OUTPUT_INDEX_3 			3
#define _IO_OUTPUT_INDEX_4 			4
#define _IO_OUTPUT_INDEX_5 			5
#define _IO_OUTPUT_INDEX_6 			6
#define _IO_OUTPUT_INDEX_7 			7
#define _IO_OUTPUT_INDEX_8 			8
#define _IO_OUTPUT_INDEX_9 			9
#define _IO_OUTPUT_INDEX_10			10
#define _IO_OUTPUT_INDEX_11			11
#define _IO_OUTPUT_INDEX_12			12
#define _IO_OUTPUT_INDEX_13			13
#define _IO_OUTPUT_INDEX_14			14
#define _IO_OUTPUT_INDEX_15			15
#define _IO_OUTPUT_INDEX_16 		16
#define _IO_OUTPUT_INDEX_17 		17
#define _IO_OUTPUT_INDEX_18 		18
#define _IO_OUTPUT_INDEX_19 		19
#define _IO_OUTPUT_INDEX_20			20
#define _IO_OUTPUT_INDEX_21			21
#define _IO_OUTPUT_INDEX_22			22
#define _IO_OUTPUT_INDEX_23			23
#define _IO_OUTPUT_INDEX_24			24
#define _IO_OUTPUT_INDEX_25			25
#define _IO_OUTPUT_INDEX_26 		26
#define _IO_OUTPUT_INDEX_27 		27
#define _IO_OUTPUT_INDEX_28 		28
#define _IO_OUTPUT_INDEX_29 		29
#define _IO_OUTPUT_INDEX_30			30
#define _IO_OUTPUT_INDEX_31			31
#define _IO_OUTPUT_INDEX_32			32
#define _IO_OUTPUT_INDEX_33			33
#define _IO_OUTPUT_INDEX_34			34
#define _IO_OUTPUT_INDEX_35			35
#define _IO_OUTPUT_INDEX_36 		36
#define _IO_OUTPUT_INDEX_37 		37
#define _IO_OUTPUT_INDEX_38 		38
#define _IO_OUTPUT_INDEX_39 		39
#define _IO_OUTPUT_INDEX_40			40

#define	SPI2_CS					_IO_OUTPUT_INDEX_0
#define	PB12_USART3_EN			_IO_OUTPUT_INDEX_1
#define	DO_RO_1					_IO_OUTPUT_INDEX_2
#define	DO_RO_2					_IO_OUTPUT_INDEX_3
#define	DO_RO_3					_IO_OUTPUT_INDEX_4
#define	DO_RO_4					_IO_OUTPUT_INDEX_5
#define	DO_RO_5					_IO_OUTPUT_INDEX_6
#define	DO_RO_6					_IO_OUTPUT_INDEX_7
#define	DO_RO_7					_IO_OUTPUT_INDEX_8
#define	DO_RO_8					_IO_OUTPUT_INDEX_9
#define	DO01					_IO_OUTPUT_INDEX_10
#define	DO02					_IO_OUTPUT_INDEX_11
#define	DO03					_IO_OUTPUT_INDEX_12
#define	DO04					_IO_OUTPUT_INDEX_13
#define	DO05					_IO_OUTPUT_INDEX_14
#define	DO06					_IO_OUTPUT_INDEX_15
#define	DO07					_IO_OUTPUT_INDEX_16
#define	DO08					_IO_OUTPUT_INDEX_17
#define	DO09					_IO_OUTPUT_INDEX_18
#define	DO10					_IO_OUTPUT_INDEX_19
#define	DO11					_IO_OUTPUT_INDEX_20
#define	DO12					_IO_OUTPUT_INDEX_21
#define	DO13					_IO_OUTPUT_INDEX_22
#define	DO14					_IO_OUTPUT_INDEX_23
#define	DO15					_IO_OUTPUT_INDEX_24



#define GPIO_PORT_IO_OUT_0			SPI2_CS_GPIO_Port
#define GPIO_PORT_IO_OUT_1			PB12_USART3_EN_GPIO_Port
#define GPIO_PORT_IO_OUT_2			DO_RO_1_GPIO_Port
#define GPIO_PORT_IO_OUT_3			DO_RO_2_GPIO_Port
#define GPIO_PORT_IO_OUT_4			DO_RO_3_GPIO_Port
#define GPIO_PORT_IO_OUT_5			DO_RO_4_GPIO_Port
#define GPIO_PORT_IO_OUT_6			DO_RO_5_GPIO_Port
#define GPIO_PORT_IO_OUT_7			DO_RO_6_GPIO_Port
#define GPIO_PORT_IO_OUT_8			DO_RO_7_GPIO_Port
#define GPIO_PORT_IO_OUT_9			DO_RO_8_GPIO_Port
#define GPIO_PORT_IO_OUT_10			0x00
#define GPIO_PORT_IO_OUT_11			0x00
#define GPIO_PORT_IO_OUT_12			0x00
#define GPIO_PORT_IO_OUT_13			0x00
#define GPIO_PORT_IO_OUT_14			0x00
#define GPIO_PORT_IO_OUT_15			0x00
#define GPIO_PORT_IO_OUT_16			0x00
#define GPIO_PORT_IO_OUT_17			0x00
#define GPIO_PORT_IO_OUT_18			0x00
#define GPIO_PORT_IO_OUT_19			0x00
#define GPIO_PORT_IO_OUT_20			0x00
#define GPIO_PORT_IO_OUT_21			0x00
#define GPIO_PORT_IO_OUT_22			0x00
#define GPIO_PORT_IO_OUT_23			0x00
#define GPIO_PORT_IO_OUT_24			0x00
#define GPIO_PORT_IO_OUT_25			0x00
#define GPIO_PORT_IO_OUT_26			0x00
#define GPIO_PORT_IO_OUT_27			0x00
#define GPIO_PORT_IO_OUT_28			0x00
#define GPIO_PORT_IO_OUT_29			0x00
#define GPIO_PORT_IO_OUT_30			0x00
#define GPIO_PORT_IO_OUT_31			0x00
#define GPIO_PORT_IO_OUT_32			0x00
#define GPIO_PORT_IO_OUT_33			0x00
#define GPIO_PORT_IO_OUT_34			0x00
#define GPIO_PORT_IO_OUT_35			0x00
#define GPIO_PORT_IO_OUT_36			0x00
#define GPIO_PORT_IO_OUT_37			0x00
#define GPIO_PORT_IO_OUT_38			0x00
#define GPIO_PORT_IO_OUT_39			0x00
#define GPIO_PORT_IO_OUT_40			0x00

#define PIN_IO_OUT_0			SPI2_CS_Pin
#define PIN_IO_OUT_1			PB12_USART3_EN_Pin
#define PIN_IO_OUT_2			DO_RO_1_Pin
#define PIN_IO_OUT_3			DO_RO_2_Pin
#define PIN_IO_OUT_4			DO_RO_3_Pin
#define PIN_IO_OUT_5			DO_RO_4_Pin
#define PIN_IO_OUT_6			DO_RO_5_Pin
#define PIN_IO_OUT_7			DO_RO_6_Pin
#define PIN_IO_OUT_8			DO_RO_7_Pin
#define PIN_IO_OUT_9			DO_RO_8_Pin
#define PIN_IO_OUT_10		0x00
#define PIN_IO_OUT_11		0x00
#define PIN_IO_OUT_12		0x00
#define PIN_IO_OUT_13		0x00
#define PIN_IO_OUT_14		0x00
#define PIN_IO_OUT_15		0x00
#define PIN_IO_OUT_16		0x00
#define PIN_IO_OUT_17		0x00
#define PIN_IO_OUT_18		0x00
#define PIN_IO_OUT_19		0x00
#define PIN_IO_OUT_20		0x00
#define PIN_IO_OUT_21		0x00
#define PIN_IO_OUT_22		0x00
#define PIN_IO_OUT_23		0x00
#define PIN_IO_OUT_24		0x00
#define PIN_IO_OUT_25		0x00
#define PIN_IO_OUT_26		0x00
#define PIN_IO_OUT_27		0x00
#define PIN_IO_OUT_28		0x00
#define PIN_IO_OUT_29		0x00
#define PIN_IO_OUT_30		0x00
#define PIN_IO_OUT_31		0x00
#define PIN_IO_OUT_32		0x00
#define PIN_IO_OUT_33		0x00
#define PIN_IO_OUT_34		0x00
#define PIN_IO_OUT_35		0x00
#define PIN_IO_OUT_36		0x00
#define PIN_IO_OUT_37		0x00
#define PIN_IO_OUT_38		0x00
#define PIN_IO_OUT_39		0x00
#define PIN_IO_OUT_40		0x00


#define PIN_DEFAULT_IO_OUT_0		GPIO_PIN_RESET
#define PIN_DEFAULT_IO_OUT_1		GPIO_PIN_RESET
#define PIN_DEFAULT_IO_OUT_2		GPIO_PIN_RESET
#define PIN_DEFAULT_IO_OUT_3		GPIO_PIN_RESET
#define PIN_DEFAULT_IO_OUT_4		GPIO_PIN_RESET
#define PIN_DEFAULT_IO_OUT_5		GPIO_PIN_RESET
#define PIN_DEFAULT_IO_OUT_6		GPIO_PIN_RESET
#define PIN_DEFAULT_IO_OUT_7		GPIO_PIN_RESET
#define PIN_DEFAULT_IO_OUT_8		GPIO_PIN_RESET
#define PIN_DEFAULT_IO_OUT_9		GPIO_PIN_RESET
#define PIN_DEFAULT_IO_OUT_10		GPIO_PIN_RESET
#define PIN_DEFAULT_IO_OUT_11		GPIO_PIN_RESET
#define PIN_DEFAULT_IO_OUT_12		GPIO_PIN_RESET
#define PIN_DEFAULT_IO_OUT_13		GPIO_PIN_RESET
#define PIN_DEFAULT_IO_OUT_14		GPIO_PIN_RESET
#define PIN_DEFAULT_IO_OUT_15		GPIO_PIN_RESET
#define PIN_DEFAULT_IO_OUT_16		GPIO_PIN_RESET
#define PIN_DEFAULT_IO_OUT_17		GPIO_PIN_RESET
#define PIN_DEFAULT_IO_OUT_18		GPIO_PIN_RESET
#define PIN_DEFAULT_IO_OUT_19		GPIO_PIN_RESET
#define PIN_DEFAULT_IO_OUT_20		GPIO_PIN_RESET
#define PIN_DEFAULT_IO_OUT_21		GPIO_PIN_RESET
#define PIN_DEFAULT_IO_OUT_22		GPIO_PIN_RESET
#define PIN_DEFAULT_IO_OUT_23		GPIO_PIN_RESET
#define PIN_DEFAULT_IO_OUT_24		GPIO_PIN_RESET
#define PIN_DEFAULT_IO_OUT_25		GPIO_PIN_RESET
#define PIN_DEFAULT_IO_OUT_26		GPIO_PIN_RESET
#define PIN_DEFAULT_IO_OUT_27		GPIO_PIN_RESET
#define PIN_DEFAULT_IO_OUT_28		GPIO_PIN_RESET
#define PIN_DEFAULT_IO_OUT_29		GPIO_PIN_RESET			//GPIO_PIN_SET
#define PIN_DEFAULT_IO_OUT_30		GPIO_PIN_RESET			//GPIO_PIN_SET
#define PIN_DEFAULT_IO_OUT_31		GPIO_PIN_RESET
#define PIN_DEFAULT_IO_OUT_32		GPIO_PIN_RESET
#define PIN_DEFAULT_IO_OUT_33		GPIO_PIN_RESET
#define PIN_DEFAULT_IO_OUT_34		GPIO_PIN_RESET
#define PIN_DEFAULT_IO_OUT_35		GPIO_PIN_RESET
#define PIN_DEFAULT_IO_OUT_36		GPIO_PIN_RESET
#define PIN_DEFAULT_IO_OUT_37		GPIO_PIN_RESET
#define PIN_DEFAULT_IO_OUT_38		GPIO_PIN_RESET
#define PIN_DEFAULT_IO_OUT_39		GPIO_PIN_RESET
#define PIN_DEFAULT_IO_OUT_40		GPIO_PIN_RESET


#define PIN_STATE_IO_OUT_0		GPIO_PIN_RESET
#define PIN_STATE_IO_OUT_1		GPIO_PIN_RESET
#define PIN_STATE_IO_OUT_2		GPIO_PIN_RESET
#define PIN_STATE_IO_OUT_3		GPIO_PIN_RESET
#define PIN_STATE_IO_OUT_4		GPIO_PIN_RESET
#define PIN_STATE_IO_OUT_5		GPIO_PIN_RESET
#define PIN_STATE_IO_OUT_6		GPIO_PIN_RESET
#define PIN_STATE_IO_OUT_7		GPIO_PIN_RESET
#define PIN_STATE_IO_OUT_8		GPIO_PIN_RESET
#define PIN_STATE_IO_OUT_9		GPIO_PIN_RESET
#define PIN_STATE_IO_OUT_10		GPIO_PIN_RESET
#define PIN_STATE_IO_OUT_11		GPIO_PIN_RESET
#define PIN_STATE_IO_OUT_12		GPIO_PIN_RESET
#define PIN_STATE_IO_OUT_13		GPIO_PIN_RESET
#define PIN_STATE_IO_OUT_14		GPIO_PIN_RESET
#define PIN_STATE_IO_OUT_15		GPIO_PIN_RESET
#define PIN_STATE_IO_OUT_16		GPIO_PIN_RESET
#define PIN_STATE_IO_OUT_17		GPIO_PIN_RESET
#define PIN_STATE_IO_OUT_18		GPIO_PIN_RESET
#define PIN_STATE_IO_OUT_19		GPIO_PIN_RESET
#define PIN_STATE_IO_OUT_20		GPIO_PIN_RESET
#define PIN_STATE_IO_OUT_21		GPIO_PIN_RESET
#define PIN_STATE_IO_OUT_22		GPIO_PIN_RESET
#define PIN_STATE_IO_OUT_23		GPIO_PIN_RESET
#define PIN_STATE_IO_OUT_24		GPIO_PIN_RESET
#define PIN_STATE_IO_OUT_25		GPIO_PIN_RESET
#define PIN_STATE_IO_OUT_26		GPIO_PIN_RESET
#define PIN_STATE_IO_OUT_27		GPIO_PIN_RESET
#define PIN_STATE_IO_OUT_28		GPIO_PIN_RESET
#define PIN_STATE_IO_OUT_29		GPIO_PIN_RESET			//GPIO_PIN_SET
#define PIN_STATE_IO_OUT_30		GPIO_PIN_RESET			//GPIO_PIN_SET
#define PIN_STATE_IO_OUT_31		GPIO_PIN_RESET
#define PIN_STATE_IO_OUT_32		GPIO_PIN_RESET
#define PIN_STATE_IO_OUT_33		GPIO_PIN_RESET
#define PIN_STATE_IO_OUT_34		GPIO_PIN_RESET
#define PIN_STATE_IO_OUT_35		GPIO_PIN_RESET
#define PIN_STATE_IO_OUT_36		GPIO_PIN_RESET
#define PIN_STATE_IO_OUT_37		GPIO_PIN_RESET
#define PIN_STATE_IO_OUT_38		GPIO_PIN_RESET
#define PIN_STATE_IO_OUT_39		GPIO_PIN_RESET
#define PIN_STATE_IO_OUT_40		GPIO_PIN_RESET




#define _IO_OUTPUT_INDEX_MAX_COUNT				IO_OUTPUT_INDEX_MAX_COUNT
#define _IO_OUTPUT_INDEX_USED_PIN_in_BYTE		((_IO_OUTPUT_INDEX_MAX_COUNT % 8 == 0) ? (_IO_OUTPUT_INDEX_MAX_COUNT / 8) :	(_IO_OUTPUT_INDEX_MAX_COUNT / 8)+1)


#define IO_OUTPUT_MAX_CHATTERING    1  // (ms)



extern volatile unsigned char g_io_output_chattering_count[_IO_OUTPUT_INDEX_MAX_COUNT];
//extern volatile unsigned char g_io_output_pressed_info[_IO_OUTPUT_INDEX_MAX_COUNT];







#pragma pack(1)

typedef struct tag_st_io_output_flicker
{
	uint8_t step;
	uint32_t max_count;
	uint32_t set_count;
	uint32_t str_tick_us;
	uint32_t step1_del_us;
	uint32_t step2_del_us;
}st_io_output_flicker, *pst_io_output_flicker;

typedef struct tag_st_io_output_port
{
	GPIO_TypeDef* GPIO;
	uint16_t Pin;
	GPIO_PinState pin_default;
	uint8_t pin_state;
	uint8_t mode;
	st_io_output_flicker flicker;
}st_io_output_port, *pst_io_output_port;
#pragma pack(8)

extern un_st_bitfield g_io_output_pin[_IO_OUTPUT_INDEX_USED_PIN_in_BYTE];









void isr_io_output_key(void);

void IO_output_control_process(void);

void IO_output_bulk_read(uint8_t *signal);
uint8_t IO_output_unit_read(uint8_t pin);
void IO_output_write(uint8_t pin, uint8_t gpio_set);
void IO_output_flicker_write(uint8_t pin, uint8_t gpio_set, uint32_t maxcount, uint32_t delay1, uint32_t delay2);

void IO_output_bulk_write(uint8_t *selet_pin, uint8_t gpio_set);


#define IO_OUTPUT_LOW						0		//
#define IO_OUTPUT_HIGH						1		//
#define IO_OUTPUT_FLICKER					2		//
#define IO_OUTPUT_FLICKER2					3		//

#define IO_OUTPUT_FLICKER_MODE_STEP_1				0
#define IO_OUTPUT_FLICKER_MODE_STEP_2				1


#define GPIO_WritePin(P, S)					(IO_output_write(P, S))




#endif /* OT_GPIO_OUTPUT_H_ */
