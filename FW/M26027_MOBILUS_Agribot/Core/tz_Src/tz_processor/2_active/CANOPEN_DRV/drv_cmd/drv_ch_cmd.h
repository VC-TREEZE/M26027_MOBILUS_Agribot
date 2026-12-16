#ifndef __PROC_DRV_CH_CMD_H_
#define __PROC_DRV_CH_CMD_H_

#include "common_ot_util.h"

/*
 * 구동 모터 채널 명령 처리 (proc_comm 채널별 변수 -> 채널 API) : 채널마다 독립 동작
 *  - 채널 데이터 : proc_comm.drv_motor[ch] (st_proc_drv_motor, proc_common.h)
 *      입력은 명령 API(drv_ch_api.h : Ctrl_Drive_Speed_DRV_CH / Ctrl_Drive_Torque_DRV_CH / Ctrl_Brake_DRV_CH ...)로만 쓴다.
 *      입력 : gear_cmd / mode_cmd / speed_mps_cmd / torque_001a_cmd / brake_pct_cmd / stop_cmd / emg_cmd
 *             max_speed_mps_cmd / acc_mps2_cmd / dec_mps2_cmd / position_speed_01hz_cmd (0 = 기본값)
 *      출력 : act_cmd / brake_torque_001a_cmd / rollback_brk_cmd / lock_position_cmd
 *      상태 : ready_st / fault_st / fb_lost_st / lock_st / speed_01hz_st / speed_mps_st / position_st
 *  - 부호 : 기어 진행 방향 = + (D/N/P : 차량 전진 = +, R : 차량 후진 = +) - 파싱에서 연산
 *           송신 시 기어 부호를 다시 곱해 채널 API(차량 전진 = +)로 넘긴다.
 *  - 속도 단위 : 입출력 m/s, 내부(드라이버) 0.1Hz 정류주파수
 *      변환 함수 : Drv_Mps_To_01Hz / Drv_01Hz_To_Mps (CANOPEN_DRV_common.c)
 *  - 구동 모터 상태(속도/위치)만 사용한다. 다른 장치(조향 등) 상태는 보지 않는다.
 *  - 고장 코드 / 피드백 끊김에도 정지하지 않는다. (상태만 알림 : fault_st / fb_lost_st)
 *  - 주행 제어기(DRV_CTRL_CMD.enable = 1) 사용 중에는 실행하지 않는다.
 *
 *  명령 시퀀스 (채널 API) : 속도 제어 / 토크 제어 / 위치 고정 / 정상정지 / 긴급정지
 *
 *  판단 순서 (채널별, DRV_CH_CMD_PERIOD_MS 주기)
 *   -. 명령 끊김 (명령 API 호출 없음 DRV_CMD_TIMEOUT_MS) -> 가속 0 + 브레이크 DRV_CMD_TIMEOUT_BRAKE_PCT (4번 흐름 -> 위치 고정)
 *   0. 긴급정지(emg_cmd)              -> DRV_EMG_HW_STOP 0 : 역토크 DRV_EMG_BRAKE_PCT 후 위치 고정 / 1 : 0x11 (기어/지령 무관 최우선, 해제 후 가속 전까지 유지)
 *   1. 정상정지(stop_cmd)             -> 정상정지(0x10) : 구동 중인 모터 정지만 (정지 후 유지력 없음)
 *   2. 기어 P                         -> 브레이크 동작 (DRV_PARK_BRAKE_PCT 이상, 4와 같은 흐름) -> 위치 고정 (가속 무시, 이미 고정이면 유지)
 *   3. 위치 고정 / 긴급정지 후 유지 중 (브레이크로 멈춘 뒤에는 고속 / 저속 무관 고정 유지)
 *        가속 > 0 DRV_LOCK_RELEASE_ACC_MS 유지 (브레이크 0) -> 고정 해제 : 설정 모드(속도/토크) 전환 송신 -> 이 채널 모드 에코 확인 -> 주행
 *        N + 브레이크 0               -> 고정 해제 : 토크 0 전환 확인 후 관성 (긴급정지 후는 가속 신호로만 해제)
 *        그 외 (기어 R/D 변경, 가속 0) -> 고정 유지
 *   4. 브레이크 > 0 (가속 0 강제)     -> 속도 모드 0 지령 제동 (261215, 역토크 대체). 감속도 0x2007 = 브레이크 % 에 비례
 *        (DRV_BRK_DEC_MIN_MPS2 ~ MAX, DRV_BRK_DEC_STEP_PCT 단위). 브레이크 0 / 가속이면 평소 감속도로 되돌림
 *        제동 시작 보강 : 속도 모드 확인 후 DRV_BRK_BOOST_MS 동안 DRV_BRK_BOOST_DEC_MPS2 (261215 효과 없음 확인 -> 0 = 끔, 아래 7 참고)
 *        속도 모드가 아니면 현재 속도를 먼저 보내 램프 시작점을 맞춘 뒤 모드 확인 후 0 (명령 끊김 / 밀림 / 파킹도 같은 흐름)
 *        저속 감속 줄이기 (261216) : |속도| DRV_BRK_TAPER_HI_MPS 이상 그대로, LO 까지 직선으로 DRV_BRK_TAPER_RATIO 배, LO 이하 그 배율
 *          (최소 DRV_BRK_TAPER_MIN_MPS2, 원래 값보다 크게 하지 않음). 브레이크 최대 / 명령 끊김 / 밀림 제동은 줄이지 않음
 *        브레이크 >= DRV_BRK_FULL_PCT : 긴급정지와 같은 역토크 DRV_EMG_BRAKE_PCT (261216 내리막 등 속도 모드 제동 부족 대비)
 *          정지 후 위치 고정 · 해제는 일반 브레이크와 같음 (긴급정지 고정 유지 아님)
 *        아래 중 먼저 오는 것에서 바로 위치 고정 (그 순간의 절대 위치, 261215 고정 대기 1초 삭제)
 *          |속도| <= DRV_BRK_LOCK_SPD_MPS / 0 통과 / 홀 위치 변화 없음 DRV_BRK_STALL_MS
 *   5. 가속 0 + 브레이크 0 + D/R + 기어 반대 방향 밀림 -> 자동 제동 (DRV_ROLLBACK_BRAKE_PCT) -> 4와 같은 흐름
 *   6. 가속 > 0 + 브레이크 0 + R/D   -> 주행 (속도/토크 모드, 방향 = 기어)
 *        채널 실행 모드가 가속 모드와 다르면 -> 모드 전환 (속도 = 현재 속도, 토크 = 목표 토크 바로) -> 에코 확인 -> 목표 지령
 *        토크 모드는 가속 지령을 바로 출력 (261215 평소 램프 삭제, 올림 / 내림 즉시)
 *        토크 모드 최대 속도 근처 : 예측 속도(속도 + 가속도 x 0.1s)가 최대에 닿으면 바닥 토크(처음) 또는 기억한 유지 토크로 내리고
 *          속도가 낮아지면 서서히 올림. 부하로 처지면 빠르게 올림 (261215 저속 튕김 대책, Torque_Drive_CANOPEN_DRV)
 *          제한 초기화 : 준비 안 됨 / 기어 변경 / 토크 주행 아님 / 가속 0. 유지 토크 기억 지움 : 준비 안 됨 / 기어 변경 / 최대 속도 변경
 *   7. 그 외 (가속 0 / N, 고정 아님)  -> 관성
 *        D/R : 속도 모드 0 지령 + 관성 감속도 DRV_COAST_DEC_MPS2 (261215 B1, 드라이버 PWM 유지 -> 브레이크 바로 반응)
 *              |속도| <= DRV_COAST_FREE_SPD_MPS 이면 자유 정지, 자유 정지 중 > DRV_COAST_RESUME_SPD_MPS 이면 다시 속도 모드
 *              (자유 정지 -> 속도 모드 제동은 드라이버가 PWM 을 0 부터 10ms 당 3% 로 올려 제동 시작 0.3~0.4s 늦음, 반복 밟기는 제동 안 됨)
 *        N / DRV_COAST_VEL_ON 0 : 자유 정지 0x12 (출력 차단, 전환 실패 시 토크 0)
 *        261215 토크 0 은 구르는 중 드라이버가 제동 전류를 흘려 확 멈춤 -> 쓰지 않음
 */


