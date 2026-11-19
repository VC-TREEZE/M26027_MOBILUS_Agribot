#ifndef __TZ_SERIAL_IMU_H_
#define __TZ_SERIAL_IMU_H_


#include "common_ot_util.h"

#ifndef		TRUE
#define TRUE	1
#endif

#ifndef		FALSE
#define FALSE	0
#endif

#ifndef		TIMER_WAIT
#define TIMER_WAIT	0
#endif

#ifndef		TIMER_END
#define TIMER_END	1
#endif


#define IMU_RCV_PK_DATA_MAX_COUNT			11


// PACKET
#define IMU_UART_PK_STX					0
#define IMU_UART_PK_TYPE				1
#define IMU_UART_PK_DATA				2
#define IMU_UART_PK_SUMCRC				3

// HEADER : 0x55 (FIX) //

// TYPE //
#define IMU_UART_TYPE_ACCELERATION		0x51			// 가속
#define IMU_UART_TYPE_ANGULAR_VELOCITY	0x52			// 각속도
#define IMU_UART_TYPE_ANGLE				0x53			// 각



#pragma pack(1)

typedef struct tag_st_IMU_UART_ACC_0x51
{
    int16_t ADC_ACC_X;		// ADC_ACC_X / 32768 * 16 * 9.8 = ACC_X [m/s^2]
    int16_t ADC_ACC_Y;		// ADC_ACC_Y / 32768 * 16 * 9.8 = ACC_Y [m/s^2]
    int16_t ADC_ACC_Z;		// ADC_ACC_Z / 32768 * 16 * 9.8 = ACC_Z [m/s^2]
    int16_t TEMP;			// TEMP / 340 + 36.53 =  [℃]
}st_IMU_UART_ACC_0x51, *pst_IMU_UART_ACC_0x51;
typedef union tag_un_IMU_UART_ACC_0x51
{
	st_IMU_UART_ACC_0x51 CMD;
	uint8_t b8[1];
}un_IMU_UART_ACC_0x51, *pun_IMU_UART_ACC_0x51;

typedef struct tag_st_IMU_UART_ANG_VEL_0x52
{
    int16_t ADC_ANG_VEL_X;		// ADC_ANG_VEL_X / 32768 * 2000 = ANG_VEL_X [deg/s]
    int16_t ADC_ANG_VEL_Y;		// ADC_ANG_VEL_Y / 32768 * 2000 = ANG_VEL_Y [deg/s]
    int16_t ADC_ANG_VEL_Z;		// ADC_ANG_VEL_Z / 32768 * 2000 = ANG_VEL_Z [deg/s]
    int16_t TEMP;				// TEMP / 340 + 36.53 =  [℃]
}st_IMU_UART_ANG_VEL_0x52, *pst_IMU_UART_ANG_VEL_0x52;
typedef union tag_un_IMU_UART_ANG_VEL_0x52
{
	st_IMU_UART_ANG_VEL_0x52 CMD;
	uint8_t b8[1];
}un_IMU_UART_ANG_VEL_0x52, *pun_IMU_UART_ANG_VEL_0x52;

typedef struct tag_st_IMU_UART_ANG_0x53
{
    int16_t ADC_ROLL_ANG;		// ADC_ROLL_ANG / 32768 * 180 = ROLL_ANG [deg]
    int16_t ADC_PITCH_ANG;		// ADC_PITCH_ANG / 32768 * 180 = PITCH_ANG [deg]
    int16_t ADC_YAW_ANG;		// ADC_YAW_ANG / 32768 * 180 = YAW_ANG [deg]
    int16_t TEMP;				// TEMP / 340 + 36.53 =  [℃]
}st_IMU_UART_ANG_0x53, *pst_IMU_UART_ANG_0x53;
typedef union tag_un_IMU_UART_ANG_0x53
{
	st_IMU_UART_ANG_0x53 CMD;
	uint8_t b8[1];
}un_IMU_UART_ANG_0x53, *pun_IMU_UART_ANG_0x53;

typedef union tag_un_IMU_UART_DATA
{
	st_IMU_UART_ACC_0x51 ACC;
	st_IMU_UART_ANG_VEL_0x52 ANG_VEL;
	st_IMU_UART_ANG_0x53 ANG;
	uint8_t b8[1];
}un_IMU_UART_DATA, *pun_IMU_UART_DATA;


typedef struct tag_st_IMU_UART_DATA_PK
{
	uint8_t STX;
	uint8_t PK_TYPE;
	un_IMU_UART_DATA DATA;
	uint8_t CHECK_SUM;								// CHECK_SUM = 0x55+0x51 + AxL+AxH + AyL+AyH + AzL+AzH + TL+Th
}st_IMU_UART_DATA_PK, *pst_IMU_UART_DATA_PK;
typedef union tag_un_IMU_UART_DATA_PK
{
	st_IMU_UART_DATA_PK CMD;
	uint8_t b8[1];
}un_IMU_UART_DATA_PK, *pun_IMU_UART_DATA_PK;

typedef struct tag_st_IMU_WT61C_RCV
{
	uint8_t IS_READY;
	uint32_t SYS_ALIVE_CNT_PREV;
	uint32_t SYS_ALIVE_CNT;

	un_IMU_UART_ACC_0x51 IMU_UART_ACC_0x51;
	un_IMU_UART_ANG_VEL_0x52 IMU_UART_ANG_VEL_0x52;
	un_IMU_UART_ANG_0x53 IMU_UART_ANG_0x53;
}st_IMU_WT61C_RCV, *pst_IMU_WT61C_RCV;
#pragma pack(0)


extern st_IMU_WT61C_RCV IMU_WT61C_RCV_DATA;


void IMU_WT61C_Received_data(uint8_t _dt);

#endif // __TZ_SERIAL_IMU_H_
