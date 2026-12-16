#ifndef __PROC_CANOPEN_DRV_COMMON_H_
#define __PROC_CANOPEN_DRV_COMMON_H_

#include "common_ot_util.h"
#include "CANOPEN_DRV/tz_can_CANOPEN_DRV.h"		// 프레임/수신 타입 (tz_can 경로)

/*
 * 구동 모터 CANopen Active 공통 정의 (4채널 공용)
 *  - 채널별 처리는 DRV_FL / DRV_FR / DRV_RL / DRV_RR 폴더에서 각각 수행한다.
 *  - 명령 시퀀스 (채널별 파일) : 속도 제어 md_velocity / 토크 제어 md_torque / 위치 고정 md_position
 *                                정상정지 md_stop / 긴급정지 md_emg_stop
 *  - 명령 입력 : Ctrl_Velocity_Mode / Ctrl_Torque_Mode / Ctrl_Position_Lock / Ctrl_Stop / Ctrl_Emg_Stop _CANOPEN_DRV_xx
 *  - 제한값   : Ctrl_Set_Limit_CANOPEN_DRV_xx (RPDO2) / Ctrl_Set_Current_Limit_CANOPEN_DRV_xx (SDO + SW 변화율)
 *  - 주행 제어 : drv_ctrl/ (기어·속도·경사·밀림 판단 후 토크/방향 계산 -> 채널 API 호출)
 *
 *  ※ 채널 API 의 지령/피드백 부호는 "차량 전진 = +" 기준이다.
 *     바퀴 장착 방향 보정(CANOPEN_DRV_DIR_xx)은 채널 내부에서 송신/수신 시 곱한다.
 *     위치 고정 위치만 드라이버 원시 절대 위치 (부호 변환 없음)
 */


// 명령 모드 (mot_mode_comm / mot_mode_state)
#define DRV_MOT_MODE_NONE				0x00
#define DRV_MOT_MODE_VELOCITY			0x03
#define DRV_MOT_MODE_TORQUE				0x04
#define DRV_MOT_MODE_POSITION			0x05		// 위치 고정 (절대 위치)
#define DRV_MOT_MODE_STOP				0x10		// 정상정지 (0x10 / 0x12)
#define DRV_MOT_MODE_EMG_STOP			0x11		// 긴급정지 (0x11)

// 명령 상태 (mot_state)
#define DRV_MOT_STATE_IDLE				0
#define DRV_MOT_STATE_START				1
#define DRV_MOT_STATE_OPERATION			2
#define DRV_MOT_STATE_ERROR				0xFF

// 에러 코드 (err_code)
#define DRV_MOT_ERR_NONE				0
#define DRV_MOT_ERR_INIT_SDO_TIMEOUT	1		// Init SDO 응답 없음 -> 재초기화
#define DRV_MOT_ERR_INIT_SDO_ABORT		2		// Init SDO Abort (sdo_err_* 참조, Init은 계속 진행)
#define DRV_MOT_ERR_INIT_OPERATIONAL	3		// NMT Operational 후 TPDO 미수신
#define DRV_MOT_ERR_MODE_SET			4		// 모드 전환 후 TPDO3 모드 불일치
#define DRV_MOT_ERR_LIMIT_SDO			5		// 전류 제한 SDO 실패
#define DRV_MOT_ERR_DRV_FAULT			6		// 드라이버 고장 (fault_code 참조, TPDO3 B0)

// SDO 사용 주체 (채널당 SDO 1건만 진행)
#define DRV_SDO_OWNER_NONE				0
#define DRV_SDO_OWNER_INIT				1
#define DRV_SDO_OWNER_LIMIT				2


// Debug log (0: off, 1: on)
#ifndef CANOPEN_DRV_LOG_ENABLE
#define CANOPEN_DRV_LOG_ENABLE			0
#endif

