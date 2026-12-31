#ifndef __PROC_ACTIVE_STR_SYNC_H_
#define __PROC_ACTIVE_STR_SYNC_H_

#include "common_ot_util.h"

/*
 * ============================================================================================
 *  STR_SYNC : 조향 동기화 · 아커만 연산 (모터 기능 아님, 조향 API 사용하는 통합 기능)
 * ============================================================================================
 *  참고 : M25035 ECU_ECM proc_active_ecm.c (대표각 사다리꼴 프로파일 -> 아커만 -> 전송 주기마다 위치 송신)
 *         M26016 VCU ctrl_mode.c Calc_Wheel_Speed_Limits (선회 반경에 따른 바퀴별 속도)
 *
 *  입력 (명령 API, ctrl_mode 에서 매 루프 호출)
 *   Ctrl_Steer_STR_SYNC(steer_mode, deg)        조향 모드 + 차량 대표 조향각 목표 (Calc_Steer_Target_Deg 의 deg_target)
 *   Ctrl_Set_Limit_STR_SYNC(dps, acc, dec)      대표각 각속도 · 각가감속도 (0 = 기본값)
 *   Ctrl_Release_STR_SYNC()                     동기 명령 해제 (송신 멈춤) : 명령 제어 Individual 이 바퀴별로 직접 명령할 때
 *                                               다음 Ctrl_Steer_STR_SYNC 는 현재 바퀴 각에서 다시 시작 (MOVE)
 *
 *  처리 (Processor_STR_SYNC, STR_SYNC_PERIOD_MS = 조향 채널 전송 주기마다)
 *   TRACK (전륜 · 후륜 · 역위상 · 크랩)
 *    1. 대표각을 사다리꼴 프로파일로 한 주기만큼 이동 (다음 위치)
 *    2. 아커만 공식으로 바퀴별 각 (Calc_Wheel_Deg_STR_SYNC)
 *    3. 바퀴별 비율 = |d바퀴각 / d대표각| -> 각속도 · 각가감속도 = 대표값 x 비율 (좌우 바퀴가 같은 시간에 같은 곡선 위로 이동)
 *       가장 빠른 바퀴가 조향 최대 각속도(CANOPEN_STR_DEF_MAX_SPEED_DPS)를 넘지 않게 대표 각속도를 줄임
 *    4. Ctrl_Set_Limit_STR_CH / Ctrl_Steer_STR_CH 로 송신 (proc_comm.steer.whl_*_cmd 에도 기록)
 *   MOVE (시작 · 조향 모드 변경 · 제로턴 · 셀프 파킹 · 바퀴 준비 상태 변경)
 *    - 현재 명령 각 -> 새 모드 목표 각 : 이동 거리 비율로 각속도 · 각가감속도를 나눠 4 바퀴가 동시에 도착
 *    - 아커만 모드는 도착 후 TRACK 으로 (그 사이 바뀐 목표는 TRACK 에서 이어서 따라감)
 *
 *  구동 바퀴 속도 비율 (proc_comm.steer.whl_spd_ratio[]) : 현재 명령 대표각 기준
 *   바퀴 비율 = 바퀴 ~ 회전 중심 거리 / 차량 중심 ~ 회전 중심 거리  (차량 중심 속도 x 비율 = 바퀴 속도)
 *   크랩 · 직진 = 1, 제로턴 = 1 (모두 같은 크기), 셀프 파킹 = 0 (구동 불가)
 *
 *  차량 좌표 (ISO 8855, 261231) : 중심 원점, 앞 +x, 왼쪽 +y. 바퀴 FL(+L/2, +T/2) FR(+L/2, -T/2) RL(-L/2, +T/2) RR(-L/2, -T/2)
 *  각도 부호 : 직진 = 0, 왼쪽(반시계) = + (조향 모드별 바퀴 부호는 Calc_Steer_Target_Deg 와 같음 : 후륜 · 역위상 뒤 바퀴 = 반대)
 *  조향 준비(IS_Ready + IS_Homed + IS_Angle_Valid)가 안 된 바퀴는 명령하지 않고 동기 계산에서 뺌
 * ============================================================================================
 */

