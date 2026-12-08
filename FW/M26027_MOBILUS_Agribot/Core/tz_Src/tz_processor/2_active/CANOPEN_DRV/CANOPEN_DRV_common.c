/*
 * ============================================================================================
 *  CANOPEN_DRV : 구동 모터 CANopen 제어 (CAN2 전륜 / CAN3 후륜, AKELC AQMD6030BLS-E2, Node 5~8)
 * ============================================================================================
 *  - 채널     : XX = FL / FR / RL / RR  (Node ID 5 / 6 / 7 / 8)
 *  - 아래 함수/변수 이름의 XX를 채널명으로 바꿔서 사용한다.
 *      예) Ctrl_Velocity_Mode_CANOPEN_DRV_XX -> Ctrl_Velocity_Mode_CANOPEN_DRV_FR
 *  - 선언 위치 : DRV_XX/DRV_XX_common.h (채널 API), drv_ctrl/ctrl_drv_motor_comm.h (주행 제어기 API),
 *               tz_can/CANOPEN_DRV/tz_can_CANOPEN_DRV.h (피드백 구조체)
 *  - 부호     : 채널 API의 지령/피드백은 "차량 전진 = +" (바퀴 장착 방향 CANOPEN_DRV_DIR_XX 는 채널 내부에서 곱함)
 *               채널 명령(proc_comm.drv_motor[])의 XXX_st 속도/위치는 "기어 진행 방향 = +" (D/N/P 전진 +, R 후진 +)
 *               위치 고정 위치는 드라이버 원시 절대 위치 (부호 연산 전)
 *  - 단위     : 속도 0.1Hz (정류 주파수, P=20 G=5 -> 1 = 모터 0.1RPM = 바퀴 0.02RPM, 바퀴 RPM x 50 = 지령)
 *               토크 0.01A (모터 상전류, 200 = 2.00A)
 *
 *  ※ 사용 방식은 하나만 쓴다.
 *     (A) 채널 명령 (기본값, DRV_CTRL_CMD.enable = 0) : proc_comm.drv_motor[ch] 에 값만 입력 -> drv_cmd/drv_ch_cmd.c 가 채널 API 호출
 *     (B) 주행 제어기 (Ctrl_Drive_Enable(true)) : Ctrl_Drive_* 만 호출, 4륜 일괄 (채널 명령은 정지됨)
 *     (C) 채널 API 직접 : 단일 바퀴 벤치 시험용. (A)가 매 주기 채널 API를 호출하므로 Proc_Ch_Cmd_CANOPEN_DRV 호출을 막고 사용
 *
 * --------------------------------------------------------------------------------------------
 *  0. 채널 명령 : proc_comm.drv_motor[ch] (st_proc_drv_motor, ch = PROC_CH_FL / FR / RL / RR)
 * --------------------------------------------------------------------------------------------
 *  입력  .gear_cmd                DRV_CH_GEAR_P(위치 고정) / R / N / D  (채널마다 따로 지정 가능 : 제로턴 좌 D / 우 R)
 *        .mode_cmd                가속 모드 DRV_CH_MODE_SPEED / DRV_CH_MODE_TORQUE
 *        .speed_mps_cmd           속도 모드 가속 지령 m/s (크기만, 방향 = 기어, 내부에서 0.1Hz로 변환)
 *        .torque_001a_cmd         토크 모드 가속 지령 0.01A (크기만, 방향 = 기어)
 *        .max_speed_mps_cmd       최대 속도 m/s   (0 = CANOPEN_DRV_DEF_MAX_SPEED_MPS 13.9)
 *        .acc_mps2_cmd / .dec_mps2_cmd   가속도 / 감속도 m/s^2 (0 = 기본값 5.0)
 *        .brake_pct_cmd           브레이크 0 ~ 100 % (> 0 이면 가속 지령 무시, 클수록 빨리 감속)
 *        .position_speed_01hz_cmd 위치 고정 복귀 속도 0.1Hz (0 = CANOPEN_DRV_POSITION_SPEED_01HZ 100)
 *        .stop_cmd                1 = 정상정지 (0x10, 구동 중인 모터 정지만, 정지 후 유지력 없음), 0 = 해제
 *        .emg_cmd                 1 = 긴급정지 (0x11 명령만, 최우선), 0 = 해제 (해제 후 가속 전까지 0x11 유지)
 *  출력  .act_cmd                 보낸 지령 종류 DRV_ACT_NONE / LOCK / DRIVE / BRAKE / COAST / LOCK_WAIT / RELEASE / STOP / EMG
 *        .brake_torque_001a_cmd   계산된 역토크 0.01A (기어 진행 방향 = +)
 *        .rollback_brk_cmd        1 = 가속 0 기어 반대 밀림 자동 제동 중
 *        .lock_position_cmd       위치 고정 목표 (드라이버 원시 절대 위치)
 *  상태  .ready_st                통신 정상 + Init 완료
 *        .fault_st / .fb_lost_st  드라이버 고장 코드 / 피드백 끊김 (DRV_POS_FB_TIMEOUT_MS) : 알림만, 정지하지 않음
 *        .lock_st                 위치 고정 성립 (위치 고정 요청 + TPDO3 모드 에코 0x03)
 *        .speed_01hz_st / .speed_mps_st / .position_st   현재 속도 / 위치 (기어 진행 방향 = +)
 *        .position_raw_st         드라이버 원시 절대 위치 (위치 고정 캡처용)
 *
 *  속도 변환  int32_t Drv_Mps_To_01Hz(float m/s) / float Drv_01Hz_To_Mps(int32_t 0.1Hz)
 *        바퀴 외경 CANOPEN_DRV_WHEEL_DIAMETER_M (0.60m, 실측 필요) 기준 1 m/s = 1592 (0.1Hz)
 *
 *  동작  긴급정지                        -> 긴급정지 명령(0x11)만 (최우선)
 *        정상정지                        -> 정상정지(0x10) (정지 후 밀면 밀림)
 *        P                               -> 위치 고정 (현재 절대 위치, 가속 무시)
 *        브레이크 > 0 + 움직이는 중      -> 역토크 제동 (토크 모드, Drv_Brake_Calc) - 가속 0 강제
 *        브레이크 > 0 + 정지 근사        -> 고정 대기 (정지 직전 역토크 유지) -> DRV_LOCK_SETTLE_MS 후 위치 고정
 *        제동 중 속도 부호 반전(0 통과)  -> 역토크 0 (기어 반대 방향 구동 금지) -> 고정 대기
 *        위치 고정 중 기어 R/N/D 변경    -> 고정 유지
 *        위치 고정 중 가속 > 0           -> 설정 모드 전환 확인(이 채널) 후 주행 (N 은 토크 0 -> 관성)
 *        가속 0 + 브레이크 0 + 미정지    -> 관성 (토크 0)
 *        가속 0 + D/R + 기어 반대 밀림   -> 자동 제동 (DRV_ROLLBACK_BRAKE_PCT) -> 고정 대기 -> 위치 고정
 *        고장 / 피드백 끊김              -> 정지하지 않음, 상태(fault_st / fb_lost_st)만 알림
 *
 *  uint8_t Drv_Brake_Calc(pst_proc_drv_motor drv, float brake_pct)
 *        현재 속도(기어 진행 방향 = +)와 브레이크%로 속도가 0이 될 때까지의 역토크 계산
 *        반환 DRV_BRK_RUN (제동 중) / DRV_BRK_STOP (정지 근사) / DRV_BRK_CROSS (0 통과)
 *        튜닝 : DRV_BRK_MAX_001A (100% 역토크) / DRV_BRK_FADE_SPD_MPS / DRV_BRK_FADE_MIN (drv_cmd/drv_ch_cmd.h)
 *        위치 고정 : DRV_LOCK_STOP_SPD_MPS / DRV_LOCK_SETTLE_MS / DRV_LOCK_WAIT_POS_CNT / DRV_LOCK_WAIT_TQ_DECAY
 *        밀림 자동 제동 : DRV_ROLLBACK_DETECT_SPD_MPS / DRV_ROLLBACK_BRAKE_PCT
 *
 * --------------------------------------------------------------------------------------------
 *  1. 상태 확인
 * --------------------------------------------------------------------------------------------
 *  uint8_t IS_Ready_CANOPEN_DRV_XX(void)   true : 통신 정상 + Init 완료 -> 명령 접수 가능
 *  uint8_t IS_Busy_CANOPEN_DRV_XX(void)    true : 명령 처리 중 (mot_state = START / OPERATION)
 *  uint8_t IS_Fault_CANOPEN_DRV_XX(void)   true : 드라이버 고장 (TPDO3 B0 != 0)
 *
 *  CANOPEN_DRV_XX_PROC_DATA (st_CANOPEN_DRV_PROC)
 *      .IS_SET_MOT_INIT  uint8_t   Init 완료
 *      .mot_mode_comm    uint8_t   요청 모드  DRV_MOT_MODE_NONE / VELOCITY / TORQUE / POSITION / STOP / EMG_STOP
 *      .mot_mode_run     uint8_t   마지막으로 드라이버에 적용된 모드 (무충격 전환 판단)
 *      .mot_state        uint8_t   DRV_MOT_STATE_IDLE / START / OPERATION / ERROR
 *      .err_code         uint8_t   DRV_MOT_ERR_* (마지막 에러)
 *      .fault_code       uint8_t   드라이버 고장 DRV_HW_FAULT_* (0 = 정상)
 *      .IS_SPEED_16BIT   uint8_t   TPDO1 정류주파수 16비트 매핑으로 대체됨 (Init Abort 자동 대체)
 *      .IS_PARAM_4BYTE   uint8_t   0x2006~0x2008 SDO 4바이트로 대체됨 (Init Abort 자동 대체)
 *      .sdo_err_index / sdo_err_sub / sdo_err_abort   마지막 SDO 실패 객체 / 중단코드
 *
 * --------------------------------------------------------------------------------------------
 *  2. 채널 API : 모드 변경 + 지령값 (반환 uint8_t : true = 접수, false = 거부)
 *     - 모드 함수를 호출하면 RPDO1 한 프레임으로 모드와 지령값이 함께 전송된다. (별도 모드 전환 불필요)
 *     - 모드가 바뀌면 TPDO3 모드 에코를 200ms x 3회 확인 (실패 시 err_code = DRV_MOT_ERR_MODE_SET)
 *     - 주기 호출 가능 : 값이 바뀌면 송신(최소 10ms), 같은 값은 100ms 이후 호출 시 재송신
 *     - ※ 서로 다른 모드 명령을 같은 루프에 넣지 말 것 (마지막 명령만 적용)
 * --------------------------------------------------------------------------------------------
 *  Ctrl_Velocity_Mode_CANOPEN_DRV_XX(int16_t velocity_01hz)
 *      속도 제어 (모드 0x01) : 목표 0.1Hz (바퀴 100RPM = 5000)
 *      - 정/역 반전 보호 : 반대 방향 지령 시 |실제| <= 0.03 m/s 까지 0 지령 후 반전 (CANOPEN_DRV_ZERO_CROSS_MPS)
 *      - 토크 -> 속도 전환 : 첫 프레임 = 현재 실제 속도 (드라이버 가감속 램프 시작점 일치)
 *
 *  Ctrl_Torque_Mode_CANOPEN_DRV_XX(int16_t current_001A)
 *      토크 제어 (모드 0x02) : 목표 상전류 0.01A (차량 전진 방향 = +, 주행 반대 방향 = 역토크 제동)
 *      - 상한 CANOPEN_DRV_TORQUE_CMD_MAX (24.50A)
 *      - 과속 보호 : |속도| > 최대속도(0x2008) 이면 그 방향 구동 토크 0 (제동 방향은 허용)
 *      - 속도 -> 토크 전환 : 변화율(CurrentRate) 설정 시 현재 상전류 x 회전 방향에서 램프 시작
 *
 *  Ctrl_Position_Lock_CANOPEN_DRV_XX(int32_t lock_position, uint16_t speed_01hz)
 *      위치 고정 (모드 0x03, 절대 위치) : lock_position = 드라이버 원시 절대 위치 (TPDO1 0x2105 값, 부호 변환 없음)
 *      - speed_01hz : 위치 복귀 속도 0.1Hz (0 = CANOPEN_DRV_POSITION_SPEED_01HZ)
 *      - 토크/속도 모드에서 0x10 을 거치지 않고 바로 전환. 같은 위치로 주기 호출 가능 (이동 누적 없음)
 *      - 버티는 힘 상한 = 최대 부하전류 0x406B. 주차 브레이크 대체 아님
 *
 *  Ctrl_Stop_CANOPEN_DRV_XX(uint8_t stop_mode)
 *      정상정지 : DRV_HW_MODE_STOP      (0x10 정상 정지 : 감속도 0x2007 로 정지. 정지 후 유지력 없음 -> 밀면 밀림)
 *                 DRV_HW_MODE_FREE_STOP (0x12 자유 정지 : 출력 차단, 경사지 사용 금지)
 *                 DRV_HW_MODE_EMG_STOP  -> Ctrl_Emg_Stop_CANOPEN_DRV_XX() 로 넘김
 *
 *  Ctrl_Emg_Stop_CANOPEN_DRV_XX(void)
 *      긴급정지 (0x11 비상 제동 : 드라이버 최대 제동전류 0x406C 역토크) - 명령만 송신, 리셋/위치 고정 없음
 *
 * --------------------------------------------------------------------------------------------
 *  3. 채널 API : 제한값 (반환 없음, Init 전 설정 가능 / 통신 재초기화 시에도 유지)
 * --------------------------------------------------------------------------------------------
 *  Ctrl_Set_Limit_CANOPEN_DRV_XX(float max_speed_mps, float acc_mps2, float dec_mps2)
 *      최대 속도 m/s / 가속 m/s^2 / 감속 m/s^2 -> 0.1Hz 변환 후 RPDO2 (값 변경 시에만 송신)
 *      Default : CANOPEN_DRV_DEF_MAX_SPEED_MPS 13.9 (50 km/h) / CANOPEN_DRV_DEF_ACC_MPS2 5.0 / CANOPEN_DRV_DEF_DEC_MPS2 5.0
 *
 *  Ctrl_Set_Current_Limit_CANOPEN_DRV_XX(uint16_t current_limit_001A, uint16_t current_rate_001A_s)
 *      current_limit_001A  : 최대 부하전류 0.01A -> SDO 0x406B (0 = 송신 안 함, PC 설정값 24.50A 유지)
 *      current_rate_001A_s : 토크(전류) 변화율 0.01A/s -> 채널 SW 램프 (0 = 제한 없음)
 *      Default : 0 / 0  (주행 제어기 사용 시 제어기가 자체 램프를 쓰므로 0 유지)
 *
 * --------------------------------------------------------------------------------------------
 *  4. 피드백 (차량 전진 = +)
 * --------------------------------------------------------------------------------------------
 *  int32_t  Get_Speed_01Hz_CANOPEN_DRV_XX(void)       정류 주파수 0.1Hz (바퀴 RPM = 값 x 0.02)
 *  int32_t  Get_Position_CANOPEN_DRV_XX(void)         홀 위치 카운트
 *  uint16_t Get_Phase_Current_CANOPEN_DRV_XX(void)    상전류 0.01A (부호 없음)
 *  uint16_t Get_Bus_Current_CANOPEN_DRV_XX(void)      전원(배터리) 전류 0.01A (부호 없음)
 *
 *  원시값 : CANOPEN_DRV_XX_PARSING_DATA (st_CANOPEN_DRV_RCV, 드라이버 기준 부호)
 *  .tpdo1.CMD.position / .speed_01hz      TPDO1 (0x180+N, 10ms)
 *  .tpdo2.CMD.phase_curr_001a / .bus_curr_001a   TPDO2 (0x280+N, 10ms)
 *  .tpdo3.CMD.fault / .stall / .mode / .err_register   TPDO3 (0x380+N, 50ms)
 *
 * --------------------------------------------------------------------------------------------
 *  5. 주행 제어기 API (drv_ctrl/ctrl_drv_motor_comm.h) - 4륜 일괄
 * --------------------------------------------------------------------------------------------
 *  Ctrl_Drive_Command(gear, drive_mode, throttle_pct, brake_pct)    300ms 이내 주기 호출 (미호출 시 정지)
 *      gear       : DRVC_GEAR_P / R / N / D
 *      drive_mode : DRVC_MODE_SPEED (가속% -> 목표 속도) / DRVC_MODE_TORQUE (가속% -> 구동 토크)
 *      throttle / brake : 0 ~ 100 %  (브레이크는 항상 역토크 제동)
 *  Ctrl_Drive_Stop(0 / 1)          정지 요청 / 비상 정지 (해제 : Ctrl_Drive_Stop_Release)
 *  Ctrl_Drive_Set_Slope(pitch, v)  IMU 피치 입력 (경사 보상), 미입력 시 HOLD 적분으로 경사 부하 학습
 *  Ctrl_Drive_Enable(0 / 1)        제어기 해제 / 사용 (해제 시 4륜 정상정지 1회 후 채널 직접 제어)
 *
 *  상태 / 진단 : drvc_out (DrvCtrlOutput_t)
 *      .state              DRVC_ST_INIT / PARK / HOLD / NEUTRAL / DRIVE / COAST / BRAKE / EMG
 *      .vehicle_speed_mps  차속 (유효 바퀴 평균)     .standstill   정지 판정
 *      .rollback           밀림 감지                 .slope_load_a 학습 경사 부하 (A)
 *      .tq_drive_a / tq_brake_a / tq_slope_a / tq_hold_a     성분별 토크 (튜닝 확인용)
 *  튜닝값 : drv_ctrl/drv_ctrl_core.h (DRVC_*)
 *
 * --------------------------------------------------------------------------------------------
 *  6. 사용 예 : 아래 Example_*_CANOPEN_DRV() 참조 (CANOPEN_DRV_EXAMPLE_ENABLE = 1 로 빌드)
 * --------------------------------------------------------------------------------------------
 *  (채널 명령) FL 한 채널 : 기어 / 가속 / 제동 / 정지 / 긴급정지 (값만 넣으면 drv_ch_cmd.c 가 처리)
 *      pst_proc_drv_motor fl = &proc_comm.drv_motor[PROC_CH_FL];
 *      fl->gear_cmd = DRV_CH_GEAR_D;                                   // 기어 변경 (P / R / N / D)
 *      fl->mode_cmd = DRV_CH_MODE_SPEED;   fl->speed_mps_cmd = 1.5f;   // 가속 : 속도 모드 1.5 m/s
 *      fl->mode_cmd = DRV_CH_MODE_TORQUE;  fl->torque_001a_cmd = 300;  // 가속 : 토크 모드 3.00A
 *      fl->speed_mps_cmd = 0.0f;           fl->torque_001a_cmd = 0;    // 가속 0 -> 관성
 *      fl->brake_pct_cmd = 50.0f;          // 제동 -> 정지 근사 1초 -> 위치 고정 (fl->act_cmd = DRV_ACT_LOCK, fl->lock_st = 1)
 *      fl->brake_pct_cmd = 0.0f;           // 고정 유지 (가속 > 0 이 되면 해제 후 주행)
 *      fl->gear_cmd = DRV_CH_GEAR_P;       // P : 위치 고정
 *      fl->stop_cmd = 1;                   // 정상정지 (0x10), 0 으로 해제
 *      fl->emg_cmd = 1;                    // 긴급정지 (0x11), 0 으로 해제
 *
 *  (채널 명령) 제로턴 : 좌측 D / 우측 R (채널별 기어, 부호는 각 채널 기어 진행 방향 = +)
 *      proc_comm.drv_motor[PROC_CH_FL].gear_cmd = DRV_CH_GEAR_D;   proc_comm.drv_motor[PROC_CH_FR].gear_cmd = DRV_CH_GEAR_R;
 *      proc_comm.drv_motor[PROC_CH_RL].gear_cmd = DRV_CH_GEAR_D;   proc_comm.drv_motor[PROC_CH_RR].gear_cmd = DRV_CH_GEAR_R;
 *
 *  (A) 주행 제어기
 *      Ctrl_Drive_Command(DRVC_GEAR_D, DRVC_MODE_SPEED, 30.0f, 0.0f);     // 전진, 속도 모드, 가속 30%
 *      Ctrl_Drive_Command(DRVC_GEAR_D, DRVC_MODE_SPEED, 0.0f, 50.0f);     // 브레이크 50% -> 역토크 제동 -> 정지 유지
 *
 *  (B) 채널 API 직접 (Ctrl_Drive_Enable(false) + Proc_Ch_Cmd_CANOPEN_DRV 호출을 막은 뒤)
 *      if(IS_Ready_CANOPEN_DRV_XX())
 *      {
 *          Ctrl_Set_Limit_CANOPEN_DRV_XX(3.0f, 1.0f, 1.0f);              // 최대 3 m/s, 가감속 1 m/s^2
 *          Ctrl_Velocity_Mode_CANOPEN_DRV_XX(2500);                       // 바퀴 50RPM 전진
 *      }
 *      Ctrl_Torque_Mode_CANOPEN_DRV_XX(450);                              // 전진 토크 4.50A (속도 -> 토크 전환)
 *      Ctrl_Position_Lock_CANOPEN_DRV_XX(CANOPEN_DRV_XX_PARSING_DATA.tpdo1.CMD.position, 0);   // 현재 위치 고정
 *      Ctrl_Stop_CANOPEN_DRV_XX(DRV_HW_MODE_STOP);                        // 정상정지
 *      Ctrl_Emg_Stop_CANOPEN_DRV_XX();                                    // 긴급정지
 * ============================================================================================
 */




