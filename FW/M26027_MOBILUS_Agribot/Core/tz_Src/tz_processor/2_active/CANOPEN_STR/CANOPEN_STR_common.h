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
#define STR_MOT_MODE_STROKE				0x07		// 스트로크 측정 (SQ1/SQ2 왕복) -> 원점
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
#define STR_MOT_ERR_STROKE_SDO			8		// 스트로크 측정 SDO 실패 (0x40CF / 0x40C2)
#define STR_MOT_ERR_STROKE_TIMEOUT		9		// 스트로크 측정 시간 초과
#define STR_MOT_ERR_STROKE_INVALID		10		// 측정 후 0x40C2 = 0
#define STR_MOT_ERR_HOME_REJECT			11		// 원점 명령 거부 (0x40CF 가 0 으로만 읽히고 SQ2 안 눌림, CANOPEN_STR_HOME_RETRY 회 재시도 후)
#define STR_MOT_ERR_HOME_SQ1			12		// 원점 이동 중 반대편 리미트 눌림 (SQ2 원점이면 SQ1, SQ1 원점이면 SQ2)
#define STR_MOT_ERR_HOME_POS			13		// SQ1 원점 완료 후 위치가 스트로크 끝 값이 아님 (위치 기준이 예상과 다름 -> 이동 금지)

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
#define CANOPEN_STR_HOME_RETRY			(3U)		// 원점 명령 거부 시 재시도 횟수 (261215 NMT 시작 직후 거부 EMCY 0x1005 실측)
#define CANOPEN_STR_STROKE_TIMEOUT_MS	(90000U)	// 스트로크 측정 시간 초과 (원점 속도 전 행정 약 16.4s FL 실측, 왕복 + 여유)

// ※ 사용자 입력 속도 매크로는 조향 각속도 deg/s, 각가감속도 deg/s^2.
//    모터 RPM 변환은 Str_Dps_To_Rpm / Str_Rpm_To_Dps / Str_Dps2_To_Rpm_S / Str_Rpm_S_To_Dps2 함수로만 한다.
//
//  기구 : 스트로크 중심 기준 좌/우 약 90도 (전체 CANOPEN_STR_STROKE_DEG = 180도)
//    모터 1회전 = 엔코더 PPR x 체배 [count]
//    모터 1회전 각도 = STROKE_DEG x (PPR x 체배) / 스트로크 count  (160100 count 기준 약 1.124 deg)
//    각속도 deg/s = RPM x 모터 1회전 각도 / 60   (1000 RPM = 약 18.7 deg/s)
#define CANOPEN_STR_ENC_PPR				(1000.0f)	// 엔코더 회전당 펄스 (0x0069)
#define CANOPEN_STR_ENC_MULT			(1.0f)		// 엔코더 체배 (1 또는 4, 문서 9.3 H8 실차 확인 필요)
#define CANOPEN_STR_STROKE_NOMINAL_CNT	(160100U)	// 스트로크 미확인(Init 전) 시 변환 기준 count (FL 실측)

// Default 각속도 / 각가감속도 (부팅 / 통신 재연결 시 기본값)
#define CANOPEN_STR_DEF_MAX_SPEED_DPS	(37.0f)		// 0x2008 최대 각속도 deg/s (약 1780 RPM, 모터 정격 1800 RPM 이하)
#define CANOPEN_STR_DEF_SPEED_DPS		(35.0f)		// 이동 각속도 deg/s (약 1690 RPM, 원점 후 중앙 이동 포함)
#define CANOPEN_STR_DEF_ACC_DPS2		(120.0f)	// 0x2006 각가속도 deg/s^2 (약 5800 RPM/s)
#define CANOPEN_STR_DEF_DEC_DPS2		(120.0f)	// 0x2007 각감속도 deg/s^2
#define CANOPEN_STR_DEF_CURRENT_LIMIT	(0U)		// 0x4087 0.01A, 0: PC 프로그램 설정값 유지 (SDO 미전송)
#define CANOPEN_STR_DEF_CURRENT_RATE	(0U)		// 0.01A/s, 0: 변화율 제한 없음

// 모드 전환 확인 (1: TPDO2의 0x2000 모드 에코 확인, 0: 확인 생략)
//  TPDO2에 0x2000 매핑이 불가(Abort)한 드라이버면 0으로 변경
#define CANOPEN_STR_MODE_ECHO_CHECK		(1)

// 위치 명령
#define CANOPEN_STR_POS_REQUIRE_HOME	(1)			// 1: 원점 완료 전 위치 명령 거부
#define CANOPEN_STR_POS_MARGIN			(500)		// 소프트 리밋 [MARGIN, STROKE-MARGIN] count (약 0.56도)

