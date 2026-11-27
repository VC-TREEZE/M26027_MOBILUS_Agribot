#ifndef __DRV_CTRL_CORE_H_
#define __DRV_CTRL_CORE_H_

#include <stdint.h>

#include "common_ot_util.h"

/*
 * ============================================================================================
 *  구동 주행 / 역토크 제동 제어기 (4륜 공용)
 * ============================================================================================
 *  ※ 현재 사용 안 함 (DRVC_DEFAULT_ENABLE = 0) : 채널 명령(proc_comm.drv_motor[], drv_cmd/)이 기본.
 *     추후 통합 주행 프로세스 개발 시 참고 코드
 *       - 재확인 정지 시퀀스 : BRAKE(역토크) -> 정지 판정 -> HOLD -> P단 안정 후 PARK (밀리면 HOLD 복귀)
 *       - 힐 홀드           : HOLD 바퀴 위치 PID, 적분 = 경사 부하 학습 (+ IMU 경사 보상)
 *       - 언덕 출발 보조     : HOLD -> DRIVE 시 HOLD 토크를 바닥값으로 유지 후 페이드, 밀림 보상
 *     켜면(Ctrl_Drive_Enable(true)) 채널 명령은 정지된다. (같은 모터에 두 경로가 지령하지 않도록)
 *  구조 (ECM_ECU_CTRL sbw_controller 와 같은 형식)
 *    ctrl_drv_motor_comm.c : 10ms 마다 입력(drvc_in) 채움 -> Drv_Ctrl_Update() -> 출력(drvc_out)을 채널 API로 전달
 *    drv_ctrl_controller.c : 상태 판단 + 토크/방향 계산 (CAN 송신 없음)
 *
 *  상태 (DRVC_ST_*)
 *    INIT    : 바퀴 통신/Init 미완료 -> 지령 없음
 *    PARK    : P단 정지 유지 확정 -> 드라이버 정상정지(0x10, 자가잠금 전류)
 *    HOLD    : 정지 유지 (바퀴 위치 PID + 경사 보상) -> 밀림 방지, 적분값 = 경사 부하 추정
 *    NEUTRAL : N단 -> 토크 0 (주행 중) / 정지 시 HOLD (DRVC_NEUTRAL_HOLD)
 *    DRIVE   : 가속 (속도 모드 = 목표 속도 / 토크 모드 = 목표 토크 + 언덕 출발 보조 + 밀림 보상)
 *    COAST   : 가속 페달 해제 주행 -> 약한 회생 역토크 (엔진 브레이크 느낌)
 *    BRAKE   : 브레이크 / 정지 요청 / 진행 반대 기어 / 주행 중 P -> 역토크 제동 후 HOLD
 *    EMG     : 비상 정지 -> 최대 역토크 제동 후 HOLD (해제 : emg_req = 0 + 가속 페달 0)
 *
 *  역토크 제동 토크 (바퀴별, 차량 전진 방향 = +)
 *    T_brake = -sign(v_w) * [ BRK_MAX * brake% * fade(|v_w|) + K_BRK_DAMP * |v_w| ]   (+ 감속도 피드백 PI)
 *              + T_slope (경사 보상 : 정지 직전 밀림 방지)
 *    fade : 정지 직전 역토크가 반대 방향 구동으로 넘어가지 않도록 |v| < BRK_FADE_MPS 구간에서 줄인다.
 *
 *  [실차 튜닝 순서]
 *   1) 바퀴 외경(DRVC_WHEEL_DIAMETER_M), 홀 카운트/바퀴 1회전(DRVC_POS_CNT_PER_REV) 실측 입력
 *   2) DRVC_MODE_SPEED 로 저속 주행 확인 -> 피드백 부호/속도(m/s) 확인
 *   3) 평지 BRAKE : DRVC_BRK_MAX_A 를 낮게 시작해 제동거리/울컥거림 보면서 올림 -> K_BRK_DAMP
 *   4) 평지 HOLD : DRVC_HOLD_KP -> KD -> KI 순서, 경사지에서 밀림(rollback_cnt) 확인
 *   5) 경사지 언덕 출발 : DRVC_HILL_* 확인, IMU 연결 시 DRVC_SLOPE_FF_A 튜닝
 *   6) EMG : DRVC_EMG_BRK_A / DRVC_EMG_RATE_A_S
 *  속도 단위는 m/s, 가속도 m/s^2 (0.1Hz 변환은 Drv_Mps_To_01Hz / Drv_01Hz_To_Mps)
 *  모든 전류 단위는 A (모터 상전류 지령, 채널에서 0.01A로 변환)
 * ============================================================================================
 */


