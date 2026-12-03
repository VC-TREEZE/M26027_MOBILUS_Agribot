#ifndef __TZ_CAN_CANOPEN_STR_H_
#define __TZ_CAN_CANOPEN_STR_H_


// 공통 타입 헤더 : common_ot_util.h -> tz_can.h -> 본 헤더 순서로 포함되므로
// 타입 정의가 Active 헤더보다 먼저 오도록 기본 헤더만 포함한다.
#include <stdint.h>
#include <string.h>
#include "main.h"

/*
 * 조향 모터 드라이버 CANopen 공통 정의 (4채널 공용)
 *  - 드라이버 : AKELC AQMD6008NS-TBE (CiA301 제한 지원, CiA402 미지원)
 *  - 근거     : 20261113_M26027_조향모터_CAN통신정리.docx
 *  - 통신     : CAN2(전륜 FL/FR) / CAN3(후륜 RL/RR), 500kbps, 11bit 표준 ID
 *  - 제어     : RPDO1(모드/지령값/위치기준/목표위치), RPDO2(가속/감속/최대속도)
 *               TPDO1(위치/회전속도), TPDO2(전류/위치완료/스톨/고장/리밋/모드/오류)
 */


/* ---------------------------------------------------------------------------
 * Node ID (채널별)
 * ------------------------------------------------------------------------- */
#define CANOPEN_STR_FL					0x01
#define CANOPEN_STR_FR					0x02
#define CANOPEN_STR_RL					0x03
#define CANOPEN_STR_RR					0x04


/* ---------------------------------------------------------------------------
 * CAN 채널 : 축별 분리 (전륜 FL/FR = CAN2, 후륜 RL/RR = CAN3)
 *  - 같은 축의 구동(Node 5~8)과 버스 공유 -> 송신 전 Tx FIFO 여유 확인
 *  - 송신 함수는 node 로 버스를 고른다 (호출 측 변경 없음)
 * ------------------------------------------------------------------------- */
#define CANOPEN_STR_FRONT_CAN_HANDLE		hfdcan2
#define CANOPEN_STR_FRONT_CAN_WRITE(ID, LEN, DT)	TXCAN2(ID, LEN, DT)

#define CANOPEN_STR_REAR_CAN_HANDLE			hfdcan3
#define CANOPEN_STR_REAR_CAN_WRITE(ID, LEN, DT)	TXCAN3(ID, LEN, DT)

#define CANOPEN_STR_IS_FRONT(node)			(((node) == CANOPEN_STR_FL) || ((node) == CANOPEN_STR_FR))


/* ---------------------------------------------------------------------------
 * COB-ID (+ Node ID)
 * ------------------------------------------------------------------------- */
#define CANOPEN_STR_COB_NMT				0x000
#define CANOPEN_STR_COB_EMCY			0x080
#define CANOPEN_STR_COB_TPDO1			0x180		// 드라이버 -> 마스터 : 위치 / 회전속도
#define CANOPEN_STR_COB_RPDO1			0x200		// 마스터 -> 드라이버 : 모드 / 지령값 / 위치기준 / 목표위치
#define CANOPEN_STR_COB_TPDO2			0x280		// 드라이버 -> 마스터 : 전류 / 상태
#define CANOPEN_STR_COB_RPDO2			0x300		// 마스터 -> 드라이버 : 가속 / 감속 / 최대속도
#define CANOPEN_STR_COB_SDO_RESP		0x580		// 드라이버 -> 마스터 : SDO 응답
#define CANOPEN_STR_COB_SDO_REQ			0x600		// 마스터 -> 드라이버 : SDO 요청
#define CANOPEN_STR_COB_HEARTBEAT		0x700		// 드라이버 -> 마스터 : Boot-up / Heartbeat


/* ---------------------------------------------------------------------------
 * NMT
 * ------------------------------------------------------------------------- */
#define CANOPEN_STR_NMT_START			0x01
#define CANOPEN_STR_NMT_STOP			0x02
#define CANOPEN_STR_NMT_PRE_OPERATION	0x80
#define CANOPEN_STR_NMT_RESET_NODE		0x81
#define CANOPEN_STR_NMT_RESET_COMM		0x82

// Heartbeat 상태값
#define CANOPEN_STR_HB_BOOT_UP			0x00
#define CANOPEN_STR_HB_STOPPED			0x04
#define CANOPEN_STR_HB_OPERATIONAL		0x05
#define CANOPEN_STR_HB_PRE_OPERATIONAL	0x7F


