#include "tz_serial_CRSF.h"


// STM32CubeMX Setting
// Baudrate - 420000, 8N1
// DMA - Add, Rx/Mode Circular, Tx/Mode Normal


volatile un_CRSF_UART_PK CRSF_UART_RCV;

volatile st_CRSF_RCV CRSF_RCV_DATA;		// UART 수신 인터럽트(DMA 이벤트)에서 갱신
st_CRSF_RCV CRSF_PAR_DATA;					// 프로세서 처리용 : 1_parsing/RMT_CRSF 에서 CRSF_RCV_DATA 를 복사
st_CRSF_SND CRSF_SND_DATA;					// 송신 값 : CRSF_Generate_Packet 입력

uint8_t _crsf_uart_pk_seq = CRSF_UART_PK_STX;
uint8_t _crsf_uart_dt_cnt = 0;
uint32_t _crsf_uart_last_byte_tick = 0;

#define CRSF_PK_RESULT_NONE			0
#define CRSF_PK_RESULT_RESCAN		1		// 길이/CRC 오류 : 첫 바이트 이후의 데이터를 다시 검색


static uint8_t _crsf_crc8(const uint8_t *data, uint8_t length)
{
	uint8_t crc = 0;
	uint8_t bit;

	while(length--)
	{
		crc ^= *data++;
		for(bit = 0; bit < 8; bit++)
		{
			crc = (uint8_t)((crc & 0x80) ? ((crc << 1) ^ CRSF_CRC8_POLY) : (crc << 1));
		}
	}
	return crc;
}

static uint8_t _crsf_is_address(uint8_t _dt)
{
	switch(_dt)
	{
		case 0x00: case 0x10: case 0x12: case 0x80: case 0x8A:
		case 0xC0: case 0xC2: case 0xC4: case 0xC8: case 0xCA:
		case 0xCC: case 0xEA: case 0xEC: case 0xEE: case 0xEF:
			return true;
		default:
			return false;
	}
}

static void _crsf_pk_reset(void)
{
	memset((uint8_t *)CRSF_UART_RCV.b8, 0, sizeof(CRSF_UART_RCV.b8));
	_crsf_uart_dt_cnt = 0;
	_crsf_uart_pk_seq = CRSF_UART_PK_STX;
}

static void _crsf_pk_accept(uint32_t now)
{
	uint8_t ch;
	uint8_t byte = 3;
	uint8_t bit_cnt = 0;
	uint32_t bits = 0;
	uint16_t raw;

	if((CRSF_UART_RCV.CMD.TYPE == CRSF_UART_TYPE_RC_CHANNELS_PACKED) && (CRSF_UART_RCV.CMD.LEN == CRSF_UART_LEN_RC_CHANNELS_PACKED))
	{
		for(ch = 0; ch < CRSF_RC_CH_MAX_COUNT; ch++)
		{
			while(bit_cnt < 11)
			{
				bits |= (uint32_t)CRSF_UART_RCV.b8[byte++] << bit_cnt;
				bit_cnt += 8;
			}
			raw = (uint16_t)(bits & 0x7FF);
			bits >>= 11;
			bit_cnt -= 11;

			CRSF_RCV_DATA.CH_RAW[ch] = raw;
			CRSF_RCV_DATA.CH_US[ch] = (uint16_t)((((int32_t)raw - CRSF_RC_RAW_CENTER) * 5 / 8) + CRSF_RC_US_CENTER);
		}
		CRSF_RCV_DATA.RC_LAST_TICK = now;
		CRSF_RCV_DATA.SYS_ALIVE_CNT++;
		CRSF_RCV_DATA.IS_READY = true;
	}
	else if((CRSF_UART_RCV.CMD.TYPE == CRSF_UART_TYPE_LINK_STATISTICS) && (CRSF_UART_RCV.CMD.LEN == CRSF_UART_LEN_LINK_STATISTICS))
	{
		// LQ 는 진단용 : RC 유효 시간(RC_LAST_TICK)을 갱신하지 않는다.
		CRSF_RCV_DATA.LINK_UPLINK_LQ = CRSF_UART_RCV.b8[5];		// payload[2]
		CRSF_RCV_DATA.LINK_LAST_TICK = now;
		CRSF_RCV_DATA.LINK_LQ_READY = true;
	}
	else
	{
		CRSF_RCV_DATA.DIAG_IGNORED_CNT++;
	}
}

