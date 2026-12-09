#ifndef __PROC_ACTIVE_CONTROL_REMOTE_H_
#define __PROC_ACTIVE_CONTROL_REMOTE_H_

#include "common_ot_util.h"

/*
 * 리모컨 제어 (vcu_ctrl_priority = 1, ctrl_mode 에서 CTRL_MODE_PERIOD_MS 마다 호출)
 *  입력 : proc_comm.rmt.*_cmd (PAR_RMT_CRSF_PROC.c 키 매칭)
 *  출력 : 조향 Ctrl_Steer_STR_SYNC (조향 모드 · 대표각), 구동 Ctrl_Set_Limit_DRV_CH / Ctrl_Drive_Speed_DRV_CH / Ctrl_Drive_Torque_DRV_CH / Ctrl_Brake_DRV_CH
 *         proc_comm.vcu_steer_mode / vcu_gear_mode (vcu_drive_mode 는 VCU 정의 0 Throttle / 1 Torque / 2 RPM 이 달라 쓰지 않음)
 *
 *  조향 모드 (VCU 와 같음) : 4륜 정지 = 모든 모드 / 주행 중 = 대표각 |deg| <= RMT_CTRL_STEER_MD_CHG_DEG 일 때 전륜 · 후륜 · 크랩 · 역위상끼리만
 *  SE 속도 <-> 토크 : 바뀌면 가속 스틱 0 을 한 번 받을 때까지 가속 0 (리모컨 제어권을 얻을 때도 같음)
 *  SB (1) P / (3) 정지 + 셀프 파킹 : 주행 중이면 브레이크 CTRL_STOP_BRK_STEP_PCT / CTRL_STOP_BRK_PERIOD_MS 증가 (리모컨 브레이크와 큰 값)
 *                                    -> 4륜 정지 -> 기어 P (위치 고정) -> (3) 셀프 파킹 (조향 모드 5)
 *  정렬 : 조향 모드가 바뀐 뒤 · 제어권 얻은 뒤 바퀴 각이 목표 ±STEER_ALIGN_TOL_DEG 안에 들 때까지 가속 0 (관성, 브레이크는 적용)
 *  속도 : 가속 % x 최대 속도(SE 우 스틱 종) x 바퀴 속도 비율 (whl_spd_ratio)
 *         토크 모드 = 가속 % x 비율 토크, 바퀴별 최대 속도 제한 = 최대 속도 x 비율
 *  제로턴 : 기어 D 일 때만, 바퀴별 기어 Calc_Zero_Turn_Gear, 속도 = 가속 % x ZERO_TURN_MAX_SPD_MPS, 스틱 중앙 = N (관성)
 *           방향 바꿈은 4륜 정지 후 (그 전에는 가속 0), 기어 D 외 = N (P 는 P)
 */

#define RMT_CTRL_STEER_MD_CHG_DEG		(10.0f)		// 주행 중 조향 모드 변경 허용 대표각 |deg| (VCU fabs(deg) <= 10)
#define RMT_CTRL_LIMIT_STEP_MPS			(0.05f)		// 바퀴별 최대 속도 제한 단위 m/s (RPDO2 재송신 줄임)
#define RMT_CTRL_LIMIT_MIN_MPS			(0.1f)		// 바퀴별 최대 속도 제한 최소 m/s (0 = 드라이버 기본값이 되므로)


void Reset_Remote_Ctrl_Mode(void);
void Proc_Remote_Ctrl_Mode(void);


#endif // __PROC_ACTIVE_CONTROL_REMOTE_H_
