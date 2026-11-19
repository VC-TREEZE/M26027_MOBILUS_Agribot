/*
 * ot_gpio_common.h
 *
 *  Created on: 2019. 9. 30.
 *      Author: PJJ
 */

#ifndef OT_GPIO_COMMON_H_
#define OT_GPIO_COMMON_H_

#include "common_ot_util.h"


#define KEY_PRESSED                 0x01
#define KEY_RELEASED                0x00



#pragma pack(1)

typedef struct tag_st_bitfield
{
	uint8_t p0 : 1;
	uint8_t p1 : 1;
	uint8_t p2 : 1;
	uint8_t p3 : 1;
	uint8_t p4 : 1;
	uint8_t p5 : 1;
	uint8_t p6 : 1;
	uint8_t p7 : 1;
}st_bitfield, *pst_bitfield;


typedef union tag_un_st_bitfield
{
	uint8_t data;
	st_bitfield p;
}un_st_bitfield, *pun_st_bitfield;

#pragma pack(8)



#include "tz_io_input/tz_io_input.h"
#include "tz_io_output/tz_io_output.h"





#endif /* OT_GPIO_COMMON_H_ */
