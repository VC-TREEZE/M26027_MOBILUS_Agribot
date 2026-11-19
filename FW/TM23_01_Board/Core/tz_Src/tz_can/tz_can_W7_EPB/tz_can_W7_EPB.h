#ifndef __TZ_CAN_W7_EPB_H_
#define __TZ_CAN_W7_EPB_H_


#include "common_ot_util.h"

void RXCAN_W7_EPB_FRONT(FDCAN_RxHeaderTypeDef *head, uint8_t *receive);
void RXCAN_W7_EPB_REAR(FDCAN_RxHeaderTypeDef *head, uint8_t *receive);


#pragma pack(1)

typedef struct tag_st_EPB_STATUS_0x376
{
	uint8_t EPB_FINAL_STATES_L : 8;			
	uint8_t EPB_FINAL_STATES_R : 8;			
	uint16_t Dummy : 16;
	uint32_t Empty : 32;
}st_EPB_STATUS_0x376, *pst_EPB_STATUS_0x376;

typedef union tag_un_EPB_STATUS_0x376
{
	st_EPB_STATUS_0x376 CMD;
	uint8_t b8[1];
}un_EPB_STATUS_0x376, *pun_EPB_STATUS_0x376;	

typedef struct tag_st_W7_EPB_RCV
{
	uint8_t IS_READY;
	uint32_t SYS_ALIVE_CNT;

	un_EPB_STATUS_0x376 EPB_STATUS_0x376;
	uint8_t IS_RD_EPB_STATUS_0x376;
	uint8_t ALIVE_EPB_STATUS_0x376;
	uint32_t TIMER_EPB_STATUS_0x376;

}st_W7_EPB_RCV, *pst_W7_EPB_RCV;


// ABU -> W7_EPB(PROTOCOL_CAN59)

typedef struct tag_st_EPB_REQUEST_0x311
{
	uint8_t Parking_R : 8;			
	uint8_t Parking_L : 8;			
	uint8_t Parking_ALL : 8;			
	uint8_t Flag_EPB_R  : 8;			
	uint8_t Flag_EPB_L  : 8;			
	uint8_t Flag_EPB_ALL : 8;			
	uint8_t EPB_Clamping_Force_R : 8;			
	uint8_t EPB_Clamping_Force_L : 8;
}st_EPB_REQUEST_0x311, *pst_EPB_REQUEST_0x311;

typedef union tag_un_EPB_REQUEST_0x311
{
	st_EPB_REQUEST_0x311 CMD;
	uint8_t b8[1];
}un_EPB_REQUEST_0x311, *pun_EPB_REQUEST_0x311;


typedef struct tag_st_W7_EPB_SEND
{
	un_EPB_REQUEST_0x311 EPB_REQUEST_0x311;
}st_W7_EPB_SEND, *pst_W7_EPB_SEND;

#pragma pack(0)

extern volatile st_W7_EPB_RCV W7_EPB_FRONT_RCV_DATA;
extern st_W7_EPB_RCV W7_EPB_FRONT_PARSING_DATA;
extern st_W7_EPB_SEND W7_EPB_FRONT_SEND;

extern volatile st_W7_EPB_RCV W7_EPB_REAR_RCV_DATA;
extern st_W7_EPB_RCV W7_EPB_REAR_PARSING_DATA;
extern st_W7_EPB_SEND W7_EPB_REAR_SEND;

#endif // __TZ_CAN_W7_EPB_H_
