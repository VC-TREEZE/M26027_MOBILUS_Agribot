#ifndef __PROC_STR_CH_CMD_H_
#define __PROC_STR_CH_CMD_H_

#include "common_ot_util.h"

/*
 * 조향 장치 채널 명령 처리 (proc_comm.str_motor[ch] -> 채널 API) : 채널마다 독립 동작
 *  - 입력은 명령 API(str_ch_api.h : Ctrl_Steer_STR_CH / Ctrl_Home_STR_CH ...)로만 쓴다.
 *  - 입력 : angle_deg_cmd (직진 = 0) / speed_dps_cmd (각속도) / acc_dps2_cmd, dec_dps2_cmd (각가감속도)
 *           home_cmd / stroke_cmd (요청, 접수 후 0) / stop_cmd / emg_cmd
 *  - 출력 : act_cmd (STR_ACT_*) / position_cmd (각도 -> 위치 count 변환 값)
 *
 *  판단 순서 (채널별, STR_CH_CMD_PERIOD_MS 주기)
 *   0. 긴급정지(emg_cmd)   -> 비상 정지(STR_DRV_MODE_EMG_STOP) 1회, 원점/스트로크 요청 취소, 각도 지령 중단
 *   1. 정지(stop_cmd)      -> 정상 정지(STR_DRV_MODE_STOP) 1회, 각도 지령 중단 (원점 중이면 원점 취소)
 *   2. 스트로크/원점 요청  -> 채널 스트로크/원점 1회 (진행 중에는 각도 지령 안 보냄)
 *   3. 원점 전 / 스트로크 0 -> 대기 (Init 후 기본값 처리가 원점 -> 중앙 이동)
 *   4. 각도 지령           -> 위치 모드 (같은 목표는 채널에서 송신 생략)
 *  - 각속도 / 각가감속도는 Str_Dps_To_Rpm / Str_Dps2_To_Rpm_S 로 모터 RPM 변환 후 송신
 *      각속도   -> 위치 모드 이동 속도 (RPDO1 지령값, 상한 CANOPEN_STR_DEF_MAX_SPEED_DPS)
 *      각가감속 -> RPDO2 가속 / 감속 (0x2006 / 0x2007), 값이 바뀔 때만 송신
 *  - 아커만 등 4륜 동시 도착 : 바퀴별 이동각 |dθ| 에 비례해 각속도와 각가감속도를 같이 비율 조정하면
 *    사다리꼴 속도 프로파일의 도착 시간이 같아진다. (속도만 맞추면 가감속 구간 때문에 도착 시간이 달라짐)
 *  - 수신 값(ready_st / homed_st / stroke_st)은 파싱(PAR_CANOPEN_STR_PROC.c)에서 가공한 값을 사용한다.
 *  - 원점 완료 전에는 지령하지 않는다. (Init 후 기본값 처리가 원점 -> 중앙 이동을 진행)
 *  - 조향 모터 상태만 사용한다. 다른 장치(구동 등) 상태는 보지 않는다.
 *
 *  각도 -> 위치 : 위치 = 스트로크/2 + OFS + 각도 x DIR x (스트로크 / CANOPEN_STR_STROKE_DEG)
 *                 이후 채널에서 소프트 리밋 [MARGIN, 스트로크 - MARGIN] 적용
 */


// 1: proc_comm.str_motor[] 각도 지령 사용 / 0: 사용 안 함 (채널 API 직접 사용, 벤치 시험)
#ifndef CANOPEN_STR_CH_CMD_ENABLE
#define CANOPEN_STR_CH_CMD_ENABLE		(1)
#endif

#define STR_CH_CMD_PERIOD_MS			(10U)

// 지령 종류 (str_motor[].act_cmd)
#define STR_ACT_NONE					0		// 통신/Init 미완료
#define STR_ACT_WAIT					1		// 원점 전 대기 (기본값 처리 원점 진행 포함)
#define STR_ACT_ANGLE					2		// 각도 (위치 모드)
#define STR_ACT_HOME					3		// 원점 / 스트로크 측정 진행
#define STR_ACT_STOP					4		// 정지
#define STR_ACT_EMG						5		// 긴급정지


void Initialize_Ch_Cmd_CANOPEN_STR(void);
void Proc_Ch_Cmd_CANOPEN_STR(void);

void Example_Angle_CANOPEN_STR(void);


#endif // __PROC_STR_CH_CMD_H_