// 바퀴 장착 방향 보정 (차량 전진 = +) : 앞(Node 5, 6) / 뒤(Node 7, 8) 반대 장착 (사용자 확정 261209)
//  같은 방향 주행 = 5 · 6 같은 값, 7 · 8 은 반대 값 / 제로턴 = 5 · 8 과 6 · 7 반대 값
//  앞 바퀴 전진 부호(+1 / -1)는 실차 바퀴 회전 확인 후 확정 (9장 P6)
#define CANOPEN_DRV_DIR_FL				(+1)
#define CANOPEN_DRV_DIR_FR				(+1)
#define CANOPEN_DRV_DIR_RL				(-1)
#define CANOPEN_DRV_DIR_RR				(-1)

// Timing
#define CANOPEN_DRV_INIT_DELAY_MS		(500U)		// Heartbeat 수신 후 Init 시작 지연
#define CANOPEN_DRV_BOOTUP_RETRY_MS		(2000U)		// Heartbeat 미수신 시 NMT Reset Comm 재요청 주기
#define CANOPEN_DRV_NMT_WAIT_MS			(50U)		// NMT 송신 후 대기 (응답 없음)
#define CANOPEN_DRV_OPERATIONAL_WAIT_MS	(1000U)		// NMT Operational 후 TPDO1~3 수신 대기
#define CANOPEN_DRV_MODE_SET_WAIT_MS	(200U)		// 모드 전환 후 TPDO3 모드 에코 확인 대기
#define CANOPEN_DRV_MODE_SET_RETRY		(2U)
#define CANOPEN_DRV_RPDO_MIN_PERIOD_MS	(10U)		// RPDO1 최소 송신 간격
#define CANOPEN_DRV_RPDO_REFRESH_MS		(100U)		// 같은 지령이라도 이 간격 이후 명령 시 재송신

// TPDO 송신 주기 (Event timer)
#define CANOPEN_DRV_TPDO1_EVENT_MS		(10U)		// 위치 / 정류주파수
#define CANOPEN_DRV_TPDO2_EVENT_MS		(10U)		// 상전류 / 전원전류
#define CANOPEN_DRV_TPDO3_EVENT_MS		(50U)		// 고장 / 스톨 / 모드 에코 / 오류

// 통신 단절 정지 시간 (0x4095) : 0 = OFF (문서 v0.3 설계값)
//  ※ 0이면 제어기 정지(Hang) 시 드라이버가 마지막 지령을 유지한다. 동작 확인(9장) 후 사용 권장.
#define CANOPEN_DRV_COMM_STOP_TIME		(0U)

// 최대 제동전류 0x406C (레지스터 0x006C, 0.01A, 범위 0 ~ 1200 = 12.00A) : Init SDO 로 설정 (PC 설정 6.00A 대신)
//  261215 결정 : 주행 감속 · 긴급정지는 역토크(토크 모드)로 하고 드라이버 자체 제동은 거의 쓰지 않음 -> 최대값의 5 %
//  드라이버 자체 제동이 쓰이는 곳 : 0x11 비상 제동, 위치 모드 감속, 속도 모드 감속 · 방향 전환 (매뉴얼 1.3.2 ~ 1.3.5)
#define CANOPEN_DRV_BRAKE_CURRENT_MAX_001A	(1200U)		// 0x406C 최대 설정값 (12.00A)
#define CANOPEN_DRV_BRAKE_CURRENT_PCT		(70U)		// 최대 제동전류 % (261216 8.40A, 드라이버 원래 값 50 % 6.00A, 모터 정격 설정 24.5A) (0 ~ 100, 바꾸면 Init 때 적용)
#define CANOPEN_DRV_BRAKE_CURRENT_001A		((CANOPEN_DRV_BRAKE_CURRENT_MAX_001A * CANOPEN_DRV_BRAKE_CURRENT_PCT) / 100U)	// 70 % = 840 (8.40A)

// ※ 사용자 입력 속도 매크로는 m/s (가감속 m/s^2). 드라이버 단위(0.1Hz 정류주파수) 변환은
//    Drv_Mps_To_01Hz / Drv_01Hz_To_Mps / Drv_Mps2_To_01Hz_S / Drv_01Hz_S_To_Mps2 함수로만 한다.

