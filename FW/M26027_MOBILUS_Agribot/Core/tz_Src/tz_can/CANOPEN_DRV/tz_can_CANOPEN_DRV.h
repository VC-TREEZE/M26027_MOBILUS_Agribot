#ifndef __TZ_CAN_CANOPEN_DRV_H_
#define __TZ_CAN_CANOPEN_DRV_H_


// 공통 타입 헤더 : common_ot_util.h -> tz_can.h -> 본 헤더 순서로 포함되므로
// 타입 정의가 Active 헤더보다 먼저 오도록 기본 헤더만 포함한다.
#include <stdint.h>
#include <string.h>
#include "main.h"

/*
 * 구동 모터 드라이버 CANopen 공통 정의 (4채널 공용)
 *  - 드라이버 : AKELC AQMD6030BLS-E2 (CiA301 제한 지원, CiA402 미지원, 홀센서 BLDC)
 *  - 기구     : 극수 P = 20, 감속비 G = 5:1  ->  지령 1 = 0.1Hz = 모터 0.1RPM = 바퀴 0.02RPM
 *  - 근거     : 20261113_M26027_구동모터_CAN통신정리.md, 구동모터_CAN_명령_시퀀스_2.md (v0.3),
 *               M26027_Driving_CANopen_4CH_N5to8.dbc
 *  - 통신     : CAN2(전륜 FL/FR) / CAN3(후륜 RL/RR), 같은 축 조향과 같은 버스, 500kbps, 11bit 표준 ID, Node 5~8
 *  - 제어     : RPDO1(모드/지령값/위치기준/목표위치), RPDO2(가속/감속/최대속도)
 *               TPDO1(위치/정류주파수), TPDO2(상전류/전원전류/PWM/온도), TPDO3(고장/스톨/모드/오류)
 */


/* ---------------------------------------------------------------------------
 * Node ID (채널별) : 조향(1~4)과 ID 대역 분리
 * ------------------------------------------------------------------------- */
#define CANOPEN_DRV_FL					0x05
#define CANOPEN_DRV_FR					0x06
#define CANOPEN_DRV_RL					0x07
#define CANOPEN_DRV_RR					0x08


/* ---------------------------------------------------------------------------
 * CAN 채널 : 축별 분리 (전륜 FL/FR = CAN2, 후륜 RL/RR = CAN3)
 *  - 같은 축의 조향(Node 1~4)과 Tx FIFO 3개 공유 -> 송신 전 여유 확인
 *  - 송신 함수는 node 로 버스를 고른다 (호출 측 변경 없음)
 *  - 채널 변경 시 아래 정의와 tz_can.c RXCANx 호출 위치만 바꾼다.
 * ------------------------------------------------------------------------- */
#define CANOPEN_DRV_FRONT_CAN_HANDLE		hfdcan2
#define CANOPEN_DRV_FRONT_CAN_WRITE(ID, LEN, DT)	TXCAN2(ID, LEN, DT)
#define CANOPEN_DRV_REAR_CAN_HANDLE			hfdcan3
#define CANOPEN_DRV_REAR_CAN_WRITE(ID, LEN, DT)	TXCAN3(ID, LEN, DT)
#define CANOPEN_DRV_IS_FRONT(node)			(((node) == CANOPEN_DRV_FL) || ((node) == CANOPEN_DRV_FR))


/* ---------------------------------------------------------------------------
 * COB-ID (+ Node ID)
 * ------------------------------------------------------------------------- */
#define CANOPEN_DRV_COB_NMT				0x000
#define CANOPEN_DRV_COB_EMCY			0x080
#define CANOPEN_DRV_COB_TPDO1			0x180		// 드라이버 -> 마스터 : 위치 / 정류주파수(속도)
#define CANOPEN_DRV_COB_RPDO1			0x200		// 마스터 -> 드라이버 : 모드 / 지령값 / 위치기준 / 목표위치
#define CANOPEN_DRV_COB_TPDO2			0x280		// 드라이버 -> 마스터 : 상전류 / 전원전류 / PWM / 온도
#define CANOPEN_DRV_COB_RPDO2			0x300		// 마스터 -> 드라이버 : 가속 / 감속 / 최대속도
#define CANOPEN_DRV_COB_TPDO3			0x380		// 드라이버 -> 마스터 : 고장 / 스톨 / 모드 / 오류
#define CANOPEN_DRV_COB_SDO_RESP		0x580		// 드라이버 -> 마스터 : SDO 응답
#define CANOPEN_DRV_COB_SDO_REQ			0x600		// 마스터 -> 드라이버 : SDO 요청
#define CANOPEN_DRV_COB_HEARTBEAT		0x700		// 드라이버 -> 마스터 : Boot-up / Heartbeat


