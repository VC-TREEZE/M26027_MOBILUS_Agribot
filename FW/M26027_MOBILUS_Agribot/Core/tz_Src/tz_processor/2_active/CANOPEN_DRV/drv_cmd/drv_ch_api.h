#ifndef __PROC_DRV_CH_API_H_
#define __PROC_DRV_CH_API_H_

#include "common_ot_util.h"

/*
 * 구동 모터 명령 API (상위 -> 구동 채널 명령)
 *  - proc_comm.drv_motor[ch] 의 입력(XXX_cmd)은 이 함수들로만 쓴다. (변수 직접 입력 금지)
 *  - 함수가 명령 사이 조건을 정리한다. 모터 송신 / 모드 전환 확인은 채널 명령(drv_ch_cmd.c)이 한다.
 *  - ch : DRV_CH_FL / FR / RL / RR 또는 DRV_CH_ALL (4륜 같은 명령)
 *  - 반환 : true = 접수 (DRV_CH_ALL 은 4륜 모두 접수), false = 거부 (값 변경 없음)
 *  - 속도/토크는 크기만 넣는다. 방향 = 기어 (D 전진, R 후진)
 *
 *  명령 조건
 *   Ctrl_Gear      : P = 정지 상태만 / N = 항상 / D, R = 정지 또는 같은 방향 주행 중 (반대 방향 주행 중 거부)
 *                    기어가 바뀌면 가속 지령 0 (새 기어로 가속하려면 가속 함수를 다시 부른다)
 *   Ctrl_Speed     : 속도 모드 가속. 브레이크 / 정상정지 해제. 거부 : 미준비, 긴급정지 중, 기어 P / N
 *   Ctrl_Torque    : 토크 모드 가속. 조건은 Ctrl_Speed 와 같음
 *                    (가속 모드가 바뀌면 채널 명령이 모드 전환 -> 에코 확인 -> 지령 적용 순서로 처리)
 *   Ctrl_Brake     : 브레이크 > 0 이면 가속 지령 0. 정상정지 해제. 정지 근사 1초 후 위치 고정
 *   Ctrl_Coast     : 가속 0 + 브레이크 0 (관성). 정상정지 해제
 *   Ctrl_Stop      : 정상정지 0x10 (가속 / 브레이크 0). 해제 = 가속 / 브레이크 / 관성 함수
 *   Ctrl_Emg_Stop  : 긴급정지 0x11 (가속 / 브레이크 / 정상정지 0, 최우선). 해제 = Ctrl_Emg_Release 만
 *   Ctrl_Emg_Release : 긴급정지 해제 (가속 0, 0x11 유지 -> 다음 가속 지령에서 모드 전환 확인 후 주행)
 */


#define DRV_CH_ALL						(0xFF)		// 4륜 같은 명령

// 기어 변경 허용 정지 판정 |속도| m/s (드라이버 측정 하한 ≈0.063 m/s 이상) ※ 실기 결정
#define DRV_GEAR_STOP_SPD_MPS			(0.07f)


// 기어 / 가속 / 제동 / 정지
uint8_t Ctrl_Gear_DRV_CH(uint8_t ch, uint8_t gear);
uint8_t Ctrl_Speed_DRV_CH(uint8_t ch, float speed_mps);
uint8_t Ctrl_Torque_DRV_CH(uint8_t ch, uint16_t torque_001a);
uint8_t Ctrl_Brake_DRV_CH(uint8_t ch, float brake_pct);
uint8_t Ctrl_Coast_DRV_CH(uint8_t ch);
uint8_t Ctrl_Stop_DRV_CH(uint8_t ch);
uint8_t Ctrl_Emg_Stop_DRV_CH(uint8_t ch);
uint8_t Ctrl_Emg_Release_DRV_CH(uint8_t ch);

// 제한값 (0 = 기본값)
uint8_t Ctrl_Set_Max_Speed_DRV_CH(uint8_t ch, float max_speed_mps);
uint8_t Ctrl_Set_Acc_Dec_DRV_CH(uint8_t ch, float acc_mps2, float dec_mps2);
uint8_t Ctrl_Set_Lock_Speed_DRV_CH(uint8_t ch, uint16_t speed_01hz);

// 상태 (ch 한 채널)
uint8_t IS_Ready_DRV_CH(uint8_t ch);
uint8_t IS_Lock_DRV_CH(uint8_t ch);
uint8_t IS_Stopped_DRV_CH(uint8_t ch);
uint8_t IS_Fb_Lost_DRV_CH(uint8_t ch);
uint8_t Get_Act_DRV_CH(uint8_t ch);
uint8_t Get_Gear_DRV_CH(uint8_t ch);
uint8_t Get_Fault_DRV_CH(uint8_t ch);
float Get_Speed_Mps_DRV_CH(uint8_t ch);


#endif // __PROC_DRV_CH_API_H_