// 원점 완료 판정 (매뉴얼 미명시 - 실차 확인 후 조정)
//  0x40CF 읽기 = 0 + 회전속도 0 + 원점 쪽 리미트 눌림 (위치로는 판정하지 않음, 아래는 SQ2 원점 기준 설명)
//  드라이버는 SQ2 감지 순간 위치를 0으로 리셋하고 감속 정지하므로 정지 위치가 0을 지나친다.
//  (FL 실측 : 정지 위치 -205, TPDO2 limit 0x03 -> 0x01)
//  261215 : |위치| <= 100 보조 조건 삭제 - 원점 명령 거부 시 SQ1 끝(위치 -20)에서 완료로 잘못 판정됨
//  원점 실패 : 0x40CF 가 0 으로만 읽힘(거부) -> 재시도 후 STR_MOT_ERR_HOME_REJECT, 이동 중 SQ1 눌림 -> STR_MOT_ERR_HOME_SQ1
#define CANOPEN_STR_LIMIT_SQ1_BIT		(0x01U)		// TPDO2 limit bit0 = SQ1 레벨 (Low = 눌림)
#define CANOPEN_STR_LIMIT_SQ2_BIT		(0x02U)		// TPDO2 limit bit1 = SQ2 레벨 (Low = 눌림)

// 채널별 원점 방향 (261231) : 4 바퀴가 같은 쪽으로 꺾으면 차량이 밀리므로 대각으로 나눔
//  STR_DRV_RESET_SQ2 (0x40CF = 3) : SQ2 끝(시작점, 위치 0)으로 이동 - 기존 방향 (사용자 확인 : 좌회전 방향)
//  STR_DRV_RESET_SQ1 (0x40CF = 2) : SQ1 끝(끝점, 위치 = 스트로크로 봄)으로 이동 - 반대 방향 (우회전 방향)
//  FL · RR = 좌회전 방향, FR · RL = 우회전 방향
//  ※ SQ1 원점 뒤 위치 값이 스트로크가 되는지는 매뉴얼에 없음 (시작점 / 끝점 표현으로 추정) -> 실기 확인 필요
//     완료 후 위치가 스트로크 절반보다 작으면 STR_MOT_ERR_HOME_POS 로 멈춤 (중앙 이동 안 함)
#define CANOPEN_STR_HOME_SQ_FL			STR_DRV_RESET_SQ2
#define CANOPEN_STR_HOME_SQ_FR			STR_DRV_RESET_SQ1
#define CANOPEN_STR_HOME_SQ_RL			STR_DRV_RESET_SQ1
#define CANOPEN_STR_HOME_SQ_RR			STR_DRV_RESET_SQ2

// Init 완료 후 기본값 지령 (부팅 / 통신 단절 후 재연결 공통)
//  1: 원점(채널별 SQ2 / SQ1) -> 중앙(직진) 위치 이동  ※ 원점 동작 중 바퀴가 한쪽 끝까지 꺾인다.
//     주행 중(proc_comm.is_vehicle_driving = 1)에는 현재 위치 유지(정지 모드), 차량 정지 후 진행
//  0: 정상 정지(0x10)만 송신 (현재 위치 유지)
#ifndef CANOPEN_STR_DEFAULT_CENTER
#define CANOPEN_STR_DEFAULT_CENTER		(1)
#endif
// 중앙(직진) 보정 count : 중앙 = 스트로크 / 2 + OFS (실차 정렬 후 입력)
#define CANOPEN_STR_CENTER_OFS_FL		(0)
#define CANOPEN_STR_CENTER_OFS_FR		(0)
#define CANOPEN_STR_CENTER_OFS_RL		(0)
#define CANOPEN_STR_CENTER_OFS_RR		(0)
// 위치 -> 각도 변환 (파싱 PAR_CANOPEN_STR_PROC.c, 문서 10.1)
//  각도 = (위치 - 중앙) x DIR / K,  중앙 = 스트로크/2 + OFS,  K = 스트로크 / CANOPEN_STR_STROKE_DEG
#define CANOPEN_STR_STROKE_DEG			(180.0f)	// 전체 스트로크에 해당하는 조향 각도 (실차 확인 필요)
// 각도 부호 (261231) : VCU 내부 각도 + = 좌회전 (ISO 8855), 조향 드라이버 위치 + = 우회전 (실차 증상에서 판단)
//  실차 증상 : EMS 셀프 파킹(X 자) 지령이 제로턴 모양으로 나옴, 리모컨 우 -> 좌회전, SQ2 원점(위치 0) = 좌회전 끝
//  -> 4 채널 모두 -1 (부호 반대). 261216 FL 벤치 기록 (+ = 좌) 과 반대이므로 바퀴마다 다르면 그 채널만 +1
#define CANOPEN_STR_ANGLE_DIR_FL		(-1)		// VCU +각도(좌) -> 드라이버 위치 방향 (+1 같음, -1 반대)
#define CANOPEN_STR_ANGLE_DIR_FR		(-1)
#define CANOPEN_STR_ANGLE_DIR_RL		(-1)
#define CANOPEN_STR_ANGLE_DIR_RR		(-1)
// 재연결 시 원점 유지 판정 : 단절 전 위치와 재연결 후 위치 차이 이내면 원점 다시 안 함 (약 1도)
//  드라이버가 재부팅되지 않았으면 위치 카운트가 유지된다. (실차 확인 필요)
#define CANOPEN_STR_RESUME_POS_TOL		(900)