#include "CANOPEN_DRV_common.h"


void Initialize_Active_CANOPEN_DRV(void)
{
	Reset_Active_CANOPEN_DRV_FL();
	Reset_Active_CANOPEN_DRV_FR();
	Reset_Active_CANOPEN_DRV_RL();
	Reset_Active_CANOPEN_DRV_RR();

	Initialize_Ctrl_CANOPEN_DRV();
	Initialize_Ch_Cmd_CANOPEN_DRV();
}


// 축별 버스(CAN2/CAN3) Tx FIFO(3개)를 같은 축의 조향 2채널 + 구동 2채널이 공유하므로 매 루프 시작 채널을 바꿔 특정 채널의 송신 지연을 막는다.
static uint8_t _start_ch_CANOPEN_DRV = 0;
void Processor_Active_CANOPEN_DRV(void)
{
	uint8_t i;

	// 주행 제어기 (DRV_CTRL_CMD.enable = 1) : 상태 판단 + 토크/방향 계산 -> 채널 명령 입력
	Proc_Ctrl_CANOPEN_DRV();

	// 채널 명령 (기본) : proc_comm.drv_motor[] -> 채널 명령 입력
	if(DRV_CTRL_CMD.enable != true)
	{
		Proc_Ch_Cmd_CANOPEN_DRV();
	}

	for(i = 0; i < 4; i++)
	{
		switch((_start_ch_CANOPEN_DRV + i) % 4)
		{
			case 0:	Processor_Active_CANOPEN_DRV_FL();	break;
			case 1:	Processor_Active_CANOPEN_DRV_FR();	break;
			case 2:	Processor_Active_CANOPEN_DRV_RL();	break;
			case 3:	Processor_Active_CANOPEN_DRV_RR();	break;
		}
	}
	_start_ch_CANOPEN_DRV = (_start_ch_CANOPEN_DRV + 1) % 4;
}




