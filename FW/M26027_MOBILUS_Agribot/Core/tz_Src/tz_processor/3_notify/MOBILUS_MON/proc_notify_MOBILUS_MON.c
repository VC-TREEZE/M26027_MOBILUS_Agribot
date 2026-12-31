#include "proc_notify_MOBILUS_MON.h"

/*
 * MOBILUS_MON : VCU -> 모니터링 송신 (J1939, SA 0x80)
 *  - 메시지마다 Notify_VCU_XXX() 에서 송신 값을 채우고(proc_comm -> MOBILUS_MON_SEND) 바로 송신한다.
 *  - 신호 값은 확정된 신호부터 작성
 *  - 제어 모드별 (M26016 VCU monitoring 과 같음) : Bulk(리모컨 · 명령 제어 Bulk, vcu_ctrl_mode = 0) 일 때 BULK_DRV_ST · BULK_STR_ST 를 채움
 *    Individual(vcu_ctrl_mode = 1) 전용 메시지는 없음 : 바퀴별 값은 모드와 관계없는 모터 공통 메시지 (DRV_MOT_ST ~ ST4 · STEER_MOT_ST)
 *  - 부호 : 조향 왼쪽 + (ISO 8855, 261231), 차속 · 바퀴 속도 · RPM 전진 + (기어 R = -), 모터 공통 메시지는 제어 모드와 관계없이 채움
 */

/*
 * 송신 스케줄 (DBC GenMsgCycleTime 기준) : 한 스텝에 패킷 1개 (FDCAN 송신 FIFO 3칸, CAN1 다른 송신과 겹침 방지)
 *  - 20ms 그룹 (_STEP_NOTIFY_MOBILUS_MON_20) : 시작 지연 MOBILUS_MON_20_START_MS(0ms) 후 2ms 간격, 20ms 1주기
 *      0 : SYS_ST,  2 : BULK_DRV_ST,  4 : BULK_STR_ST  -> 16ms 대기 (2 + 2 + 16 = 20)
 *  - 50/100ms 그룹 (_STEP_NOTIFY_MOBILUS_MON_50) : 시작 지연 MOBILUS_MON_50_START_MS(1ms) 후 2ms 간격, 100ms 1주기
 *      0 : DRV_MOT_ST,  2 : DRV_MOT_ST2,  4 : DRV_MOT_ST3,  6 : DRV_MOT_ST4,  8 : STEER_MOT_ST (50ms)
 *      10 : COMMUNICATION_ST,  12 : BAT_ST (100ms)  -> 38ms 대기 (2 x 6 + 38 = 50)
 *      50 : DRV_MOT_ST,  52 : DRV_MOT_ST2,  54 : DRV_MOT_ST3,  56 : DRV_MOT_ST4,  58 : STEER_MOT_ST  -> 42ms 대기 (2 x 4 + 42 = 50)
 *  - 20ms 그룹은 짝수 ms, 50/100ms 그룹은 홀수 ms 에 송신 (시작 1ms 차이, 두 그룹 대기 시간은 모두 짝수 ms)
 *  - 두 그룹은 같은 tick(_tick_now_MOBILUS_MON) 에서 시작하고, 대기는 이전 송신 예정 시각부터 셈 (루프 지연이 쌓이지 않아 1주기 = 20 / 100ms 유지)
 *  - 예정 시각보다 MOBILUS_MON_RESYNC_MS 넘게 늦으면 두 그룹을 STEP0 부터 다시 시작 (짝수 / 홀수 ms 엇갈림 다시 맞춤)
 */


st_timer _timer_notify_MOBILUS_MON_20;		// 20ms 그룹
st_timer _timer_notify_MOBILUS_MON_50;		// 50/100ms 그룹
uint32_t _tick_now_MOBILUS_MON = 0;		// Notify_Data_MOBILUS_MON 시작 시 tick : 두 그룹이 같은 tick 사용
uint8_t _is_resync_MOBILUS_MON = false;		// 송신 예정 시각보다 크게 늦음 -> 두 그룹 STEP0 부터 다시

// 시작 : 현재 tick 기준 delay 후
static void Set_Wait_Time_Notify_MOBILUS_MON(pst_timer timer, uint32_t delay)
{
	timer->delay_ms = delay;
	timer->start_tick = _tick_now_MOBILUS_MON;
}
// 다음 송신 : 이번 송신 예정 시각 기준 delay 후 (루프 지연 누적 없음)
static void Next_Wait_Time_Notify_MOBILUS_MON(pst_timer timer, uint32_t delay)
{
	timer->start_tick += timer->delay_ms;
	timer->delay_ms = delay;

	if(CAL_DIFF_TIMER_TICK(timer->start_tick, _tick_now_MOBILUS_MON) > MOBILUS_MON_RESYNC_MS)
	{
		_is_resync_MOBILUS_MON = true;
	}
}
static uint8_t Check_Wait_Time_Notify_MOBILUS_MON(pst_timer timer)
{
	uint32_t diff_time = CAL_DIFF_TIMER_TICK(timer->start_tick, _tick_now_MOBILUS_MON);

	if(diff_time < timer->delay_ms)
	{
		return TIMER_WAIT;
	}
	return TIMER_END;
}


