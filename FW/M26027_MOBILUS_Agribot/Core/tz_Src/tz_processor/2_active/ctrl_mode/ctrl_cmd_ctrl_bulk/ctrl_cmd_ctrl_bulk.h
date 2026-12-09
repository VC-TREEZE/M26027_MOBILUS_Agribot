#ifndef __PROC_ACTIVE_CONTROL_CMD_CTRL_BULK_H_
#define __PROC_ACTIVE_CONTROL_CMD_CTRL_BULK_H_

#include "common_ot_util.h"

/*
 * 명령 제어 Bulk (vcu_ctrl_priority = 2 · vcu_ctrl_mode = 0, ctrl_mode 에서 CTRL_MODE_PERIOD_MS 마다 호출)
 *  입력 : proc_comm.cmd.*_cmd (PAR_MOBILUS_CMD_PROC.c, J1939 VCU_BULK_DRV / STR / PARAM_CMD)
 *  출력 : 리모컨 제어(ctrl_remote)와 같음 - Ctrl_Steer_STR_SYNC, Ctrl_Set_Limit_DRV_CH / Ctrl_Drive_Speed_DRV_CH / Ctrl_Drive_Torque_DRV_CH / Ctrl_Brake_DRV_CH
 *         proc_comm.vcu_steer_mode / vcu_gear_mode / vcu_drive_mode
 *
 *  리모컨과 같은 흐름 : 조향 모드 -> 차량 기어 -> 조향 -> P · 정지 -> 구동 모드 전환 -> 정렬 -> 바퀴별 기어 -> 구동 명령
 *  리모컨과 다른 점
 *   - 속도 모드 (DrvMot_Mode 0) : 목표 속도 = DrvMot_Speed (m/s, 최대 속도 이하) x 바퀴 속도 비율 (리모컨은 가속 % x 최대 속도)
 *   - 토크 모드 (DrvMot_Mode 1) : 가속 % (DrvMot_Throttle) x 비율, 바퀴별 최대 속도 = DrvMot_Speed_Limit x 비율
 *   - 구동 모드 바뀜 / 제어권 얻음 : 가속 · 목표 속도가 모두 0 을 한 번 받을 때까지 구동 0
 *   - 조향 각속도 : Str_AngVel_En 1 = 제한 해제 (STR_SYNC_WHL_MAX_DPS), 0 = 기본값
 *   - 제로턴 : 속도 모드 = 목표 속도 (ZERO_TURN_MAX_SPD_MPS 이하), 토크 모드 = 가속 % (최대 ZERO_TURN_MAX_SPD_MPS)
 *           방향 = 조향 % 부호 (±MOBILUS_CMD_ZERO_TURN_DEADBAND_PCT), 불감대 안 = N (관성)
 *   - P · 정지 : 기어 P = P 위치 고정, 조향 모드 5 = 정지 + 셀프 파킹 (리모컨 SB (1) · (3) 과 같음)
 */

#define BULK_CTRL_STEER_MD_CHG_DEG		(10.0f)		// 주행 중 조향 모드 변경 허용 대표각 |deg| (리모컨과 같음)
#define BULK_CTRL_LIMIT_STEP_MPS		(0.05f)		// 바퀴별 최대 속도 제한 단위 m/s
#define BULK_CTRL_LIMIT_MIN_MPS			(0.1f)		// 바퀴별 최대 속도 제한 최소 m/s


void Reset_Command_Ctrl_Mode_Bulk(void);
void Proc_Command_Ctrl_Mode_Bulk(void);


#endif // __PROC_ACTIVE_CONTROL_CMD_CTRL_BULK_H_