static uint8_t _crsf_pk_proc(uint8_t _dt, uint32_t now)
{
	switch(_crsf_uart_pk_seq)
	{
		case CRSF_UART_PK_STX:
			{
				if(true == _crsf_is_address(_dt))
				{
					CRSF_UART_RCV.b8[_crsf_uart_dt_cnt++] = _dt;

					_crsf_uart_pk_seq = CRSF_UART_PK_LEN;
				}
			}
			break;
		case CRSF_UART_PK_LEN:
			{
				CRSF_UART_RCV.b8[_crsf_uart_dt_cnt++] = _dt;

				if((_dt >= CRSF_RCV_LEN_MIN) && (_dt <= CRSF_RCV_LEN_MAX))
				{
					_crsf_uart_pk_seq = CRSF_UART_PK_DATA;
				}
				else
				{
					CRSF_RCV_DATA.DIAG_LEN_ERR_CNT++;
					return CRSF_PK_RESULT_RESCAN;
				}
			}
			break;
		case CRSF_UART_PK_DATA:
			{
				CRSF_UART_RCV.b8[_crsf_uart_dt_cnt++] = _dt;

				// ADDR + LEN + (TYPE + PAYLOAD) : CRC 직전까지 수신
				if(_crsf_uart_dt_cnt >= (CRSF_UART_RCV.CMD.LEN + 1))
				{
					_crsf_uart_pk_seq = CRSF_UART_PK_CRC;
				}
			}
			break;
		case CRSF_UART_PK_CRC:
			{
				if(_crsf_crc8((uint8_t *)&CRSF_UART_RCV.b8[2], (uint8_t)(CRSF_UART_RCV.CMD.LEN - 1)) == _dt)
				{
					_crsf_pk_accept(now);

					//Packet Reset
					_crsf_pk_reset();
				}
				else
				{
					CRSF_UART_RCV.b8[_crsf_uart_dt_cnt++] = _dt;

					CRSF_RCV_DATA.DIAG_CRC_ERR_CNT++;
					return CRSF_PK_RESULT_RESCAN;
				}
			}
			break;
	}
	return CRSF_PK_RESULT_NONE;
}

void CRSF_Reset_Receiver(void)
{
	_crsf_pk_reset();
	_crsf_uart_last_byte_tick = HAL_GetTick();
}

void CRSF_Received_data(uint8_t _dt)
{
	uint8_t rescan_buf[CRSF_RCV_PK_MAX_SIZE];
	uint16_t rescan_cnt = 0;
	uint16_t rescan_idx = 0;
	uint16_t keep_cnt;
	uint16_t pend_cnt;
	uint32_t now = HAL_GetTick();

	if((uint32_t)(now - _crsf_uart_last_byte_tick) > CRSF_RCV_BYTE_TIMEOUT_MS)
	{
		_crsf_pk_reset();
	}
	_crsf_uart_last_byte_tick = now;

	while(1)
	{
		if(CRSF_PK_RESULT_RESCAN == _crsf_pk_proc(_dt, now))
		{
			// 첫 바이트(ADDR)만 버리고, 나머지 수신 데이터를 처음부터 다시 검색 (바이트 유실/손상 재동기화)
			keep_cnt = _crsf_uart_dt_cnt - 1;
			pend_cnt = rescan_cnt - rescan_idx;
			memmove(&rescan_buf[keep_cnt], &rescan_buf[rescan_idx], pend_cnt);
			memcpy(rescan_buf, (uint8_t *)&CRSF_UART_RCV.b8[1], keep_cnt);
			rescan_cnt = keep_cnt + pend_cnt;
			rescan_idx = 0;

			_crsf_pk_reset();
		}

		if(rescan_idx >= rescan_cnt)
		{
			break;
		}
		_dt = rescan_buf[rescan_idx++];
	}
}


// ===================================== TX ===================================== //

// [미사용] 표준 CRSF 타입 빅엔디안 변환 (표준 타입 case 와 함께 사용, tz_serial_CRSF.h 끝 주석 참고)
//static uint8_t _crsf_put_u8(uint8_t *p, uint8_t v)
//{
//	p[0] = v;
//	return 1;
//}
//static uint8_t _crsf_put_u16_be(uint8_t *p, uint16_t v)
//{
//	p[0] = (uint8_t)(v >> 8);
//	p[1] = (uint8_t)(v);
//	return 2;
//}
//static uint8_t _crsf_put_u24_be(uint8_t *p, uint32_t v)
//{
//	p[0] = (uint8_t)(v >> 16);
//	p[1] = (uint8_t)(v >> 8);
//	p[2] = (uint8_t)(v);
//	return 3;
//}
//static uint8_t _crsf_put_u32_be(uint8_t *p, uint32_t v)
//{
//	p[0] = (uint8_t)(v >> 24);
//	p[1] = (uint8_t)(v >> 16);
//	p[2] = (uint8_t)(v >> 8);
//	p[3] = (uint8_t)(v);
//	return 4;
//}

