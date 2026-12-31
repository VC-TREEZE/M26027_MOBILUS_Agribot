#ifndef __PROC_COMMON_H_
#define __PROC_COMMON_H_

#include "common_ot_util.h"
#include "2_active/err_code/err_code.h"


#define PROC_MODE_RUN		0
#define PROC_MODE_DEBUG		1
#define PROJECT_PROC_MODE	PROC_MODE_RUN

void Processor_Data_Initialize(void);

#define TIMER_WAIT		0
#define TIMER_END		1

#pragma pack(1)
typedef struct tag_st_timer
{
	uint32_t start_tick;
	uint32_t delay_ms;
}st_timer, *pst_timer;


// 모터 채널 번호 (proc_comm.drv_motor[] / str_motor[] 인덱스)
#define PROC_CH_FL			0
#define PROC_CH_FR			1
#define PROC_CH_RL			2
#define PROC_CH_RR			3
#define PROC_CH_CNT			4

/*
 * 변수 이름 규칙
 *  XXX_cmd : 송신(지령) 값    XXX_cmd_prev : 이전 송신 값 (계산 필요 시)
 *  XXX_st  : 수신(읽은) 값    XXX_st_prev  : 이전 수신 값 (계산 필요 시)
 *  XXX_tick: 송신/수신 시각 1ms (간격/미적분 계산용)
 */

// 구동 모터 채널 (proc_comm.drv_motor[PROC_CH_CNT])
//  부호 : XXX_st 속도/위치는 "기어 진행 방향 = +" (D/N/P : 차량 전진 = +, R : 차량 후진 = +)
typedef struct tag_st_proc_drv_motor
{
	// 상위 입력 지령 (명령 API drv_ch_api.h 로만 입력, 구동 프로세스는 읽기만)
	uint8_t gear_cmd;						// 0:P(위치 고정), 1:R, 2:N, 3:D  (vcu_gear_mode 와 같은 값, 채널별 지정 가능 - 제로턴)
	uint8_t mode_cmd;						// 가속 모드 0:속도, 1:토크
	float speed_mps_cmd;					// 속도 모드 가속 지령 m/s (크기만, 방향 = 기어, 내부에서 0.1Hz로 변환)
	float max_speed_mps_cmd;				// 최대 속도 m/s   (0 = CANOPEN_DRV_DEF_MAX_SPEED_MPS)
	float acc_mps2_cmd;						// 가속도 m/s^2    (0 = CANOPEN_DRV_DEF_ACC_MPS2)
	float dec_mps2_cmd;						// 감속도 m/s^2    (0 = CANOPEN_DRV_DEF_DEC_MPS2)
	uint16_t torque_001a_cmd;				// 토크 모드 가속 지령 0.01A (크기만, 방향 = 기어)
	float brake_pct_cmd;					// 브레이크 0 ~ 100% (> 0 이면 가속 지령 무시)
	uint16_t position_speed_01hz_cmd;		// 위치 고정 복귀 속도 0.1Hz (0 = CANOPEN_DRV_POSITION_SPEED_01HZ)
	uint8_t stop_cmd;						// 1: 정상정지 (0x10, 정지 후 유지력 없음), 0 으로 해제
	uint8_t emg_cmd;						// 1: 긴급정지 (0x11 명령만), 0 으로 해제 (해제 후 가속 시 모드 전환 확인 후 주행)
	uint8_t emg_release_wait_cmd;			// 1: 긴급정지 해제 후 가속 0 확인 대기 (해제 즉시 출발 방지)
	uint32_t cmd_tick;						// 마지막 명령 API 호출 시각 (명령 끊김 판단)

	// 구동 프로세스가 모터로 보낸 지령 / 내부 상태
	uint8_t act_cmd;						// 지령 종류 DRV_ACT_* (drv_ch_cmd.h)
	int16_t brake_torque_001a_cmd;			// 계산된 역토크 0.01A (기어 진행 방향 = +)
	int8_t brake_dir_st_prev;				// 제동 시작 시 속도 방향 (+1/-1, 0 = 제동 아님) : 0 통과 감지용
	uint8_t rollback_brk_cmd;				// 1: 가속 0 기어 반대 밀림 자동 제동 중
	int32_t lock_position_cmd;				// 위치 고정 목표 (드라이버 원시 절대 위치)
	uint32_t lock_wait_tick;				// 제동 중 위치 정지 감시 기준 시각 (홀 위치가 마지막으로 바뀐 시각)
	int32_t lock_wait_position_st_prev;		// 제동 중 위치 정지 감시 기준 위치 (드라이버 원시)
	uint8_t gear_cmd_prev;					// 이전 기어 (기어 변경 시 부호 판단 새로 시작)
	int16_t torque_ramp_001a_cmd;			// 토크 모드 주행 출력 0.01A (크기, 최대 속도 제한 PI 적용 후, 모니터링용)
	uint8_t cmd_lost_st;					// 1: 명령 API 끊김 (DRV_CMD_TIMEOUT_MS) -> 제동 -> 위치 고정

	// 구동 모터에서 읽은 값 (파싱 PAR_CANOPEN_DRV_PROC.c 에서 가공/갱신)
	uint8_t ready_st;						// 1: 통신 정상 + Init 완료
	uint8_t fault_st;						// 드라이버 고장 DRV_HW_FAULT_* (0 = 정상) : 상태 알림만, 정지하지 않음
	uint8_t fb_lost_st;						// 1: TPDO1/TPDO3 DRV_POS_FB_TIMEOUT_MS 이상 끊김 : 상태 알림만, 정지하지 않음
	uint8_t lock_st;						// 1: 위치 고정 성립 (위치 고정 요청 + TPDO3 모드 에코 0x03)
	int32_t speed_01hz_st;					// 현재 속도 0.1Hz 정류주파수 (기어 진행 방향 = +)
	float speed_mps_st;						// 현재 속도 m/s (기어 진행 방향 = +)
	int32_t position_st;					// 홀 위치 카운트 (기어 진행 방향 = +)
	int32_t position_raw_st;				// 홀 위치 카운트 (드라이버 원시 절대 위치, 부호 연산 전) : 위치 고정 캡처용
	float phase_curr_a_st;					// 모터 상전류 A (부호 없음)
	float bus_curr_a_st;					// 전원(배터리) 전류 A (부호 없음)
	float pwm_pct_st;						// 출력 PWM % (-100~100, 기어 진행 방향 = +) : 토크 방향
	float temp_c_st;						// 드라이버 파워 소자 근처 온도 °C
}st_proc_drv_motor, *pst_proc_drv_motor;