/* ---------------------------------------------------------------------------
 * NMT
 * ------------------------------------------------------------------------- */
#define CANOPEN_DRV_NMT_START			0x01
#define CANOPEN_DRV_NMT_STOP			0x02
#define CANOPEN_DRV_NMT_PRE_OPERATION	0x80
#define CANOPEN_DRV_NMT_RESET_NODE		0x81
#define CANOPEN_DRV_NMT_RESET_COMM		0x82

// Heartbeat 상태값
#define CANOPEN_DRV_HB_BOOT_UP			0x00
#define CANOPEN_DRV_HB_STOPPED			0x04
#define CANOPEN_DRV_HB_OPERATIONAL		0x05
#define CANOPEN_DRV_HB_PRE_OPERATIONAL	0x7F


/* ---------------------------------------------------------------------------
 * SDO Command Specifier
 * ------------------------------------------------------------------------- */
#define CANOPEN_DRV_SDO_WRITE_1			0x2F
#define CANOPEN_DRV_SDO_WRITE_2			0x2B
#define CANOPEN_DRV_SDO_WRITE_3			0x27
#define CANOPEN_DRV_SDO_WRITE_4			0x23
#define CANOPEN_DRV_SDO_READ			0x40

#define CANOPEN_DRV_SDO_RESP_WRITE_OK	0x60
#define CANOPEN_DRV_SDO_RESP_READ_MASK	0xE0		// 0x4F/0x4B/0x47/0x43 -> 0x40
#define CANOPEN_DRV_SDO_RESP_READ_OK	0x40
#define CANOPEN_DRV_SDO_RESP_ABORT		0x80

// SDO 전송 결과
#define CANOPEN_DRV_SDO_BUSY			0
#define CANOPEN_DRV_SDO_DONE			1
#define CANOPEN_DRV_SDO_ABORT			2
#define CANOPEN_DRV_SDO_TIMEOUT			3

#define CANOPEN_DRV_SDO_TIMEOUT_MS		(100U)		// 응답 대기
#define CANOPEN_DRV_SDO_RETRY_MAX		(2U)		// 응답 없음 재시도 횟수

// SDO Abort 중단코드 (Init 대체 송신 판단용)
#define CANOPEN_DRV_ABORT_PDO_MAP		(0x06040041UL)	// PDO 매핑 불가 / 길이 불일치
#define CANOPEN_DRV_ABORT_LEN			(0x06070010UL)	// 데이터 길이 불일치
#define CANOPEN_DRV_ABORT_LEN_HIGH		(0x06070012UL)	// 데이터 길이 큼
#define CANOPEN_DRV_ABORT_LEN_LOW		(0x06070013UL)	// 데이터 길이 작음

// SDO 데이터 4바이트 (하위 바이트 먼저)
#define CANOPEN_DRV_U32_BYTES(v)		{(uint8_t)((uint32_t)(v)), (uint8_t)((uint32_t)(v) >> 8), (uint8_t)((uint32_t)(v) >> 16), (uint8_t)((uint32_t)(v) >> 24)}
// PDO 매핑 항목 : 인덱스(16) | 서브(8) | 비트 길이(8)
#define CANOPEN_DRV_PDO_MAP(idx, sub, bits)	(((uint32_t)(idx) << 16) | ((uint32_t)(sub) << 8) | (uint32_t)(bits))
// PDO COB-ID bit31 = 1 : PDO 정지
#define CANOPEN_DRV_PDO_COB_INVALID		(0x80000000UL)


/* ---------------------------------------------------------------------------
 * 드라이버 객체
 * ------------------------------------------------------------------------- */