/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// 속도 단위 변환 : 사용자 입력(m/s, m/s^2) <-> 드라이버(0.1Hz 정류주파수, 0.1Hz/s)
//  0.1Hz = m/s x 60 / (PI x 바퀴 외경) x CANOPEN_DRV_01HZ_PER_WHEEL_RPM
//  외경 0.60m 기준 1 m/s = 1592 (0.1Hz) = 바퀴 31.8RPM

#define DRV_PI							(3.14159265f)
#define DRV_MPS_TO_01HZ					(60.0f / (DRV_PI * CANOPEN_DRV_WHEEL_DIAMETER_M) * CANOPEN_DRV_01HZ_PER_WHEEL_RPM)

// m/s -> 0.1Hz (반올림)
int32_t Drv_Mps_To_01Hz(float speed_mps)
{
	float v = speed_mps * DRV_MPS_TO_01HZ;
	return (v >= 0.0f) ? (int32_t)(v + 0.5f) : (int32_t)(v - 0.5f);
}

// 0.1Hz -> m/s
float Drv_01Hz_To_Mps(int32_t speed_01hz)
{
	return (float)speed_01hz / DRV_MPS_TO_01HZ;
}

// m/s^2 -> 0.1Hz/s (가감속, 반올림)
int32_t Drv_Mps2_To_01Hz_S(float acc_mps2)
{
	return Drv_Mps_To_01Hz(acc_mps2);
}