// 바퀴 / 기구 (속도 단위 변환 기준)
#define CANOPEN_DRV_WHEEL_DIAMETER_M	(0.60f)		// 바퀴 외경 [m] ※ 실측 필요
#define CANOPEN_DRV_01HZ_PER_WHEEL_RPM	(50.0f)		// 바퀴 1RPM = 정류주파수 5.0Hz (극수 P=20, 감속비 G=5)

// Default 제한값 (부팅 / 통신 재연결 시 Init 에서 송신)
#define CANOPEN_DRV_DEF_MAX_SPEED_MPS	(5.0f)		// 0x2008 최대 속도 m/s = 기본값이자 상한 (261215 무부하 실측 PWM 100 % 에서 5.0 m/s)
#define CANOPEN_DRV_DEF_ACC_MPS2		(5.0f)		// 0x2006 가속 m/s^2
#define CANOPEN_DRV_DEF_DEC_MPS2		(5.0f)		// 0x2007 감속 m/s^2
#define CANOPEN_DRV_DEF_CURRENT_LIMIT	(0U)		// 0x406B 0.01A, 0: PC 설정값(24.50A) 유지 (SDO 미전송)
#define CANOPEN_DRV_DEF_CURRENT_RATE	(0U)		// 0.01A/s, 0: 채널 SW 변화율 제한 없음 (주행 제어기가 자체 램프 사용)

// 토크 지령 절대 상한 (0.01A) : PC 설정 최대 부하전류 24.50A
#define CANOPEN_DRV_TORQUE_CMD_MAX		(2450)

// 최소 구동 토크 (0.01A) : 구르는 바퀴가 겨우 유지되는 토크 (261215 무부하 로그 : 0.16~0.20A 가속도 0, 정지 출발 0.23~0.30A)
//  과속 보호 / 토크 모드 최대 속도 제한의 바닥값. 0 을 보내면 드라이버가 제동 전류(5~7A)를 흘려 바퀴가 확 멈춤 (261215 멈칫 원인)
#define CANOPEN_DRV_TORQUE_MIN_DRIVE	(20)

// 정/역 반전 보호 속도 m/s : 반대 방향 지령 시 이 속도 이하로 떨어질 때까지 0 지령 (0.03 m/s = 바퀴 약 1RPM)
#define CANOPEN_DRV_ZERO_CROSS_MPS		(0.03f)

// 위치 고정 (모드 0x03, 절대 위치)
#define CANOPEN_DRV_POSITION_SPEED_01HZ	(100U)		// 위치 이동(복귀) 속도 0.1Hz (100 = 10.0Hz), 실기 조정 필요

// 피드백 끊김 판정 (상태 알림용, 정지하지 않음) : TPDO1 / TPDO3 수신 간격 (TPDO3 50ms 주기)
#define DRV_POS_FB_TIMEOUT_MS			(200U)

// 모드 전환 확인 (1: TPDO3의 0x2000 모드 에코 확인, 0: 확인 생략)
#define CANOPEN_DRV_MODE_ECHO_CHECK		(1)

// 토크(전류) 램프 : 긴 루프 공백 시 급변 방지
#define CANOPEN_DRV_PT_RAMP_DT_MAX_MS	(100U)

// 모드별 STEP (채널 공통)
// initialize
#define DRV_INIT_STEP_DELAY				STEP0		// Heartbeat 수신 후 지연
#define DRV_INIT_STEP_NMT_PRE_OPERATION	STEP1		// NMT Pre-Operational
#define DRV_INIT_STEP_SDO_TABLE			STEP2		// 감시 OFF / 정지 모드 / TPDO1~3 / RPDO1~2
#define DRV_INIT_STEP_PARAM				STEP3		// 최대속도 / 가속 / 감속 / 전류 제한
#define DRV_INIT_STEP_NMT_OPERATION		STEP4		// NMT Operational
#define DRV_INIT_STEP_OPERATION_WAIT	STEP5		// TPDO1~3 수신 확인
#define DRV_INIT_STEP_END				STEP6