// 조향 장치 채널 (proc_comm.str_motor[PROC_CH_CNT])
typedef struct tag_st_proc_str_motor
{
	// 상위 입력 지령 (명령 API str_ch_api.h 로만 입력, 각도는 원점 완료 후 적용)
	float angle_deg_cmd;					// 목표 조향 각도 deg (직진 = 0, 부호 = CANOPEN_STR_ANGLE_DIR_xx)
	float speed_dps_cmd;					// 이동 각속도 deg/s     (0 = CANOPEN_STR_DEF_SPEED_DPS, 상한 CANOPEN_STR_DEF_MAX_SPEED_DPS)
	float acc_dps2_cmd;						// 각가속도 deg/s^2      (0 = CANOPEN_STR_DEF_ACC_DPS2)
	float dec_dps2_cmd;						// 각감속도 deg/s^2      (0 = CANOPEN_STR_DEF_DEC_DPS2)
	uint8_t home_cmd;						// 1: 원점 요청 (채널 명령이 접수 후 0)
	uint8_t stroke_cmd;						// 1: 스트로크 측정 -> 원점 요청 (채널 명령이 접수 후 0)
	uint8_t home_permit_cmd;				// 1: 전원 ON 자동 원점 허가 (ctrl_mode 원점 순서 Proc_Home_Order_Ctrl_Mode 가 씀, 조향 통신 끊기면 0)

	// 조향 프로세스가 모터로 보낸 지령
	uint8_t act_cmd;						// 지령 종류 STR_ACT_* (str_ch_cmd.h)
	int32_t position_cmd;					// 송신한 목표 위치 count (소프트 리밋 전)

	// 조향 모터에서 읽은 값 (파싱 PAR_CANOPEN_STR_PROC.c 에서 가공/갱신)
	uint8_t ready_st;						// 1: 통신 정상 + Init 완료
	uint8_t homed_st;						// 1: 원점 완료
	uint8_t err_st;							// 마지막 에러 STR_MOT_ERR_*
	int32_t position_st;					// 현재 위치 count (0 = SQ2 원점)
	int32_t speed_rpm_st;					// 현재 모터 회전속도 RPM
	float speed_dps_st;						// 현재 조향 각속도 deg/s (부호 = CANOPEN_STR_ANGLE_DIR_xx)
	uint32_t stroke_st;						// 전체 스트로크 count (중앙 = stroke / 2)
	uint8_t angle_valid_st;					// 1: 각도 유효 (원점 완료 + 스트로크 확인)
	float angle_deg_st;						// 현재 조향 각도 deg (직진 = 0, 부호 = CANOPEN_STR_ANGLE_DIR_xx)
}st_proc_str_motor, *pst_proc_str_motor;