// 채널 번호 (proc_comm.drv_motor[] 인덱스)
#define DRV_CH_FL						PROC_CH_FL
#define DRV_CH_FR						PROC_CH_FR
#define DRV_CH_RL						PROC_CH_RL
#define DRV_CH_RR						PROC_CH_RR
#define DRV_CH_CNT						PROC_CH_CNT

// 기어 (drv_motor[].gear_cmd, vcu_gear_mode 와 같은 값)
#define DRV_CH_GEAR_P					0
#define DRV_CH_GEAR_R					1
#define DRV_CH_GEAR_N					2
#define DRV_CH_GEAR_D					3

// 가속 모드 (drv_motor[].mode_cmd)
#define DRV_CH_MODE_SPEED				0
#define DRV_CH_MODE_TORQUE				1

// 지령 종류 (drv_motor[].act_cmd)
#define DRV_ACT_NONE					0		// 통신/Init 미완료
#define DRV_ACT_LOCK					1		// 위치 고정 (0x03, 절대 위치) : 성립 확인 lock_st
#define DRV_ACT_DRIVE					2		// 주행 (속도/토크)
#define DRV_ACT_BRAKE					3		// 역토크 제동 (토크)
#define DRV_ACT_COAST					4		// 관성 (D/R 속도 모드 0 지령 + 관성 감속도 / N 자유 정지)
#define DRV_ACT_LOCK_WAIT				5		// 고정 대기 : 261215 부터 쓰지 않음 (제동 -> 바로 위치 고정), 번호 유지
#define DRV_ACT_RELEASE					6		// 고정 해제 : 설정 모드 전환 확인 중 (지령 0)
#define DRV_ACT_STOP					7		// 정상정지 (0x10)
#define DRV_ACT_EMG						8		// 긴급정지 고정 (DRV_EMG_HW_STOP 0 : 역토크 후 위치 고정, 1 : 0x11)
#define DRV_ACT_MODE_CHG				9		// 주행 모드 전환 확인 중 (속도 = 현재 속도 / 토크 = 0 지령 -> 에코 확인 후 DRIVE)