// 차량 치수 (현재 컨셉 값, mm)
#define STR_SYNC_TRACK_WIDTH_MM			(1200.0f)	// 윤거 T : 좌우 바퀴 중심 거리
#define STR_SYNC_WHEEL_BASE_MM			(1000.0f)	// 축거 L : 앞뒤 바퀴 중심 거리
#define STR_SYNC_WHEEL_ARM_MM			(0.0f)		// 휠 암 R : 조향축 ~ 바퀴 중심 (이 차량은 없음 = 0)

// 주기 · 기본값
#define STR_SYNC_PERIOD_MS				STR_CH_CMD_PERIOD_MS		// 조향 채널 전송 주기 (10 ms)
#define STR_SYNC_DT_MAX_MS				(50U)						// 루프가 늦어도 한 번에 적분하는 최대 시간
#define STR_SYNC_DEF_DPS				CANOPEN_STR_DEF_SPEED_DPS	// 대표각 각속도 기본값 deg/s
#define STR_SYNC_DEF_ACC_DPS2			CANOPEN_STR_DEF_ACC_DPS2	// 대표각 각가속도 기본값 deg/s^2
#define STR_SYNC_DEF_DEC_DPS2			CANOPEN_STR_DEF_DEC_DPS2	// 대표각 각감속도 기본값 deg/s^2
#define STR_SYNC_WHL_MAX_DPS			CANOPEN_STR_DEF_MAX_SPEED_DPS	// 바퀴 최대 각속도 (조향 채널 상한)

// 송신 값 하한 · 단위 (조향 API 0 = 기본값이므로 0 을 보내지 않음, 가감속은 바뀔 때만 RPDO2 송신하므로 단위로 자름)
#define STR_SYNC_MIN_DPS				(0.5f)		// 바퀴 각속도 하한 deg/s
#define STR_SYNC_MIN_ACC_DPS2			(5.0f)		// 바퀴 각가감속도 하한 deg/s^2
#define STR_SYNC_ACC_STEP_DPS2			(5.0f)		// 바퀴 각가감속도 송신 단위 deg/s^2

#define STR_SYNC_DONE_DEG				(0.01f)		// 목표 도착 판정 deg
#define STR_SYNC_RATIO_H_DEG			(0.05f)		// 바퀴 비율 미분 간격 deg

// 동기 상태 (_state_STR_SYNC)
#define STR_SYNC_STATE_NONE				0			// 명령 없음 (Ctrl_Steer_STR_SYNC 호출 전)
#define STR_SYNC_STATE_MOVE				1			// 모드 전환 이동 (4 바퀴 동시 도착)
#define STR_SYNC_STATE_TRACK			2			// 대표각 프로파일 + 아커만


void Initialize_STR_SYNC(void);
void Processor_STR_SYNC(void);

// 명령 API
void Ctrl_Steer_STR_SYNC(uint8_t steer_mode, float deg);
void Ctrl_Set_Limit_STR_SYNC(float dps, float acc_dps2, float dec_dps2);
void Ctrl_Release_STR_SYNC(void);

// 상태
uint8_t IS_Done_STR_SYNC(void);
uint8_t Get_State_STR_SYNC(void);
uint8_t Get_Cmd_STR_SYNC(uint8_t *steer_mode, float *deg);

// 계산 (차량 치수 사용)
float Get_Max_Deg_STR_SYNC(uint8_t steer_mode);
float Get_Zero_Turn_Deg_STR_SYNC(void);
float Get_Self_Parking_Deg_STR_SYNC(void);
void Calc_Ackermann_Deg_STR_SYNC(float deg, uint8_t is_4ws, float *inner, float *outer);
void Calc_Wheel_Deg_STR_SYNC(uint8_t steer_mode, float deg, float whl_deg[PROC_CH_CNT]);
void Calc_Wheel_Spd_Ratio_STR_SYNC(uint8_t steer_mode, float deg, float ratio[PROC_CH_CNT]);


#endif // __PROC_ACTIVE_STR_SYNC_H_