// ========================================================
// 0. 제어 주기 / 사용 여부
// ========================================================
#define DRVC_PERIOD_MS				(10U)		// 제어 주기 (RPDO1 최소 송신 간격과 같게)
#define DRVC_DT_MIN_SEC				(0.005f)
#define DRVC_DT_MAX_SEC				(0.050f)	// 루프 공백 시 미분/적분 폭주 방지
#define DRVC_CMD_TIMEOUT_MS			(300U)		// 주행 명령(Ctrl_Drive_Command) 미갱신 시 정지 요청
#define DRVC_DEFAULT_ENABLE			(0U)		// 1: 부팅 시 제어기 사용, 0: 채널 명령(proc_comm.drv_motor[]) 사용
#define DRVC_REQUIRE_ALL_WHEELS		(1U)		// 1: 한 바퀴라도 통신/Init 미완료면 주행 금지(정지 유지), 0: 유효 바퀴만으로 주행


// ========================================================
// 1. 차량 / 기구 상수 (실측 후 입력)
// ========================================================
#define DRVC_WHEEL_DIAMETER_M		(CANOPEN_DRV_WHEEL_DIAMETER_M)	// 바퀴 외경 [m] (CANOPEN_DRV_common.h 에서 입력)
#define DRVC_POS_CNT_PER_REV		(300.0f)	// 홀 위치 카운트 / 바퀴 1회전 (10극쌍 x 6 x 감속 5 추정) ※ 실측 필요
#define DRVC_WHEEL_CNT				(4U)

// 휠 인덱스
#define DRVC_W_FL					0
#define DRVC_W_FR					1
#define DRVC_W_RL					2
#define DRVC_W_RR					3


// ========================================================
// 2. 속도 판정 (m/s)
// ========================================================
#define DRVC_SPEED_LPF_ALPHA		(0.30f)		// 차속 LPF (10ms 기준)
#define DRVC_ACC_LPF_ALPHA			(0.10f)		// 가속도 LPF
#define DRVC_V_HOLD_ENTER_MPS		(0.083f)		// 이 속도 미만이 HOLD_ENTER_MS 지속되면 정지 판정 m/s (0.3 km/h)
#define DRVC_HOLD_ENTER_MS			(100U)
#define DRVC_V_MOVE_MPS				(0.222f)		// 이 속도 초과 시 주행 판정 m/s (0.8 km/h, 히스테리시스)
#define DRVC_V_DIR_CONFLICT_MPS		(0.139f)		// 기어 방향과 반대로 이 속도 초과 시 밀림/반대 진행 -> 제동 m/s (0.5 km/h)


// ========================================================
// 3. 주행 (DRIVE)
// ========================================================
#define DRVC_THROTTLE_DEADBAND		(3.0f)		// 가속 페달 % 데드밴드
#define DRVC_BRAKE_DEADBAND			(2.0f)		// 브레이크 % 데드밴드

// 속도 모드
#define DRVC_SPEED_MAX_FWD_MPS		(1.667f)		// 가속 100% 전진 목표 속도 m/s (6 km/h)
#define DRVC_SPEED_MAX_REV_MPS		(0.833f)		// 가속 100% 후진 목표 속도 m/s (3 km/h)
#define DRVC_SPEED_SLEW_MPS2		(0.833f)		// 목표 속도 변화율 m/s^2 (3 km/h/s, 드라이버 가감속 0x2006/7 과 별도)

// 토크 모드
#define DRVC_DRIVE_MAX_A			(15.0f)		// 가속 100% 구동 전류 (문서 리모컨 풀스케일 15.00A)
#define DRVC_DRIVE_REV_MAX_A		(10.0f)		// 후진 최대 구동 전류
#define DRVC_DRIVE_RATE_A_S			(10.0f)		// 구동 토크 변화율 (문서 10.00A/s)
#define DRVC_OVERSPEED_MARGIN_MPS	(0.278f)		// 최대 속도 초과 구간에서 구동 토크 선형 감소 m/s (1 km/h)

