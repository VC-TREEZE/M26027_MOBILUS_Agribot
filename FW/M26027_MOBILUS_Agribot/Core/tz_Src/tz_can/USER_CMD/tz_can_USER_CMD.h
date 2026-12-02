#ifndef __TZ_CAN_USER_CMD_H_
#define __TZ_CAN_USER_CMD_H_

#include "common_ot_util.h"

/*
 * ============================================================================================
 *  USER_CMD : 데모(시험용) 명령 패킷  ※ 프로세스 동작 검증 후 삭제 예정
 * ============================================================================================
 *  CAN1  ID 0x010  DLC 8  (Little Endian)
 *
 *  Byte | 내용                         | 값
 *  -----+------------------------------+---------------------------------------------
 *  B0   | 명령                         | 0x00 없음 / 0x01 원점(Home) / 0x02 조향 값 / 0x03 스트로크 측정
 *  B1   | 대상                         | 0x00 조향 FL  (4채널 / 구동모터 확장 예정)
 *  B2~3 | 조향 값 int16 (0.1 %)        | -1000 ~ 1000 = -100.0 ~ 100.0 %  (0 = 직진)
 *  B4~7 | 예약                         | 0
 *
 *  예) 원점      : 010 [8] 01 00 00 00 00 00 00 00
 *      스트로크  : 010 [8] 03 00 00 00 00 00 00 00   (측정 -> 원점, 명령이 바뀔 때 1회)
 *      +50.0 %   : 010 [8] 02 00 F4 01 00 00 00 00
 *      -100.0 %  : 010 [8] 02 00 18 FC 00 00 00 00
 *
 *  사용 위치 : tz_can.c RXCAN1 (수신) / 1_parsing/USER_CMD (파싱 + Proc_Parsing_Data_USER_CMD)
 * ============================================================================================
 */


#define USER_CMD_CAN_ID					(0x010U)

// B0 명령
#define USER_CMD_CMD_NONE				(0x00U)
#define USER_CMD_CMD_HOME				(0x01U)
#define USER_CMD_CMD_STEER				(0x02U)
#define USER_CMD_CMD_STROKE				(0x03U)

// B1 대상
#define USER_CMD_TARGET_STR_FL			(0x00U)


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

typedef struct tag_st_USER_CMD_RCV
{
	uint8_t IS_READY;
	uint32_t live_count;

	un_USER_CMD_0x010 cmd_0x010;
	uint8_t IS_RD_cmd_0x010;
	uint8_t ALIVE_cmd_0x010;
	uint32_t TIMER_cmd_0x010;
}st_USER_CMD_RCV, *pst_USER_CMD_RCV;

#pragma pack(pop)


extern volatile st_USER_CMD_RCV USER_CMD_RCV_DATA;
extern st_USER_CMD_RCV USER_CMD_PARSING_DATA;

void RXCAN_USER_CMD(FDCAN_RxHeaderTypeDef *head, uint8_t *receive);


#endif // __TZ_CAN_USER_CMD_H_