// Drv_Brake_Calc 반환
#define DRV_BRK_RUN						0		// 제동 중 (역토크 계산)
#define DRV_BRK_STOP					1		// 저속 |속도| <= DRV_BRK_LOCK_SPD_MPS (위치 고정으로)
#define DRV_BRK_CROSS					2		// 0 통과 (역토크 0, 위치 고정으로)


// 처리 주기
#define DRV_CH_CMD_PERIOD_MS			(10U)

// 브레이크 (속도 모드 제동 감속도, 261215) - 실차 검증하며 조정. 1 m/s^2 = 1592 (0.1Hz/s)
#define DRV_BRK_DEC_MIN_MPS2			(5.0f)		// 브레이크 0 % 쪽 감속도 m/s^2 (평소 기본 감속도와 같음) ※ 실기 결정
#define DRV_BRK_DEC_MAX_MPS2			(16.0f)		// 브레이크 100 % 감속도 m/s^2 (261215 무부하 바퀴 0x406C 6A 최대 감속 약 26,000 = 16.3) ※ 실기 결정
#define DRV_BRK_DEC_STEP_PCT			(5.0f)		// 감속도 바꾸는 브레이크 % 단위 (올림)
// 저속 제동 감속 줄이기 (261216) : 멈추기 직전 감속을 줄여 부드럽게 서고 위치 고정 충격을 줄임 ※ 실기 결정 (땅 시험)
#define DRV_BRK_TAPER_ON				(1)			// 1 = 사용, 0 = 끔 (모든 속도에서 브레이크 % 비례 감속도)
#define DRV_BRK_TAPER_HI_MPS			(1.0f)		// 이 속도 이상은 그대로 m/s
#define DRV_BRK_TAPER_LO_MPS			(0.3f)		// 이 속도 이하는 DRV_BRK_TAPER_RATIO 배 m/s (HI ~ LO 직선)
#define DRV_BRK_TAPER_RATIO				(0.5f)		// 저속 감속 배율 (브레이크 감속도 대비)
#define DRV_BRK_TAPER_MIN_MPS2			(3.0f)		// 줄인 감속도 최소 m/s^2 (브레이크 감각 유지)
#define DRV_BRK_TAPER_STEP_MPS			(0.1f)		// 판단 속도 단위 m/s (올림 : 홀 속도 지연 보수, RPDO2 재송신 줄임)
#define DRV_BRK_BOOST_DEC_MPS2			(16.0f)		// 제동 시작 보강 감속도 m/s^2 (브레이크 감속도가 이보다 작을 때만) ※ 실기 결정
#define DRV_BRK_BOOST_MS				(0U)		// 제동 시작 보강 시간 ms (속도 모드 확인 후부터, 0 = 보강 안 함). 261215 제동검사5 : 지연 원인은 자유 정지 후 PWM 상승 -> 끔