// 0.1Hz/s -> m/s^2
float Drv_01Hz_S_To_Mps2(int32_t acc_01hz_s)
{
	return Drv_01Hz_To_Mps(acc_01hz_s);
}

// 제한값 레지스터 범위 (0x2006~0x2008 : 1 ~ 65535)
uint16_t Drv_Limit_U16(int32_t value_01hz)
{
	if(value_01hz < 1)			{return 1;}
	if(value_01hz > 65535)		{return 65535;}
	return (uint16_t)value_01hz;
}




/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// 사용 예제 (빌드 제외 : CANOPEN_DRV_EXAMPLE_ENABLE = 1 로 바꾸고 원하는 Example 함수를 Active_Processor 에서 주기 호출)
//  - 예제 1~5 : 채널 명령 (proc_comm.drv_motor[]) 입력만 한다. 모터 송신은 drv_cmd/drv_ch_cmd.c 가 처리
//  - 예제 6   : 주행 제어기 (호출 시 채널 명령은 정지됨)

#ifndef CANOPEN_DRV_EXAMPLE_ENABLE
#define CANOPEN_DRV_EXAMPLE_ENABLE		0
#endif

#if (CANOPEN_DRV_EXAMPLE_ENABLE == 1)


// 채널 명령 입력 (한 채널)
static void EX_Set_Ch_CANOPEN_DRV(pst_proc_drv_motor drv, uint8_t gear, uint8_t mode, float speed_mps, uint16_t torque_001A, float brake_pct)
{
	drv->gear_cmd = gear;
	drv->mode_cmd = mode;
	drv->speed_mps_cmd = speed_mps;
	drv->torque_001a_cmd = torque_001A;
	drv->brake_pct_cmd = brake_pct;
}

