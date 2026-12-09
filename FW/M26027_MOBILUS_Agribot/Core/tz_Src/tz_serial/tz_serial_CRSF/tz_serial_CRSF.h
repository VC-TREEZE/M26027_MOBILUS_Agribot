#ifndef __TZ_SERIAL_CRSF_H_
#define __TZ_SERIAL_CRSF_H_


#include "common_ot_util.h"

// CRSF (ER8GV Receiver -> Controller) UART Rx Packet
// Baudrate - 420000, 8N1, 3.3V TTL
// UART Rx is handled byte by byte : CRSF_Received_data()


#define CRSF_RCV_PK_MAX_SIZE				64		// ADDR + LEN + TYPE + PAYLOAD + CRC (LEN : 2 ~ 62)
#define CRSF_RCV_LEN_MIN					2
#define CRSF_RCV_LEN_MAX					62
#define CRSF_RCV_BYTE_TIMEOUT_MS			5		// 마지막 수신 후 5ms 초과 시 미완성 패킷 폐기
#define CRSF_RC_CH_MAX_COUNT				16


// PACKET
#define CRSF_UART_PK_STX					0		// ADDRESS / SYNC
#define CRSF_UART_PK_LEN					1
#define CRSF_UART_PK_DATA					2		// TYPE + PAYLOAD
#define CRSF_UART_PK_CRC					3

// ADDRESS (SYNC) //
// 00 10 12 80 8A C0 C2 C4 C8 CA CC EA EC EE EF

// TYPE //
#define CRSF_UART_TYPE_LINK_STATISTICS		0x14	// LEN : 12
#define CRSF_UART_TYPE_RC_CHANNELS_PACKED	0x16	// LEN : 24 (16CH x 11bit)

#define CRSF_UART_LEN_LINK_STATISTICS		12
#define CRSF_UART_LEN_RC_CHANNELS_PACKED	24

// TX (Controller -> ER8GV -> 송신기 텔레메트리) //
//  프레임 : ADDR(0xC8) + LEN(TYPE + PAYLOAD + CRC) + TYPE + PAYLOAD + CRC
//  사용자 타입 0x7F (AGRIBOT) 만 송신 : J1939 모니터링 CAN 바이트를 그대로 복사 (인텔, LSB first)
//  표준 타입(0x02 / 0x08 / 0x1E / 0x21) 은 사용 안함 (파일 끝 주석 참고)
#define CRSF_ADDR_FLIGHT_CONTROLLER			0xC8	// 송신 프레임 ADDR (SYNC)

// 사용자 타입 : AGRIBOT 텔레메트리 (리모컨 Lua 위젯 전용)
//  문서 : Doc/CAN DBC/리모컨 텔레메트리/M26027_CRSF_텔레메트리_프레임.md
//  프레임 : C8 3E 7F [PAYLOAD 60] CRC = 64 byte (CRSF 최대)
#define CRSF_UART_TYPE_AGRIBOT				0x7F	// PAYLOAD 60
#define CRSF_AGRIBOT_PAYLOAD_SIZE			60
#define CRSF_AGRIBOT_FORMAT					0x01	// 페이로드 구성 번호 (구성이 바뀌면 증가, Lua 가 구분)
#define CRSF_AGRIBOT_RESERVED_SIZE			2		// 예약 (추후 사용)
#define CRSF_AGRIBOT_RESERVED_FILL			0xFF	// 예약 바이트 값 (J1939 미사용 비트 = 1 과 같게)

// CRC-8/DVB-S2 : poly 0xD5, init 0x00, TYPE ~ PAYLOAD
#define CRSF_CRC8_POLY						0xD5

// RC CHANNEL //
// CH_US = (CH_RAW - 992) * 5 / 8 + 1500 [us]
#define CRSF_RC_RAW_CENTER					992
#define CRSF_RC_US_CENTER					1500


#pragma pack(1)

typedef struct tag_st_CRSF_UART_PK
{
	uint8_t ADDR;
	uint8_t LEN;											// TYPE + PAYLOAD + CRC
	uint8_t TYPE;
	uint8_t DATA[CRSF_RCV_PK_MAX_SIZE-3];					// PAYLOAD + CRC
}st_CRSF_UART_PK, *pst_CRSF_UART_PK;
typedef union tag_un_CRSF_UART_PK
{
	st_CRSF_UART_PK CMD;
	uint8_t b8[CRSF_RCV_PK_MAX_SIZE];
}un_CRSF_UART_PK, *pun_CRSF_UART_PK;