#define DRV_OBJ_CTRL_MODE				0x2000		// U8  제어 모드
#define DRV_OBJ_CTRL_VALUE				0x2001		// S16 지령값 (속도 0.1Hz / 토크 0.01A / 듀티 0.1%)
#define DRV_OBJ_POS_REF					0x2002		// U8  위치 기준 0:절대 1:상대 (속도/토크 모드 미사용)
#define DRV_OBJ_TARGET_POS				0x2003		// S32 목표 위치 (속도/토크 모드 미사용)
#define DRV_OBJ_ACC						0x2006		// 가속도 0.1Hz/s (SDO 2B, Abort 시 4B 자동 재송신 / RPDO2 16비트 매핑)
#define DRV_OBJ_DEC						0x2007		// 감속도 0.1Hz/s
#define DRV_OBJ_MAX_SPEED				0x2008		// 최대 속도 0.1Hz (SDO 32비트 0x23 쓰기 실측 확정)
#define DRV_OBJ_PHASE_CURRENT			0x2100		// U16 모터 상전류 0.01A (부호 없음) : 토크 크기 (토크 객체 없음, 매뉴얼 1.3.6)
#define DRV_OBJ_OUTPUT_PWM				0x2101		// S16 출력 PWM 0.1% (-1000~1000) : 부호 = 출력 방향
#define DRV_OBJ_COMM_FREQ				0x2102		// S32 정류 주파수 0.1Hz (부호 있음, 16비트 매핑 사례 있음)
#define DRV_OBJ_POSITION				0x2105		// S32 홀 위치 카운트
#define DRV_OBJ_BUS_CURRENT				0x210C		// U16 전원(배터리) 전류 0.01A (부호 없음)
#define DRV_OBJ_TEMP					0x210F		// U16 파워 소자 근처 온도 0.1°C (매뉴얼 7.6.2 표에는 0x021F 오기)
#define DRV_OBJ_STALL					0x2111		// U8  스톨 상태
#define DRV_OBJ_FAULT					0x2112		// U8  고장 상태
#define DRV_OBJ_ERR_REGISTER			0x1001		// U8  오류 레지스터
#define DRV_OBJ_REG_MAX_CURRENT			0x406B		// 레지스터 0x006B 최대 부하전류 0.01A (PC 설정 24.50A)
#define DRV_OBJ_REG_BRAKE_CURRENT		0x406C		// 레지스터 0x006C 최대 제동전류 0.01A (PC 설정 6.00A, 0x11 비상제동에 사용)
#define DRV_OBJ_REG_SPEED_X10			0x4077		// 레지스터 0x0077 속도 x10 (0 = 해제, 1 = 0.1Hz)
#define DRV_OBJ_REG_LOCK_CURRENT		0x4078		// 레지스터 0x0078 정지 자가잠금 전류 0.01A (PC 설정 3.00A)
#define DRV_OBJ_REG_COMM_STOP_TIME		0x4095		// 레지스터 0x0095 통신 단절 정지 시간 (0 = OFF)

// 제어 모드 (0x2000)
#define DRV_HW_MODE_DUTY				0x00		// 듀티 개루프 (사용 안 함)
#define DRV_HW_MODE_SPEED				0x01		// 속도 폐루프 : 지령 0.1Hz
#define DRV_HW_MODE_CURRENT				0x02		// 토크(전류) : 지령 0.01A
#define DRV_HW_MODE_POSITION			0x03		// 위치 폐루프 (상대 위치 제어/자리 유지)
#define DRV_HW_MODE_STOP				0x10		// 정상 정지 (감속 후 자가잠금 전류로 유지)
#define DRV_HW_MODE_EMG_STOP			0x11		// 비상 제동 (최대 제동전류 0x406C로 역토크 제동)
#define DRV_HW_MODE_FREE_STOP			0x12		// 자유 정지 (출력 차단, 경사지 금지)

// 위치 기준 (0x2002)
#define DRV_HW_POS_REF_ABS				0x00
#define DRV_HW_POS_REF_REL				0x01

// 고장 상태 (0x2112)
#define DRV_HW_FAULT_NONE				0
#define DRV_HW_FAULT_NOT_LEARNED		1
#define DRV_HW_FAULT_STALL				2
#define DRV_HW_FAULT_HALL				3
#define DRV_HW_FAULT_OVER_CURRENT		6
#define DRV_HW_FAULT_OVER_TEMP			7
#define DRV_HW_FAULT_OVER_VOLT			8
#define DRV_HW_FAULT_UNDER_VOLT			9
#define DRV_HW_FAULT_SHORT				10


/* ---------------------------------------------------------------------------
 * 프레임 구조
 * ------------------------------------------------------------------------- */
