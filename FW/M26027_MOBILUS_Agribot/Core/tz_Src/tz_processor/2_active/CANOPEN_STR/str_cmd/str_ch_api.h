#ifndef __PROC_STR_CH_API_H_
#define __PROC_STR_CH_API_H_

#include "common_ot_util.h"

/*
 * 조향 장치 명령 API (상위 -> 조향 채널 명령)
 *  - proc_comm.str_motor[ch] 의 입력(XXX_cmd)은 이 함수들로만 쓴다. (변수 직접 입력 / 채널 API 직접 호출 금지)
 *  - 함수가 명령 사이 조건을 정리한다. 모터 송신 / 우선순위 처리는 채널 명령(str_ch_cmd.c)이 한다.
 *  - ch : PROC_CH_FL / FR / RL / RR 또는 STR_CH_ALL (4륜 같은 명령)
 *  - 반환 : STR_CMD_OK (0) = 접수, 그 외 = 거부 이유 (STR_CH_ALL 은 거부된 채널의 첫 이유, 나머지 채널은 처리)
 *
 *  Ctrl_Steer_STR_CH(ch, angle_deg, speed_dps)   각도 (직진 = 0, ±CANOPEN_STR_STROKE_DEG/2 제한), 각속도 (0 = 기본값)
 *                                                 매 주기 호출 가능. 원점 전 / 원점 중 입력은 원점 완료 후 적용
 *                                                 거부 : 정지 / 긴급정지 중 (Ctrl_Release_STR_CH 필요)
 *  Ctrl_Home_STR_CH(ch, home_mode)               STR_HOME_SQ2 원점 / STR_HOME_STROKE 스트로크 측정 -> 원점 (1회 호출)
 *                                                 진행 중 각도 지령 중단, 정지 해제. 거부 : 긴급정지 중
 *  Ctrl_Stop_STR_CH(ch)                           현재 위치 정지 (원점 중이면 취소)
 *  Ctrl_Emg_Stop_STR_CH(ch)                       긴급정지 (최우선, 원점 요청 취소)
 *  Ctrl_Release_STR_CH(ch)                        정지 / 긴급정지 해제. 목표 각도 = 현재 각도 (다음 Ctrl_Steer 부터 이동)
 *  Ctrl_Set_Limit_STR_CH(ch, acc_dps2, dec_dps2)  각가감속도 deg/s^2 (0 = 기본값)
 */


#define STR_CH_ALL						(0xFF)		// 4륜 같은 명령

// Ctrl_Home_STR_CH home_mode
#define STR_HOME_SQ2					0			// 원점 (SQ2 끝 = 위치 0)
#define STR_HOME_STROKE					1			// 스트로크 측정 -> 원점

// 반환 (명령 API)
#define STR_CMD_OK						0			// 접수
#define STR_CMD_REJ_CH					1			// 잘못된 채널 / 인자
#define STR_CMD_REJ_EMG					2			// 긴급정지 중 (Ctrl_Release_STR_CH 필요)
#define STR_CMD_REJ_STOP				3			// 정지 중 (Ctrl_Release_STR_CH 또는 Ctrl_Home_STR_CH)


// 각도 / 원점 / 정지 / 해제
uint8_t Ctrl_Steer_STR_CH(uint8_t ch, float angle_deg, float speed_dps);
uint8_t Ctrl_Home_STR_CH(uint8_t ch, uint8_t home_mode);
uint8_t Ctrl_Stop_STR_CH(uint8_t ch);
uint8_t Ctrl_Emg_Stop_STR_CH(uint8_t ch);
uint8_t Ctrl_Release_STR_CH(uint8_t ch);

// 설정 (0 = 기본값)
uint8_t Ctrl_Set_Limit_STR_CH(uint8_t ch, float acc_dps2, float dec_dps2);

// 상태 (ch 한 채널)
uint8_t IS_Ready_STR_CH(uint8_t ch);
uint8_t IS_Homed_STR_CH(uint8_t ch);
uint8_t IS_Angle_Valid_STR_CH(uint8_t ch);
uint8_t IS_Angle_Reached_STR_CH(uint8_t ch, float tol_deg);
uint8_t Get_Act_STR_CH(uint8_t ch);
uint8_t Get_Err_STR_CH(uint8_t ch);
float Get_Angle_Deg_STR_CH(uint8_t ch);


#endif // __PROC_STR_CH_API_H_