// 송신 프레임 생성 : snd 의 TYPE 값을 pk 에 [ADDR][LEN][TYPE][PAYLOAD][CRC] 로 만든다.
//  사용자 타입 0x7F AGRIBOT 만 지원 (바이트 배열 그대로 복사)
//  반환 = 전송할 바이트 수 (pk->b8[0] 부터), 0 = 미지원 TYPE
//  pk 는 DMA 송신 버퍼로 그대로 사용하므로, 송신 완료 전에는 다시 만들지 않는다.
uint8_t CRSF_Generate_Packet(uint8_t type, const st_CRSF_SND *snd, pun_CRSF_UART_PK pk)
{
	uint8_t *p;
	uint8_t n = 0;
//	uint8_t i;								// [미사용] 0x21 FLIGHT_MODE 문자열

	if((snd == 0x00) || (pk == 0x00))	{return 0;}

	p = pk->CMD.DATA;

	switch(type)
	{
		// [미사용] 표준 CRSF 타입 (0x02 / 0x08 / 0x1E / 0x21) : 사용 시 주석 해제 (i 변수, 변환 함수, 헤더 구조체 함께)
//		case CRSF_UART_TYPE_GPS:
//			{
//				n += _crsf_put_u32_be(&p[n], (uint32_t)snd->GPS.LATITUDE);
//				n += _crsf_put_u32_be(&p[n], (uint32_t)snd->GPS.LONGITUDE);
//				n += _crsf_put_u16_be(&p[n], snd->GPS.GROUNDSPEED);
//				n += _crsf_put_u16_be(&p[n], snd->GPS.HEADING);
//				n += _crsf_put_u16_be(&p[n], snd->GPS.ALTITUDE);
//				n += _crsf_put_u8(&p[n], snd->GPS.SATELLITES);
//			}
//			break;
//		case CRSF_UART_TYPE_BATTERY_SENSOR:
//			{
//				n += _crsf_put_u16_be(&p[n], snd->BATTERY.VOLTAGE);
//				n += _crsf_put_u16_be(&p[n], snd->BATTERY.CURRENT);
//				n += _crsf_put_u24_be(&p[n], snd->BATTERY.CAPACITY);
//				n += _crsf_put_u8(&p[n], snd->BATTERY.REMAINING);
//			}
//			break;
//		case CRSF_UART_TYPE_ATTITUDE:
//			{
//				n += _crsf_put_u16_be(&p[n], (uint16_t)snd->ATTITUDE.PITCH);
//				n += _crsf_put_u16_be(&p[n], (uint16_t)snd->ATTITUDE.ROLL);
//				n += _crsf_put_u16_be(&p[n], (uint16_t)snd->ATTITUDE.YAW);
//			}
//			break;
//		case CRSF_UART_TYPE_FLIGHT_MODE:
//			{
//				for(i = 0; (i < (CRSF_SND_FLIGHT_MODE_TEXT_MAX - 1)) && (snd->FLIGHT_MODE.TEXT[i] != '\0'); i++)
//				{
//					p[n++] = (uint8_t)snd->FLIGHT_MODE.TEXT[i];
//				}
//				p[n++] = '\0';
//			}
//			break;
		case CRSF_UART_TYPE_AGRIBOT:
			{
				memcpy(&p[n], &snd->AGRIBOT, sizeof(snd->AGRIBOT));
				n += (uint8_t)sizeof(snd->AGRIBOT);
			}
			break;
		default:
			return 0;
	}

	pk->CMD.ADDR = CRSF_ADDR_FLIGHT_CONTROLLER;
	pk->CMD.LEN = (uint8_t)(n + 2);						// TYPE + PAYLOAD + CRC
	pk->CMD.TYPE = type;
	p[n] = _crsf_crc8(&pk->b8[2], (uint8_t)(n + 1));	// CRC : TYPE ~ PAYLOAD

	return (uint8_t)(n + 4);							// ADDR + LEN + TYPE + PAYLOAD + CRC
}