// 리모컨 스위치 번호 (proc_comm.rmt.sw_st[] 인덱스) : RadioMaster TX16S MK3
#define PROC_RMT_SW_A		0
#define PROC_RMT_SW_B		1
#define PROC_RMT_SW_C		2
#define PROC_RMT_SW_D		3
#define PROC_RMT_SW_E		4
#define PROC_RMT_SW_F		5
#define PROC_RMT_SW_G		6
#define PROC_RMT_SW_H		7
#define PROC_RMT_SW_CNT		8

// 리모컨 스위치 위치 (proc_comm.rmt.sw_st[])
#define PROC_RMT_SW_UP		0		// 위   (채널 -100%)
#define PROC_RMT_SW_MID		1		// 가운데 (채널 0%, 3단 스위치만)
#define PROC_RMT_SW_DOWN	2		// 아래 (채널 +100%)
#define PROC_RMT_SW_UNKNOWN	0xFF	// 리모컨 무수신

// 리모컨 다이얼/슬라이더 번호 (proc_comm.rmt.pot_pct_st[] 인덱스)
#define PROC_RMT_POT_S1		0		// 다이얼 S1
#define PROC_RMT_POT_S2		1		// 다이얼 S2
#define PROC_RMT_POT_CNT	2		// LS · RS 슬라이더는 CRSF 16 채널 밖 (Mixes CH17 · 18) 이라 없음

// 리모컨 수신 값 (proc_comm.rmt) : RadioMaster TX16S MK3 -> ER8GV (ELRS, CRSF)
//  파싱 PAR_RMT_CRSF_PROC.c 에서만 갱신, 다른 곳은 읽기만
//  ready_st = 0 (무수신) 이면 스틱/다이얼 = 0, 스위치 = PROC_RMT_SW_UNKNOWN
typedef struct tag_st_proc_rmt
{
	uint8_t ready_st;						// 1: 리모컨 정상 수신 (RMT_CRSF_PARSING_TIMEOUT_MS 이내 RC 프레임 수신)
	uint8_t link_lq_st;						// 링크 품질 Uplink LQ % (진단용, 0 = 정보 없음)
	uint32_t alive_st;						// RC 프레임 수신 카운트
	uint32_t rcv_tick;						// 마지막 RC 프레임 수신 시각 1ms

	// 스틱 -100 ~ +100 % (중립 = 0) : 종 = 위(앞) +, 횡 = 오른쪽 + (리모컨 원래 부호)
	float l_stick_x_pct_st;					// 좌 스틱 횡방향 (Rudder, 중립 복귀)
	float l_stick_y_pct_st;					// 좌 스틱 종방향 (Throttle, 중립 복귀, 불감대 RMT_CRSF_ACC_DEADBAND_RAW)
	float r_stick_x_pct_st;					// 우 스틱 횡방향 (Aileron, 중립 복귀)
	float r_stick_y_pct_st;					// 우 스틱 종방향 (Elevator, 위치 유지)

	uint8_t sw_st[PROC_RMT_SW_CNT];			// 스위치 SA ~ SH 위치 PROC_RMT_SW_*
	float pot_pct_st[PROC_RMT_POT_CNT];		// 다이얼 S1/S2 -100 ~ +100 %

	// 리모컨 키 -> 차량 명령 값 (PAR_RMT_CRSF_PROC.c Proc_Remote_Key_RMT_CRSF, 적용 조건은 Active ctrl_mode)
	//  무수신 : 제어권 OFF, 입력 0, P
	float acc_pct_cmd;						// 가속 0 ~ 100.0 % (좌 스틱 종 위)
	float brk_pct_cmd;						// 브레이크 0 ~ 100.0 % (좌 스틱 종 아래)
	float steer_pct_cmd;					// 조향 -100.0 ~ +100.0 % (우 스틱 횡 x RMT_CRSF_STEER_DIR : 왼쪽 + = VCU 조향각 부호, 261231)
	int8_t zero_turn_dir_cmd;				// 제로턴 방향 +1 오른쪽, -1 왼쪽, 0 없음 (우 스틱 횡 ±RMT_CRSF_ZERO_TURN_DEADBAND_PCT 불감대)
	float max_spd_pct_cmd;					// 최대 속도 설정 0 ~ 100.0 % (S1 다이얼, 아래 끝 = 0, 중앙 = 50)
	float max_spd_mps_cmd;					// 최대 속도 m/s (RMT_CRSF_MAX_SPD_MIN_MPS ~ _MAX_MPS)
	uint8_t ems_cmd;						// 0:EMS OFF, 1:EMS ON (SF)
	uint8_t ctrl_cmd;						// 0:제어권 OFF, 1:ON (SE)
	uint8_t drv_md_cmd;						// 0:속도 제어, 1:토크 제어 (SE)
	uint8_t gear_cmd;						// 0:P, 1:R, 2:N, 3:D (SB (1) · (3) 이면 P, 그 외 SA)
	uint8_t parking_cmd;					// 1:P 위치 고정 (SB (1))
	uint8_t stop_cmd;						// 1:정지 시퀀스 브레이크 감속 -> 위치 고정 (SB (3), 셀프 파킹과 함께)
	uint8_t self_parking_cmd;				// 1:셀프 파킹 모드 (SB (3))
	uint8_t buzzer_cmd;						// 1:부저 (SH 누름, EMS 부저가 우선 : sys_control Check_Buzzer)
	uint8_t steer_md_cmd;					// 0:Front, 1:Rear, 2:Crab, 3:Opposite(4WS), 4:ZeroTurn, 5:Parking(X) (vcu_steer_mode 와 같은 번호)
}st_proc_rmt, *pst_proc_rmt;