uint8_t _STEP_NOTIFY_MOBILUS_MON_20 = 0;		// 20ms 그룹 스텝
uint8_t _STEP_NOTIFY_MOBILUS_MON_50 = 0;		// 50/100ms 그룹 스텝
uint8_t _ctrl_mode_prev_MOBILUS_MON = 0;		// 이전 제어 모드 (0 Bulk, 1 Individual) : 바뀌면 이전 모드 송신 값 초기화

static void Init_Bulk_ST_MOBILUS_MON(void);
static void Init_Individual_ST_MOBILUS_MON(void);

void Initialize_Notify_MOBILUS_MON(void)
{
	// 미사용 비트 (KnownX) = 1 : J1939 관례 (DBC 작업본 1장). 처음 한 번 0xFF 로 채우고, 신호는 Notify_VCU_XXX 에서 매번 덮어씀
	memset(&MOBILUS_MON_SEND, 0xFF, sizeof(MOBILUS_MON_SEND));
	Init_Bulk_ST_MOBILUS_MON();
	Init_Individual_ST_MOBILUS_MON();
	_ctrl_mode_prev_MOBILUS_MON = proc_comm.vcu_ctrl_mode;

	_STEP_NOTIFY_MOBILUS_MON_20 = STEP0;
	_STEP_NOTIFY_MOBILUS_MON_50 = STEP0;
	_timer_notify_MOBILUS_MON_20.start_tick = 0;
	_timer_notify_MOBILUS_MON_20.delay_ms = 0;
	_timer_notify_MOBILUS_MON_50.start_tick = 0;
	_timer_notify_MOBILUS_MON_50.delay_ms = 0;
}



// 물리값 -> J1939 원시값 (raw = (값 - Offset) / Factor, 0 ~ 65535 제한)
static uint16_t Raw_U16_MOBILUS_MON(float value, float factor, float offset)
{
	float raw = ((value - offset) / factor) + 0.5f;

	if(raw <= 0.0f)			{return 0U;}
	if(raw >= 65535.0f)		{return 65535U;}
	return (uint16_t)raw;
}


// 2bit 상태 : 1 / 0 (조건 거짓이면 0)
#define MON_BIT2(cond)		((cond) ? 1U : 0U)

// 바퀴 진행 방향 부호 : 기어 R = -1 (속도 · RPM 피드백은 기어 진행 방향 = +)
static float Dir_By_Gear_MOBILUS_MON(uint8_t ch)
{
	return (proc_comm.drv_motor[ch].gear_cmd == DRV_CH_GEAR_R) ? -1.0f : 1.0f;
}

// 바퀴 속도 m/s (전진 +)
static float Whl_Spd_Mps_MOBILUS_MON(uint8_t ch)
{
	return proc_comm.drv_motor[ch].speed_mps_st * Dir_By_Gear_MOBILUS_MON(ch);
}

// 모터 RPM (전진 +) : 정류주파수 0.1Hz -> 바퀴 RPM -> x 감속비
static float Mot_Rpm_MOBILUS_MON(uint8_t ch)
{
	float whl_rpm = (float)proc_comm.drv_motor[ch].speed_01hz_st / CANOPEN_DRV_01HZ_PER_WHEEL_RPM;

	return whl_rpm * MOBILUS_MON_DRV_GEAR_RATIO * Dir_By_Gear_MOBILUS_MON(ch);
}

// 차속 m/s (전진 +) : 통신 정상 바퀴 평균 (제로턴 = 약 0)
static float Vehicle_Spd_Mps_MOBILUS_MON(void)
{
	float sum = 0.0f;
	uint8_t ch, cnt = 0;

	for(ch = 0; ch < PROC_CH_CNT; ch++)
	{
		if(proc_comm.drv_motor[ch].ready_st != true)	{continue;}
		sum += Whl_Spd_Mps_MOBILUS_MON(ch);
		cnt++;
	}
	return (cnt > 0U) ? (sum / (float)cnt) : 0.0f;
}

// 구동 상태 (Drive_State) : 4륜 구동 채널 지령(act_cmd) 중 우선순위 높은 것
//  NOT_READY(통신 · Init 미완료 채널 있음) > EMG > ROLLBACK > PARK(기어 P) > LOCK(위치 고정 · 대기) > BRAKE > NEUTRAL(기어 N) > DRIVE > READY
//  TRQ_LACK 는 판정 근거 없음 (보내지 않음)
static uint8_t Drive_State_MOBILUS_MON(void)
{
	uint8_t ch, act;
	uint8_t is_emg = (proc_comm.emergency_stop_cmd != 0U) ? true : false;
	uint8_t is_rollback = false, is_lock = false, is_brake = false, is_drive = false;

	for(ch = 0; ch < PROC_CH_CNT; ch++)
	{
		pst_proc_drv_motor drv = &proc_comm.drv_motor[ch];

		if(drv->ready_st != true)	{return 0U;}		// NOT_READY
		act = drv->act_cmd;
		if(act == DRV_ACT_EMG)									{is_emg = true;}
		if(drv->rollback_brk_cmd != 0U)							{is_rollback = true;}
		if((act == DRV_ACT_LOCK) || (act == DRV_ACT_LOCK_WAIT))	{is_lock = true;}
		if((act == DRV_ACT_BRAKE) || (act == DRV_ACT_STOP))		{is_brake = true;}
		if(act == DRV_ACT_DRIVE)								{is_drive = true;}
	}

	if(is_emg == true)									{return 7U;}	// EMG
	if(is_rollback == true)								{return 5U;}	// ROLLBACK
	if(proc_comm.vcu_gear_mode == DRV_CH_GEAR_P)		{return 8U;}	// PARK
	if(is_lock == true)									{return 1U;}	// LOCK
	if(is_brake == true)								{return 4U;}	// BRAKE
	if(proc_comm.vcu_gear_mode == DRV_CH_GEAR_N)		{return 6U;}	// NEUTRAL
	if(is_drive == true)								{return 3U;}	// DRIVE
	return 2U;															// READY
}