// 채널 명령 입력 (4륜 같은 값)
static void EX_Set_All_CANOPEN_DRV(uint8_t gear, uint8_t mode, float speed_mps, uint16_t torque_001A, float brake_pct)
{
	uint8_t ch;
	for(ch = 0; ch < DRV_CH_CNT; ch++)
	{
		EX_Set_Ch_CANOPEN_DRV(&proc_comm.drv_motor[ch], gear, mode, speed_mps, torque_001A, brake_pct);
	}
}

// 4륜 모두 state 인지 확인
static uint8_t EX_All_State_CANOPEN_DRV(uint8_t state)
{
	uint8_t ch;
	for(ch = 0; ch < DRV_CH_CNT; ch++)
	{
		if(proc_comm.drv_motor[ch].act_cmd != state)	{return false;}
	}
	return true;
}


// [예제 1] 제한값 : 4륜 최대 속도 / 가감속 / 전류 (Init 전에 호출해도 Init 파라미터 단계에서 적용)
//  ※ 통신 단절 후 재연결 시 기본값으로 돌아가므로 IS_Ready 시점에 다시 호출한다.
void Example_Limit_CANOPEN_DRV(void)
{
	// 최대 3.0 m/s, 가속/감속 1.0 m/s^2
	Ctrl_Set_Limit_CANOPEN_DRV_FL(3.0f, 1.0f, 1.0f);
	Ctrl_Set_Limit_CANOPEN_DRV_FR(3.0f, 1.0f, 1.0f);
	Ctrl_Set_Limit_CANOPEN_DRV_RL(3.0f, 1.0f, 1.0f);
	Ctrl_Set_Limit_CANOPEN_DRV_RR(3.0f, 1.0f, 1.0f);

	// 최대 부하전류 20.00A (SDO 0x406B), 토크 변화율 10.00A/s (채널 SW 램프)
	Ctrl_Set_Current_Limit_CANOPEN_DRV_FL(2000, 1000);
	Ctrl_Set_Current_Limit_CANOPEN_DRV_FR(2000, 1000);
	Ctrl_Set_Current_Limit_CANOPEN_DRV_RL(2000, 1000);
	Ctrl_Set_Current_Limit_CANOPEN_DRV_RR(2000, 1000);
}


// [예제 2] 속도 모드 : 4륜 gear(D 전진 / R 후진) 방향으로 speed_mps (m/s)
//  예) Example_Velocity_CANOPEN_DRV(DRV_CH_GEAR_D, 1.5f);   // 전진 1.5 m/s
//  - 위치 고정 상태여도 지령 > 0 + 브레이크 0 이면 모드 전환 확인 후 주행 (P 는 고정 유지)
//  - 피드백 : proc_comm.drv_motor[ch].speed_mps_st (m/s, 기어 진행 방향 = +)
void Example_Velocity_CANOPEN_DRV(uint8_t gear, float speed_mps)
{
	EX_Set_All_CANOPEN_DRV(gear, DRV_CH_MODE_SPEED, speed_mps, 0, 0.0f);
}


