#ifndef __PROC_CANOPEN_STR_COMMON_H_
#define __PROC_CANOPEN_STR_COMMON_H_

#include "common_ot_util.h"
#include "CANOPEN_STR/tz_can_CANOPEN_STR.h"		// 프레임/수신 타입 (tz_can 경로)

/*
 * 조향 모터 CANopen Active 공통 정의 (4채널 공용)
 *  - 채널별 처리는 STR_FL / STR_FR / STR_RL / STR_RR 폴더에서 각각 수행한다.
 *  - 명령 입력 : Ctrl_STR_xx_Position_Mode / Velocity_Mode / Torque_Mode / Stop / Home
 *  - 제한값   : Ctrl_STR_xx_Set_Limit (RPDO2) / Ctrl_STR_xx_Set_Current_Limit (SDO + SW 변화율)
 */


// 명령 모드 (mot_mode_comm / mot_mode_state)
#define STR_MOT_MODE_NONE				0x00
#define STR_MOT_MODE_POSITION			0x01
#define STR_MOT_MODE_VELOCITY			0x03
#define STR_MOT_MODE_TORQUE				0x04
#define STR_MOT_MODE_HOME				0x06
#define STR_MOT_MODE_STOP				0x10

// 명령 상태 (mot_state)
#define STR_MOT_STATE_IDLE				0
#define STR_MOT_STATE_START				1
#define STR_MOT_STATE_OPERATION			2
#define STR_MOT_STATE_ERROR				0xFF

// 에러 코드 (err_code)
#define STR_MOT_ERR_NONE				0
#define STR_MOT_ERR_INIT_SDO_TIMEOUT	1		// Init SDO 응답 없음 -> 재초기화
#define STR_MOT_ERR_INIT_SDO_ABORT		2		// Init SDO Abort (sdo_err_* 참조, Init은 계속 진행)
#define STR_MOT_ERR_INIT_OPERATIONAL	3		// NMT Operational 후 TPDO 미수신
#define STR_MOT_ERR_MODE_SET			4		// 모드 전환 후 TPDO2 모드 불일치
#define STR_MOT_ERR_HOME_SDO			5		// 원점 SDO 실패
#define STR_MOT_ERR_HOME_TIMEOUT		6		// 원점 완료 시간 초과
#define STR_MOT_ERR_LIMIT_SDO			7		// 전류 제한 SDO 실패

// SDO 사용 주체 (채널당 SDO 1건만 진행)
#define STR_SDO_OWNER_NONE				0
#define STR_SDO_OWNER_INIT				1
#define STR_SDO_OWNER_HOME				2
#define STR_SDO_OWNER_LIMIT				3


// Debug log (0: off, 1: on)
#ifndef CANOPEN_STR_LOG_ENABLE
#define CANOPEN_STR_LOG_ENABLE			0
#endif

// Timing
#define CANOPEN_STR_INIT_DELAY_MS		(500U)		// Heartbeat 수신 후 Init 시작 지연 (드라이버/제어기 전원 분리)
#define CANOPEN_STR_BOOTUP_RETRY_MS		(2000U)		// Heartbeat 미수신 시 NMT Reset Comm 재요청 주기
#define CANOPEN_STR_NMT_WAIT_MS			(50U)		// NMT 송신 후 대기 (응답 없음)
#define CANOPEN_STR_OPERATIONAL_WAIT_MS	(1000U)		// NMT Operational 후 TPDO 수신 대기
#define CANOPEN_STR_MODE_SET_WAIT_MS	(200U)		// 모드 전환 후 TPDO2 모드 확인 대기
#define CANOPEN_STR_MODE_SET_RETRY		(2U)
#define CANOPEN_STR_RPDO_MIN_PERIOD_MS	(10U)		// RPDO1 최소 송신 간격
#define CANOPEN_STR_RPDO_REFRESH_MS		(100U)		// 같은 지령이라도 이 간격 이후 명령 시 재송신
#define CANOPEN_STR_HOME_POLL_MS		(100U)		// 원점 상태 조회 주기
#define CANOPEN_STR_HOME_MIN_MS			(500U)		// 원점 시작 후 완료 판정 최소 시간
#define CANOPEN_STR_HOME_TIMEOUT_MS		(30000U)	// 원점 시간 초과 (1체배 기준 전 행정 약 9.6s)

