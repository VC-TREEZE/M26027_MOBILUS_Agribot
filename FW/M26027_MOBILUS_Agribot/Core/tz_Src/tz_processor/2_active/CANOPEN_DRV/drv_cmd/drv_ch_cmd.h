#ifndef __PROC_DRV_CH_CMD_H_
#define __PROC_DRV_CH_CMD_H_

#include "common_ot_util.h"

/*
 * 구동 모터 채널 명령 처리 (proc_comm 채널별 변수 -> 채널 API)
 *  - 채널 데이터 : proc_comm.drv_motor[ch] (st_proc_drv_motor, proc_common.h)
 *      입력 : gear_cmd / mode_cmd / speed_mps_cmd / torque_001a_cmd / brake_pct_cmd / emg_cmd
 *             max_speed_mps_cmd / acc_mps2_cmd / dec_mps2_cmd (0 = 기본값)
 *      상대 위치 : mode_cmd = DRV_CH_MODE_POSITION, relative_position_cmd (0 = 자리 유지),
 *                  position_speed_01hz_cmd (0 = 기본 저속), position_request_cmd 증가 시 1회 요청.
 *                  기어 방향 미사용. 긴급/브레이크 우선, 주행 중이면 정상정지 후 위치 API 접수.
 *                  같은 이동 재요청도 요청 번호를 다시 증가한다. 유지 중에는 증가시키지 않는다.
 *                  피드백 position_request_st = 접수 번호, position_active_st = 모드 확인 상태.
 *      출력 : act_cmd / brake_torque_001a_cmd / speed_01hz_st / speed_mps_st
 *  - 속도 단위 : 입출력 m/s, 내부(드라이버) 0.1Hz 정류주파수
 *      변환 함수 : Drv_Mps_To_01Hz / Drv_01Hz_To_Mps (CANOPEN_DRV_common.c)
 *  - 구동 모터 상태(속도)만 사용한다. 다른 장치(조향 등) 상태는 보지 않는다.
 *  - 주행 제어기(DRV_CTRL_CMD.enable = 1) 사용 중에는 실행하지 않는다.
 *
 *  판단 순서 (채널별, DRV_CH_CMD_PERIOD_MS 주기)
 *   0. 긴급 정지(emg_cmd)              -> 최대 역토크(DRV_BRK_EMG_001A) 제동 -> 정지 -> 잠김 (기어 무관, 해제 전까지 유지)
 *   1. 기어 P                         -> 잠김 (드라이버 정상정지 0x10 : 정지 후 자가잠금 전류 유지)
 *   2. 브레이크 > 0
 *        |속도| > 정지 속도           -> 제동 : Drv_Brake_Calc 역토크 (토크 모드)
 *        |속도| <= 정지 속도          -> 잠김
 *        속도 부호가 제동 시작 방향과 반대 -> 즉시 잠김 (0 통과 = 역토크로 역주행 시작 방지)
 *   3. 브레이크 0 + 기어 R/D + 지령 > 0 -> 잠김 해제, 주행 (속도/토크 모드, 방향 = 기어)
 *   4. 그 외 (지령 0 / N)              -> 잠김 상태면 유지, 아니면 대기
 *                                       (속도 모드 D/R : 속도 0 지령, 토크 모드 또는 N : 토크 0)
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

// 모드 (drv_motor[].mode_cmd)
#define DRV_CH_MODE_SPEED				0
#define DRV_CH_MODE_TORQUE				1
#define DRV_CH_MODE_POSITION				2		// 요청 번호 변경 시 상대 이동 1회 (기어 방향 미사용)

// 지령 종류 (drv_motor[].act_cmd)
#define DRV_ACT_NONE					0		// 통신/Init 미완료
#define DRV_ACT_LOCK					1		// 잠김 (정상정지 0x10)
#define DRV_ACT_DRIVE					2		// 주행
#define DRV_ACT_BRAKE					3		// 역토크 제동
#define DRV_ACT_IDLE					4		// 지령 0 / N
#define DRV_ACT_POSITION					5		// 상대 위치 요청/유지 (성립 확인: position_active_st)


// 처리 주기
#define DRV_CH_CMD_PERIOD_MS			(10U)

// 브레이크 (역토크) 튜닝값 - 실차 검증하며 조정
#define DRV_BRK_MAX_001A				(800)		// 브레이크 100% 역토크 0.01A (8.00A)
#define DRV_BRK_EMG_001A				(1500)		// 긴급 정지 역토크 0.01A (15.00A)
#define DRV_BRK_STOP_SPD_MPS			(0.016f)	// 정지 판정 |속도| m/s (바퀴 약 0.5RPM) -> 잠김
#define DRV_BRK_FADE_SPD_MPS			(0.16f)		// 이 속도 미만에서 역토크 감소 시작 m/s (바퀴 약 5RPM)
#define DRV_BRK_FADE_MIN				(0.3f)		// 정지 직전 최소 역토크 비율 (역방향 구동 방지)


uint8_t Drv_Brake_Calc(pst_proc_drv_motor drv);

void Initialize_Ch_Cmd_CANOPEN_DRV(void);
void Proc_Ch_Cmd_CANOPEN_DRV(void);


#endif // __PROC_DRV_CH_CMD_H_