/* ---------------------------------------------------------------------------
 * SDO Command Specifier
 * ------------------------------------------------------------------------- */
#define CANOPEN_STR_SDO_WRITE_1			0x2F
#define CANOPEN_STR_SDO_WRITE_2			0x2B
#define CANOPEN_STR_SDO_WRITE_3			0x27
#define CANOPEN_STR_SDO_WRITE_4			0x23
#define CANOPEN_STR_SDO_READ			0x40

#define CANOPEN_STR_SDO_RESP_WRITE_OK	0x60
#define CANOPEN_STR_SDO_RESP_READ_MASK	0xE0		// 0x4F/0x4B/0x47/0x43 -> 0x40
#define CANOPEN_STR_SDO_RESP_READ_OK	0x40
#define CANOPEN_STR_SDO_RESP_ABORT		0x80

// SDO 전송 결과
#define CANOPEN_STR_SDO_BUSY			0
#define CANOPEN_STR_SDO_DONE			1
#define CANOPEN_STR_SDO_ABORT			2
#define CANOPEN_STR_SDO_TIMEOUT			3

#define CANOPEN_STR_SDO_TIMEOUT_MS		(100U)		// 응답 대기 (docx 권장)
#define CANOPEN_STR_SDO_RETRY_MAX		(2U)		// 응답 없음 재시도 횟수

// SDO 데이터 4바이트 (하위 바이트 먼저)
#define CANOPEN_STR_U32_BYTES(v)		{(uint8_t)((uint32_t)(v)), (uint8_t)((uint32_t)(v) >> 8), (uint8_t)((uint32_t)(v) >> 16), (uint8_t)((uint32_t)(v) >> 24)}
// PDO 매핑 항목 : 인덱스(16) | 서브(8) | 비트 길이(8)
#define CANOPEN_STR_PDO_MAP(idx, sub, bits)	(((uint32_t)(idx) << 16) | ((uint32_t)(sub) << 8) | (uint32_t)(bits))
// PDO COB-ID bit31 = 1 : PDO 정지
#define CANOPEN_STR_PDO_COB_INVALID		(0x80000000UL)


/* ---------------------------------------------------------------------------
 * 드라이버 객체
 * ------------------------------------------------------------------------- */
#define STR_OBJ_CTRL_MODE				0x2000		// U8  제어 모드
#define STR_OBJ_CTRL_VALUE				0x2001		// S16 지령값 (모드별 의미 상이)
#define STR_OBJ_POS_REF					0x2002		// U8  위치 기준 0:절대 1:상대
#define STR_OBJ_TARGET_POS				0x2003		// S32 목표 위치 (count)
#define STR_OBJ_ACC						0x2006		// U32(SDO 4바이트 쓰기) / RPDO2 16비트 매핑 가속도 RPM/s
#define STR_OBJ_DEC						0x2007		// U32(SDO 4바이트 쓰기) / RPDO2 16비트 매핑 감속도 RPM/s
#define STR_OBJ_MAX_SPEED				0x2008		// U32(SDO 4바이트 쓰기) / RPDO2 16비트 매핑 최대 속도 RPM
#define STR_OBJ_REG_WORK_CURRENT		0x4087		// 레지스터 0x0087 작업(최대) 전류 0.01A
#define STR_OBJ_REG_BRAKE_CURRENT		0x4088		// 레지스터 0x0088 제동 전류 0.01A
#define STR_OBJ_REG_COMM_STOP_TIME		0x408E		// 레지스터 0x008E 통신 단절 정지 시간
#define STR_OBJ_REG_STROKE				0x40C2		// 레지스터 0x00C2 전체 스트로크 (읽기 응답 4바이트 0x43, 32비트 한 번에)
#define STR_OBJ_REG_RESET_CMD			0x40CF		// 레지스터 0x00CF 리셋(원점) 명령

// 제어 모드 (0x2000)
#define STR_DRV_MODE_DUTY				0x00		// 듀티 (사용 안 함)
#define STR_DRV_MODE_SPEED				0x01		// 속도 : 외부 측속(엔코더) 폐루프, 지령 RPM
#define STR_DRV_MODE_CURRENT			0x02		// 토크 : 전류 제어, 지령 0.01A
#define STR_DRV_MODE_POSITION			0x03		// 위치 : 지령 = 이동 속도 RPM, 목표 = 0x2003
#define STR_DRV_MODE_SPEED_SENSORLESS	0x04		// 자율 측속 속도 (사용 안 함)
#define STR_DRV_MODE_STOP				0x10		// 정상 정지
#define STR_DRV_MODE_EMG_STOP			0x11		// 비상 정지
#define STR_DRV_MODE_FREE_STOP			0x12		// 자유 정지 (유지력 없음)