// Default 제한값 (docx 4.1)
#define CANOPEN_STR_DEF_MAX_SPEED_RPM	(1500U)		// 0x2008 (정격 1800 이하)
#define CANOPEN_STR_DEF_ACC_RPM_S		(8000U)		// 0x2006
#define CANOPEN_STR_DEF_DEC_RPM_S		(8000U)		// 0x2007
#define CANOPEN_STR_DEF_CURRENT_LIMIT	(0U)		// 0x4087 0.01A, 0: PC 프로그램 설정값 유지 (SDO 미전송)
#define CANOPEN_STR_DEF_CURRENT_RATE	(0U)		// 0.01A/s, 0: 변화율 제한 없음

// 모드 전환 확인 (1: TPDO2의 0x2000 모드 에코 확인, 0: 확인 생략)
//  TPDO2에 0x2000 매핑이 불가(Abort)한 드라이버면 0으로 변경
#define CANOPEN_STR_MODE_ECHO_CHECK		(1)

// 위치 명령
#define CANOPEN_STR_POS_REQUIRE_HOME	(1)			// 1: 원점 완료 전 위치 명령 거부
#define CANOPEN_STR_POS_MARGIN			(500)		// 소프트 리밋 [MARGIN, STROKE-MARGIN] count (약 0.56도)

// 원점 완료 판정 (매뉴얼 미명시 - 실차 확인 후 조정)
//  0x40CF 읽기 = 0 + 회전속도 0 + |위치| <= TOL
#define CANOPEN_STR_HOME_POS_TOL		(100)


// TPDO 송신 주기 (Event timer)
#define CANOPEN_STR_TPDO1_EVENT_MS		(20U)		// 위치 / 회전속도
#define CANOPEN_STR_TPDO2_EVENT_MS		(50U)		// 전류 / 상태

// 토크(전류) 램프 : 긴 루프 공백 시 급변 방지
#define CANOPEN_STR_PT_RAMP_DT_MAX_MS	(100U)

// 모드별 STEP (채널 공통)
// initialize
#define STR_INIT_STEP_DELAY				STEP0		// Heartbeat 수신 후 지연
#define STR_INIT_STEP_NMT_PRE_OPERATION	STEP1		// NMT Pre-Operational
#define STR_INIT_STEP_SDO_TABLE			STEP2		// 감시 OFF / 정지 모드 / TPDO1~2 / RPDO1~2
#define STR_INIT_STEP_PARAM				STEP3		// 최대속도 / 가속 / 감속 / 전류 제한
#define STR_INIT_STEP_STROKE_H			STEP4		// 전체 스트로크 상위 워드 읽기
#define STR_INIT_STEP_STROKE_L			STEP5		// 전체 스트로크 하위 워드 읽기
#define STR_INIT_STEP_NMT_OPERATION		STEP6		// NMT Operational
#define STR_INIT_STEP_OPERATION_WAIT		STEP7		// TPDO 수신 확인
#define STR_INIT_STEP_END				STEP8

// position
#define STR_PP_STEP_MODE_SET_SEND		STEP0		// RPDO1 (모드=위치 + 목표)
#define STR_PP_STEP_MODE_SET_WAIT		STEP1		// TPDO2 모드 = 위치 확인
#define STR_PP_STEP_IDLE					STEP2
#define STR_PP_STEP_COMM_SEND			STEP3		// RPDO1 목표 위치 갱신

// velocity
#define STR_PV_STEP_MODE_SET_SEND		STEP0		// RPDO1 (모드=속도 + 목표 RPM)
#define STR_PV_STEP_MODE_SET_WAIT		STEP1		// TPDO2 모드 = 속도 확인
#define STR_PV_STEP_IDLE					STEP2
#define STR_PV_STEP_COMM_SEND			STEP3		// RPDO1 목표 속도 갱신

// torque
#define STR_PT_STEP_MODE_SET_SEND		STEP0		// RPDO1 (모드=전류 + 램프 시작값)
#define STR_PT_STEP_MODE_SET_WAIT		STEP1		// TPDO2 모드 = 전류 확인
#define STR_PT_STEP_IDLE					STEP2
#define STR_PT_STEP_COMM_SEND			STEP3		// RPDO1 전류 지령 갱신 (변화율 제한 적용)