// 조향 상태 (Steer_State) : N/A(조향 통신 · 각도 무효) > ModeChangeWait(요청 모드 != 적용 모드) > Aligned(4륜 목표 ±MOBILUS_MON_STR_IN_TARGET_DEG) > Moving
static uint8_t Steer_State_MOBILUS_MON(void)
{
	uint8_t ch, req_md = proc_comm.vcu_steer_mode;
	uint8_t is_aligned = true;
	float diff;

	for(ch = 0; ch < PROC_CH_CNT; ch++)
	{
		pst_proc_str_motor str = &proc_comm.str_motor[ch];

		if((str->ready_st != true) || (str->angle_valid_st != true))	{return 15U;}		// Not_Available
		diff = str->angle_deg_st - proc_comm.steer.whl_deg_target[ch];
		if(diff < 0.0f)	{diff = -diff;}
		if(diff > MOBILUS_MON_STR_IN_TARGET_DEG)	{is_aligned = false;}
	}

	// 요청 조향 모드 : 제어 권한별 (EMS 중에는 EMS 가 정한 모드)
	if(proc_comm.emergency_stop_cmd == 0U)
	{
		if(proc_comm.vcu_ctrl_priority == 1U)		{req_md = proc_comm.rmt.steer_md_cmd;}
		else if(proc_comm.vcu_ctrl_priority == 2U)	{req_md = proc_comm.cmd.steer_md_cmd;}
	}
	if(req_md != proc_comm.vcu_steer_mode)	{return 2U;}		// ModeChangeWait (주행 중 모드 변경 대기)

	return (is_aligned == true) ? 0U : 1U;						// Aligned / Moving
}


// Bulk 송신 값 초기화 (BULK_DRV_ST · BULK_STR_ST) : 상태 = Not_Available, 값 = 물리값 0 (기어 = P)
//  Bulk -> Individual 로 바뀔 때 (Individual 중 마지막 Bulk 값이 남아 나가지 않게), 부팅 시
static void Init_Bulk_ST_MOBILUS_MON(void)
{
	pst_VCU_BULK_DRV_ST_0x0CFF3580 drv_st = &MOBILUS_MON_SEND.VCU_BULK_DRV_ST_0x0CFF3580.CMD;
	pst_VCU_BULK_STR_ST_0x0CFF3680 str_st = &MOBILUS_MON_SEND.VCU_BULK_STR_ST_0x0CFF3680.CMD;

	drv_st->Drive_State = 15U;										// Not_Available
	drv_st->DrvMot_Mode = 3U;										// Not_Available
	drv_st->Vehicle_Gear = DRV_CH_GEAR_P;							// 2bit 모두 사용 (N/A 없음)
	drv_st->Throttle_Applied = 0U;
	drv_st->Brake_Applied = 0U;
	drv_st->Vehicle_Speed = Raw_U16_MOBILUS_MON(0.0f, 0.001f, -32.0f);

	str_st->StrCtrl_Mode = 15U;										// Not_Available
	str_st->Steer_State = 15U;										// Not_Available
	str_st->Str_AngVel_En = 3U;										// Not_Available
	str_st->Steering_Applied = Raw_U16_MOBILUS_MON(0.0f, 0.01f, -320.0f);
	str_st->Steer_Deg = Raw_U16_MOBILUS_MON(0.0f, 0.01f, -320.0f);
	str_st->Steer_Max_Deg = Raw_U16_MOBILUS_MON(0.0f, 0.01f, 0.0f);
}

// Individual 송신 값 초기화 : Individual -> Bulk 로 바뀔 때, 부팅 시 (Individual 전용 메시지가 없어 비어 있음, 생기면 여기서 초기화)
static void Init_Individual_ST_MOBILUS_MON(void)
{
}

// 제어 모드 바뀜 : 이전 모드의 송신 값 초기화. 새 모드 값은 각 Notify 에서 그 모드일 때만 채움
static void Check_Ctrl_Mode_MOBILUS_MON(void)
{
	if(proc_comm.vcu_ctrl_mode == _ctrl_mode_prev_MOBILUS_MON)	{return;}

	if(_ctrl_mode_prev_MOBILUS_MON == 0U)	{Init_Bulk_ST_MOBILUS_MON();}			// Bulk -> Individual
	else									{Init_Individual_ST_MOBILUS_MON();}		// Individual -> Bulk
	_ctrl_mode_prev_MOBILUS_MON = proc_comm.vcu_ctrl_mode;
}