// velocity
#define DRV_PV_STEP_MODE_SET_SEND		STEP0		// RPDO1 (모드=속도 + 시작값)
#define DRV_PV_STEP_MODE_SET_WAIT		STEP1		// TPDO3 모드 = 속도 확인
#define DRV_PV_STEP_IDLE				STEP2
#define DRV_PV_STEP_COMM_SEND			STEP3		// RPDO1 목표 속도 갱신 (반전 보호 적용)

// torque
#define DRV_PT_STEP_MODE_SET_SEND		STEP0		// RPDO1 (모드=전류 + 램프 시작값)
#define DRV_PT_STEP_MODE_SET_WAIT		STEP1		// TPDO3 모드 = 전류 확인
#define DRV_PT_STEP_IDLE				STEP2
#define DRV_PT_STEP_COMM_SEND			STEP3		// RPDO1 전류 지령 갱신 (변화율 / 과속 보호 적용)

// position (위치 고정)
#define DRV_PP_STEP_MODE_SET_SEND		STEP0		// RPDO1 (모드=위치 + 이동 속도 + 절대 + 고정 위치)
#define DRV_PP_STEP_MODE_SET_WAIT		STEP1		// TPDO3 모드 = 위치 확인
#define DRV_PP_STEP_IDLE				STEP2
#define DRV_PP_STEP_COMM_SEND			STEP3		// RPDO1 같은 고정 위치 재송신 (REFRESH)

// stop (정상정지)
#define DRV_ST_STEP_MODE_SET_SEND		STEP0		// RPDO1 (모드=정상정지/자유정지)
#define DRV_ST_STEP_MODE_SET_WAIT		STEP1		// TPDO3 모드 확인
#define DRV_ST_STEP_END					STEP2

// emg stop (긴급정지)
#define DRV_ES_STEP_MODE_SET_SEND		STEP0		// RPDO1 (모드=비상제동 0x11)
#define DRV_ES_STEP_MODE_SET_WAIT		STEP1		// TPDO3 모드 = 0x11 확인
#define DRV_ES_STEP_END					STEP2


#pragma pack(push, 1)

typedef struct tag_st_DRV_velocity_comm
{
	int16_t PV_Velocity;			// 목표 속도 0.1Hz (차량 전진 = +)
	int16_t PV_Velocity_Out;		// 반전 보호 적용 후 실제 송신값 (차량 기준)
}st_DRV_velocity_comm;

typedef struct tag_st_DRV_torque_comm
{
	int16_t PT_Current;				// 목표 전류 0.01A (차량 전진 = +)
	int16_t PT_Current_Ramp;		// 변화율 / 과속 보호 적용 후 실제 송신값 (차량 기준)
	uint32_t PT_Ramp_Tick;
}st_DRV_torque_comm;

typedef struct tag_st_DRV_stop_comm
{
	uint8_t STOP_Mode;				// DRV_HW_MODE_STOP / FREE_STOP (EMG_STOP 은 긴급정지 시퀀스)
}st_DRV_stop_comm;

typedef struct tag_st_DRV_position_comm
{
	int32_t LockPosition;			// 고정 위치 (드라이버 원시 절대 위치, 홀 카운트)
	uint16_t Speed;					// 위치 이동(복귀) 속도 0.1Hz, 1~INT16_MAX (방향과 무관한 양수)
}st_DRV_position_comm;

typedef struct tag_st_DRV_limit_comm
{
	uint16_t MaxSpeed;				// 0x2008 0.1Hz		(RPDO2)
	uint16_t Acc;					// 0x2006 0.1Hz/s	(RPDO2)
	uint16_t Dec;					// 0x2007 0.1Hz/s	(RPDO2)
	uint16_t CurrentLimit;			// 0x406B 0.01A		(SDO, 0 = 미전송)
	uint16_t CurrentRate;			// 0.01A/s			(SW 변화율 제한, 0 = 제한 없음)
	uint8_t IS_SET_RPDO2;			// RPDO2 송신 요청
	uint8_t IS_SET_CURRENT_LIMIT;	// 전류 제한 SDO 송신 요청
}st_DRV_limit_comm;