// 0x7F AGRIBOT (사용자 타입) : 바이트 배열 그대로 송신 (변환 없음)
//  각 8 byte = MOBILUS_MON_SEND 의 같은 메시지 b8[0..7] (DBC M26027_Mon_CmdCtrl_J1939_V0.3 비트 정의)
typedef struct tag_st_CRSF_SND_AGRIBOT
{
	uint8_t FORMAT;										// [0]      CRSF_AGRIBOT_FORMAT
	uint8_t SEQ;										// [1]      순번 0 ~ 255 (송신 시작마다 +1)
	uint8_t VCU_SYS_ST[8];								// [2..9]   0x0CFF3080
	uint8_t VCU_BULK_DRV_ST[8];							// [10..17] 0x0CFF3580
	uint8_t VCU_BULK_STR_ST[8];							// [18..25] 0x0CFF3680
	uint8_t VCU_DRV_MOT_ST[8];							// [26..33] 0x18FF3A80
	uint8_t VCU_DRV_MOT_ST3[8];							// [34..41] 0x18FF3C80
	uint8_t VCU_STEER_MOT_ST[8];						// [42..49] 0x18FF4080
	uint8_t VCU_BAT_ST[8];								// [50..57] 0x18FF4580
	uint8_t RESERVED[CRSF_AGRIBOT_RESERVED_SIZE];		// [58..59] 예약 (CRSF_AGRIBOT_RESERVED_FILL)
}st_CRSF_SND_AGRIBOT, *pst_CRSF_SND_AGRIBOT;

typedef struct tag_st_CRSF_SND
{
	st_CRSF_SND_AGRIBOT AGRIBOT;
}st_CRSF_SND, *pst_CRSF_SND;

typedef struct tag_st_CRSF_RCV
{
	uint8_t IS_READY;										// 유효한 RC 프레임 수신 시 true (RMT_CRSF_PARSING_TIMEOUT_MS 무수신 시 파싱에서 false)
	uint32_t SYS_ALIVE_CNT_PREV;
	uint32_t SYS_ALIVE_CNT;									// 유효한 RC 프레임 수신 시 증가

	uint32_t RC_LAST_TICK;									// 마지막 RC 프레임 수신 시각 [ms, HAL_GetTick]
	uint16_t CH_RAW[CRSF_RC_CH_MAX_COUNT];					// 11bit 원시값
	uint16_t CH_US[CRSF_RC_CH_MAX_COUNT];					// [us]

	uint8_t LINK_LQ_READY;
	uint8_t LINK_UPLINK_LQ;									// [%] 진단용
	uint32_t LINK_LAST_TICK;								// 마지막 링크 통계 수신 시각 [ms, HAL_GetTick]

	uint32_t DIAG_CRC_ERR_CNT;
	uint32_t DIAG_LEN_ERR_CNT;
	uint32_t DIAG_IGNORED_CNT;
}st_CRSF_RCV, *pst_CRSF_RCV;

#pragma pack()

_Static_assert(sizeof(st_CRSF_SND_AGRIBOT) == CRSF_AGRIBOT_PAYLOAD_SIZE, "CRSF AGRIBOT payload size");
_Static_assert((CRSF_AGRIBOT_PAYLOAD_SIZE + 4) <= CRSF_RCV_PK_MAX_SIZE, "CRSF AGRIBOT frame size");


extern volatile st_CRSF_RCV CRSF_RCV_DATA;		// ISR 수신 버퍼 (메인 루프에서 직접 읽지 않음)
extern st_CRSF_RCV CRSF_PAR_DATA;					// 프로세서 처리용 (1_parsing/RMT_CRSF 에서 복사, 무수신 판정)
extern st_CRSF_SND CRSF_SND_DATA;					// 송신 값 (3_notify/RMT_CRSF 에서 채움, AGRIBOT = MOBILUS_MON_SEND 복사)


void CRSF_Received_data(uint8_t _dt);
void CRSF_Reset_Receiver(void);
uint8_t CRSF_Generate_Packet(uint8_t type, const st_CRSF_SND *snd, pun_CRSF_UART_PK pk);	// 송신 프레임 생성, 반환 = 전송 길이 (0 = 미지원 TYPE)