// 0x0CFF3080 (20ms)
void Notify_VCU_SYS_ST_0x0CFF3080(void)
{
	pst_VCU_SYS_ST_0x0CFF3080 sys_st = &MOBILUS_MON_SEND.VCU_SYS_ST_0x0CFF3080.CMD;

	sys_st->Alive_Counter++;

	// 제어 권한 · 제어 모드 (sys_control)
	sys_st->ControlUnit = proc_comm.vcu_ctrl_priority;				// 0 None, 1 Remote, 2 CmdCtrl
	sys_st->Remote_Link = MON_BIT2(proc_comm.rmt.ready_st == true);
	sys_st->CmdCtrl_Request = MON_BIT2(proc_comm.cmd.ctrl_req_cmd != 0U);	// 리모컨이 제어 중이면 요청 대기
	sys_st->Control_Mode = proc_comm.vcu_ctrl_mode;					// 0 Bulk, 1 Individual

	// EMS 입력원 (emergency_stop_cmd 비트)
	sys_st->EMS_Vehicle = MON_BIT2((proc_comm.emergency_stop_cmd & 0x01U) != 0U);
	sys_st->EMS_Remote = MON_BIT2((proc_comm.emergency_stop_cmd & 0x02U) != 0U);
	sys_st->EMS_CmdCtrl = MON_BIT2((proc_comm.emergency_stop_cmd & 0x04U) != 0U);

	// VCU 오류 (err_code, 오류 수집 등록 전이면 0)
	sys_st->VCU_Error_Level = proc_comm.total_Err_Level & 0x07U;
	sys_st->VCU_Error_Code = proc_comm.err_code.b16 & 0x1FFFU;

	TXCAN_MOBILUS_MON(MOBILUS_MON_ID_VCU_SYS_ST, FDCAN_DLC_BYTES_8, MOBILUS_MON_SEND.VCU_SYS_ST_0x0CFF3080.b8);
}
// 0x0CFF3580 (20ms)
void Notify_VCU_BULK_DRV_ST_0x0CFF3580(void)
{
	pst_VCU_BULK_DRV_ST_0x0CFF3580 drv_st = &MOBILUS_MON_SEND.VCU_BULK_DRV_ST_0x0CFF3580.CMD;

	if(proc_comm.vcu_ctrl_mode == 0U)
	{
		// Bulk (리모컨 · 명령 제어 Bulk)
		drv_st->Drive_State = Drive_State_MOBILUS_MON();
		drv_st->DrvMot_Mode = (proc_comm.vcu_drive_mode == 1U) ? 1U : 0U;		// 0=Speed, 1=Torque (vcu_drive_mode 와 같은 번호)
		drv_st->Vehicle_Gear = proc_comm.vcu_gear_mode & 0x03U;
		drv_st->Throttle_Applied = Raw_U16_MOBILUS_MON(proc_comm.vcu_acc_pct_cmd, 0.1f, 0.0f);
		drv_st->Brake_Applied = Raw_U16_MOBILUS_MON(proc_comm.vcu_brk_pct_cmd, 0.1f, 0.0f);
		drv_st->Vehicle_Speed = Raw_U16_MOBILUS_MON(Vehicle_Spd_Mps_MOBILUS_MON(), 0.001f, -32.0f);
	}
	else
	{
		// Individual : 개별 제어 처리 후 작성 (구조만). Bulk 값은 모드가 바뀔 때 Init_Bulk_ST_MOBILUS_MON 로 초기화됨
	}

	TXCAN_MOBILUS_MON(MOBILUS_MON_ID_VCU_BULK_DRV_ST, FDCAN_DLC_BYTES_8, MOBILUS_MON_SEND.VCU_BULK_DRV_ST_0x0CFF3580.b8);
}
// 현재 조향 모드 최대각 deg (절대값, Steer_Max_Deg, 오프셋 없음)
//  전륜 · 후륜 · 역위상 30 · 크랩 90 : 조향 입력 100 % 대표각 (Steer_Deg 범위 ±값)
//  제로턴 · 셀프 파킹 : 고정 바퀴 각 (Steer_Deg = 4 바퀴 명령 각 절대값 평균, 정렬되면 이 값)
static float Steer_Max_Deg_MOBILUS_MON(uint8_t steer_mode)
{
	if(steer_mode == STEER_MD_ZERO_TURN)		{return Get_Zero_Turn_Deg_STR_SYNC();}
	if(steer_mode == STEER_MD_SELF_PARKING)	{return Get_Self_Parking_Deg_STR_SYNC();}
	return Get_Max_Deg_STR_SYNC(steer_mode);
}

// Steer_Deg : 전륜 · 후륜 · 역위상 · 크랩 = 대표각 명령 (steer.deg_cmd, 왼쪽 +)
//  제로턴 · 셀프 파킹 = 4 바퀴 명령 각 (steer.whl_deg_cmd) 절대값 합의 평균 (대표각 없음, 0 -> 고정 각으로 올라감)
static float Steer_Deg_MOBILUS_MON(uint8_t steer_mode)
{
	float sum = 0.0f;
	uint8_t ch;

	if((steer_mode != STEER_MD_ZERO_TURN) && (steer_mode != STEER_MD_SELF_PARKING))	{return proc_comm.steer.deg_cmd;}

	for(ch = 0; ch < PROC_CH_CNT; ch++)
	{
		sum += (proc_comm.steer.whl_deg_cmd[ch] >= 0.0f) ? proc_comm.steer.whl_deg_cmd[ch] : -proc_comm.steer.whl_deg_cmd[ch];
	}
	return sum / (float)PROC_CH_CNT;
}