// [예제 3] 토크 모드 : 4륜 gear 방향으로 current_001A (0.01A)
//  예) Example_Torque_CANOPEN_DRV(DRV_CH_GEAR_D, 450);    // 전진 토크 4.50A
//  - 피드백 : 상전류 Get_Phase_Current_CANOPEN_DRV_XX() 0.01A
void Example_Torque_CANOPEN_DRV(uint8_t gear, uint16_t current_001A)
{
	EX_Set_All_CANOPEN_DRV(gear, DRV_CH_MODE_TORQUE, 0, current_001A, 0.0f);
}


// [예제 4] 브레이크 : 현재 기어/모드 유지, 지령 0 + 브레이크 brake_pct
//  예) Example_Brake_CANOPEN_DRV(50.0f);
//  - 움직이는 중 : drv_motor[ch].act_cmd = DRV_ACT_BRAKE, .brake_torque_001a_cmd = 역토크 (속도가 줄수록 감소)
//  - 정지 근사   : DRV_ACT_LOCK_WAIT (정지 직전 역토크 유지) -> DRV_LOCK_SETTLE_MS 후 DRV_ACT_LOCK (위치 고정)
//  - 해제         : 브레이크 0 + 지령 > 0 (예제 2 / 3 호출) -> 모드 전환 확인 후 주행
void Example_Brake_CANOPEN_DRV(float brake_pct)
{
	uint8_t ch;
	for(ch = 0; ch < DRV_CH_CNT; ch++)
	{
		pst_proc_drv_motor drv = &proc_comm.drv_motor[ch];
		drv->speed_mps_cmd = 0.0f;
		drv->torque_001a_cmd = 0;
		drv->brake_pct_cmd = brake_pct;
	}
}


// [예제 5] 모드 변경 시퀀스 (4륜)
//  P 위치 고정 -> D 속도 1.5m/s 3초 -> 토크 모드 3.00A 3초 -> 속도 모드 1.0m/s 3초
//  -> 브레이크 50% (역토크 제동 -> 정지 근사 1초 -> 위치 고정) -> 1초 후 R 후진 속도 0.5m/s 3초 -> 브레이크 100% -> P
void Example_Mode_Switch_CANOPEN_DRV(void)
{
	static uint8_t step = 0;
	static uint32_t tick = 0;
	uint32_t elapsed = CAL_DIFF_TIMER_TICK(tick, HAL_GetTick());

	switch(step)
	{
		case 0:		// P 위치 고정, 4륜 준비 대기 (준비 전 상태 = DRV_ACT_NONE)
			EX_Set_All_CANOPEN_DRV(DRV_CH_GEAR_P, DRV_CH_MODE_SPEED, 0.0f, 0, 0.0f);
			if(EX_All_State_CANOPEN_DRV(DRV_ACT_LOCK) == true)	{tick = HAL_GetTick();	step = 1;}
			break;
		case 1:		// D + 속도 모드 1.5 m/s (고정 해제 : 모드 전환 확인 후 주행)
			EX_Set_All_CANOPEN_DRV(DRV_CH_GEAR_D, DRV_CH_MODE_SPEED, 1.5f, 0, 0.0f);
			if(elapsed >= 3000)	{tick = HAL_GetTick();	step = 2;}
			break;
		case 2:		// 주행 중 토크 모드로 변경 3.00A
			EX_Set_All_CANOPEN_DRV(DRV_CH_GEAR_D, DRV_CH_MODE_TORQUE, 0.0f, 300, 0.0f);
			if(elapsed >= 3000)	{tick = HAL_GetTick();	step = 3;}
			break;
		case 3:		// 속도 모드로 복귀 1.0 m/s
			EX_Set_All_CANOPEN_DRV(DRV_CH_GEAR_D, DRV_CH_MODE_SPEED, 1.0f, 0, 0.0f);
			if(elapsed >= 3000)	{tick = HAL_GetTick();	step = 4;}
			break;
		case 4:		// 브레이크 50% : 역토크 제동 -> 정지 근사 1초 -> 위치 고정
			EX_Set_All_CANOPEN_DRV(DRV_CH_GEAR_D, DRV_CH_MODE_SPEED, 0.0f, 0, 50.0f);
			if(EX_All_State_CANOPEN_DRV(DRV_ACT_LOCK) == true)	{tick = HAL_GetTick();	step = 5;}
			break;
		case 5:		// 고정 1초 유지 후 R 후진 0.5 m/s (브레이크 0 + 지령 > 0 -> 고정 해제)
			if(elapsed < 1000)	{break;}
			EX_Set_All_CANOPEN_DRV(DRV_CH_GEAR_R, DRV_CH_MODE_SPEED, 0.5f, 0, 0.0f);
			if(elapsed >= 4000)	{tick = HAL_GetTick();	step = 6;}
			break;
		case 6:		// 브레이크 100% -> 위치 고정
			EX_Set_All_CANOPEN_DRV(DRV_CH_GEAR_R, DRV_CH_MODE_SPEED, 0.0f, 0, 100.0f);
			if(EX_All_State_CANOPEN_DRV(DRV_ACT_LOCK) == true)	{step = 7;}
			break;
		case 7:		// P (위치 고정 유지)
			EX_Set_All_CANOPEN_DRV(DRV_CH_GEAR_P, DRV_CH_MODE_SPEED, 0.0f, 0, 0.0f);
			break;
		default:
			break;
	}

	// 단일 채널 예 : FL 만 토크 모드 2.00A 전진
	//  EX_Set_Ch_CANOPEN_DRV(&proc_comm.drv_motor[PROC_CH_FL], DRV_CH_GEAR_D, DRV_CH_MODE_TORQUE, 0.0f, 200, 0.0f);
}


