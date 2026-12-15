#ifndef __TZ_CAN_USER_CMD_H_
#define __TZ_CAN_USER_CMD_H_

#include "common_ot_util.h"

/*
 * ============================================================================================
 *  USER_CMD : 데모(시험용) 명령 패킷  ※ 프로세스 동작 검증 후 삭제 예정
 *   - CAN2 (테스트 베드, 전륜 CANopen 버스), 11bit 표준 ID, DLC 8, Little Endian
 *   - DBC / 사용법 : Doc/CAN DBC/사용자 명령/ (M26027_USER_CMD_CTRL.dbc, M26027_USER_CMD_사용법.md)
 *   - 사용 위치 : tz_can.c RXCAN2 (수신) / 1_parsing/USER_CMD (파싱 + 제어 입력 값 넣기)
 * ============================================================================================
 *
 *  [0x010] 조향
 *  Byte | 내용                         | 값
 *  -----+------------------------------+---------------------------------------------
 *  B0   | 명령                         | 0x00 없음 / 0x01 원점(Home) / 0x02 조향 값 / 0x03 스트로크 측정
 *  B1   | 대상                         | 0x00 조향 FL
 *  B2~3 | 조향 값 int16 (0.1 %)        | -1000 ~ 1000 = -100.0 ~ 100.0 %  (0 = 직진)
 *  B4~7 | 예약                         | 0
 *
 *  예) 원점      : 010 [8] 01 00 00 00 00 00 00 00
 *      스트로크  : 010 [8] 03 00 00 00 00 00 00 00   (측정 -> 원점, 명령이 바뀔 때 1회)
 *      +50.0 %   : 010 [8] 02 00 F4 01 00 00 00 00
 *      -100.0 %  : 010 [8] 02 00 18 FC 00 00 00 00
 *
 *  [0x011] 구동
 *  Byte | 내용                         | 값
 *  -----+------------------------------+---------------------------------------------
 *  B0   | 명령                         | 0x00 없음 / 0x01 최대 속도 / 0x02 속도 제어 / 0x03 토크 제어
 *  B1   | 대상 (비트)                  | bit0 FL / bit1 FR / bit2 RL / bit3 RR  (0x0F = 4륜)
 *  B2   | 기어 (0x02, 0x03)            | 0 P(잠김) / 1 R / 2 N / 3 D
 *  B3   | 예약                         | 0
 *  B4~5 | uint16 (명령별)              | 0x01 최대 속도 0.01 m/s (0 = 기본 5.0 m/s, 5.0 초과는 5.0)
 *       |                              | 0x02 목표 속도 0.01 m/s (크기, 방향 = 기어)
 *       |                              | 0x03 토크 스로틀 0.1 % (0 ~ 1000 = 0 ~ 100.0 %, 방향 = 기어)
 *  B6   | 가속도 (0x02)                | 0.1 m/s^2 (0 = 기본 5.0 m/s^2)
 *  B7   | 감속도 (0x02)                | 0.1 m/s^2 (0 = 기본 5.0 m/s^2)
 *
 *  예) 최대 속도 2.00 m/s (4륜)          : 011 [8] 01 0F 00 00 C8 00 00 00
 *      속도 D 1.50 m/s 가속 1.0 감속 2.0 : 011 [8] 02 0F 03 00 96 00 0A 14
 *      속도 R 0.50 m/s 기본 가감속 (FL)  : 011 [8] 02 01 01 00 32 00 00 00
 *      토크 D 20.0 % (4륜)               : 011 [8] 03 0F 03 00 C8 00 00 00
 *      정지 (속도 0, 기어 유지)          : 011 [8] 02 0F 03 00 00 00 00 00
 *      잠김 (기어 P)                     : 011 [8] 02 0F 00 00 00 00 00 00
 * ============================================================================================
 */


#define USER_CMD_CAN_ID					(0x010U)		// 조향
#define USER_CMD_DRV_CAN_ID				(0x011U)		// 구동

// [0x010] B0 명령
#define USER_CMD_CMD_NONE				(0x00U)
#define USER_CMD_CMD_HOME				(0x01U)
#define USER_CMD_CMD_STEER				(0x02U)
#define USER_CMD_CMD_STROKE				(0x03U)

// [0x010] B1 대상
#define USER_CMD_TARGET_STR_FL			(0x00U)