// stop
#define STR_ST_STEP_MODE_SET_SEND		STEP0		// RPDO1 (모드=정지/비상정지/자유정지)
#define STR_ST_STEP_MODE_SET_WAIT		STEP1		// TPDO2 모드 확인
#define STR_ST_STEP_HOME_CANCEL			STEP2		// 원점 동작 중이었으면 리셋 취소 SDO
#define STR_ST_STEP_END					STEP3

// home
#define STR_HM_STEP_STOP_SEND			STEP0		// RPDO1 정상 정지 (docx Init 8)
#define STR_HM_STEP_STOP_WAIT			STEP1
#define STR_HM_STEP_RESET_SEND			STEP2		// SDO 0x40CF = 3 (SQ2 리셋)
#define STR_HM_STEP_POLL_WAIT			STEP3
#define STR_HM_STEP_POLL_READ			STEP4		// SDO 0x40CF 읽기 + 위치/속도 확인
#define STR_HM_STEP_CANCEL				STEP5		// 시간 초과 시 리셋 취소 (0x40CF = 1)
#define STR_HM_STEP_END					STEP6


#pragma pack(push, 1)

typedef struct tag_st_STR_position_comm
{
	int32_t PP_Position;			// 목표 위치 count (절대)
	uint16_t PP_Speed;				// 이동 속도 RPM
}st_STR_position_comm;

typedef struct tag_st_STR_velocity_comm
{
	int16_t PV_Velocity;			// 목표 속도 RPM (부호 = 방향)
}st_STR_velocity_comm;

typedef struct tag_st_STR_torque_comm
{
	int16_t PT_Current;				// 목표 전류 0.01A (부호 = 방향)
	int16_t PT_Current_Ramp;		// 변화율 제한 적용 후 실제 송신값
	uint32_t PT_Ramp_Tick;
}st_STR_torque_comm;

typedef struct tag_st_STR_stop_comm
{
	uint8_t STOP_Mode;				// STR_DRV_MODE_STOP / EMG_STOP / FREE_STOP
}st_STR_stop_comm;

typedef struct tag_st_STR_limit_comm
{
	uint16_t MaxSpeed;				// 0x2008 RPM		(RPDO2)
	uint16_t Acc;					// 0x2006 RPM/s		(RPDO2)
	uint16_t Dec;					// 0x2007 RPM/s		(RPDO2)
	uint16_t CurrentLimit;			// 0x4087 0.01A		(SDO, 0 = 미전송)
	uint16_t CurrentRate;			// 0.01A/s			(SW 변화율 제한, 0 = 제한 없음)
	uint8_t IS_SET_RPDO2;			// RPDO2 송신 요청
	uint8_t IS_SET_CURRENT_LIMIT;	// 전류 제한 SDO 송신 요청
}st_STR_limit_comm;

typedef struct tag_st_CANOPEN_STR_PROC
{
	uint8_t IS_SET_MOT_INIT;
	uint8_t IS_HOMED;
	uint8_t IS_HOME_ACTIVE;			// 드라이버 원점 동작 중 (취소 필요)
	uint8_t IS_SET_COMM;
	uint8_t mot_mode_comm;
	uint8_t mot_mode_state;
	uint8_t mot_state;
	uint8_t test_step;
	uint8_t retry;
	uint8_t err_code;

	uint32_t stroke;				// 전체 스트로크 count (Init에서 읽음)

	st_STR_position_comm set_position;
	st_STR_velocity_comm set_velocity;
	st_STR_torque_comm set_torque;
	st_STR_stop_comm set_stop;
	st_STR_limit_comm set_limit;

	un_STR_RPDO1 rpdo1_last;		// 마지막 RPDO1 송신값
	uint32_t rpdo1_tick;			// 마지막 RPDO1 송신 시각

	uint8_t sdo_owner;
	st_CANOPEN_STR_SDO_CTX sdo;
	uint16_t sdo_err_index;			// 마지막 SDO 실패 객체
	uint8_t sdo_err_sub;
	uint32_t sdo_err_abort;			// 마지막 Abort 중단코드 (0x06040041: PDO 매핑 불가)

}st_CANOPEN_STR_PROC, *pst_CANOPEN_STR_PROC;

#pragma pack(pop)


void Initialize_Active_CANOPEN_STR(void);
void Processor_Active_CANOPEN_STR(void);


#include "STR_FL/STR_FL_common.h"
#include "STR_FR/STR_FR_common.h"
#include "STR_RL/STR_RL_common.h"
#include "STR_RR/STR_RR_common.h"

#endif // __PROC_CANOPEN_STR_COMMON_H_