// [예제 6] 주행 제어기 : 전진 가속 -> 가속 해제(회생) -> 브레이크(역토크) -> 정지 유지 -> P 주차
//  - Ctrl_Drive_Enable(true) 이후 채널 명령(proc_comm.drv_motor[])은 사용되지 않는다.
//  - Ctrl_Drive_Command 는 300ms 이내 주기로 호출 (미호출 시 자동 정지 요청)
//  - 상태 확인 : drvc_out.state / vehicle_speed_mps / rollback / tq_*_a
void Example_Drive_Ctrl_CANOPEN_DRV(void)
{
	static uint8_t step = 0;
	static uint32_t tick = 0;
	uint32_t elapsed = CAL_DIFF_TIMER_TICK(tick, HAL_GetTick());

	Ctrl_Drive_Enable(true);

	switch(step)
	{
		case 0:		// 4륜 Init 대기 (P단 정지 유지)
			Ctrl_Drive_Command(DRVC_GEAR_P, DRVC_MODE_SPEED, 0.0f, 0.0f);
			if(IS_Ready_CANOPEN_DRV_FL() && IS_Ready_CANOPEN_DRV_FR() && IS_Ready_CANOPEN_DRV_RL() && IS_Ready_CANOPEN_DRV_RR())
			{
				tick = HAL_GetTick();
				step = 1;
			}
			break;
		case 1:		// D단 속도 모드 가속 30% (DRVC_SPEED_MAX_FWD_MPS x 0.3)
			Ctrl_Drive_Command(DRVC_GEAR_D, DRVC_MODE_SPEED, 30.0f, 0.0f);
			if(elapsed >= 5000)	{tick = HAL_GetTick();	step = 2;}
			break;
		case 2:		// 가속 해제 -> COAST (약한 회생 역토크)
			Ctrl_Drive_Command(DRVC_GEAR_D, DRVC_MODE_SPEED, 0.0f, 0.0f);
			if(elapsed >= 1000)	{tick = HAL_GetTick();	step = 3;}
			break;
		case 3:		// 브레이크 50% -> BRAKE (역토크) -> 정지 후 HOLD (밀림 방지)
			Ctrl_Drive_Command(DRVC_GEAR_D, DRVC_MODE_SPEED, 0.0f, 50.0f);
			if((drvc_out.state == DRVC_ST_HOLD) && (elapsed >= 1000))	{tick = HAL_GetTick();	step = 4;}
			break;
		case 4:		// 토크 모드 재출발 20% (HOLD -> DRIVE : 언덕 출발 보조)
			Ctrl_Drive_Command(DRVC_GEAR_D, DRVC_MODE_TORQUE, 20.0f, 0.0f);
			if(elapsed >= 3000)	{tick = HAL_GetTick();	step = 5;}
			break;
		case 5:		// 주행 중 P 선택 -> 정지 요청 제동 -> HOLD -> PARK (드라이버 0x10)
			Ctrl_Drive_Command(DRVC_GEAR_P, DRVC_MODE_TORQUE, 0.0f, 0.0f);
			break;
		default:
			break;
	}
}


// [예제 7] 시나리오 (4륜) : 속도 1 -> 5 -> 20 m/s -> 브레이크 10% -> 100% (정지 -> 위치 고정)
//  -> 재출발 1 m/s -> 긴급정지 (0x11) -> 해제 -> P
//  - 속도는 드라이버 최대속도(CANOPEN_DRV_DEF_MAX_SPEED_MPS 13.9 m/s = 50 km/h)에서 제한된다.
//  - 확인 : drv_motor[ch].act_cmd / brake_torque_001a_cmd / speed_mps_st
void Example_Scenario_CANOPEN_DRV(void)
{
	static uint8_t step = 0;
	static uint32_t tick = 0;
	uint32_t elapsed = CAL_DIFF_TIMER_TICK(tick, HAL_GetTick());
	uint8_t ch;

	switch(step)
	{
		case 0:		// P 위치 고정, 4륜 준비 대기
			EX_Set_All_CANOPEN_DRV(DRV_CH_GEAR_P, DRV_CH_MODE_SPEED, 0.0f, 0, 0.0f);
			if(EX_All_State_CANOPEN_DRV(DRV_ACT_LOCK) == true)	{tick = HAL_GetTick();	step = 1;}
			break;
		case 1:		// D 1 m/s
			EX_Set_All_CANOPEN_DRV(DRV_CH_GEAR_D, DRV_CH_MODE_SPEED, 1.0f, 0, 0.0f);
			if(elapsed >= 3000)	{tick = HAL_GetTick();	step = 2;}
			break;
		case 2:		// 5 m/s
			EX_Set_All_CANOPEN_DRV(DRV_CH_GEAR_D, DRV_CH_MODE_SPEED, 5.0f, 0, 0.0f);
			if(elapsed >= 3000)	{tick = HAL_GetTick();	step = 3;}
			break;
		case 3:		// 20 m/s (최대속도 제한 확인)
			EX_Set_All_CANOPEN_DRV(DRV_CH_GEAR_D, DRV_CH_MODE_SPEED, 20.0f, 0, 0.0f);
			if(elapsed >= 3000)	{tick = HAL_GetTick();	step = 4;}
			break;
		case 4:		// 브레이크 10% (약한 역토크)
			EX_Set_All_CANOPEN_DRV(DRV_CH_GEAR_D, DRV_CH_MODE_SPEED, 0.0f, 0, 10.0f);
			if(elapsed >= 2000)	{tick = HAL_GetTick();	step = 5;}
			break;
		case 5:		// 브레이크 100% -> 정지 근사 1초 -> 위치 고정
			EX_Set_All_CANOPEN_DRV(DRV_CH_GEAR_D, DRV_CH_MODE_SPEED, 0.0f, 0, 100.0f);
			if(EX_All_State_CANOPEN_DRV(DRV_ACT_LOCK) == true)	{tick = HAL_GetTick();	step = 6;}
			break;
		case 6:		// 1초 후 재출발 1 m/s (브레이크 0 + 지령 > 0 -> 고정 해제)
			if(elapsed < 1000)	{break;}
			EX_Set_All_CANOPEN_DRV(DRV_CH_GEAR_D, DRV_CH_MODE_SPEED, 1.0f, 0, 0.0f);
			if(elapsed >= 4000)	{tick = HAL_GetTick();	step = 7;}
			break;
		case 7:		// 긴급정지 (지령 유지 상태에서 emg_cmd = 1 -> 지령보다 우선, 0x11 명령만)
			for(ch = 0; ch < DRV_CH_CNT; ch++)	{proc_comm.drv_motor[ch].emg_cmd = 1;}
			if(EX_All_State_CANOPEN_DRV(DRV_ACT_EMG) == true)	{tick = HAL_GetTick();	step = 8;}
			break;
		case 8:		// 2초 후 해제 : 지령 0 으로 먼저 내린 뒤 emg 해제 (해제 즉시 재출발 방지) -> P 위치 고정
			if(elapsed < 2000)	{break;}
			EX_Set_All_CANOPEN_DRV(DRV_CH_GEAR_P, DRV_CH_MODE_SPEED, 0.0f, 0, 0.0f);
			for(ch = 0; ch < DRV_CH_CNT; ch++)	{proc_comm.drv_motor[ch].emg_cmd = 0;}
			step = 9;
			break;
		default:	// P 위치 고정 유지
			break;
	}
}