// 명령 제어 수신 값 (proc_comm.cmd) : MOBILUS_CMD J1939 (CAN1, SA 0x81)
//  파싱 PAR_MOBILUS_CMD_PROC.c 에서만 갱신, 다른 곳은 읽기만 (리모컨 proc_comm.rmt.*_cmd 와 같은 역할)
//  메시지 끊김 (IS_RD_XXX = false) : SYS = 제어권 요청 0 · EMS 0 / BULK_DRV = 가속 0 · 기어 P / BULK_STR = 조향 0 (모드 유지) / PARAM = 기본 최대 속도
typedef struct tag_st_proc_cmd
{
	uint8_t ready_st;						// 1: MOBILUS_CMD 수신 중 (MOBILUS_CMD_PARSING_DATA.IS_READY)

	// VCU_SYS_CMD (0x0CFF0081)
	uint8_t ctrl_req_cmd;					// 1: 제어권 요청 (Request_Cmd_Ctrl_Md = 1 Request) -> sys_control
	uint8_t ems_cmd;						// 1: EMS (Emergency = 1 EMS · 2 Error · 3 N/A) -> sys_control emergency_stop_cmd bit2
	uint8_t ctrl_md_cmd;					// 0: Bulk, 1: Individual (2 Error · 3 N/A = Bulk) -> sys_control vcu_ctrl_mode
	uint8_t buzzer_cmd;						// 1: 부저 (Buzzer = 1 On, 0 · 2 · 3 = Off) -> sys_control Check_Buzzer (EMS 부저가 우선)

	// VCU_BULK_DRV_CMD (0x0CFF0581)
	uint8_t drv_md_cmd;						// 0: 속도, 1: 토크 (vcu_drive_mode 와 같은 번호, 2 · 3 = 속도 + 가속 0)
	uint8_t gear_cmd;						// 0:P, 1:R, 2:N, 3:D (셀프 파킹이면 P)
	float acc_pct_cmd;						// 가속 0 ~ 100.0 % (DrvMot_Throttle, 토크 모드)
	float brk_pct_cmd;						// 브레이크 0 ~ 100.0 % (DrvMot_Brake, 역토크)
	float spd_mps_cmd;						// 목표 속도 m/s (DrvMot_Speed 값 입력, 속도 모드, max_spd_mps_cmd 이하)

	// VCU_BULK_STR_CMD (0x0CFF0681)
	uint8_t steer_md_cmd;					// 0:Front, 1:Rear, 2:Crab, 3:Opposite(4WS), 4:ZeroTurn, 5:Parking(X) (14 · 15 = 이전 값 유지)
	uint8_t str_angvel_en_cmd;				// 0: 조향 기본 각속도 제한, 1: 제한 해제 (STR_SYNC_WHL_MAX_DPS)
	float steer_pct_cmd;					// 조향 -100.0 ~ +100.0 % (왼쪽 + = CAN1 = VCU 조향각 부호, MOBILUS_CMD_STEER_DIR)
	int8_t zero_turn_dir_cmd;				// 제로턴 방향 +1 오른쪽, -1 왼쪽, 0 없음 (Steering_Cmd + = 왼쪽, ±MOBILUS_CMD_ZERO_TURN_DEADBAND_PCT 불감대)

	// VCU_BULK_PARAM_CMD (0x18FF0781)
	float max_spd_mps_cmd;					// 최대 속도 m/s (DrvMot_Speed_Limit 값 입력, VCU 고정 상한 MOBILUS_CMD_MAX_SPD_MPS 10, N/A · 끊김 = 10)

	// 기어 · 조향 모드에서 정함 (리모컨 SB 와 같은 처리)
	uint8_t parking_cmd;					// 1: P 위치 고정 (기어 P)
	uint8_t stop_cmd;						// 1: 정지 시퀀스 브레이크 감속 -> 위치 고정 (셀프 파킹과 함께)
	uint8_t self_parking_cmd;				// 1: 셀프 파킹 (조향 모드 5)

	// Individual (vcu_ctrl_mode = 1) : 바퀴별 [PROC_CH_FL / FR / RL / RR], 메시지 끊김 = 아래 안전 값
	// VCU_DRV_MOT1_CMD (0x0CFF0A81, FL · FR) / VCU_DRV_MOT2_CMD (0x0CFF0B81, RL · RR)
	uint8_t ind_drv_md_cmd[PROC_CH_CNT];		// 0: 속도, 1: 토크 (2 · 3 = 속도 + 가속 0, 끊김 = 0)
	uint8_t ind_gear_cmd[PROC_CH_CNT];			// 0:P, 1:R, 2:N, 3:D (끊김 = P)
	float ind_spd_mps_cmd[PROC_CH_CNT];			// 목표 속도 m/s (DrvMotX_Speed_Cmd 0.02, max_spd_mps_cmd 이하, 끊김 = 0)
	float ind_acc_pct_cmd[PROC_CH_CNT];			// 가속 0 ~ 100.0 % (DrvMotX_Torque_Cmd 0.1, raw 1000 초과 = 0, 끊김 = 0)
	float ind_brk_pct_cmd[PROC_CH_CNT];			// 브레이크 0 ~ 100.0 % (DrvMotX_BrkTorq_Cmd 0.4, 역토크, raw 250 초과 = 0, 끊김 = 0)
	// VCU_STEER_FL / FR / RL / RR_CMD (0x0CFF1081 ~ 0x0CFF1381)
	uint8_t ind_str_valid_st[PROC_CH_CNT];		// 1: 목표 각 있음 (수신 중 + 값 유효), 0: 마지막 각 유지
	float ind_str_deg_cmd[PROC_CH_CNT];			// 바퀴 목표 각 deg (왼쪽 +, StrMotX_Target_Deg)
	uint8_t ind_str_angvel_en_cmd[PROC_CH_CNT];	// 1: 각속도 · 각가속도 사용 (AngVel_En = 1), 0: 기본값
	float ind_str_dps_cmd[PROC_CH_CNT];			// 바퀴 각속도 deg/s (StrMotX_AngVel 0.1)
	float ind_str_acc_dps2_cmd[PROC_CH_CNT];	// 바퀴 각가속도 deg/s^2 (StrMotX_AngAcc 0.1, 감속도 같이 씀)
	uint8_t ind_str_home_req_cmd[PROC_CH_CNT];	// 1: 원점 요청 (Home_Req = 1, 0 -> 1 바뀐 순간 원점)
}st_proc_cmd, *pst_proc_cmd;