// ============================================================================================
//  [미사용] 표준 CRSF 텔레메트리 타입 (DEC-001 설계, DEC-002 로 사용자 타입 0x7F 만 송신)
//   다시 쓸 때 : 주석 해제 -> st_CRSF_SND 에 멤버 추가 -> CRSF_Generate_Packet 에 TYPE 별 빅엔디안 변환 case 추가
//   (PAYLOAD 의 여러 바이트 값은 빅엔디안, 0x21 은 문자열 + '\0')
// ============================================================================================
/*
#define CRSF_UART_TYPE_GPS					0x02	// PAYLOAD 15
#define CRSF_UART_TYPE_BATTERY_SENSOR		0x08	// PAYLOAD 8
#define CRSF_UART_TYPE_ATTITUDE				0x1E	// PAYLOAD 6
#define CRSF_UART_TYPE_FLIGHT_MODE			0x21	// PAYLOAD 문자열 + '\0'

#define CRSF_SND_FLIGHT_MODE_TEXT_MAX		16		// '\0' 포함

// ---- TX PAYLOAD (원시값) : 송신 버퍼는 CRSF_Generate_Packet 으로 만든다 ---- //
//  물리값 = 원시값 x F(Factor) + O(Offset)  ->  원시값 = (물리값 - O) / F
//  범위 = 물리값 기준 (괄호 안 = 원시값)

// 0x02 GPS
typedef struct tag_st_CRSF_SND_GPS
{
	int32_t LATITUDE;			// 위도     F(0.0000001) O(0) deg   : -90 ~ +90          (-900000000 ~ 900000000)
	int32_t LONGITUDE;			// 경도     F(0.0000001) O(0) deg   : -180 ~ +180        (-1800000000 ~ 1800000000)
	uint16_t GROUNDSPEED;		// 속도     F(0.1)       O(0) km/h  : 0 ~ 6553.5         (0 ~ 65535)
	uint16_t HEADING;			// 방향     F(0.01)      O(0) deg   : 0 ~ 359.99         (0 ~ 35999)
	uint16_t ALTITUDE;			// 고도     F(1)     O(-1000) m     : -1000 ~ 64535      (0 ~ 65535, 1000 = 0 m)
	uint8_t SATELLITES;			// 위성 수  F(1)         O(0) 개    : 0 ~ 255            (0 ~ 255)
}st_CRSF_SND_GPS, *pst_CRSF_SND_GPS;

// 0x08 BATTERY_SENSOR
typedef struct tag_st_CRSF_SND_BATTERY
{
	uint16_t VOLTAGE;			// 전압     F(0.1)       O(0) V     : 0 ~ 6553.5         (0 ~ 65535)
	uint16_t CURRENT;			// 전류     F(0.1)       O(0) A     : 0 ~ 6553.5         (0 ~ 65535)
	uint32_t CAPACITY;			// 사용량   F(1)         O(0) mAh   : 0 ~ 16777215       (24bit 만 송신)
	uint8_t REMAINING;			// 잔량     F(1)         O(0) %     : 0 ~ 100            (0 ~ 100)
}st_CRSF_SND_BATTERY, *pst_CRSF_SND_BATTERY;

// 0x1E ATTITUDE
typedef struct tag_st_CRSF_SND_ATTITUDE
{
	int16_t PITCH;				// 피치     F(0.0001)    O(0) rad   : -3.1416 ~ +3.1416  (-31416 ~ 31416)
	int16_t ROLL;				// 롤       F(0.0001)    O(0) rad   : -3.1416 ~ +3.1416  (-31416 ~ 31416)
	int16_t YAW;				// 요       F(0.0001)    O(0) rad   : -3.1416 ~ +3.1416  (-31416 ~ 31416)
}st_CRSF_SND_ATTITUDE, *pst_CRSF_SND_ATTITUDE;

// 0x21 FLIGHT_MODE
typedef struct tag_st_CRSF_SND_FLIGHT_MODE
{
	char TEXT[CRSF_SND_FLIGHT_MODE_TEXT_MAX];	// 표시 문자열 : ASCII 최대 15자 + '\0'
}st_CRSF_SND_FLIGHT_MODE, *pst_CRSF_SND_FLIGHT_MODE;
*/

#endif // __TZ_SERIAL_CRSF_H_