#pragma pack(push, 1)

// SDO 요청/응답 (0x600+N / 0x580+N)
typedef struct tag_st_DRV_SDO
{
	uint8_t cs;				// Command specifier
	uint16_t index;
	uint8_t sub;
	uint8_t data[4];		// 하위 바이트 먼저 (응답 Abort 시 중단코드)
}st_DRV_SDO;
typedef union tag_un_DRV_SDO
{
	st_DRV_SDO CMD;
	uint8_t b8[8];
}un_DRV_SDO, *pun_DRV_SDO;

// TPDO1 (0x180+N) : 0x2105 위치 / 0x2102 정류주파수
//  - 정류주파수 32비트 매핑 시 DLC 8, 16비트 매핑(대체) 시 DLC 6 -> 수신부에서 int32로 부호 확장
typedef struct tag_st_DRV_TPDO1
{
	int32_t position;		// 홀 카운트
	int32_t speed_01hz;		// 0.1Hz (부호 있음) : 바퀴 RPM = speed_01hz * 0.02
}st_DRV_TPDO1;
typedef union tag_un_DRV_TPDO1
{
	st_DRV_TPDO1 CMD;
	uint8_t b8[8];
}un_DRV_TPDO1;

// TPDO2 (0x280+N) : 0x2100 상전류 / 0x210C 전원전류 / 0x2101 출력 PWM / 0x210F 온도
typedef struct tag_st_DRV_TPDO2
{
	uint16_t phase_curr_001a;	// 모터 상전류 0.01A (부호 없음 -> 방향은 PWM/속도로 판단) : 토크 크기
	uint16_t bus_curr_001a;		// 전원(배터리) 전류 0.01A (부호 없음)
	int16_t pwm_01pct;			// 출력 PWM 0.1% (-1000~1000, 드라이버 원시 방향)
	uint16_t temp_01c;			// 파워 소자 근처 온도 0.1°C
}st_DRV_TPDO2;
typedef union tag_un_DRV_TPDO2
{
	st_DRV_TPDO2 CMD;
	uint8_t b8[8];
}un_DRV_TPDO2;

// TPDO3 (0x380+N) : 0x2112 고장 / 0x2111 스톨 / 0x2000 모드 / 0x1001 오류
typedef struct tag_st_DRV_TPDO3
{
	uint8_t fault;			// DRV_HW_FAULT_*
	uint8_t stall;			// 0:없음 1:정회전 스톨 2:역회전 스톨
	uint8_t mode;			// 현재 제어 모드 (0x2000 에코)
	uint8_t err_register;	// 0x1001 오류 레지스터
}st_DRV_TPDO3;
typedef union tag_un_DRV_TPDO3
{
	st_DRV_TPDO3 CMD;
	uint8_t b8[4];
}un_DRV_TPDO3;

// RPDO1 (0x200+N) : 0x2000 / 0x2001 / 0x2002 / 0x2003
typedef struct tag_st_DRV_RPDO1
{
	uint8_t mode;			// 제어 모드
	int16_t value;			// 속도 0.1Hz / 토크 0.01A
	uint8_t pos_ref;		// 위치 기준 (00 절대 / 01 상대)
	int32_t target_pos;		// 목표 위치/상대 이동량 (홀 카운트)
}st_DRV_RPDO1;
typedef union tag_un_DRV_RPDO1
{
	st_DRV_RPDO1 CMD;
	uint8_t b8[8];
}un_DRV_RPDO1;

// RPDO2 (0x300+N) : 0x2006 / 0x2007 / 0x2008
typedef struct tag_st_DRV_RPDO2
{
	uint16_t acc;			// 0.1Hz/s
	uint16_t dec;			// 0.1Hz/s
	uint16_t max_speed;		// 0.1Hz
}st_DRV_RPDO2;
typedef union tag_un_DRV_RPDO2
{
	st_DRV_RPDO2 CMD;
	uint8_t b8[6];
}un_DRV_RPDO2;