// 조향 각 계산 (proc_comm.steer)
//  _target : 조향 모드 · 입력으로 정한 목표 각 (최종 각) -> ctrl_mode (Calc_Steer_Target_Deg) 에서만 갱신
//  _cmd    : 전송 주기마다 조향 API(Ctrl_Steer_STR_CH / Ctrl_Set_Limit_STR_CH) 로 보내는 값 -> STR_SYNC 에서만 갱신
//            대표각 프로파일 다음 위치 -> 아커만 바퀴 각, 바퀴별 비율로 각속도 · 각가감속도 (좌우 바퀴 동기)
//  whl_spd_ratio : 선회 반경에 따른 구동 바퀴 속도 비율 -> STR_SYNC 에서만 갱신
//  각도 부호 : 직진 = 0, 왼쪽 = + (deg, ISO 8855 261231 : 리모컨 · CAN1 · 조향 드라이버 변환은 파싱 · DIR 에서)
typedef struct tag_st_proc_steer
{
	float pct_target;						// 조향 입력 % (-100 ~ +100, 왼쪽 +, 리모컨 · 명령 제어 적용 값 -> MON Steering_Applied)
	float deg_target;						// 차량 대표 조향각 목표 deg (전륜 · 후륜 · 역위상 ±Get_Max_Deg_STR_SYNC, 크랩 ±STEER_CRAB_MAX_DEG, 크랩 R 반전 포함)
	float whl_deg_target[PROC_CH_CNT];		// 바퀴별 목표 각 deg (조향 모드 · 아커만 반영)
	float deg_cmd;							// 차량 대표 조향각 명령 deg (프로파일 현재 위치)
	float whl_deg_cmd[PROC_CH_CNT];			// 바퀴별 명령 각 deg
	float whl_dps_cmd[PROC_CH_CNT];			// 바퀴별 각속도 deg/s
	float whl_acc_dps2_cmd[PROC_CH_CNT];	// 바퀴별 각가속도 deg/s^2
	float whl_dec_dps2_cmd[PROC_CH_CNT];	// 바퀴별 각감속도 deg/s^2
	float whl_spd_ratio[PROC_CH_CNT];		// 구동 바퀴 속도 비율 (차량 중심 속도 x 비율 = 바퀴 속도, 직진 1, 셀프 파킹 0)
	uint32_t cmd_tick;						// 마지막 명령 계산 시각 1ms
}st_proc_steer, *pst_proc_steer;