// 위치 기준 (0x2002)
#define STR_DRV_POS_REF_ABS				0x00
#define STR_DRV_POS_REF_REL				0x01

// 리셋(원점) 명령 (0x40CF)
#define STR_DRV_RESET_CANCEL			0x01
#define STR_DRV_RESET_SQ1				0x02
#define STR_DRV_RESET_SQ2				0x03
#define STR_DRV_RESET_MEASURE_STROKE	0x04


/* ---------------------------------------------------------------------------
 * 브레이크 (전원 OFF 시 조향 좌우 움직임 방지용)
 *  - 현재 모터/드라이버(AQMD6008NS-TBE)는 브레이크 전용 객체가 없고 BRK 단자
 *    출력 조건도 미확인 -> Disable.
 *  - 브레이크 타입 모터/드라이버 적용 시 ENABLE로 변경하고 제어 코드를 구현한다.
 * ------------------------------------------------------------------------- */
#define CANOPEN_STR_BRAKE_DISABLE		0
#define CANOPEN_STR_BRAKE_ENABLE		1
#define CANOPEN_STR_BRAKE_USE			CANOPEN_STR_BRAKE_DISABLE


/* ---------------------------------------------------------------------------
 * 프레임 구조
 * ------------------------------------------------------------------------- */
#pragma pack(push, 1)

// SDO 요청/응답 (0x600+N / 0x580+N)
typedef struct tag_st_STR_SDO
{
	uint8_t cs;				// Command specifier
	uint16_t index;
	uint8_t sub;
	uint8_t data[4];		// 하위 바이트 먼저 (응답 Abort 시 중단코드)
}st_STR_SDO;
typedef union tag_un_STR_SDO
{
	st_STR_SDO CMD;
	uint8_t b8[8];
}un_STR_SDO, *pun_STR_SDO;

// TPDO1 (0x180+N) : 0x2105 위치 / 0x210A 모터 회전속도
typedef struct tag_st_STR_TPDO1
{
	int32_t position;		// count
	int32_t speed_rpm;		// RPM (부호 있음, 역회전 음수 : FF FF FF 04 = -252)
}st_STR_TPDO1;
typedef union tag_un_STR_TPDO1
{
	st_STR_TPDO1 CMD;
	uint8_t b8[8];
}un_STR_TPDO1;

// TPDO2 (0x280+N) : 0x2100 / 0x2106 / 0x2111 / 0x2112 / 0x2114 / 0x2000 / 0x1001
typedef struct tag_st_STR_TPDO2
{
	uint16_t current;		// 모터 상전류 0.01A
	uint8_t pos_done;		// 위치 완료 상태 (0/1 의미 실차 확인 필요)
	uint8_t stall;			// 0:없음 1:정회전 스톨 2:역회전 스톨
	uint8_t fault;			// 0:정상 2:스톨정지 4:속도미도달 6:과전류 7:과열 8:과전압 9:저전압 10:단락/제동전류
	uint8_t limit;			// bit0:SQ1 bit1:SQ2 레벨 (극성 Low -> 0 = 눌림)
	uint8_t mode;			// 현재 제어 모드 (0x2000)
	uint8_t err_register;	// 0x1001 오류 레지스터
}st_STR_TPDO2;
typedef union tag_un_STR_TPDO2
{
	st_STR_TPDO2 CMD;
	uint8_t b8[8];
}un_STR_TPDO2;

// RPDO1 (0x200+N) : 0x2000 / 0x2001 / 0x2002 / 0x2003
typedef struct tag_st_STR_RPDO1
{
	uint8_t mode;			// 제어 모드
	int16_t value;			// 위치:이동속도 RPM, 속도:RPM, 토크:전류 0.01A
	uint8_t pos_ref;		// 위치 기준
	int32_t target_pos;		// 목표 위치 count
}st_STR_RPDO1;
typedef union tag_un_STR_RPDO1
{
	st_STR_RPDO1 CMD;
	uint8_t b8[8];
}un_STR_RPDO1;

// RPDO2 (0x300+N) : 0x2006 / 0x2007 / 0x2008
typedef struct tag_st_STR_RPDO2
{
	uint16_t acc;			// RPM/s
	uint16_t dec;			// RPM/s
	uint16_t max_speed;		// RPM
}st_STR_RPDO2;
typedef union tag_un_STR_RPDO2
{
	st_STR_RPDO2 CMD;
	uint8_t b8[6];
}un_STR_RPDO2;