// 언덕 출발 보조 (HOLD -> DRIVE, 토크 모드) : HOLD 적분 토크를 바닥값으로 유지 후 페이드
#define DRVC_HILL_ASSIST_ENABLE		(1U)
#define DRVC_HILL_FADE_MS			(800U)		// 주행 판정 후 보조 토크 0까지 줄이는 시간
#define DRVC_HILL_MAX_MS			(3000U)		// 출발 못 하면 이 시간 후 보조 해제

// 밀림 보상 (DRIVE, 토크 모드) : 기어 반대 방향으로 밀리면 기어 방향 토크 추가
#define DRVC_K_ROLLBACK_A_PER_MPS	(14.4f)		// 밀림 속도 1 m/s 당 보상 전류 A (4 A/(km/h))
#define DRVC_ROLLBACK_MAX_A			(8.0f)


// ========================================================
// 4. 가속 해제 (COAST)
// ========================================================
#define DRVC_K_COAST_A_PER_MPS		(1.8f)		// 회생 역토크 = K * |v|, A/(m/s) (0.5 A/(km/h))
#define DRVC_COAST_MAX_A			(3.0f)
#define DRVC_COAST_RATE_A_S			(10.0f)


// ========================================================
// 5. 역토크 제동 (BRAKE) - 실차 검증하며 상향
// ========================================================
#define DRVC_BRK_MAX_A				(8.0f)		// 브레이크 100% 역토크 전류 ※ 낮게 시작 (PC 최대 제동전류 6.00A 설정 영향 확인)
#define DRVC_K_BRK_DAMP_A_PER_MPS	(1.8f)		// 속도 비례 감쇠 A/(m/s) (0.5 A/(km/h), 고속일수록 제동 보강)
#define DRVC_BRK_FADE_MPS			(0.278f)		// 이 속도 이하에서 역토크 선형 감소 m/s (1 km/h, 반대 구동 방지)
#define DRVC_BRK_FADE_MIN			(0.30f)		// 페이드 최소 비율 (0이면 정지 직전 제동력 없음)
#define DRVC_BRK_RATE_A_S			(40.0f)		// 제동 토크 변화율 (저크 제한)
#define DRVC_STOP_BRAKE_PCT			(40.0f)		// 정지 요청(stop_req / P단 주행 / 반대 기어 / 고장) 시 브레이크 %

// 감속도 피드백 PI (0: 사용 안 함) : 목표 감속도 = brake% * DRVC_DECEL_MAX
#define DRVC_DECEL_FB_ENABLE		(0U)
#define DRVC_DECEL_MAX_MPS2			(2.0f)		// 브레이크 100% 목표 감속도
#define DRVC_DECEL_KP_A				(2.0f)		// A / (m/s^2)
#define DRVC_DECEL_KI_A				(1.0f)
#define DRVC_DECEL_I_MAX_A			(5.0f)


// ========================================================
// 6. 비상 정지 (EMG)
// ========================================================
#define DRVC_EMG_BRK_A				(15.0f)		// 비상 역토크 전류
#define DRVC_EMG_RATE_A_S			(150.0f)


// ========================================================
// 7. 정지 유지 (HOLD) / 주차 (PARK) - 밀림 방지
// ========================================================
#define DRVC_HOLD_KP_A_PER_CNT		(0.05f)		// 위치 오차 1카운트당 전류
#define DRVC_HOLD_KI_A_PER_CNT_S	(0.10f)		// 적분 (경사 부하 학습)
#define DRVC_HOLD_KD_A_PER_MPS		(10.8f)		// 속도 감쇠 A/(m/s) (3 A/(km/h))
#define DRVC_HOLD_I_MAX_A			(12.0f)
#define DRVC_HOLD_MAX_A				(15.0f)
#define DRVC_HOLD_DEADBAND_CNT		(1.0f)		// 위치 오차 데드밴드 (채터링 방지)
#define DRVC_ROLLBACK_CNT			(30.0f)		// HOLD 중 이 카운트 이상 밀리면 밀림 판정 (약 0.1회전)
#define DRVC_NEUTRAL_HOLD			(1U)		// 1: N단 정지 시에도 HOLD (경사지 밀림 방지)
#define DRVC_PARK_DELAY_MS			(1000U)		// P단 HOLD 안정 후 드라이버 정상정지(0x10)로 전환
#define DRVC_PARK_SETTLE_CNT		(5.0f)		// PARK 전환 허용 위치 오차