// 배터리 수신 값 (proc_comm.bat) : SJTECH SPP121 48V 100Ah BMS (CAN1)
//  파싱 PAR_BAT_SPP121_PROC.c 에서만 갱신, 다른 곳은 읽기만
//  ready_st = 0 (무수신) 이면 값 모두 0
#define PROC_BAT_CELL_CNT	14		// 셀 전압 01 ~ 14
#define PROC_BAT_TEMP_CNT	8		// 온도 1 ~ 8

typedef struct tag_st_proc_bat
{
	uint8_t ready_st;						// 1: 배터리 정상 수신 (0x501 BMS_Info1 BAT_SPP121_MSG_TIMEOUT_MS 이내 수신)
	uint32_t alive_st;						// 배터리 메시지 수신 카운트

	float voltage_v_st;						// 팩 전압 V
	float current_a_st;						// 팩 전류 A (BMS 부호 그대로, 충전/방전 부호 실기 확인)
	float soc_pct_st;						// 사용자 SOC % (BMS_UserSOC)
	float real_soc_pct_st;					// 실제 SOC % (BMS_RealSOC)
	float remain_ah_st;						// 잔여 용량 Ah (DBC 이름 BMS_SOH)

	float cell_v_min_st;					// 셀 최저 전압 V
	float cell_v_max_st;					// 셀 최고 전압 V
	float temp_min_c_st;					// 최저 온도 degC
	float temp_max_c_st;					// 최고 온도 degC
	float cell_v_st[PROC_BAT_CELL_CNT];		// 셀 전압 V
	float temp_c_st[PROC_BAT_TEMP_CNT];		// 온도 degC

	uint8_t relay_on_st;					// 1: 릴레이 ON
	uint8_t charging_st;					// 1: 충전 중
	uint8_t discharging_st;					// 1: 방전 중
	uint8_t charger_in_st;					// 1: 충전기 연결
	uint32_t alarm_bits_st;					// 0x504 Byte2~5 원시 비트 (bit0 = DBC bit16 BMS_CellVoltCut ... bit24 = bit40 BMS_CurrentTooLow) : 오류 코드 설계용
}st_proc_bat, *pst_proc_bat;