// 채널별 수신 데이터
typedef struct tag_st_CANOPEN_DRV_RCV
{
	uint8_t IS_READY;				// Boot-up/Heartbeat 수신
	uint8_t nmt_state;				// Heartbeat 상태값
	uint8_t ALIVE_heartbeat;
	uint32_t live_count;			// TPDO 수신 카운트

	un_DRV_TPDO1 tpdo1;
	uint8_t IS_RD_tpdo1;
	uint8_t ALIVE_tpdo1;
	uint32_t TIMER_tpdo1;

	un_DRV_TPDO2 tpdo2;
	uint8_t IS_RD_tpdo2;
	uint8_t ALIVE_tpdo2;
	uint32_t TIMER_tpdo2;

	un_DRV_TPDO3 tpdo3;
	uint8_t IS_RD_tpdo3;
	uint8_t ALIVE_tpdo3;
	uint32_t TIMER_tpdo3;

	un_DRV_SDO sdo_resp;
	uint8_t IS_RD_sdo_resp;
	uint8_t ALIVE_sdo_resp;
}st_CANOPEN_DRV_RCV, *pst_CANOPEN_DRV_RCV;


// SDO 전송 상태 (요청 1건 송신 -> 응답 대기)
typedef struct tag_st_CANOPEN_DRV_SDO_CTX
{
	uint8_t step;
	uint8_t retry;
	uint8_t alive;					// 송신 시점의 응답 ALIVE
	uint32_t start_tick;
	un_DRV_SDO resp;				// 마지막 정상 응답
	uint32_t abort_code;			// 마지막 Abort 중단코드
}st_CANOPEN_DRV_SDO_CTX, *pst_CANOPEN_DRV_SDO_CTX;

#pragma pack(pop)


/* ---------------------------------------------------------------------------
 * 채널별 수신 데이터
 * ------------------------------------------------------------------------- */
extern volatile st_CANOPEN_DRV_RCV CANOPEN_DRV_FL_RCV_DATA;
extern st_CANOPEN_DRV_RCV CANOPEN_DRV_FL_PARSING_DATA;
extern volatile st_CANOPEN_DRV_RCV CANOPEN_DRV_FR_RCV_DATA;
extern st_CANOPEN_DRV_RCV CANOPEN_DRV_FR_PARSING_DATA;
extern volatile st_CANOPEN_DRV_RCV CANOPEN_DRV_RL_RCV_DATA;
extern st_CANOPEN_DRV_RCV CANOPEN_DRV_RL_PARSING_DATA;
extern volatile st_CANOPEN_DRV_RCV CANOPEN_DRV_RR_RCV_DATA;
extern st_CANOPEN_DRV_RCV CANOPEN_DRV_RR_PARSING_DATA;

void RXCAN_CANOPEN_DRV_FL(FDCAN_RxHeaderTypeDef *head, uint8_t *receive);
void RXCAN_CANOPEN_DRV_FR(FDCAN_RxHeaderTypeDef *head, uint8_t *receive);
void RXCAN_CANOPEN_DRV_RL(FDCAN_RxHeaderTypeDef *head, uint8_t *receive);
void RXCAN_CANOPEN_DRV_RR(FDCAN_RxHeaderTypeDef *head, uint8_t *receive);


/* ---------------------------------------------------------------------------
 * 송신 공통 함수 (TX FIFO 여유 없으면 false -> 호출 측에서 다음 루프 재시도)
 * ------------------------------------------------------------------------- */
uint8_t CANOPEN_DRV_Tx_Ready(uint8_t node);
uint8_t CANOPEN_DRV_NMT_Write(uint8_t node, uint8_t nmt_cmd);
uint8_t CANOPEN_DRV_SDO_Write(uint8_t node, const un_DRV_SDO *cmd);
uint8_t CANOPEN_DRV_RPDO1_Write(uint8_t node, const un_DRV_RPDO1 *pdo);
uint8_t CANOPEN_DRV_RPDO2_Write(uint8_t node, const un_DRV_RPDO2 *pdo);

void CANOPEN_DRV_SDO_Make(un_DRV_SDO *cmd, uint8_t cs, uint16_t index, uint8_t sub, uint32_t value);
uint32_t CANOPEN_DRV_SDO_Get_Value(const un_DRV_SDO *resp);

void CANOPEN_DRV_SDO_Reset(pst_CANOPEN_DRV_SDO_CTX ctx);
uint8_t CANOPEN_DRV_SDO_Transfer(uint8_t node, pst_CANOPEN_DRV_SDO_CTX ctx, const un_DRV_SDO *req, const st_CANOPEN_DRV_RCV *par);


#endif // __TZ_CAN_CANOPEN_DRV_H_
