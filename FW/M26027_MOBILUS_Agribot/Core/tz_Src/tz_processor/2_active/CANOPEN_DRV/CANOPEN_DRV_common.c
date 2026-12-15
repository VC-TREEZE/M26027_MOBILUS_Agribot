/*
 * ============================================================================================
 *  CANOPEN_DRV : 구동 모터 CANopen 제어 (CAN2 전륜 / CAN3 후륜, AKELC AQMD6030BLS-E2, Node 5~8)
 * ============================================================================================
 *  - 채널     : XX = FL / FR / RL / RR  (Node ID 5 / 6 / 7 / 8)
 *  - 아래 함수/변수 이름의 XX를 채널명으로 바꿔서 사용한다.
 *      예) Ctrl_Velocity_Mode_CANOPEN_DRV_XX -> Ctrl_Velocity_Mode_CANOPEN_DRV_FR
 *  - 선언 위치 : drv_cmd/drv_ch_api.h (명령 API), DRV_XX/DRV_XX_common.h (채널 API), drv_ctrl/ctrl_drv_motor_comm.h (주행 제어기 API),
 *               tz_can/CANOPEN_DRV/tz_can_CANOPEN_DRV.h (피드백 구조체)
 *  - 부호     : 채널 API의 지령/피드백은 "차량 전진 = +" (바퀴 장착 방향 CANOPEN_DRV_DIR_XX 는 채널 내부에서 곱함)
 *               채널 명령(proc_comm.drv_motor[])의 XXX_st 속도/위치는 "기어 진행 방향 = +" (D/N/P 전진 +, R 후진 +)
 *               위치 고정 위치는 드라이버 원시 절대 위치 (부호 연산 전)
 *  - 단위     : 속도 0.1Hz (정류 주파수, P=20 G=5 -> 1 = 모터 0.1RPM = 바퀴 0.02RPM, 바퀴 RPM x 50 = 지령)
 *               토크 0.01A (모터 상전류, 200 = 2.00A)
 *
 *  ※ 사용 방식은 하나만 쓴다.
 *     (A) 명령 API (기본값, DRV_CTRL_CMD.enable = 0) : Ctrl_Drive_Speed_DRV_CH / Ctrl_Brake_DRV_CH ... 만 호출
 *         -> drv_cmd/drv_ch_cmd.c 가 조건 판단 + 채널 API 호출 (proc_comm.drv_motor[] 직접 입력 금지)
 *     (B) 주행 제어기 (Ctrl_Drive_Enable(true)) : Ctrl_Drive_* 만 호출, 4륜 일괄 (명령 API 는 정지됨)
 *     (C) 채널 API 직접 : 단일 바퀴 벤치 시험용. (A)가 매 주기 채널 API를 호출하므로 Proc_Ch_Cmd_CANOPEN_DRV 호출을 막고 사용
 *
 * --------------------------------------------------------------------------------------------
 *  0. 명령 API (drv_cmd/drv_ch_api.h) - ch = DRV_CH_FL / FR / RL / RR / DRV_CH_ALL
 * --------------------------------------------------------------------------------------------
 *  반환 : DRV_CMD_OK (0) = 접수 / DRV_CMD_REJ_CH / REJ_NOT_READY / REJ_EMG / REJ_GEAR / REJ_WAIT (거부 이유)
 *  ※ 상위는 DRV_CMD_TIMEOUT_MS (300ms) 보다 짧은 주기로 호출한다. 끊기면 가속 0 + 제동 DRV_CMD_TIMEOUT_BRAKE_PCT -> 위치 고정
 *
 *  주행 (페달처럼 매 주기 호출, 두 함수 호출 순서 무관)
 *  Ctrl_Drive_Speed_DRV_CH(ch, gear, speed_mps)    속도 모드 : 기어 + 목표 속도 m/s (크기, 방향 = 기어, 최대 속도로 제한)
 *  Ctrl_Drive_Torque_DRV_CH(ch, gear, accel_pct)   토크 모드 : 기어 + 가속 0 ~ 100 % (100 % = DRV_TORQUE_100PCT_001A 15.00A)
 *                                                   토크는 바로 출력 (최대 속도 근처에서만 속도 제한 PI 상한, DRV_TQ_LIM_*)
 *                                                   가속 0 + 브레이크 0 = 관성 (자유 정지 0x12)
 *  Ctrl_Brake_DRV_CH(ch, brake_pct)                브레이크 0 ~ 100 % : > 0 이면 가속 무시 -> 역토크 제동 -> 정지 1초 후 위치 고정
 *      기어 : P = 정지 상태만, N = 항상, D/R = 정지 또는 같은 방향 주행 중
 *             거부 (반대 방향 주행 중 D/R, 주행 중 P) -> 기존 기어 유지 + 가속 0 (관성), DRV_CMD_REJ_GEAR
 *      가속 : P / N 에서는 무시. 모드가 바뀌면 (주행 중 포함) 모드 전환 -> TPDO3 에코 확인 -> 지령 적용
 *             위치 고정 중이면 고정 해제 -> 모드 전환 확인 -> 주행
 *
 *  정지 (1회 호출)
 *  Ctrl_Emg_Stop_DRV_CH(ch)      긴급정지 역토크 100 % -> 위치 고정 (DRV_EMG_HW_STOP 1 이면 0x11) (최우선, 주행 명령은 DRV_CMD_REJ_EMG) : 긴급정지 스위치(토글) ON
 *  Ctrl_Release_DRV_CH(ch)       해제 : 스위치 OFF. 긴급정지 중에는 가속으로 풀리지 않는다
 *                                해제 후 가속 0 을 한 번 받아야 가속 적용 (밟은 채 해제 시 DRV_CMD_REJ_WAIT)
 *  Ctrl_Stop_DRV_CH(ch)          정상정지 0x10 (FailSafe 용, 정지 후 유지력 없음). 해제 = Ctrl_Release_DRV_CH
 *                                평소 정지는 Ctrl_Brake_DRV_CH (제동 -> 위치 고정)
 *
 *  설정  Ctrl_Set_Limit_DRV_CH(ch, max_speed_mps, acc_mps2, dec_mps2)   0 = 기본값 (5.0 m/s, 5.0, 5.0 m/s^2), 최대 속도는 5.0 m/s 상한
 *
 *  상태  IS_Ready_DRV_CH(ch)                통신 정상 + Init 완료
 *        IS_Lock_DRV_CH(ch)                 위치 고정 성립 (위치 고정 요청 + TPDO3 모드 에코 0x03)
 *        IS_Stopped_DRV_CH(ch)              |속도| <= DRV_GEAR_STOP_SPD_MPS (기어 P / 방향 변경 가능)
 *        IS_Cmd_Lost_DRV_CH(ch)             명령 끊김 (제동 -> 위치 고정 중)
 *        IS_Fb_Lost_DRV_CH(ch) / Get_Fault_DRV_CH(ch)   피드백 끊김 / 드라이버 고장 코드 : 알림만, 정지하지 않음
 *        Get_Act_DRV_CH(ch)                 지령 종류 DRV_ACT_NONE / LOCK / DRIVE / BRAKE / COAST / LOCK_WAIT / RELEASE / STOP / EMG / MODE_CHG
 *        Get_Gear_DRV_CH(ch) / Get_Speed_Mps_DRV_CH(ch)  현재 기어 / 속도 m/s (기어 진행 방향 = +)
 *        세부 값 : proc_comm.drv_motor[ch] (읽기만) .brake_torque_001a_cmd / .torque_ramp_001a_cmd / .lock_position_cmd ...
 *
 *  속도 변환  int32_t Drv_Mps_To_01Hz(float m/s) / float Drv_01Hz_To_Mps(int32_t 0.1Hz)
 *        바퀴 외경 CANOPEN_DRV_WHEEL_DIAMETER_M (0.60m, 실측 필요) 기준 1 m/s = 1592 (0.1Hz)
 *
 *  동작  긴급정지 (EMS)                  -> 역토크 100 % 후 위치 고정 (최우선, DRV_EMG_HW_STOP 1 이면 0x11)
 *        정상정지                        -> 정상정지(0x10) (정지 후 밀면 밀림)
 *        P                               -> 브레이크 동작 (DRV_PARK_BRAKE_PCT 이상) -> 위치 고정 (가속 무시)
 *        브레이크 > 0 + 움직이는 중      -> 속도 모드 0 지령 제동, 감속도 0x2007 = 브레이크 % 비례 (261215) - 가속 0 강제
 *        브레이크 0 / 가속               -> 원래 모드, 감속도는 평소 값으로 되돌림
 *        브레이크 > 0 + 저속 / 위치 정지 -> 바로 위치 고정 (DRV_BRK_LOCK_SPD_MPS / DRV_BRK_STALL_MS, 먼저 오는 것)
 *        제동 중 속도 부호 반전(0 통과)  -> 위치 고정
 *        위치 고정 중 기어 R/D 변경      -> 고정 유지
 *        위치 고정 중 가속 > 0           -> 설정 모드 전환 확인(이 채널) 후 주행
 *        위치 고정 중 N + 브레이크 0     -> 토크 0 전환 확인 후 관성 (긴급정지 후는 가속 신호로만 해제)
 *        가속 0 + 브레이크 0 + 미정지    -> 관성 (자유 정지 0x12)
 *        명령 끊김                       -> 브레이크 동작 (DRV_CMD_TIMEOUT_BRAKE_PCT) -> 위치 고정
 *        가속 0 + D/R + 기어 반대 밀림   -> 자동 제동 (DRV_ROLLBACK_BRAKE_PCT) -> 위치 고정
 *        고장 / 피드백 끊김              -> 정지하지 않음, 상태(fault_st / fb_lost_st)만 알림
 *
 *  uint8_t Drv_Brake_Calc(pst_proc_drv_motor drv, float brake_pct)
 *        현재 속도(기어 진행 방향 = +)와 브레이크%로 역토크 계산 (역토크 송신은 긴급정지만), 저속 / 0 통과 판단은 모든 제동에 사용
 *        반환 DRV_BRK_RUN (제동 중) / DRV_BRK_STOP (저속) / DRV_BRK_CROSS (0 통과)
 *        튜닝 : 브레이크 감속도 DRV_BRK_DEC_MIN_MPS2 / DRV_BRK_DEC_MAX_MPS2 / DRV_BRK_DEC_STEP_PCT, 파킹 DRV_PARK_BRAKE_PCT
 *               긴급정지 역토크 DRV_BRK_MAX_001A / DRV_BRK_FADE_SPD_MPS / DRV_BRK_FADE_MIN (drv_cmd/drv_ch_cmd.h)
 *        위치 고정 넘김 : DRV_BRK_LOCK_SPD_MPS / DRV_BRK_STALL_MS / DRV_BRK_STALL_POS_CNT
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
 *      - 과속 보호 : |속도| > 최대속도(0x2008) 이면 그 방향 구동 토크를 최소 구동 토크(CANOPEN_DRV_TORQUE_MIN_DRIVE)로 줄임
 *                    (0 은 드라이버가 제동 전류를 흘려 확 멈춤 - 261215 실측, 제동 방향은 허용)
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
 *      긴급정지 : 역토크 100 % -> 위치 고정 (DRV_EMG_HW_STOP 1 이면 0x11 비상 제동, 최대 제동전류 0x406C)
 *
 * --------------------------------------------------------------------------------------------
 *  3. 채널 API : 제한값 (반환 없음, Init 전 설정 가능 / 통신 재초기화 시에도 유지)
 * --------------------------------------------------------------------------------------------
 *  Ctrl_Set_Limit_CANOPEN_DRV_XX(float max_speed_mps, float acc_mps2, float dec_mps2)
 *      최대 속도 m/s / 가속 m/s^2 / 감속 m/s^2 -> 0.1Hz 변환 후 RPDO2 (값 변경 시에만 송신)
 *      Default : CANOPEN_DRV_DEF_MAX_SPEED_MPS 5.0 (상한) / CANOPEN_DRV_DEF_ACC_MPS2 5.0 / CANOPEN_DRV_DEF_DEC_MPS2 5.0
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
 *  (명령 API) 매 주기 (300ms 이내)
 *      Ctrl_Set_Limit_DRV_CH(DRV_CH_ALL, 3.0f, 1.0f, 1.0f);              // 최대 3 m/s, 가감속 1 m/s^2 (1회)
 *      Ctrl_Drive_Speed_DRV_CH(DRV_CH_ALL, DRV_CH_GEAR_D, 1.5f);         // D 속도 모드 1.5 m/s
 *      Ctrl_Brake_DRV_CH(DRV_CH_ALL, 0.0f);                              // 브레이크 0 (> 0 이면 가속 무시)
 *
 *      Ctrl_Drive_Torque_DRV_CH(DRV_CH_ALL, DRV_CH_GEAR_D, 30.0f);       // D 토크 모드 30 % (램프로 증가)
 *      Ctrl_Drive_Speed_DRV_CH(DRV_CH_ALL, DRV_CH_GEAR_D, 0.0f);         // 가속 0 -> 관성
 *      Ctrl_Brake_DRV_CH(DRV_CH_ALL, 50.0f);                             // 제동 -> 정지 -> 위치 고정 (IS_Lock_DRV_CH = 1)
 *      Ctrl_Drive_Speed_DRV_CH(DRV_CH_ALL, DRV_CH_GEAR_P, 0.0f);         // 정지 후 P (주행 중이면 DRV_CMD_REJ_GEAR)
 *
 *  (명령 API) 1회
 *      if(emg_sw == ON)  Ctrl_Emg_Stop_DRV_CH(DRV_CH_ALL);    // 긴급정지 스위치 ON  -> 0x11
 *      else if(emg_sw_prev == ON)  Ctrl_Release_DRV_CH(DRV_CH_ALL);   // 스위치 OFF -> 해제
 *      Ctrl_Stop_DRV_CH(DRV_CH_ALL);         // FailSafe 정상정지 (0x10), 해제 = Ctrl_Release_DRV_CH
 *
 *  (명령 API) 제로턴 : 좌측 D / 우측 R (채널별 기어)
 *      Ctrl_Drive_Speed_DRV_CH(DRV_CH_FL, DRV_CH_GEAR_D, 0.3f);   Ctrl_Drive_Speed_DRV_CH(DRV_CH_RL, DRV_CH_GEAR_D, 0.3f);
 *      Ctrl_Drive_Speed_DRV_CH(DRV_CH_FR, DRV_CH_GEAR_R, 0.3f);   Ctrl_Drive_Speed_DRV_CH(DRV_CH_RR, DRV_CH_GEAR_R, 0.3f);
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
//  - 예제 2~5, 7, 8 : 명령 API(drv_cmd/drv_ch_api.h)만 호출한다. 조건 판단 / 모터 송신은 drv_cmd/drv_ch_cmd.c 가 처리
//  - 예제 6         : 주행 제어기 (호출 시 명령 API 는 정지됨)

#ifndef CANOPEN_DRV_EXAMPLE_ENABLE
#define CANOPEN_DRV_EXAMPLE_ENABLE		0
#endif

#if (CANOPEN_DRV_EXAMPLE_ENABLE == 1)


// 4륜 모두 위치 고정 성립
static uint8_t EX_All_Lock_CANOPEN_DRV(void)
{
	uint8_t ch;
	for(ch = 0; ch < DRV_CH_CNT; ch++)
	{
		if(IS_Lock_DRV_CH(ch) != true)	{return false;}
	}
	return true;
}


// [예제 1] 제한값 : 4륜 최대 속도 / 가감속 / 전류
//  - 최대 속도 / 가감속은 명령 API 로 넣으면 채널 명령이 주기마다 적용 (재연결 후에도 다시 적용)
//  - 전류 제한은 채널 API (Init 전에 호출해도 Init 파라미터 단계에서 적용)
void Example_Limit_CANOPEN_DRV(void)
{
	// 최대 3.0 m/s, 가속/감속 1.0 m/s^2
	Ctrl_Set_Limit_DRV_CH(DRV_CH_ALL, 3.0f, 1.0f, 1.0f);

	// 최대 부하전류 20.00A (SDO 0x406B), 토크 변화율 10.00A/s (채널 SW 램프)
	Ctrl_Set_Current_Limit_CANOPEN_DRV_FL(2000, 1000);
	Ctrl_Set_Current_Limit_CANOPEN_DRV_FR(2000, 1000);
	Ctrl_Set_Current_Limit_CANOPEN_DRV_RL(2000, 1000);
	Ctrl_Set_Current_Limit_CANOPEN_DRV_RR(2000, 1000);
}


// [예제 2] 속도 모드 : 4륜 gear(D 전진 / R 후진) 방향으로 speed_mps (m/s), 주기 호출
//  예) Example_Velocity_CANOPEN_DRV(DRV_CH_GEAR_D, 1.5f);   // 전진 1.5 m/s
//  - 반대 방향 주행 중 기어 변경은 DRV_CMD_REJ_GEAR (기존 기어 유지 + 관성)
//  - 위치 고정 / 다른 모드 중이면 모드 전환 확인 후 주행 (Get_Act_DRV_CH = DRV_ACT_RELEASE / MODE_CHG -> DRIVE)
void Example_Velocity_CANOPEN_DRV(uint8_t gear, float speed_mps)
{
	Ctrl_Drive_Speed_DRV_CH(DRV_CH_ALL, gear, speed_mps);
	Ctrl_Brake_DRV_CH(DRV_CH_ALL, 0.0f);
}


// [예제 3] 토크 모드 : 4륜 gear 방향으로 가속 accel_pct (0 ~ 100 %), 주기 호출
//  예) Example_Torque_CANOPEN_DRV(DRV_CH_GEAR_D, 30.0f);    // 전진 30 % (= 4.50A, 램프로 증가)
void Example_Torque_CANOPEN_DRV(uint8_t gear, float accel_pct)
{
	Ctrl_Drive_Torque_DRV_CH(DRV_CH_ALL, gear, accel_pct);
	Ctrl_Brake_DRV_CH(DRV_CH_ALL, 0.0f);
}


// [예제 4] 브레이크 : 4륜 brake_pct, 주기 호출 (가속은 그대로 두어도 무시됨)
//  예) Example_Brake_CANOPEN_DRV(50.0f);
//  - 움직이는 중 : DRV_ACT_BRAKE (역토크, 속도가 줄수록 감소)
//  - 저속 / 위치 정지 / 0 통과 : 바로 DRV_ACT_LOCK (위치 고정)
//  - 해제         : 브레이크 0 + 가속 > 0 -> 모드 전환 확인 후 주행 / N + 브레이크 0 -> 관성
void Example_Brake_CANOPEN_DRV(float brake_pct)
{
	Ctrl_Brake_DRV_CH(DRV_CH_ALL, brake_pct);
}


// 예제 시퀀스 대기 타이머 (예제는 하나씩만 사용)
st_timer _timer_active_EX_CANOPEN_DRV;
void Set_Wait_Time_Active_EX_CANOPEN_DRV(uint32_t delay)
{
	_timer_active_EX_CANOPEN_DRV.delay_ms = delay;
	_timer_active_EX_CANOPEN_DRV.start_tick = HAL_GetTick();
}
uint8_t Check_Wait_Time_Active_EX_CANOPEN_DRV(void)
{
	uint32_t get_tick = HAL_GetTick();
	uint32_t diff_time = CAL_DIFF_TIMER_TICK(_timer_active_EX_CANOPEN_DRV.start_tick, get_tick);

	if(diff_time < _timer_active_EX_CANOPEN_DRV.delay_ms)
	{
		return TIMER_WAIT;
	}
	return TIMER_END;
}


// [예제 5] 모드 변경 시퀀스 (4륜) : 단계마다 페달 값(기어 / 모드 / 가속 / 브레이크)만 정하고 끝에서 매 주기 송신
//  P 위치 고정 -> D 속도 1.5m/s 3초 -> 토크 모드 20% 3초 -> 속도 모드 1.0m/s 3초
//  -> 브레이크 50% (역토크 제동 -> 정지 근사 1초 -> 위치 고정) -> 1초 후 R 후진 속도 0.5m/s 3초 -> 브레이크 100% -> P
uint8_t _STEP_EX_Mode_Switch_CANOPEN_DRV = 0;
void Example_Mode_Switch_CANOPEN_DRV(void)
{
	uint8_t gear = DRV_CH_GEAR_P, torque_md = false;
	float accel = 0.0f, brake = 0.0f;

	switch(_STEP_EX_Mode_Switch_CANOPEN_DRV)
	{
		case STEP0:		// P 위치 고정, 4륜 준비 대기 (준비 전 = DRV_ACT_NONE)
			{
				if(EX_All_Lock_CANOPEN_DRV() != true)	{	break;	}

				Set_Wait_Time_Active_EX_CANOPEN_DRV(3000);
				_STEP_EX_Mode_Switch_CANOPEN_DRV++;
			}
			break;
		case STEP1:		// D + 속도 모드 1.5 m/s 3초 (고정 해제 : 모드 전환 확인 후 주행)
			{
				gear = DRV_CH_GEAR_D;	accel = 1.5f;
				if(TIMER_END != Check_Wait_Time_Active_EX_CANOPEN_DRV())	{	break;	}

				Set_Wait_Time_Active_EX_CANOPEN_DRV(3000);
				_STEP_EX_Mode_Switch_CANOPEN_DRV++;
			}
			break;
		case STEP2:		// 주행 중 토크 모드 20% 3초 (속도 -> 토크 전환 확인 후 램프로 증가)
			{
				gear = DRV_CH_GEAR_D;	torque_md = true;	accel = 20.0f;
				if(TIMER_END != Check_Wait_Time_Active_EX_CANOPEN_DRV())	{	break;	}

				Set_Wait_Time_Active_EX_CANOPEN_DRV(3000);
				_STEP_EX_Mode_Switch_CANOPEN_DRV++;
			}
			break;
		case STEP3:		// 속도 모드로 복귀 1.0 m/s 3초 (토크 -> 속도 : 현재 속도부터 전환)
			{
				gear = DRV_CH_GEAR_D;	accel = 1.0f;
				if(TIMER_END != Check_Wait_Time_Active_EX_CANOPEN_DRV())	{	break;	}

				_STEP_EX_Mode_Switch_CANOPEN_DRV++;
			}
			break;
		case STEP4:		// 브레이크 50% : 역토크 제동 -> 정지 근사 1초 -> 위치 고정
			{
				gear = DRV_CH_GEAR_D;	brake = 50.0f;
				if(EX_All_Lock_CANOPEN_DRV() != true)	{	break;	}

				Set_Wait_Time_Active_EX_CANOPEN_DRV(1000);
				_STEP_EX_Mode_Switch_CANOPEN_DRV++;
			}
			break;
		case STEP5:		// 고정 1초 유지 (기어 R : 정지 상태라 접수)
			{
				gear = DRV_CH_GEAR_R;
				if(TIMER_END != Check_Wait_Time_Active_EX_CANOPEN_DRV())	{	break;	}

				Set_Wait_Time_Active_EX_CANOPEN_DRV(3000);
				_STEP_EX_Mode_Switch_CANOPEN_DRV++;
			}
			break;
		case STEP6:		// R 후진 0.5 m/s 3초 (고정 해제)
			{
				gear = DRV_CH_GEAR_R;	accel = 0.5f;
				if(TIMER_END != Check_Wait_Time_Active_EX_CANOPEN_DRV())	{	break;	}

				_STEP_EX_Mode_Switch_CANOPEN_DRV++;
			}
			break;
		case STEP7:		// 브레이크 100% -> 위치 고정
			{
				gear = DRV_CH_GEAR_R;	brake = 100.0f;
				if(EX_All_Lock_CANOPEN_DRV() != true)	{	break;	}

				_STEP_EX_Mode_Switch_CANOPEN_DRV++;
			}
			break;
		default:	// P (정지 상태 -> 접수, 위치 고정 유지)
			break;
	}

	if(torque_md == true)	{Ctrl_Drive_Torque_DRV_CH(DRV_CH_ALL, gear, accel);}
	else					{Ctrl_Drive_Speed_DRV_CH(DRV_CH_ALL, gear, accel);}
	Ctrl_Brake_DRV_CH(DRV_CH_ALL, brake);

	// 단일 채널 예 : FL 만 토크 모드 20 % 전진
	//  Ctrl_Drive_Torque_DRV_CH(DRV_CH_FL, DRV_CH_GEAR_D, 20.0f);
}


// [예제 6] 주행 제어기 : 전진 가속 -> 가속 해제(회생) -> 브레이크(역토크) -> 정지 유지 -> P 주차
//  - Ctrl_Drive_Enable(true) 이후 채널 명령(proc_comm.drv_motor[])은 사용되지 않는다.
//  - Ctrl_Drive_Command 는 300ms 이내 주기로 호출 (미호출 시 자동 정지 요청)
//  - 상태 확인 : drvc_out.state / vehicle_speed_mps / rollback / tq_*_a
uint8_t _STEP_EX_Drive_Ctrl_CANOPEN_DRV = 0;
void Example_Drive_Ctrl_CANOPEN_DRV(void)
{
	Ctrl_Drive_Enable(true);

	switch(_STEP_EX_Drive_Ctrl_CANOPEN_DRV)
	{
		case STEP0:		// 4륜 Init 대기 (P단 정지 유지)
			{
				Ctrl_Drive_Command(DRVC_GEAR_P, DRVC_MODE_SPEED, 0.0f, 0.0f);
				if(!(IS_Ready_CANOPEN_DRV_FL() && IS_Ready_CANOPEN_DRV_FR() && IS_Ready_CANOPEN_DRV_RL() && IS_Ready_CANOPEN_DRV_RR()))	{	break;	}

				Set_Wait_Time_Active_EX_CANOPEN_DRV(5000);
				_STEP_EX_Drive_Ctrl_CANOPEN_DRV++;
			}
			break;
		case STEP1:		// D단 속도 모드 가속 30% 5초 (DRVC_SPEED_MAX_FWD_MPS x 0.3)
			{
				Ctrl_Drive_Command(DRVC_GEAR_D, DRVC_MODE_SPEED, 30.0f, 0.0f);
				if(TIMER_END != Check_Wait_Time_Active_EX_CANOPEN_DRV())	{	break;	}

				Set_Wait_Time_Active_EX_CANOPEN_DRV(1000);
				_STEP_EX_Drive_Ctrl_CANOPEN_DRV++;
			}
			break;
		case STEP2:		// 가속 해제 1초 -> COAST (약한 회생 역토크)
			{
				Ctrl_Drive_Command(DRVC_GEAR_D, DRVC_MODE_SPEED, 0.0f, 0.0f);
				if(TIMER_END != Check_Wait_Time_Active_EX_CANOPEN_DRV())	{	break;	}

				Set_Wait_Time_Active_EX_CANOPEN_DRV(1000);
				_STEP_EX_Drive_Ctrl_CANOPEN_DRV++;
			}
			break;
		case STEP3:		// 브레이크 50% -> BRAKE (역토크) -> 정지 후 HOLD (밀림 방지), 최소 1초
			{
				Ctrl_Drive_Command(DRVC_GEAR_D, DRVC_MODE_SPEED, 0.0f, 50.0f);
				if(drvc_out.state != DRVC_ST_HOLD)	{	break;	}
				if(TIMER_END != Check_Wait_Time_Active_EX_CANOPEN_DRV())	{	break;	}

				Set_Wait_Time_Active_EX_CANOPEN_DRV(3000);
				_STEP_EX_Drive_Ctrl_CANOPEN_DRV++;
			}
			break;
		case STEP4:		// 토크 모드 재출발 20% 3초 (HOLD -> DRIVE : 언덕 출발 보조)
			{
				Ctrl_Drive_Command(DRVC_GEAR_D, DRVC_MODE_TORQUE, 20.0f, 0.0f);
				if(TIMER_END != Check_Wait_Time_Active_EX_CANOPEN_DRV())	{	break;	}

				_STEP_EX_Drive_Ctrl_CANOPEN_DRV++;
			}
			break;
		case STEP5:		// 주행 중 P 선택 -> 정지 요청 제동 -> HOLD -> PARK (드라이버 0x10)
			{
				Ctrl_Drive_Command(DRVC_GEAR_P, DRVC_MODE_TORQUE, 0.0f, 0.0f);
			}
			break;
		default:
			break;
	}
}


// [예제 7] 시나리오 (4륜) : 속도 1 -> 5 -> 20 m/s -> 브레이크 10% -> 100% (정지 -> 위치 고정)
//  -> 재출발 1 m/s -> 긴급정지 (0x11) -> 해제 (가속 0) -> P
//  - 속도는 드라이버 최대속도(CANOPEN_DRV_DEF_MAX_SPEED_MPS 5.0 m/s)에서 제한된다.
//  - 확인 : Get_Act_DRV_CH(ch) / Get_Speed_Mps_DRV_CH(ch) / proc_comm.drv_motor[ch].brake_torque_001a_cmd
uint8_t _STEP_EX_Scenario_CANOPEN_DRV = 0;
void Example_Scenario_CANOPEN_DRV(void)
{
	uint8_t gear = DRV_CH_GEAR_D;
	float speed = 0.0f, brake = 0.0f;

	switch(_STEP_EX_Scenario_CANOPEN_DRV)
	{
		case STEP0:		// P 위치 고정, 4륜 준비 대기
			{
				gear = DRV_CH_GEAR_P;
				if(EX_All_Lock_CANOPEN_DRV() != true)	{	break;	}

				Set_Wait_Time_Active_EX_CANOPEN_DRV(3000);
				_STEP_EX_Scenario_CANOPEN_DRV++;
			}
			break;
		case STEP1:		// D 1 m/s 3초
			{
				speed = 1.0f;
				if(TIMER_END != Check_Wait_Time_Active_EX_CANOPEN_DRV())	{	break;	}

				Set_Wait_Time_Active_EX_CANOPEN_DRV(3000);
				_STEP_EX_Scenario_CANOPEN_DRV++;
			}
			break;
		case STEP2:		// 5 m/s 3초
			{
				speed = 5.0f;
				if(TIMER_END != Check_Wait_Time_Active_EX_CANOPEN_DRV())	{	break;	}

				Set_Wait_Time_Active_EX_CANOPEN_DRV(3000);
				_STEP_EX_Scenario_CANOPEN_DRV++;
			}
			break;
		case STEP3:		// 20 m/s 3초 (최대속도 제한 확인)
			{
				speed = 20.0f;
				if(TIMER_END != Check_Wait_Time_Active_EX_CANOPEN_DRV())	{	break;	}

				Set_Wait_Time_Active_EX_CANOPEN_DRV(2000);
				_STEP_EX_Scenario_CANOPEN_DRV++;
			}
			break;
		case STEP4:		// 브레이크 10% 2초 (약한 역토크) : 가속 20 m/s 를 그대로 넣어도 무시됨
			{
				speed = 20.0f;	brake = 10.0f;
				if(TIMER_END != Check_Wait_Time_Active_EX_CANOPEN_DRV())	{	break;	}

				_STEP_EX_Scenario_CANOPEN_DRV++;
			}
			break;
		case STEP5:		// 브레이크 100% -> 정지 근사 1초 -> 위치 고정
			{
				brake = 100.0f;
				if(EX_All_Lock_CANOPEN_DRV() != true)	{	break;	}

				Set_Wait_Time_Active_EX_CANOPEN_DRV(1000);
				_STEP_EX_Scenario_CANOPEN_DRV++;
			}
			break;
		case STEP6:		// 고정 1초 유지
			{
				if(TIMER_END != Check_Wait_Time_Active_EX_CANOPEN_DRV())	{	break;	}

				Set_Wait_Time_Active_EX_CANOPEN_DRV(3000);
				_STEP_EX_Scenario_CANOPEN_DRV++;
			}
			break;
		case STEP7:		// 재출발 1 m/s 3초 (브레이크 0 + 가속 > 0 -> 고정 해제) -> 긴급정지
			{
				speed = 1.0f;
				if(TIMER_END != Check_Wait_Time_Active_EX_CANOPEN_DRV())	{	break;	}

				Ctrl_Emg_Stop_DRV_CH(DRV_CH_ALL);
				Set_Wait_Time_Active_EX_CANOPEN_DRV(2000);
				_STEP_EX_Scenario_CANOPEN_DRV++;
			}
			break;
		case STEP8:		// 긴급정지 (최우선) 2초 : 주행 명령은 DRV_CMD_REJ_EMG -> 해제
			{
				speed = 1.0f;
				if(TIMER_END != Check_Wait_Time_Active_EX_CANOPEN_DRV())	{	break;	}

				Ctrl_Release_DRV_CH(DRV_CH_ALL);
				_STEP_EX_Scenario_CANOPEN_DRV++;
			}
			break;
		case STEP9:		// 해제 후 가속 0 (출발 대기 해제) -> 정지 확인 후 P 위치 고정
			{
				if(IS_Stopped_DRV_CH(DRV_CH_FL) != true)	{	break;	}

				gear = DRV_CH_GEAR_P;
				_STEP_EX_Scenario_CANOPEN_DRV++;
			}
			break;
		default:	// P 위치 고정 유지
			{
				gear = DRV_CH_GEAR_P;
			}
			break;
	}

	Ctrl_Drive_Speed_DRV_CH(DRV_CH_ALL, gear, speed);
	Ctrl_Brake_DRV_CH(DRV_CH_ALL, brake);
}


// [예제 8] 명령 API (FL 한 채널) : 기어 / 가속 / 제동 / 위치 고정 / 정상정지 / 긴급정지
//  - 채널마다 독립 동작 (다른 채널 상태는 보지 않는다). 확인 : Get_Act_DRV_CH(DRV_CH_FL) / IS_Lock_DRV_CH / Get_Speed_Mps_DRV_CH
//  P 고정 -> D 토크 20% 3초 -> 관성 1초 -> 브레이크 30% -> 위치 고정 -> 기어 R (고정 유지) 2초
//  -> R 속도 0.5 m/s 3초 -> 정상정지 2초 -> 해제 -> D 속도 0.5 m/s 2초 -> 긴급정지 2초 -> 해제 -> P
uint8_t _STEP_EX_Ch_Command_CANOPEN_DRV = 0;
void Example_Ch_Command_CANOPEN_DRV(void)
{
	uint8_t gear = DRV_CH_GEAR_P, torque_md = false;
	float accel = 0.0f, brake = 0.0f;

	switch(_STEP_EX_Ch_Command_CANOPEN_DRV)
	{
		case STEP0:		// P 위치 고정, 준비 대기
			{
				if(IS_Lock_DRV_CH(DRV_CH_FL) != true)	{	break;	}

				Set_Wait_Time_Active_EX_CANOPEN_DRV(3000);
				_STEP_EX_Ch_Command_CANOPEN_DRV++;
			}
			break;
		case STEP1:		// D + 토크 모드 20% 3초 : 고정 해제 -> 토크 모드 전환 확인 -> 램프로 증가
			{
				gear = DRV_CH_GEAR_D;	torque_md = true;	accel = 20.0f;
				if(TIMER_END != Check_Wait_Time_Active_EX_CANOPEN_DRV())	{	break;	}

				Set_Wait_Time_Active_EX_CANOPEN_DRV(1000);
				_STEP_EX_Ch_Command_CANOPEN_DRV++;
			}
			break;
		case STEP2:		// 가속 0 1초 : 램프로 감소 후 관성
			{
				gear = DRV_CH_GEAR_D;	torque_md = true;
				if(TIMER_END != Check_Wait_Time_Active_EX_CANOPEN_DRV())	{	break;	}

				_STEP_EX_Ch_Command_CANOPEN_DRV++;
			}
			break;
		case STEP3:		// 제동 30% : 역토크 -> 저속 / 위치 정지 -> 위치 고정
			{
				gear = DRV_CH_GEAR_D;	brake = 30.0f;
				if(IS_Lock_DRV_CH(DRV_CH_FL) != true)	{	break;	}

				Set_Wait_Time_Active_EX_CANOPEN_DRV(2000);
				_STEP_EX_Ch_Command_CANOPEN_DRV++;
			}
			break;
		case STEP4:		// 고정 중 기어 R 2초 (정지 상태 -> 접수, 가속 0 -> 고정 유지)
			{
				gear = DRV_CH_GEAR_R;
				if(TIMER_END != Check_Wait_Time_Active_EX_CANOPEN_DRV())	{	break;	}

				Set_Wait_Time_Active_EX_CANOPEN_DRV(3000);
				_STEP_EX_Ch_Command_CANOPEN_DRV++;
			}
			break;
		case STEP5:		// R 속도 0.5 m/s 3초 : 고정 해제 -> 속도 모드 전환 확인 -> 후진 (Get_Speed_Mps 는 후진 = +) -> 정상정지
			{
				gear = DRV_CH_GEAR_R;	accel = 0.5f;
				if(TIMER_END != Check_Wait_Time_Active_EX_CANOPEN_DRV())	{	break;	}

				Ctrl_Stop_DRV_CH(DRV_CH_FL);
				Set_Wait_Time_Active_EX_CANOPEN_DRV(2000);
				_STEP_EX_Ch_Command_CANOPEN_DRV++;
			}
			break;
		case STEP6:		// 정상정지 (0x10, FailSafe) 2초 : Release 전까지 가속 무시 -> 해제
			{
				gear = DRV_CH_GEAR_R;
				if(TIMER_END != Check_Wait_Time_Active_EX_CANOPEN_DRV())	{	break;	}

				Ctrl_Release_DRV_CH(DRV_CH_FL);
				Set_Wait_Time_Active_EX_CANOPEN_DRV(2000);
				_STEP_EX_Ch_Command_CANOPEN_DRV++;
			}
			break;
		case STEP7:		// D 속도 0.5 m/s 2초 : 속도 모드 전환 확인 후 주행 -> 긴급정지
			{
				gear = DRV_CH_GEAR_D;	accel = 0.5f;
				if(TIMER_END != Check_Wait_Time_Active_EX_CANOPEN_DRV())	{	break;	}

				Ctrl_Emg_Stop_DRV_CH(DRV_CH_FL);
				Set_Wait_Time_Active_EX_CANOPEN_DRV(2000);
				_STEP_EX_Ch_Command_CANOPEN_DRV++;
			}
			break;
		case STEP8:		// 긴급정지 (0x11) 2초 -> 해제
			{
				gear = DRV_CH_GEAR_D;
				if(TIMER_END != Check_Wait_Time_Active_EX_CANOPEN_DRV())	{	break;	}

				Ctrl_Release_DRV_CH(DRV_CH_FL);
				_STEP_EX_Ch_Command_CANOPEN_DRV++;
			}
			break;
		default:	// 해제 후 가속 0 -> 정지 상태면 P 위치 고정 (주행 중이면 기어 거부 -> D 유지 관성)
			{
				gear = DRV_CH_GEAR_P;
			}
			break;
	}

	if(torque_md == true)	{Ctrl_Drive_Torque_DRV_CH(DRV_CH_FL, gear, accel);}
	else					{Ctrl_Drive_Speed_DRV_CH(DRV_CH_FL, gear, accel);}
	Ctrl_Brake_DRV_CH(DRV_CH_FL, brake);
}

#endif