typedef struct tag_st_proc_common_set
{
	// User Variable

	uint8_t soft_stop_cmd;					// 0 or 1
	uint8_t stop_cmd;						// 0 or 1
	uint8_t emergency_stop_cmd;				// EMS 눌린 곳 비트 (0 = 정상) : bit0 차량 EMS 버튼 DIO_SP_6, bit1 리모컨 SF, bit2 명령 제어 J1939 Emergency -> sys_control.c
	uint8_t ignition_cmd;					// 0 or 1
	uint8_t bat_ign_cmd;					// 0 or 1
	uint16_t sys_err_code;					// 0 or 1

	uint8_t charge_block_st;				// 1: 충전 중 구동 차단 중 (CHARGE_DRIVE_BLOCK_ENABLE, sys_control.c) -> 제어권 None 고정, USER_CMD 무시
	uint8_t vcu_ctrl_priority;				// 0:None, 1:Remote, 2:CmdCtrl
	uint8_t vcu_ctrl_mode;					// 0:bulk, 1:individual
	uint8_t vcu_drive_mode;					// 0:RPM, 1:Torque
	uint8_t vcu_gear_mode;					// 0:P, 1:R, 2:N, 3:D
	uint8_t is_vehicle_driving;				// 0:정지, 1:주행 중 (통합 주행 프로세스에서 설정, 모터 프로세스는 읽기만)
	uint8_t vcu_steer_mode;					// 0:Front(''), 1:Rear(..), 2:Crab(//), 3:Opposite(>>), 4:ZeroTurn(O), 5:Parking(X)
	float vcu_acc_pct_cmd;					// 적용 가속 0 ~ 100.0 % (리모컨 · Bulk : 토크 모드 = 가속 %, 속도 모드 = 목표 속도 / 최대 속도) -> MON Throttle_Applied
	float vcu_brk_pct_cmd;					// 적용 브레이크 0 ~ 100.0 % (리모컨 · Bulk · 정지 시퀀스 역토크) -> MON Brake_Applied

	un_ERR_CODE err_code;
	uint8_t total_Err_Level;

	uint8_t is_gear_changing;
	uint32_t gear_change_timer_tick;

	// EPB 부팅 상태 확인.
	uint8_t is_emb_epb_boot;
	uint32_t emb_epb_active_timer_tick;

	//Remote Key Var
	uint8_t remote_key_ctrl_mode_cmd;		// 리모컨 제어권 요청 0/1 : PAR_RMT_CRSF_PROC.c 에서 rmt.ctrl_cmd 로 갱신, sys_control.c 에서 읽음


	// 모터 채널 [PROC_CH_FL / FR / RL / RR]
	st_proc_drv_motor drv_motor[PROC_CH_CNT];		// 구동 모터
	st_proc_str_motor str_motor[PROC_CH_CNT];		// 조향 장치

	// 리모컨 수신 값 (파싱 PAR_RMT_CRSF_PROC.c 에서 갱신)
	st_proc_rmt rmt;

	// 명령 제어 수신 값 (파싱 PAR_MOBILUS_CMD_PROC.c 에서 갱신)
	st_proc_cmd cmd;

	// 조향 각 목표 · 명령 (Active ctrl_mode 에서 갱신)
	st_proc_steer steer;

	// 배터리 수신 값 (파싱 PAR_BAT_SPP121_PROC.c 에서 갱신)
	st_proc_bat bat;

}st_proc_common_set, *pst_proc_common_set;
extern st_proc_common_set proc_comm;
#pragma pack(8)


#define STEP0		0
#define STEP1		1
#define STEP2		2
#define STEP3		3
#define STEP4		4
#define STEP5		5
#define STEP6		6
#define STEP7		7
#define STEP8		8
#define STEP9		9
#define STEP10		10
#define STEP11		11
#define STEP12		12
#define STEP13		13
#define STEP14		14
#define STEP15		15
#define STEP16		16
#define STEP17		17
#define STEP18		18
#define STEP19		19
#define STEP20		20
#define STEP21		21
#define STEP22		22
#define STEP23		23
#define STEP24		24
#define STEP25		25
#define STEP26		26
#define STEP27		27
#define STEP28		28
#define STEP29		29
#define STEP30		30
#define STEP31		31
#define STEP32		32


#include "1_parsing/proc_parsing.h"
#include "2_active/proc_active.h"
#include "3_notify/proc_notify.h"


void Proc_Common_Flash_Var_Set(void);


#endif // __PROC_COMMON_H_