// 위치 유지 불감대 : 새 목표가 마지막 접수 목표에서 이 값 이하로 바뀌면 마지막 목표 유지 (count, 약 0.03 도)
//  입력 떨림으로 목표가 수십 count 씩 오가며 조향 모터가 정지 중 계속 미세 위치를 잡는 잔진동 방지 (261215)
#define CANOPEN_STR_POS_HOLD_DB			(30)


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
#define STR_INIT_STEP_STROKE			STEP4		// 전체 스트로크 읽기 (0x40C2, 32비트)
#define STR_INIT_STEP_NMT_OPERATION		STEP5		// NMT Operational
#define STR_INIT_STEP_OPERATION_WAIT		STEP6		// TPDO 수신 확인
#define STR_INIT_STEP_END				STEP7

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
#define STR_HM_STEP_RESET_SEND			STEP2		// SDO 0x40CF = 3 (SQ2 리셋) / 2 (SQ1 리셋), CANOPEN_STR_HOME_SQ_XX
#define STR_HM_STEP_POLL_WAIT			STEP3
#define STR_HM_STEP_POLL_READ			STEP4		// SDO 0x40CF 읽기 + 위치/속도 확인
#define STR_HM_STEP_CANCEL				STEP5		// 시간 초과 시 리셋 취소 (0x40CF = 1)
#define STR_HM_STEP_END					STEP6

// stroke (측정 완료 후 원점 모드로 이어서 진행 -> 위치 기준 0 = SQ2)
#define STR_SK_STEP_STOP_SEND			STEP0		// RPDO1 정상 정지
#define STR_SK_STEP_STOP_WAIT			STEP1
#define STR_SK_STEP_MEASURE_SEND		STEP2		// SDO 0x40CF = 4 (스트로크 측정)
#define STR_SK_STEP_POLL_WAIT			STEP3
#define STR_SK_STEP_POLL_READ			STEP4		// SDO 0x40CF 읽기 = 0 + 속도 0 -> 측정 종료
#define STR_SK_STEP_STROKE_READ			STEP5		// SDO 0x40C2 읽기 -> stroke 갱신
#define STR_SK_STEP_CANCEL				STEP6		// 실패 / 시간 초과 시 리셋 취소 (0x40CF = 1)
#define STR_SK_STEP_END					STEP7		// 원점 모드로 전환

// default (Init 완료 후 기본값)
#define STR_DEF_STEP_RESUME_CHECK		STEP0		// 단절 전 위치와 비교 -> 원점 유지 판정
#define STR_DEF_STEP_START				STEP1		// 주행 중 대기 / 원점 명령 / 중앙 위치 명령
#define STR_DEF_STEP_HOME_WAIT			STEP2		// 원점 완료 대기
#define STR_DEF_STEP_DONE				STEP3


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
	uint8_t default_step;			// Init 완료 후 기본값 지령 진행 (STR_DEF_STEP_*)
	uint8_t default_hold;			// 기본값 처리가 보낸 정지 (상위 명령과 구분)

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

int32_t Str_Angle_To_Position(uint32_t stroke, int32_t center_ofs, int8_t dir, float angle_deg);
float Str_Position_To_Angle(uint32_t stroke, int32_t center_ofs, int8_t dir, int32_t position);

// 각속도 / 각가감속도 <-> 모터 RPM (stroke = 0 이면 CANOPEN_STR_STROKE_NOMINAL_CNT 기준)
float Str_Dps_To_Rpm(uint32_t stroke, float speed_dps);
float Str_Rpm_To_Dps(uint32_t stroke, float speed_rpm);
float Str_Dps2_To_Rpm_S(uint32_t stroke, float acc_dps2);
float Str_Rpm_S_To_Dps2(uint32_t stroke, float acc_rpm_s);
uint16_t Str_Rpm_To_U16(float rpm);


#include "STR_FL/STR_FL_common.h"
#include "STR_FR/STR_FR_common.h"
#include "STR_RL/STR_RL_common.h"
#include "STR_RR/STR_RR_common.h"

#include "str_cmd/str_ch_cmd.h"
#include "str_cmd/str_ch_api.h"

#endif // __PROC_CANOPEN_STR_COMMON_H_