// [0x011] B0 명령
#define USER_CMD_DRV_CMD_NONE			(0x00U)
#define USER_CMD_DRV_CMD_MAX_SPEED		(0x01U)
#define USER_CMD_DRV_CMD_SPEED			(0x02U)
#define USER_CMD_DRV_CMD_TORQUE			(0x03U)

// [0x011] B1 대상 비트 (bit 번호 = PROC_CH_FL / FR / RL / RR)
#define USER_CMD_DRV_TARGET_FL			(0x01U)
#define USER_CMD_DRV_TARGET_FR			(0x02U)
#define USER_CMD_DRV_TARGET_RL			(0x04U)
#define USER_CMD_DRV_TARGET_RR			(0x08U)
#define USER_CMD_DRV_TARGET_ALL			(0x0FU)

// [0x011] B2 기어 (DRV_CH_GEAR_* 와 같은 값)
#define USER_CMD_DRV_GEAR_P				(0x00U)
#define USER_CMD_DRV_GEAR_R				(0x01U)
#define USER_CMD_DRV_GEAR_N				(0x02U)
#define USER_CMD_DRV_GEAR_D				(0x03U)


#pragma pack(push, 1)

typedef struct tag_st_USER_CMD_0x010
{
	uint8_t cmd;				// B0 명령 USER_CMD_CMD_*
	uint8_t target;				// B1 대상 USER_CMD_TARGET_*
	int16_t steer_01pct;		// B2~B3 조향 값 0.1%
	uint8_t reserved[4];		// B4~B7
}st_USER_CMD_0x010, *pst_USER_CMD_0x010;

typedef union tag_un_USER_CMD_0x010
{
	st_USER_CMD_0x010 CMD;
	uint8_t b8[8];
}un_USER_CMD_0x010, *pun_USER_CMD_0x010;

typedef struct tag_st_USER_CMD_0x011
{
	uint8_t cmd;				// B0 명령 USER_CMD_DRV_CMD_*
	uint8_t target;				// B1 대상 비트 USER_CMD_DRV_TARGET_*
	uint8_t gear;				// B2 기어 USER_CMD_DRV_GEAR_* (속도 / 토크 제어)
	uint8_t reserved;			// B3
	union						// B4~B5 (명령별)
	{
		uint16_t max_speed_001mps;	// 0x01 최대 속도 0.01 m/s (0 = 기본값)
		uint16_t speed_001mps;		// 0x02 목표 속도 0.01 m/s
		uint16_t throttle_01pct;	// 0x03 토크 스로틀 0.1 % (0 ~ 1000)
	};
	uint8_t acc_01mps2;			// B6 가속도 0.1 m/s^2 (0x02, 0 = 기본값)
	uint8_t dec_01mps2;			// B7 감속도 0.1 m/s^2 (0x02, 0 = 기본값)
}st_USER_CMD_0x011, *pst_USER_CMD_0x011;

typedef union tag_un_USER_CMD_0x011
{
	st_USER_CMD_0x011 CMD;
	uint8_t b8[8];
}un_USER_CMD_0x011, *pun_USER_CMD_0x011;

typedef struct tag_st_USER_CMD_RCV
{
	uint8_t IS_READY;
	uint32_t live_count;

	un_USER_CMD_0x010 cmd_0x010;
	uint8_t IS_RD_cmd_0x010;
	uint8_t ALIVE_cmd_0x010;
	uint32_t TIMER_cmd_0x010;

	un_USER_CMD_0x011 cmd_0x011;
	uint8_t IS_RD_cmd_0x011;
	uint8_t ALIVE_cmd_0x011;
	uint32_t TIMER_cmd_0x011;
}st_USER_CMD_RCV, *pst_USER_CMD_RCV;

#pragma pack(pop)

_Static_assert(sizeof(st_USER_CMD_0x010) == 8U, "USER_CMD 0x010 size");
_Static_assert(sizeof(st_USER_CMD_0x011) == 8U, "USER_CMD 0x011 size");


extern volatile st_USER_CMD_RCV USER_CMD_RCV_DATA;
extern st_USER_CMD_RCV USER_CMD_PARSING_DATA;

void RXCAN_USER_CMD(FDCAN_RxHeaderTypeDef *head, uint8_t *receive);


#endif // __TZ_CAN_USER_CMD_H_