// 관성 (261215 B1) : D/R 가속 0 + 브레이크 0 -> 속도 모드 0 지령 + 낮은 감속도 (드라이버 PWM 을 끄지 않아 브레이크가 바로 걸림)
#define DRV_COAST_VEL_ON				(1)			// 1 = 속도 모드 관성 (B1), 0 = 자유 정지 0x12 관성 (이전 방식)
#define DRV_COAST_DEC_MPS2				(1.5f)		// 관성 감속도 m/s^2 (무부하 바퀴 자연 감속 약 1.8) ※ 실기 결정 (땅에서 자연 감속과 맞춤)
#define DRV_COAST_FREE_SPD_MPS			(0.10f)		// 이 속도 이하면 자유 정지 m/s (정지 근처 속도 0 유지 전류 방지)
#define DRV_COAST_RESUME_SPD_MPS		(0.30f)		// 자유 정지 후 이 속도를 넘으면 다시 속도 모드 관성 m/s
#define DRV_BRK_FULL_PCT				(99.0f)		// 이 브레이크 % 이상이면 긴급정지 역토크 (DRV_EMG_BRAKE_PCT) 로 제동 (261216)
#define DRV_PARK_BRAKE_PCT				(50.0f)		// 기어 P 제동 세기 % (브레이크가 더 크면 브레이크 값) ※ 실기 결정

// 브레이크 (역토크) 튜닝값 - 261215 부터 긴급정지만 사용
#define DRV_BRK_MAX_001A				(800)		// 역토크 100% 0.01A (8.00A)
#define DRV_BRK_FADE_SPD_MPS			(0.16f)		// 이 속도 미만에서 역토크 감소 시작 m/s (바퀴 약 5RPM)
#define DRV_BRK_FADE_MIN				(0.3f)		// 정지 직전 최소 역토크 비율 (역방향 구동 방지)

// 제동 -> 위치 고정 넘김 (먼저 오는 것) : 홀 속도는 정지 근처에서 늦고 튀므로 (261215 실측) 홀 위치 정지도 같이 본다
#define DRV_BRK_LOCK_SPD_MPS			(0.10f)		// 이 속도 이하면 위치 고정 m/s (바퀴 약 3RPM) ※ 실기 결정
#define DRV_BRK_STALL_MS				(50U)		// 홀 위치 변화 없음 지속 시간 -> 위치 고정 ※ 실기 결정
#define DRV_BRK_STALL_POS_CNT			(0)			// 위치 정지로 보는 홀 카운트 변화 (1 카운트 약 6.3mm)