// ========================================================
// 8. 경사 보상
// ========================================================
#define DRVC_SLOPE_FF_A				(10.0f)		// 경사 sin(pitch)=1 일 때 바퀴당 보상 전류 (m*g*r / (Kt*G*4)) ※ 튜닝
#define DRVC_SLOPE_MAX_DEG			(20.0f)


// 기어 (proc_comm.vcu_gear_mode 와 같은 값)
#define DRVC_GEAR_P					0
#define DRVC_GEAR_R					1
#define DRVC_GEAR_N					2
#define DRVC_GEAR_D					3

// 주행 방식
#define DRVC_MODE_SPEED				0			// 가속 페달 -> 목표 속도 (드라이버 속도 폐루프)
#define DRVC_MODE_TORQUE			1			// 가속 페달 -> 목표 토크 (전류 제어)

// 제어기 상태
#define DRVC_ST_INIT				0
#define DRVC_ST_PARK				1
#define DRVC_ST_HOLD				2
#define DRVC_ST_NEUTRAL				3
#define DRVC_ST_DRIVE				4
#define DRVC_ST_COAST				5
#define DRVC_ST_BRAKE				6
#define DRVC_ST_EMG					7

// 바퀴별 출력 지령
#define DRVC_CMD_NONE				0			// 송신 안 함
#define DRVC_CMD_SPEED				1			// value = 0.1Hz
#define DRVC_CMD_TORQUE				2			// value = 0.01A
#define DRVC_CMD_STOP				3			// 드라이버 0x10
#define DRVC_CMD_EMG_STOP			4			// 드라이버 0x11 (피드백 없는 바퀴 비상 대체)
#define DRVC_CMD_FREE_STOP			5			// 드라이버 0x12


// 바퀴별 피드백 입력 (차량 전진 = +)
typedef struct {
	uint8_t valid;				// 통신 + Init 완료
	uint8_t fault;				// 드라이버 고장 코드 (0 = 정상)
	float speed_mps;			// 바퀴 선속도 m/s
	int32_t position;			// 홀 위치 카운트
	float phase_current_a;		// 상전류 (부호 없음)
	uint8_t last_cmd;			// 직전 출력 지령 (DRVC_CMD_*)
} DrvCtrlWheelIn_t;

// 10ms 마다 갱신되는 입력
typedef struct {
	float dt;					// 루프 간격 (sec)
	uint8_t gear;				// DRVC_GEAR_*
	uint8_t drive_mode;			// DRVC_MODE_*
	float throttle_pct;			// 가속 0~100 %
	float brake_pct;			// 브레이크 0~100 %
	uint8_t stop_req;			// 정지 요청 (역토크 감속 후 유지)
	uint8_t emg_req;			// 비상 정지
	float slope_deg;			// 차량 피치 (+ = 전진 방향 오르막)
	uint8_t slope_valid;		// 1: slope_deg 사용 (IMU 연결 시)
	DrvCtrlWheelIn_t wheel[DRVC_WHEEL_CNT];
} DrvCtrlInput_t;

// 최종 지령 + 진단값
typedef struct {
	uint8_t state;				// DRVC_ST_*
	uint8_t cmd[DRVC_WHEEL_CNT];		// DRVC_CMD_*
	int16_t value[DRVC_WHEEL_CNT];		// SPEED: 0.1Hz / TORQUE: 0.01A (차량 전진 = +)

	float vehicle_speed_mps;	// 유효 바퀴 평균 m/s (LPF)
	float vehicle_acc_mps2;		// 가속도 (LPF)
	uint8_t standstill;			// 정지 판정
	uint8_t rollback;			// 밀림 감지 (HOLD 위치 오차 초과 / 기어 반대 진행)
	uint32_t rollback_cnt;		// 밀림 감지 횟수 (실차 튜닝 확인용)
	float slope_load_a;			// HOLD 적분으로 학습한 경사 부하 (바퀴 평균, A)
	float tq_drive_a;			// 성분별 토크 (바퀴 평균, A) - 디버그
	float tq_brake_a;
	float tq_slope_a;
	float tq_hold_a;
} DrvCtrlOutput_t;

extern DrvCtrlInput_t  drvc_in;
extern DrvCtrlOutput_t drvc_out;

void Drv_Ctrl_Reset(void);
void Drv_Ctrl_Update(const DrvCtrlInput_t *in, DrvCtrlOutput_t *out);


#endif // __DRV_CTRL_CORE_H_
