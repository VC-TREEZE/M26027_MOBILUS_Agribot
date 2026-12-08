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


extern volatile st_CRSF_RCV CRSF_RCV_DATA;		// ISR 수신 버퍼 (메인 루프에서 직접 읽지 않음)
extern st_CRSF_RCV CRSF_PAR_DATA;					// 프로세서 처리용 (1_parsing/RMT_CRSF 에서 복사, 무수신 판정)


void CRSF_Received_data(uint8_t _dt);
void CRSF_Reset_Receiver(void);

#endif // __TZ_SERIAL_CRSF_H_