// 채널별 수신 데이터
typedef struct tag_st_CANOPEN_STR_RCV
{
	uint8_t IS_READY;				// Boot-up/Heartbeat 수신
	uint8_t nmt_state;				// Heartbeat 상태값
	uint8_t ALIVE_heartbeat;
	uint32_t live_count;			// TPDO 수신 카운트

	un_STR_TPDO1 tpdo1;
	uint8_t IS_RD_tpdo1;
	uint8_t ALIVE_tpdo1;
	uint32_t TIMER_tpdo1;

	un_STR_TPDO2 tpdo2;
	uint8_t IS_RD_tpdo2;
	uint8_t ALIVE_tpdo2;
	uint32_t TIMER_tpdo2;

	un_STR_SDO sdo_resp;
	uint8_t IS_RD_sdo_resp;
	uint8_t ALIVE_sdo_resp;
}st_CANOPEN_STR_RCV, *pst_CANOPEN_STR_RCV;


// SDO 전송 상태 (요청 1건 송신 -> 응답 대기)
typedef struct tag_st_CANOPEN_STR_SDO_CTX
{
	uint8_t step;
	uint8_t retry;
	uint8_t alive;					// 송신 시점의 응답 ALIVE
	uint32_t start_tick;
	un_STR_SDO resp;				// 마지막 정상 응답
	uint32_t abort_code;			// 마지막 Abort 중단코드
}st_CANOPEN_STR_SDO_CTX, *pst_CANOPEN_STR_SDO_CTX;

#pragma pack(pop)


/* ---------------------------------------------------------------------------
 * 채널별 수신 데이터
 * ------------------------------------------------------------------------- */
extern volatile st_CANOPEN_STR_RCV CANOPEN_STR_FL_RCV_DATA;
extern st_CANOPEN_STR_RCV CANOPEN_STR_FL_PARSING_DATA;
extern volatile st_CANOPEN_STR_RCV CANOPEN_STR_FR_RCV_DATA;
extern st_CANOPEN_STR_RCV CANOPEN_STR_FR_PARSING_DATA;
extern volatile st_CANOPEN_STR_RCV CANOPEN_STR_RL_RCV_DATA;
extern st_CANOPEN_STR_RCV CANOPEN_STR_RL_PARSING_DATA;
extern volatile st_CANOPEN_STR_RCV CANOPEN_STR_RR_RCV_DATA;
extern st_CANOPEN_STR_RCV CANOPEN_STR_RR_PARSING_DATA;

void RXCAN_CANOPEN_STR_FL(FDCAN_RxHeaderTypeDef *head, uint8_t *receive);
void RXCAN_CANOPEN_STR_FR(FDCAN_RxHeaderTypeDef *head, uint8_t *receive);
void RXCAN_CANOPEN_STR_RL(FDCAN_RxHeaderTypeDef *head, uint8_t *receive);
void RXCAN_CANOPEN_STR_RR(FDCAN_RxHeaderTypeDef *head, uint8_t *receive);


/* ---------------------------------------------------------------------------
 * 송신 공통 함수 (TX FIFO 여유 없으면 false -> 호출 측에서 다음 루프 재시도)
 * ------------------------------------------------------------------------- */
uint8_t CANOPEN_STR_Tx_Ready(uint8_t node);
uint8_t CANOPEN_STR_NMT_Write(uint8_t node, uint8_t nmt_cmd);
uint8_t CANOPEN_STR_SDO_Write(uint8_t node, const un_STR_SDO *cmd);
uint8_t CANOPEN_STR_RPDO1_Write(uint8_t node, const un_STR_RPDO1 *pdo);
uint8_t CANOPEN_STR_RPDO2_Write(uint8_t node, const un_STR_RPDO2 *pdo);

void CANOPEN_STR_SDO_Make(un_STR_SDO *cmd, uint8_t cs, uint16_t index, uint8_t sub, uint32_t value);
uint32_t CANOPEN_STR_SDO_Get_Value(const un_STR_SDO *resp);

void CANOPEN_STR_SDO_Reset(pst_CANOPEN_STR_SDO_CTX ctx);
uint8_t CANOPEN_STR_SDO_Transfer(uint8_t node, pst_CANOPEN_STR_SDO_CTX ctx, const un_STR_SDO *req, const st_CANOPEN_STR_RCV *par);


#endif // __TZ_CAN_CANOPEN_STR_H_
