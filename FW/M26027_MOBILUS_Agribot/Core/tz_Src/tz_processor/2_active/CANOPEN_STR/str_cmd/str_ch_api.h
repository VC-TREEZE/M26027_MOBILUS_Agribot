#ifndef __PROC_STR_CH_API_H_
#define __PROC_STR_CH_API_H_

#include "common_ot_util.h"

/*
 * 조향 장치 명령 API (상위 -> 조향 채널 명령)
 *  - proc_comm.str_motor[ch] 의 입력(XXX_cmd)은 이 함수들로만 쓴다. (변수 직접 입력 / 채널 API 직접 호출 금지)
 *  - 함수가 명령 사이 조건을 정리한다. 모터 송신 / 우선순위 처리는 채널 명령(str_ch_cmd.c)이 한다.
 *  - ch : PROC_CH_FL / FR / RL / RR 또는 STR_CH_ALL (4륜 같은 명령)
 *  - 반환 : true = 접수 (STR_CH_ALL 은 4륜 모두 접수), false = 거부 (값 변경 없음)
 *
 *  명령 조건
 *   Ctrl_Angle       : 각도 ±CANOPEN_STR_STROKE_DEG/2 로 제한, 정지 해제. 거부 : 긴급정지 중
 *                      원점 전 / 원점 중 입력은 원점 완료 후 적용
 *   Ctrl_Home        : 원점 요청 (진행 중 각도 지령 중단), 정지 해제. 거부 : 긴급정지 중
 *   Ctrl_Stroke      : 스트로크 측정 -> 원점 요청. 조건은 Ctrl_Home 과 같음
 *   Ctrl_Stop        : 현재 위치에서 정지 (원점 중이면 원점 취소). 해제 = Ctrl_Angle / Ctrl_Home / Ctrl_Stroke
 *   Ctrl_Emg_Stop    : 긴급정지 (최우선, 원점/스트로크 요청 취소). 해제 = Ctrl_Emg_Release 만
 *   Ctrl_Emg_Release : 긴급정지 해제. 목표 각도 = 현재 각도 (해제 즉시 이동 방지, 다음 Ctrl_Angle 부터 이동)
 */


#define STR_CH_ALL						(0xFF)		// 4륜 같은 명령


// 각도 / 원점 / 정지
uint8_t Ctrl_Angle_STR_CH(uint8_t ch, float angle_deg, float speed_dps);
uint8_t Ctrl_Home_STR_CH(uint8_t ch);
uint8_t Ctrl_Stroke_STR_CH(uint8_t ch);
uint8_t Ctrl_Stop_STR_CH(uint8_t ch);
uint8_t Ctrl_Emg_Stop_STR_CH(uint8_t ch);
uint8_t Ctrl_Emg_Release_STR_CH(uint8_t ch);

// 제한값 (0 = 기본값)
uint8_t Ctrl_Set_Acc_Dec_STR_CH(uint8_t ch, float acc_dps2, float dec_dps2);

// 상태 (ch 한 채널)
uint8_t IS_Ready_STR_CH(uint8_t ch);
uint8_t IS_Homed_STR_CH(uint8_t ch);
uint8_t IS_Angle_Valid_STR_CH(uint8_t ch);
uint8_t IS_Angle_Reached_STR_CH(uint8_t ch, float tol_deg);
uint8_t Get_Act_STR_CH(uint8_t ch);
uint8_t Get_Err_STR_CH(uint8_t ch);
float Get_Angle_Deg_STR_CH(uint8_t ch);


#endif // __PROC_STR_CH_API_H_
