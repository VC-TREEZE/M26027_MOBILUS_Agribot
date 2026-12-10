#ifndef __PROC_ACTIVE_CONTROL_CMD_CTRL_INDIVIDUAL_H_
#define __PROC_ACTIVE_CONTROL_CMD_CTRL_INDIVIDUAL_H_

#include "common_ot_util.h"

/*
 * 명령 제어 Individual (vcu_ctrl_priority = 2 · vcu_ctrl_mode = 1, ctrl_mode 에서 CTRL_MODE_PERIOD_MS 마다 호출)
 *  참고 : M26016 VCU ctrl_cmd_ctrl_unit.c Proc_Command_Ctrl_Mode_Single (바퀴별 기어 · 모드 · 속도 / 토크, 바퀴별 조향 각 · 각속도 · 각가속도)
 *  입력 : proc_comm.cmd.ind_*_cmd (PAR_MOBILUS_CMD_PROC.c, J1939 VCU_DRV_MOT1/2_CMD · VCU_STEER_FL/FR/RL/RR_CMD)
 *         proc_comm.cmd.max_spd_mps_cmd (VCU_BULK_PARAM_CMD 최대 속도, Bulk 와 같이 씀)
 *  출력 : Ctrl_Steer_STR_CH / Ctrl_Set_Limit_STR_CH / Ctrl_Home_STR_CH (바퀴별 직접, STR_SYNC 는 멈춤)
 *         Ctrl_Set_Limit_DRV_CH / Ctrl_Drive_Speed_DRV_CH / Ctrl_Drive_Torque_DRV_CH / Ctrl_Brake_DRV_CH (바퀴별)
 *
 *  조향 (바퀴별)
 *   - 조향 동기화(STR_SYNC)는 멈춤 (Ctrl_Release_STR_SYNC) : 아커만 · 동시 도착 없이 받은 바퀴 각 그대로
 *   - 목표 각 : StrMotX_Target_Deg (오른쪽 +, ±STEER_ANGLE_MAX_DEG 로 자름). 메시지 끊김 · Error / N/A = 마지막 각 유지
 *   - 각속도 · 각가속도 : AngVel_En 1 = StrMotX_AngVel (최대 STR_SYNC_WHL_MAX_DPS) · StrMotX_AngAcc (가속 = 감속), 0 · 2 · 3 = 기본값
 *   - 원점 : Home_Req 0 -> 1 바뀐 순간, 4륜 정지 중일 때만 Ctrl_Home_STR_CH (1회)
 *   - 고장 리셋 (Fault_Reset) : 조향 채널에 리셋 명령이 없어 처리하지 않음
 *  구동 (바퀴별, VCU 와 같이 바퀴마다 기어 · 모드)
 *   - 속도 모드 (Mode 0) : 목표 속도 DrvMotX_Speed_Cmd (최대 속도 이하), 토크 모드 (Mode 1) : 가속 % DrvMotX_Torque_Cmd
 *   - 브레이크 : DrvMotX_BrkTorq_Cmd % (역토크, > 0 이면 가속 무시 -> 정지 후 위치 고정)
 *   - 바퀴 최대 속도 = max_spd_mps_cmd (VCU 상한 10 m/s)
 *   - 모드 바뀜 / 제어권 얻음 : 그 바퀴의 가속 · 목표 속도가 모두 0 을 한 번 받을 때까지 구동 0 (Bulk 와 같음)
 *   - 기어 P (메시지 끊김 포함) : 주행 중이면 브레이크 순차 증가 (CTRL_STOP_BRK_STEP_PCT / CTRL_STOP_BRK_PERIOD_MS), 정지하면 P 위치 고정
 */


void Reset_Command_Ctrl_Mode_Individual(void);
void Proc_Command_Ctrl_Mode_Individual(void);


#endif // __PROC_ACTIVE_CONTROL_CMD_CTRL_INDIVIDUAL_H_