// 긴급정지 방식 (261215) : 0 = 역토크 제동 DRV_EMG_BRAKE_PCT -> 위치 고정 (해제 전까지 고정 유지)
//                         1 = 드라이버 0x11 비상 제동 (최대 제동전류 0x406C 로 제동, 정지 후 유지력 없음)
#define DRV_EMG_HW_STOP					(0)
#define DRV_EMG_BRAKE_PCT				(100.0f)	// 긴급정지 역토크 % (DRV_BRK_MAX_001A 기준)

// 위치 고정 해제 : 가속 신호가 이 시간 동안 끊김 없이 이어져야 해제 (리모컨 스틱 중앙 튐 방지)
#define DRV_LOCK_RELEASE_ACC_MS			(100U)

// 토크 모드 최대 속도 제한 (261215 2차, 속도 제한 PI 대체) : 최대 속도 도달 -> 바닥 토크 / 기억한 유지 토크로 내림 -> 서서히 올림
//  무부하 바퀴 모델(261215 로그로 맞춤, 지연 60~90ms) / 실차 추정 모델 시뮬레이션으로 정한 시작값 ※ 실기 결정
#define DRV_TQ_LIM_FLOOR_001A			((float)CANOPEN_DRV_TORQUE_MIN_DRIVE)	// 바닥 토크 0.01A (최소 구동 토크 0.20A) : 최대 속도에서도 이 아래로는 안 내림
#define DRV_TQ_LIM_KP					(50.0f)		// 0.01A / (m/s) : 0.50A per 1 m/s (예측 오차)
#define DRV_TQ_LIM_KI					(1000.0f)	// 0.01A / s / (m/s) : 10.00A/s per 1 m/s (서서히 올림 / 내림)
#define DRV_TQ_LIM_LEAD_S				(0.1f)		// 예측 속도 = 속도 + 가속도 x 이 시간 (홀 속도 지연 보상)
#define DRV_TQ_LIM_ACC_CNT				(7U)		// 가속도 계산 구간 : 지금과 이 주기 수 전 속도 차 (7 x 10ms = 70ms)
#define DRV_TQ_LIM_OFF_MPS				(0.3f)		// 끄기 / 순간 부하 판단 : 속도 < 최대 속도 - 이 값
#define DRV_TQ_LIM_FAST_001A_S			(2000.0f)	// 순간 부하 올림 0.01A / s (20A/s)
#define DRV_TQ_LIM_FAST_HOLD_PCT		(90.0f)		// 순간 부하 판단 : 유지 토크 >= 기억값 x 이 % (줄여서 느려진 것 제외)
#define DRV_TQ_LIM_HOLD_BAND_MPS		(0.15f)		// 유지 토크 기억 : |최대 속도 - 속도| < 이 값
#define DRV_TQ_LIM_HOLD_TC_MS			(500U)		// 유지 토크 기억 필터 시간
#define DRV_TQ_LIM_DT_MAX_MS			(30U)		// 적분 1회 최대 시간 (처리가 밀려도 한 번에 크게 쌓이지 않게)

// 명령 끊김 : 명령 API(Ctrl_Drive_* / Ctrl_Brake / 정지 / 해제) 호출이 없으면 제동 -> 위치 고정
#define DRV_CMD_TIMEOUT_MS				(300U)		// 끊김 판단 시간 (상위는 이보다 짧은 주기로 호출)
#define DRV_CMD_TIMEOUT_BRAKE_PCT		(50.0f)		// 끊김 시 제동 세기 % ※ 실기 결정

// 가속 0 기어 반대 방향 밀림 자동 제동 (D/R, N 제외)
#define DRV_ROLLBACK_DETECT_SPD_MPS		(0.07f)		// 감지 속도 m/s (측정 하한 ≈0.063 m/s 이상) ※ 실기 결정
#define DRV_ROLLBACK_BRAKE_PCT			(50.0f)		// 자동 제동 세기 % ※ 실기 결정


uint8_t Drv_Brake_Calc(pst_proc_drv_motor drv, float brake_pct);

void Initialize_Ch_Cmd_CANOPEN_DRV(void);
void Proc_Ch_Cmd_CANOPEN_DRV(void);


#endif // __PROC_DRV_CH_CMD_H_
