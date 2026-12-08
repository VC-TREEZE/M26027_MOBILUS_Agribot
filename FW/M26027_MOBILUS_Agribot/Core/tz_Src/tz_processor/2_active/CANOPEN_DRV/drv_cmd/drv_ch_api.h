#ifndef __PROC_DRV_CH_API_H_
#define __PROC_DRV_CH_API_H_

#include "common_ot_util.h"

/*
 * 구동 모터 명령 API (상위 -> 구동 채널 명령)
 *  - proc_comm.drv_motor[ch] 의 입력(XXX_cmd)은 이 함수들로만 쓴다. (변수 직접 입력 금지)
 *  - 함수가 명령 사이 조건을 정리한다. 모터 송신 / 모드 전환 확인 / 램프는 채널 명령(drv_ch_cmd.c)이 한다.
 *  - ch : DRV_CH_FL / FR / RL / RR 또는 DRV_CH_ALL (4륜 같은 명령)
 *  - 반환 : DRV_CMD_OK (0) = 접수, 그 외 = 거부 이유 (DRV_CH_ALL 은 거부된 채널의 첫 이유, 나머지 채널은 처리)
 *  - 상위는 DRV_CMD_TIMEOUT_MS(300ms) 보다 짧은 주기로 명령 API 를 부른다. 끊기면 제동 -> 위치 고정
 *
 *  주행 (페달처럼 매 주기 호출, 두 함수 호출 순서 무관)
 *   Ctrl_Drive_Speed_DRV_CH(ch, gear, speed_mps)    속도 모드 : 기어 + 목표 속도 m/s (크기, 방향 = 기어)
 *   Ctrl_Drive_Torque_DRV_CH(ch, gear, accel_pct)   토크 모드 : 기어 + 가속 0 ~ 100 % (100 % = DRV_TORQUE_100PCT_001A)
 *   Ctrl_Brake_DRV_CH(ch, brake_pct)                브레이크 0 ~ 100 % : > 0 이면 가속 무시, 정지 후 위치 고정
 *
 *   기어 : P = 정지 상태만 / N = 항상 / D, R = 정지 또는 같은 방향 주행 중
 *          거부되면 (반대 방향 주행 중 D/R, 주행 중 P) 기존 기어 유지 + 가속 0 (관성) -> DRV_CMD_REJ_GEAR
 *   가속 : P / N 에서는 무시 (P = 위치 고정, N = 관성). 최대 속도 초과 값은 최대 속도로 제한
 *          모드가 바뀌면 (주행 중 포함) 모드 전환 -> 에코 확인 -> 지령 적용. 토크는 램프로 순차 변화
 *
 *  정지 (1회 호출)
 *   Ctrl_Emg_Stop_DRV_CH(ch)   긴급정지 0x11 (최우선, 주행 명령 거부) : 긴급정지 스위치(토글) ON 시
 *   Ctrl_Release_DRV_CH(ch)    긴급정지 해제 : 스위치 OFF 시. 해제 후 가속 0 을 한 번 받아야 가속 적용 (밟은 채 해제 시 출발 방지)
 *                              ※ 긴급정지 중에는 가속으로 풀리지 않는다.
 *   Ctrl_Stop_DRV_CH(ch)       정상정지 0x10 (FailSafe 용, 정지 후 유지력 없음 -> 경사로 밀림). 해제 = Ctrl_Release_DRV_CH
 *                              평소 정지는 Ctrl_Brake_DRV_CH (제동 -> 위치 고정)
 *
 *  설정 : Ctrl_Set_Limit_DRV_CH(ch, max_speed_mps, acc_mps2, dec_mps2)  (0 = 기본값)
 */


#define DRV_CH_ALL						(0xFF)		// 4륜 같은 명령

// 반환 (명령 API)
#define DRV_CMD_OK						0			// 접수
#define DRV_CMD_REJ_CH					1			// 잘못된 채널
#define DRV_CMD_REJ_NOT_READY			2			// 통신/Init 미완료
#define DRV_CMD_REJ_EMG					3			// 긴급정지 중 (Ctrl_Release_DRV_CH 필요)
#define DRV_CMD_REJ_GEAR				4			// 기어 변경 거부 (기존 기어 유지, 가속 0)
#define DRV_CMD_REJ_WAIT				5			// 긴급정지 해제 후 가속 0 확인 전 (가속 무시)

// 토크 모드 가속 100 % 에 해당하는 토크 0.01A (드라이버 최대 CANOPEN_DRV_TORQUE_CMD_MAX 24.50A 이하) ※ 실기 결정
#define DRV_TORQUE_100PCT_001A			(1500)

// 기어 변경 허용 정지 판정 |속도| m/s (드라이버 측정 하한 ≈0.063 m/s 이상) ※ 실기 결정
#define DRV_GEAR_STOP_SPD_MPS			(0.07f)


// 주행 / 제동
uint8_t Ctrl_Drive_Speed_DRV_CH(uint8_t ch, uint8_t gear, float speed_mps);
uint8_t Ctrl_Drive_Torque_DRV_CH(uint8_t ch, uint8_t gear, float accel_pct);
uint8_t Ctrl_Brake_DRV_CH(uint8_t ch, float brake_pct);

// 정지 / 해제
uint8_t Ctrl_Stop_DRV_CH(uint8_t ch);
uint8_t Ctrl_Emg_Stop_DRV_CH(uint8_t ch);
uint8_t Ctrl_Release_DRV_CH(uint8_t ch);

// 설정 (0 = 기본값)
uint8_t Ctrl_Set_Limit_DRV_CH(uint8_t ch, float max_speed_mps, float acc_mps2, float dec_mps2);

// 상태 (ch 한 채널)
uint8_t IS_Ready_DRV_CH(uint8_t ch);
uint8_t IS_Lock_DRV_CH(uint8_t ch);
uint8_t IS_Stopped_DRV_CH(uint8_t ch);
uint8_t IS_Fb_Lost_DRV_CH(uint8_t ch);
uint8_t IS_Cmd_Lost_DRV_CH(uint8_t ch);
uint8_t Get_Act_DRV_CH(uint8_t ch);
uint8_t Get_Gear_DRV_CH(uint8_t ch);
uint8_t Get_Fault_DRV_CH(uint8_t ch);
float Get_Speed_Mps_DRV_CH(uint8_t ch);


#endif // __PROC_DRV_CH_API_H_