// 0x0CFF3680 (20ms)
void Notify_VCU_BULK_STR_ST_0x0CFF3680(void)
{
	pst_VCU_BULK_STR_ST_0x0CFF3680 str_st = &MOBILUS_MON_SEND.VCU_BULK_STR_ST_0x0CFF3680.CMD;
	uint8_t is_cmd_bulk = (proc_comm.vcu_ctrl_priority == 2U) ? 1U : 0U;

	if(proc_comm.vcu_ctrl_mode == 0U)
	{
		// Bulk (리모컨 · 명령 제어 Bulk) : 조향 부호 왼쪽 + (차량 조향각, MOBILUS_CMD Steering_Cmd 와 같음)
		str_st->StrCtrl_Mode = proc_comm.vcu_steer_mode;
		str_st->Steer_State = Steer_State_MOBILUS_MON();
		str_st->Str_AngVel_En = MON_BIT2((is_cmd_bulk == 1U) && (proc_comm.cmd.str_angvel_en_cmd == 1U));	// 제한 해제는 명령 제어 Bulk 에서만
		str_st->Steering_Applied = Raw_U16_MOBILUS_MON(proc_comm.steer.pct_target, 0.01f, -320.0f);
		str_st->Steer_Deg = Raw_U16_MOBILUS_MON(Steer_Deg_MOBILUS_MON(proc_comm.vcu_steer_mode), 0.01f, -320.0f);
		str_st->Steer_Max_Deg = Raw_U16_MOBILUS_MON(Steer_Max_Deg_MOBILUS_MON(proc_comm.vcu_steer_mode), 0.01f, 0.0f);
	}
	else
	{
		// Individual : 개별 제어 처리 후 작성 (구조만). Bulk 값은 모드가 바뀔 때 Init_Bulk_ST_MOBILUS_MON 로 초기화됨
	}

	TXCAN_MOBILUS_MON(MOBILUS_MON_ID_VCU_BULK_STR_ST, FDCAN_DLC_BYTES_8, MOBILUS_MON_SEND.VCU_BULK_STR_ST_0x0CFF3680.b8);
}
// 0x18FF3180 (100ms)
void Notify_VCU_COMMUNICATION_ST_0x18FF3180(void)
{
	// IMU 사용 안함 : IMU_Comm_St 주석 처리 (Known_IMU 자리 유지), IMU_ST1~3 송신 안함
	// MOBILUS_MON_SEND.VCU_COMMUNICATION_ST_0x18FF3180.CMD.IMU_Comm_St = ...;

	pst_VCU_COMMUNICATION_ST_0x18FF3180 comm_st = &MOBILUS_MON_SEND.VCU_COMMUNICATION_ST_0x18FF3180.CMD;

	// 통신 상태 : 0=OFF(무수신 · Init 미완료), 1=ON
	comm_st->Remote_Comm_St = MON_BIT2(proc_comm.rmt.ready_st == true);
	comm_st->CmdCtrl_Comm_St = MON_BIT2(proc_comm.cmd.ready_st == true);
	comm_st->DrvMot1_Comm_St = MON_BIT2(proc_comm.drv_motor[PROC_CH_FL].ready_st == true);
	comm_st->DrvMot2_Comm_St = MON_BIT2(proc_comm.drv_motor[PROC_CH_FR].ready_st == true);
	comm_st->DrvMot3_Comm_St = MON_BIT2(proc_comm.drv_motor[PROC_CH_RL].ready_st == true);
	comm_st->DrvMot4_Comm_St = MON_BIT2(proc_comm.drv_motor[PROC_CH_RR].ready_st == true);
	comm_st->SteerMot1_Comm_St = MON_BIT2(proc_comm.str_motor[PROC_CH_FL].ready_st == true);
	comm_st->SteerMot2_Comm_St = MON_BIT2(proc_comm.str_motor[PROC_CH_FR].ready_st == true);
	comm_st->SteerMot3_Comm_St = MON_BIT2(proc_comm.str_motor[PROC_CH_RL].ready_st == true);
	comm_st->SteerMot4_Comm_St = MON_BIT2(proc_comm.str_motor[PROC_CH_RR].ready_st == true);

	// 배터리 통신 : 0=OFF(무수신), 1=ON
	MOBILUS_MON_SEND.VCU_COMMUNICATION_ST_0x18FF3180.CMD.Battery_Comm_St = (proc_comm.bat.ready_st == true) ? 1U : 0U;

	TXCAN_MOBILUS_MON(MOBILUS_MON_ID_VCU_COMMUNICATION_ST, FDCAN_DLC_BYTES_8, MOBILUS_MON_SEND.VCU_COMMUNICATION_ST_0x18FF3180.b8);
}
// 0x18FF3A80 (50ms)
void Notify_VCU_DRV_MOT_ST_0x18FF3A80(void)
{
	pst_VCU_DRV_MOT_ST_0x18FF3A80 mot_st = &MOBILUS_MON_SEND.VCU_DRV_MOT_ST_0x18FF3A80.CMD;

	// 구동 토크 : 드라이버 토크 모드 = 전류 제어 (토크 객체 없음) -> 사용자 토크 지령 0.01A (크기, 방향 = 기어)
	mot_st->DrvMot1_Torque_Cmd = Raw_U16_MOBILUS_MON((float)proc_comm.drv_motor[PROC_CH_FL].torque_001a_cmd * 0.01f, 0.01f, -320.0f);
	mot_st->DrvMot2_Torque_Cmd = Raw_U16_MOBILUS_MON((float)proc_comm.drv_motor[PROC_CH_FR].torque_001a_cmd * 0.01f, 0.01f, -320.0f);
	mot_st->DrvMot3_Torque_Cmd = Raw_U16_MOBILUS_MON((float)proc_comm.drv_motor[PROC_CH_RL].torque_001a_cmd * 0.01f, 0.01f, -320.0f);
	mot_st->DrvMot4_Torque_Cmd = Raw_U16_MOBILUS_MON((float)proc_comm.drv_motor[PROC_CH_RR].torque_001a_cmd * 0.01f, 0.01f, -320.0f);

	TXCAN_MOBILUS_MON(MOBILUS_MON_ID_VCU_DRV_MOT_ST, FDCAN_DLC_BYTES_8, MOBILUS_MON_SEND.VCU_DRV_MOT_ST_0x18FF3A80.b8);
}
// 0x18FF3B80 (50ms)
void Notify_VCU_DRV_MOT_ST2_0x18FF3B80(void)
{
	pst_VCU_DRV_MOT_ST2_0x18FF3B80 mot_st2 = &MOBILUS_MON_SEND.VCU_DRV_MOT_ST2_0x18FF3B80.CMD;

	// 모터 RPM (전진 +) : 정류주파수 -> 바퀴 RPM x 감속비 MOBILUS_MON_DRV_GEAR_RATIO
	mot_st2->DrvMot1_RPM = Raw_U16_MOBILUS_MON(Mot_Rpm_MOBILUS_MON(PROC_CH_FL), 1.0f, -32000.0f);
	mot_st2->DrvMot2_RPM = Raw_U16_MOBILUS_MON(Mot_Rpm_MOBILUS_MON(PROC_CH_FR), 1.0f, -32000.0f);
	mot_st2->DrvMot3_RPM = Raw_U16_MOBILUS_MON(Mot_Rpm_MOBILUS_MON(PROC_CH_RL), 1.0f, -32000.0f);
	mot_st2->DrvMot4_RPM = Raw_U16_MOBILUS_MON(Mot_Rpm_MOBILUS_MON(PROC_CH_RR), 1.0f, -32000.0f);

	TXCAN_MOBILUS_MON(MOBILUS_MON_ID_VCU_DRV_MOT_ST2, FDCAN_DLC_BYTES_8, MOBILUS_MON_SEND.VCU_DRV_MOT_ST2_0x18FF3B80.b8);
}
// 0x18FF3C80 (50ms)
void Notify_VCU_DRV_MOT_ST3_0x18FF3C80(void)
{
	pst_VCU_DRV_MOT_ST3_0x18FF3C80 mot_st3 = &MOBILUS_MON_SEND.VCU_DRV_MOT_ST3_0x18FF3C80.CMD;

	// 바퀴 속도 m/s (전진 +)
	mot_st3->DrvMot1_Speed = Raw_U16_MOBILUS_MON(Whl_Spd_Mps_MOBILUS_MON(PROC_CH_FL), 0.001f, -32.0f);
	mot_st3->DrvMot2_Speed = Raw_U16_MOBILUS_MON(Whl_Spd_Mps_MOBILUS_MON(PROC_CH_FR), 0.001f, -32.0f);
	mot_st3->DrvMot3_Speed = Raw_U16_MOBILUS_MON(Whl_Spd_Mps_MOBILUS_MON(PROC_CH_RL), 0.001f, -32.0f);
	mot_st3->DrvMot4_Speed = Raw_U16_MOBILUS_MON(Whl_Spd_Mps_MOBILUS_MON(PROC_CH_RR), 0.001f, -32.0f);

	TXCAN_MOBILUS_MON(MOBILUS_MON_ID_VCU_DRV_MOT_ST3, FDCAN_DLC_BYTES_8, MOBILUS_MON_SEND.VCU_DRV_MOT_ST3_0x18FF3C80.b8);
}
// 0x18FF3D80 (50ms)
void Notify_VCU_DRV_MOT_ST4_0x18FF3D80(void)
{
	pst_VCU_DRV_MOT_ST4_0x18FF3D80 mot_st4 = &MOBILUS_MON_SEND.VCU_DRV_MOT_ST4_0x18FF3D80.CMD;

	// 구동 전류 : 상전류 0x2100 피드백 (부호 없음) = 실제 토크 크기
	mot_st4->DrvMot1_Curr = Raw_U16_MOBILUS_MON(proc_comm.drv_motor[PROC_CH_FL].phase_curr_a_st, 0.01f, -320.0f);
	mot_st4->DrvMot2_Curr = Raw_U16_MOBILUS_MON(proc_comm.drv_motor[PROC_CH_FR].phase_curr_a_st, 0.01f, -320.0f);
	mot_st4->DrvMot3_Curr = Raw_U16_MOBILUS_MON(proc_comm.drv_motor[PROC_CH_RL].phase_curr_a_st, 0.01f, -320.0f);
	mot_st4->DrvMot4_Curr = Raw_U16_MOBILUS_MON(proc_comm.drv_motor[PROC_CH_RR].phase_curr_a_st, 0.01f, -320.0f);

	TXCAN_MOBILUS_MON(MOBILUS_MON_ID_VCU_DRV_MOT_ST4, FDCAN_DLC_BYTES_8, MOBILUS_MON_SEND.VCU_DRV_MOT_ST4_0x18FF3D80.b8);
}
// 0x18FF4080 (50ms)
void Notify_VCU_STEER_MOT_ST_0x18FF4080(void)
{
	pst_VCU_STEER_MOT_ST_0x18FF4080 mot_st = &MOBILUS_MON_SEND.VCU_STEER_MOT_ST_0x18FF4080.CMD;

	// 바퀴 각 피드백 deg (왼쪽 +)
	mot_st->StrMot1_Deg = Raw_U16_MOBILUS_MON(proc_comm.str_motor[PROC_CH_FL].angle_deg_st, 0.01f, -320.0f);
	mot_st->StrMot2_Deg = Raw_U16_MOBILUS_MON(proc_comm.str_motor[PROC_CH_FR].angle_deg_st, 0.01f, -320.0f);
	mot_st->StrMot3_Deg = Raw_U16_MOBILUS_MON(proc_comm.str_motor[PROC_CH_RL].angle_deg_st, 0.01f, -320.0f);
	mot_st->StrMot4_Deg = Raw_U16_MOBILUS_MON(proc_comm.str_motor[PROC_CH_RR].angle_deg_st, 0.01f, -320.0f);

	TXCAN_MOBILUS_MON(MOBILUS_MON_ID_VCU_STEER_MOT_ST, FDCAN_DLC_BYTES_8, MOBILUS_MON_SEND.VCU_STEER_MOT_ST_0x18FF4080.b8);
}
// 0x18FF4580 (100ms)
void Notify_VCU_BAT_ST_0x18FF4580(void)
{
	pst_VCU_BAT_ST_0x18FF4580 bat_st = &MOBILUS_MON_SEND.VCU_BAT_ST_0x18FF4580.CMD;

	// 배터리 BMS SPP121 (proc_comm.bat, 무수신 시 0) : 리모컨 텔레메트리도 이 값을 복사
	bat_st->HV_BAT_SOC = Raw_U16_MOBILUS_MON(proc_comm.bat.soc_pct_st, 0.1f, 0.0f);
	bat_st->HV_BAT_VOL = Raw_U16_MOBILUS_MON(proc_comm.bat.voltage_v_st, 0.01f, 0.0f);
	bat_st->HV_BAT_CURR = Raw_U16_MOBILUS_MON(proc_comm.bat.current_a_st, 0.1f, -3200.0f);

	TXCAN_MOBILUS_MON(MOBILUS_MON_ID_VCU_BAT_ST, FDCAN_DLC_BYTES_8, MOBILUS_MON_SEND.VCU_BAT_ST_0x18FF4580.b8);
}