typedef struct tag_st_CANOPEN_DRV_PROC
{
	uint8_t IS_SET_MOT_INIT;
	uint8_t IS_SET_COMM;
	uint8_t mot_mode_comm;
	uint8_t mot_mode_state;
	uint8_t mot_mode_run;			// 마지막으로 동작한 모드 (무충격 전환 시작값 판단용)
	uint8_t mot_state;
	uint8_t test_step;
	uint8_t retry;
	uint8_t err_code;
	uint8_t fault_code;				// 마지막 드라이버 고장 (TPDO3 B0, 0 = 정상)
	uint8_t IS_DEFAULT_SENT;		// Init 완료 후 기본값(속도 0) 지령 송신 완료

	uint8_t IS_SPEED_16BIT;			// TPDO1 정류주파수 16비트 매핑으로 대체됨 (Init)
	uint8_t IS_PARAM_4BYTE;			// 0x2006/0x2007 SDO 4바이트로 대체됨 (0x2008은 항상 4바이트)

	st_DRV_velocity_comm set_velocity;
	st_DRV_torque_comm set_torque;
	st_DRV_position_comm set_position;
	st_DRV_stop_comm set_stop;
	st_DRV_limit_comm set_limit;

	un_DRV_RPDO1 rpdo1_last;		// 마지막 RPDO1 송신값 (드라이버 기준 부호)
	uint32_t rpdo1_tick;			// 마지막 RPDO1 송신 시각

	uint8_t sdo_owner;
	st_CANOPEN_DRV_SDO_CTX sdo;
	uint16_t sdo_err_index;			// 마지막 SDO 실패 객체
	uint8_t sdo_err_sub;
	uint32_t sdo_err_abort;			// 마지막 Abort 중단코드

}st_CANOPEN_DRV_PROC, *pst_CANOPEN_DRV_PROC;

#pragma pack(pop)


void Initialize_Active_CANOPEN_DRV(void);
void Processor_Active_CANOPEN_DRV(void);

// 속도 단위 변환 (m/s <-> 0.1Hz 정류주파수)
int32_t Drv_Mps_To_01Hz(float speed_mps);
float Drv_01Hz_To_Mps(int32_t speed_01hz);
int32_t Drv_Mps2_To_01Hz_S(float acc_mps2);
float Drv_01Hz_S_To_Mps2(int32_t acc_01hz_s);
uint16_t Drv_Limit_U16(int32_t value_01hz);

// 사용 예제 (CANOPEN_DRV_common.c, CANOPEN_DRV_EXAMPLE_ENABLE = 1 일 때만 빌드)
void Example_Limit_CANOPEN_DRV(void);
void Example_Velocity_CANOPEN_DRV(uint8_t gear, float speed_mps);
void Example_Torque_CANOPEN_DRV(uint8_t gear, float accel_pct);
void Example_Brake_CANOPEN_DRV(float brake_pct);
void Example_Mode_Switch_CANOPEN_DRV(void);
void Example_Drive_Ctrl_CANOPEN_DRV(void);
void Example_Scenario_CANOPEN_DRV(void);
void Example_Ch_Command_CANOPEN_DRV(void);


#include "DRV_FL/DRV_FL_common.h"
#include "DRV_FR/DRV_FR_common.h"
#include "DRV_RL/DRV_RL_common.h"
#include "DRV_RR/DRV_RR_common.h"

#include "drv_ctrl/drv_ctrl_core.h"
#include "drv_ctrl/ctrl_drv_motor_comm.h"
#include "drv_cmd/drv_ch_cmd.h"
#include "drv_cmd/drv_ch_api.h"

#endif // __PROC_CANOPEN_DRV_COMMON_H_