// [예제 8] 채널 명령 (FL 한 채널) : 기어 변경 / 가속 / 제동 / 위치 고정 / 정상정지 / 긴급정지
//  - 채널마다 독립 동작 (다른 채널 상태는 보지 않는다). 확인 : drv_motor[PROC_CH_FL].act_cmd / lock_st / speed_mps_st
//  P 고정 -> D 토크 2.00A 3초 -> 가속 0 (관성) 1초 -> 브레이크 30% -> 정지 근사 1초 -> 위치 고정
//  -> 고정 중 기어 R (고정 유지) 2초 -> R 속도 0.5 m/s (모드 전환 확인 후 후진) 3초 -> 정상정지 2초 -> 해제
//  -> D 속도 0.5 m/s 2초 -> 긴급정지 2초 -> 해제 (가속 0) -> P
void Example_Ch_Command_CANOPEN_DRV(void)
{
	static uint8_t step = 0;
	static uint32_t tick = 0;
	uint32_t elapsed = CAL_DIFF_TIMER_TICK(tick, HAL_GetTick());
	pst_proc_drv_motor fl = &proc_comm.drv_motor[PROC_CH_FL];

	switch(step)
	{
		case 0:		// P 위치 고정, 준비 대기
			EX_Set_Ch_CANOPEN_DRV(fl, DRV_CH_GEAR_P, DRV_CH_MODE_TORQUE, 0.0f, 0, 0.0f);
			if(fl->act_cmd == DRV_ACT_LOCK)	{tick = HAL_GetTick();	step = 1;}
			break;
		case 1:		// 기어 D + 가속 (토크 모드 2.00A) : 고정 해제 -> 토크 모드 전환 확인 -> 주행
			EX_Set_Ch_CANOPEN_DRV(fl, DRV_CH_GEAR_D, DRV_CH_MODE_TORQUE, 0.0f, 200, 0.0f);
			if(elapsed >= 3000)	{tick = HAL_GetTick();	step = 2;}
			break;
		case 2:		// 가속 0 + 브레이크 0 : 관성 (토크 0)
			EX_Set_Ch_CANOPEN_DRV(fl, DRV_CH_GEAR_D, DRV_CH_MODE_TORQUE, 0.0f, 0, 0.0f);
			if(elapsed >= 1000)	{tick = HAL_GetTick();	step = 3;}
			break;
		case 3:		// 제동 30% : 역토크 -> 정지 근사 DRV_LOCK_SETTLE_MS -> 위치 고정
			EX_Set_Ch_CANOPEN_DRV(fl, DRV_CH_GEAR_D, DRV_CH_MODE_TORQUE, 0.0f, 0, 30.0f);
			if(fl->act_cmd == DRV_ACT_LOCK)	{tick = HAL_GetTick();	step = 4;}
			break;
		case 4:		// 고정 중 기어 R, 브레이크 0, 가속 0 : 고정 유지
			EX_Set_Ch_CANOPEN_DRV(fl, DRV_CH_GEAR_R, DRV_CH_MODE_SPEED, 0.0f, 0, 0.0f);
			if(elapsed >= 2000)	{tick = HAL_GetTick();	step = 5;}
			break;
		case 5:		// R 속도 0.5 m/s : 고정 해제 -> 속도 모드 전환 확인 -> 후진 (speed_mps_st 는 후진 = +)
			EX_Set_Ch_CANOPEN_DRV(fl, DRV_CH_GEAR_R, DRV_CH_MODE_SPEED, 0.5f, 0, 0.0f);
			if(elapsed >= 3000)	{tick = HAL_GetTick();	step = 6;}
			break;
		case 6:		// 정상정지 (0x10) : 정지만, 정지 후 유지력 없음
			fl->stop_cmd = 1;
			if(elapsed >= 2000)	{tick = HAL_GetTick();	step = 7;}
			break;
		case 7:		// 정상정지 해제 후 D 속도 0.5 m/s
			fl->stop_cmd = 0;
			EX_Set_Ch_CANOPEN_DRV(fl, DRV_CH_GEAR_D, DRV_CH_MODE_SPEED, 0.5f, 0, 0.0f);
			if(elapsed >= 2000)	{tick = HAL_GetTick();	step = 8;}
			break;
		case 8:		// 긴급정지 (0x11)
			fl->emg_cmd = 1;
			if(elapsed >= 2000)	{tick = HAL_GetTick();	step = 9;}
			break;
		case 9:		// 가속 0 으로 먼저 내린 뒤 긴급정지 해제 (가속 전까지 0x11 유지) -> P 위치 고정
			EX_Set_Ch_CANOPEN_DRV(fl, DRV_CH_GEAR_P, DRV_CH_MODE_SPEED, 0.0f, 0, 0.0f);
			fl->emg_cmd = 0;
			step = 10;
			break;
		default:
			break;
	}
}

#endif