// 20ms 그룹 : SYS_ST / BULK_DRV_ST / BULK_STR_ST (스텝당 1개)
static void Notify_Step_20_MOBILUS_MON(void)
{
	pst_timer timer = &_timer_notify_MOBILUS_MON_20;

	switch(_STEP_NOTIFY_MOBILUS_MON_20)
	{
		case STEP0:		// 시작 지연
			{
				Set_Wait_Time_Notify_MOBILUS_MON(timer, MOBILUS_MON_20_START_MS);
				_STEP_NOTIFY_MOBILUS_MON_20++;
			}
			break;
		case STEP1:		// 0ms
			{
				if(TIMER_END != Check_Wait_Time_Notify_MOBILUS_MON(timer))	{	break;	}

				Notify_VCU_SYS_ST_0x0CFF3080();

				Next_Wait_Time_Notify_MOBILUS_MON(timer, 2);
				_STEP_NOTIFY_MOBILUS_MON_20++;
			}
			break;
		case STEP2:		// 2ms
			{
				if(TIMER_END != Check_Wait_Time_Notify_MOBILUS_MON(timer))	{	break;	}

				Notify_VCU_BULK_DRV_ST_0x0CFF3580();

				Next_Wait_Time_Notify_MOBILUS_MON(timer, 2);
				_STEP_NOTIFY_MOBILUS_MON_20++;
			}
			break;
		case STEP3:		// 4ms
			{
				if(TIMER_END != Check_Wait_Time_Notify_MOBILUS_MON(timer))	{	break;	}

				Notify_VCU_BULK_STR_ST_0x0CFF3680();

				Next_Wait_Time_Notify_MOBILUS_MON(timer, 16);		// 2 + 2 + 16 = 20ms
				_STEP_NOTIFY_MOBILUS_MON_20 = STEP1;
			}
			break;
		default:
			{
				_STEP_NOTIFY_MOBILUS_MON_20 = STEP0;
			}
			break;
	}
}

// 50/100ms 그룹 : DRV_MOT_ST ~ ST4 / STEER_MOT_ST (50ms), COMMUNICATION_ST / BAT_ST (100ms) (스텝당 1개)
static void Notify_Step_50_MOBILUS_MON(void)
{
	pst_timer timer = &_timer_notify_MOBILUS_MON_50;

	switch(_STEP_NOTIFY_MOBILUS_MON_50)
	{
		case STEP0:		// 시작 지연 (20ms 그룹과 1ms 차이)
			{
				Set_Wait_Time_Notify_MOBILUS_MON(timer, MOBILUS_MON_50_START_MS);
				_STEP_NOTIFY_MOBILUS_MON_50++;
			}
			break;
		case STEP1:		// 0ms
			{
				if(TIMER_END != Check_Wait_Time_Notify_MOBILUS_MON(timer))	{	break;	}

				Notify_VCU_DRV_MOT_ST_0x18FF3A80();

				Next_Wait_Time_Notify_MOBILUS_MON(timer, 2);
				_STEP_NOTIFY_MOBILUS_MON_50++;
			}
			break;
		case STEP2:		// 2ms
			{
				if(TIMER_END != Check_Wait_Time_Notify_MOBILUS_MON(timer))	{	break;	}

				Notify_VCU_DRV_MOT_ST2_0x18FF3B80();

				Next_Wait_Time_Notify_MOBILUS_MON(timer, 2);
				_STEP_NOTIFY_MOBILUS_MON_50++;
			}
			break;
		case STEP3:		// 4ms
			{
				if(TIMER_END != Check_Wait_Time_Notify_MOBILUS_MON(timer))	{	break;	}

				Notify_VCU_DRV_MOT_ST3_0x18FF3C80();

				Next_Wait_Time_Notify_MOBILUS_MON(timer, 2);
				_STEP_NOTIFY_MOBILUS_MON_50++;
			}
			break;
		case STEP4:		// 6ms
			{
				if(TIMER_END != Check_Wait_Time_Notify_MOBILUS_MON(timer))	{	break;	}

				Notify_VCU_DRV_MOT_ST4_0x18FF3D80();

				Next_Wait_Time_Notify_MOBILUS_MON(timer, 2);
				_STEP_NOTIFY_MOBILUS_MON_50++;
			}
			break;
		case STEP5:		// 8ms
			{
				if(TIMER_END != Check_Wait_Time_Notify_MOBILUS_MON(timer))	{	break;	}

				Notify_VCU_STEER_MOT_ST_0x18FF4080();

				Next_Wait_Time_Notify_MOBILUS_MON(timer, 2);
				_STEP_NOTIFY_MOBILUS_MON_50++;
			}
			break;
		case STEP6:		// 10ms
			{
				if(TIMER_END != Check_Wait_Time_Notify_MOBILUS_MON(timer))	{	break;	}

				Notify_VCU_COMMUNICATION_ST_0x18FF3180();

				Next_Wait_Time_Notify_MOBILUS_MON(timer, 2);
				_STEP_NOTIFY_MOBILUS_MON_50++;
			}
			break;
		case STEP7:		// 12ms
			{
				if(TIMER_END != Check_Wait_Time_Notify_MOBILUS_MON(timer))	{	break;	}

				Notify_VCU_BAT_ST_0x18FF4580();

				Next_Wait_Time_Notify_MOBILUS_MON(timer, 38);		// 2 x 6 + 38 = 50ms
				_STEP_NOTIFY_MOBILUS_MON_50++;
			}
			break;
		case STEP8:		// 50ms
			{
				if(TIMER_END != Check_Wait_Time_Notify_MOBILUS_MON(timer))	{	break;	}

				Notify_VCU_DRV_MOT_ST_0x18FF3A80();

				Next_Wait_Time_Notify_MOBILUS_MON(timer, 2);
				_STEP_NOTIFY_MOBILUS_MON_50++;
			}
			break;
		case STEP9:		// 52ms
			{
				if(TIMER_END != Check_Wait_Time_Notify_MOBILUS_MON(timer))	{	break;	}

				Notify_VCU_DRV_MOT_ST2_0x18FF3B80();

				Next_Wait_Time_Notify_MOBILUS_MON(timer, 2);
				_STEP_NOTIFY_MOBILUS_MON_50++;
			}
			break;
		case STEP10:	// 54ms
			{
				if(TIMER_END != Check_Wait_Time_Notify_MOBILUS_MON(timer))	{	break;	}

				Notify_VCU_DRV_MOT_ST3_0x18FF3C80();

				Next_Wait_Time_Notify_MOBILUS_MON(timer, 2);
				_STEP_NOTIFY_MOBILUS_MON_50++;
			}
			break;
		case STEP11:	// 56ms
			{
				if(TIMER_END != Check_Wait_Time_Notify_MOBILUS_MON(timer))	{	break;	}

				Notify_VCU_DRV_MOT_ST4_0x18FF3D80();

				Next_Wait_Time_Notify_MOBILUS_MON(timer, 2);
				_STEP_NOTIFY_MOBILUS_MON_50++;
			}
			break;
		case STEP12:	// 58ms
			{
				if(TIMER_END != Check_Wait_Time_Notify_MOBILUS_MON(timer))	{	break;	}

				Notify_VCU_STEER_MOT_ST_0x18FF4080();

				Next_Wait_Time_Notify_MOBILUS_MON(timer, 42);		// 2 x 4 + 42 = 50ms, 100ms 에서 STEP1 부터 다시
				_STEP_NOTIFY_MOBILUS_MON_50 = STEP1;
			}
			break;
		default:
			{
				_STEP_NOTIFY_MOBILUS_MON_50 = STEP0;
			}
			break;
	}
}


uint8_t Notify_Data_MOBILUS_MON(void)
{
	uint8_t comm_result = true;

	Check_Ctrl_Mode_MOBILUS_MON();

	_tick_now_MOBILUS_MON = HAL_GetTick();
	if(_is_resync_MOBILUS_MON == true)
	{
		_is_resync_MOBILUS_MON = false;
		_STEP_NOTIFY_MOBILUS_MON_20 = STEP0;
		_STEP_NOTIFY_MOBILUS_MON_50 = STEP0;
	}

	Notify_Step_20_MOBILUS_MON();		// 짝수 ms 송신
	Notify_Step_50_MOBILUS_MON();		// 홀수 ms 송신

	return comm_result;
}
