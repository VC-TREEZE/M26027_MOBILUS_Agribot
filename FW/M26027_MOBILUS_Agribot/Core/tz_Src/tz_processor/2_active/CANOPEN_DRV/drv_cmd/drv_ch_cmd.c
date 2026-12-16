#include "../CANOPEN_DRV_common.h"

/*
 * 채널 데이터 : proc_comm.drv_motor[ch] (st_proc_drv_motor) 를 포인터로 넘겨 처리한다.
 * 변수 이름 규칙 : XXX_cmd 송신 / XXX_st 수신 / XXX_prev 이전 값 / XXX_tick 1ms 시각
 * 부호 : 속도/위치/역토크는 "기어 진행 방향 = +" (파싱에서 연산), 송신 시 기어 부호를 곱해 채널 API(차량 전진 = +)로 넘긴다.
 */


// 수신 값(ready_st / speed_01hz_st 등)은 파싱(PAR_CANOPEN_DRV_PROC.c)에서 가공한 proc_comm.drv_motor[] 를 사용한다.
typedef struct
{
	uint8_t (*Velocity)(int16_t);
	uint8_t (*Torque)(int16_t);
	uint8_t (*Position_Lock)(int32_t, uint16_t);
	uint8_t (*Stop)(uint8_t);
	uint8_t (*Emg_Stop)(void);
	void (*Set_Limit)(float, float, float);
	const st_CANOPEN_DRV_PROC *proc;
}st_DRV_CH_CMD_FUNC;

static const st_DRV_CH_CMD_FUNC DRV_CH_CMD_FUNC[DRV_CH_CNT] =
{
	{Ctrl_Velocity_Mode_CANOPEN_DRV_FL, Ctrl_Torque_Mode_CANOPEN_DRV_FL, Ctrl_Position_Lock_CANOPEN_DRV_FL, Ctrl_Stop_CANOPEN_DRV_FL, Ctrl_Emg_Stop_CANOPEN_DRV_FL, Ctrl_Set_Limit_CANOPEN_DRV_FL, &CANOPEN_DRV_FL_PROC_DATA},
	{Ctrl_Velocity_Mode_CANOPEN_DRV_FR, Ctrl_Torque_Mode_CANOPEN_DRV_FR, Ctrl_Position_Lock_CANOPEN_DRV_FR, Ctrl_Stop_CANOPEN_DRV_FR, Ctrl_Emg_Stop_CANOPEN_DRV_FR, Ctrl_Set_Limit_CANOPEN_DRV_FR, &CANOPEN_DRV_FR_PROC_DATA},
	{Ctrl_Velocity_Mode_CANOPEN_DRV_RL, Ctrl_Torque_Mode_CANOPEN_DRV_RL, Ctrl_Position_Lock_CANOPEN_DRV_RL, Ctrl_Stop_CANOPEN_DRV_RL, Ctrl_Emg_Stop_CANOPEN_DRV_RL, Ctrl_Set_Limit_CANOPEN_DRV_RL, &CANOPEN_DRV_RL_PROC_DATA},
	{Ctrl_Velocity_Mode_CANOPEN_DRV_RR, Ctrl_Torque_Mode_CANOPEN_DRV_RR, Ctrl_Position_Lock_CANOPEN_DRV_RR, Ctrl_Stop_CANOPEN_DRV_RR, Ctrl_Emg_Stop_CANOPEN_DRV_RR, Ctrl_Set_Limit_CANOPEN_DRV_RR, &CANOPEN_DRV_RR_PROC_DATA},
};


st_timer _timer_active_Ch_Cmd_CANOPEN_DRV;
void Set_Wait_Time_Active_Ch_Cmd_CANOPEN_DRV(uint32_t delay)
{
	_timer_active_Ch_Cmd_CANOPEN_DRV.delay_ms = delay;
	_timer_active_Ch_Cmd_CANOPEN_DRV.start_tick = HAL_GetTick();
}
uint8_t Check_Wait_Time_Active_Ch_Cmd_CANOPEN_DRV(void)
{
	uint32_t get_tick = HAL_GetTick();
	uint32_t diff_time = CAL_DIFF_TIMER_TICK(_timer_active_Ch_Cmd_CANOPEN_DRV.start_tick, get_tick);

	if(diff_time < _timer_active_Ch_Cmd_CANOPEN_DRV.delay_ms)
	{
		return TIMER_WAIT;
	}
	return TIMER_END;
}
uint8_t _STEP_Active_Ch_Cmd_CANOPEN_DRV = 0;

static uint8_t _stop_cmd_prev_CANOPEN_DRV[DRV_CH_CNT];			// 정상정지 송신 완료
static uint8_t _emg_cmd_prev_CANOPEN_DRV[DRV_CH_CNT];			// 긴급정지 송신 완료
static uint8_t _release_fail_prev_CANOPEN_DRV[DRV_CH_CNT];		// 고정 해제 모드 전환 실패 (가속 0 이 될 때까지 재시도 안 함)
static uint8_t _acc_on_prev_CANOPEN_DRV[DRV_CH_CNT];			// 가속 신호 > 0 이어지는 중
static uint8_t _tq_lim_on_prev_CANOPEN_DRV[DRV_CH_CNT];			// 토크 모드 최대 속도 제한 켜짐 (Torque_Drive_CANOPEN_DRV)
static float _tq_lim_i_001a_CANOPEN_DRV[DRV_CH_CNT];			// 최대 속도 제한 유지 토크 (적분) 0.01A (바닥 토크 ~ 가속 지령)
static uint32_t _tq_lim_tick_CANOPEN_DRV[DRV_CH_CNT];			// 최대 속도 제한 마지막 계산 시각 (적분 시간)
static float _tq_lim_hold_001a_CANOPEN_DRV[DRV_CH_CNT];			// 최대 속도에서 속도가 유지된 토크 (기억, 0 = 모름) 0.01A
static float _tq_lim_hold_mps_CANOPEN_DRV[DRV_CH_CNT];			// 유지 토크를 기억할 때의 최대 속도 (바뀌면 유지 토크 지움)
static float _tq_acc_v_CANOPEN_DRV[DRV_CH_CNT][DRV_TQ_LIM_ACC_CNT];		// 가속도 계산용 지난 속도 m/s (주기마다 1개)
static uint32_t _tq_acc_tick_CANOPEN_DRV[DRV_CH_CNT][DRV_TQ_LIM_ACC_CNT];	// 그 속도의 시각
static uint8_t _tq_acc_idx_CANOPEN_DRV[DRV_CH_CNT];			// 다음에 쓸 칸
static uint8_t _tq_acc_cnt_CANOPEN_DRV[DRV_CH_CNT];			// 쌓인 개수 (다 차기 전에는 가속도 0)
static uint8_t _coast_fail_prev_CANOPEN_DRV[DRV_CH_CNT];		// 관성 자유 정지(0x12) 전환 실패 -> 토크 0 으로 관성
static uint8_t _coast_free_prev_CANOPEN_DRV[DRV_CH_CNT];		// D/R 관성 중 저속 자유 정지 (DRV_COAST_FREE / RESUME_SPD_MPS)
static uint8_t _brk_boost_st_CANOPEN_DRV[DRV_CH_CNT];			// 제동 시작 보강 DRV_BRK_BOOST_* (0 대기 / 1 보강 중 / 2 끝)
static uint32_t _brk_boost_tick_CANOPEN_DRV[DRV_CH_CNT];		// 제동 시작 보강 시작 시각 (속도 모드 확인 시점)
static uint32_t _acc_on_tick_CANOPEN_DRV[DRV_CH_CNT];			// 가속 신호 > 0 시작 시각 (고정 해제 유지 시간 계수)


/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// 브레이크 : 현재 속도가 0이 될 때까지의 역토크 계산
//  입력 brake_pct             : 브레이크 0 ~ 100 % (> 0 일 때 호출, 밀림 자동 제동 포함)
//       drv->speed_01hz_st    : 현재 속도 0.1Hz (기어 진행 방향 = +)
//  출력 drv->brake_torque_001a_cmd : 송신할 역토크 0.01A (기어 진행 방향 = +, 항상 속도 반대 방향)
//  반환 DRV_BRK_RUN   : 제동 중
//       DRV_BRK_STOP  : 저속 |속도| <= DRV_BRK_LOCK_SPD_MPS -> 위치 고정으로 넘김
//       DRV_BRK_CROSS : 속도 부호가 제동 시작 방향(brake_dir_st_prev)과 반대 (역토크로 0을 지나침) -> 역토크 0, 위치 고정으로 넘김
//  ※ 홀 속도는 정지 근처에서 늦고 튄다 (마지막 홀 신호 기준, 261215 실측). 실제 정지는 Brake_Stall_CANOPEN_DRV (홀 위치)로 같이 판단
//
//  역토크 = 상한 DRV_BRK_MAX_001A x 브레이크% x 감쇠
//   감쇠 : |속도| < DRV_BRK_FADE_SPD_MPS 구간에서 속도에 비례해 줄임 (최소 DRV_BRK_FADE_MIN)
//          -> 정지 직전 역토크가 반대 방향 구동으로 넘어가는 것 방지
//   밀림 : 기어 반대 방향(-)으로 움직이면 감쇠 없이 적용

uint8_t Drv_Brake_Calc(pst_proc_drv_motor drv, float brake_pct)
{
	int32_t speed_st = drv->speed_01hz_st;
	int32_t abs_speed_st = (speed_st < 0) ? -speed_st : speed_st;
	int8_t dir_st = (speed_st > 0) ? 1 : ((speed_st < 0) ? -1 : 0);
	int32_t stop_01hz = Drv_Mps_To_01Hz(DRV_BRK_LOCK_SPD_MPS);		// 사용자 입력 m/s -> 0.1Hz
	int32_t fade_01hz = Drv_Mps_To_01Hz(DRV_BRK_FADE_SPD_MPS);
	float fade;
	float torque;

	if(brake_pct > 100.0f)	{brake_pct = 100.0f;}

	// 저속 : 위치 고정으로 넘김
	if(abs_speed_st <= stop_01hz)	{return DRV_BRK_STOP;}

	// 제동 시작 방향 기록, 방향이 바뀌면 (0 통과) 즉시 역토크 중단 -> 기어 반대 방향 구동 금지
	if(drv->brake_dir_st_prev == 0)				{drv->brake_dir_st_prev = dir_st;}
	else if(dir_st != drv->brake_dir_st_prev)
	{
		drv->brake_torque_001a_cmd = 0;
		return DRV_BRK_CROSS;
	}

	fade = (fade_01hz > 0) ? ((float)abs_speed_st / (float)fade_01hz) : 1.0f;
	if(fade > 1.0f)					{fade = 1.0f;}
	if(fade < DRV_BRK_FADE_MIN)		{fade = DRV_BRK_FADE_MIN;}

	if(speed_st < 0)	{fade = 1.0f;}		// 기어 반대 방향 밀림

	torque = (float)DRV_BRK_MAX_001A * (brake_pct / 100.0f) * fade;
	drv->brake_torque_001a_cmd = (speed_st > 0) ? (int16_t)(-torque) : (int16_t)torque;
	return DRV_BRK_RUN;
}


/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// 채널 명령 처리

void Initialize_Ch_Cmd_CANOPEN_DRV(void)
{
	uint8_t w;

	for(w = 0; w < DRV_CH_CNT; w++)
	{
		memset(&proc_comm.drv_motor[w], 0, sizeof(st_proc_drv_motor));
		proc_comm.drv_motor[w].gear_cmd = DRV_CH_GEAR_P;
		proc_comm.drv_motor[w].gear_cmd_prev = DRV_CH_GEAR_P;
		proc_comm.drv_motor[w].mode_cmd = DRV_CH_MODE_SPEED;
		proc_comm.drv_motor[w].act_cmd = DRV_ACT_NONE;
		proc_comm.drv_motor[w].cmd_tick = HAL_GetTick();
		_stop_cmd_prev_CANOPEN_DRV[w] = false;
		_emg_cmd_prev_CANOPEN_DRV[w] = false;
		_release_fail_prev_CANOPEN_DRV[w] = false;
	}
	_STEP_Active_Ch_Cmd_CANOPEN_DRV = STEP0;
	Set_Wait_Time_Active_Ch_Cmd_CANOPEN_DRV(DRV_CH_CMD_PERIOD_MS);
}

static int16_t Cmd_Clamp_CANOPEN_DRV(int32_t value)
{
	if(value > INT16_MAX)	{return INT16_MAX;}
	if(value < 0)			{return 0;}
	return (int16_t)value;
}

static int16_t Gear_Dir_CANOPEN_DRV(uint8_t gear)
{
	return (gear == DRV_CH_GEAR_R) ? -1 : 1;		// R = -1, D / N / P = +1 (N 은 D 와 같음)
}

// 토크 모드 최대 속도 제한 초기화 : 제한 끔 + 적분 0 + 가속도 계산 다시 시작 (기억한 유지 토크는 그대로)
//  부르는 곳 : 준비 안 됨 / 기어 변경 / 이번 주기가 토크 주행(DRIVE, MODE_CHG) 아님 / 가속 지령 0. 이 곳 말고는 초기화하지 않는다.
static void Torque_Limit_Reset_CANOPEN_DRV(uint8_t w)
{
	_tq_lim_on_prev_CANOPEN_DRV[w] = false;
	_tq_lim_i_001a_CANOPEN_DRV[w] = 0.0f;
	_tq_lim_tick_CANOPEN_DRV[w] = HAL_GetTick();
	_tq_acc_idx_CANOPEN_DRV[w] = 0;
	_tq_acc_cnt_CANOPEN_DRV[w] = 0;
}

// 유지 토크 지움 : 준비 안 됨 / 기어 변경 / 최대 속도 변경 (관성 · 제동 · 정지로는 지우지 않음 -> 다시 가속하면 기억한 값부터)
static void Torque_Hold_Reset_CANOPEN_DRV(uint8_t w)
{
	_tq_lim_hold_001a_CANOPEN_DRV[w] = 0.0f;
	_tq_lim_hold_mps_CANOPEN_DRV[w] = 0.0f;
}

// 가속도 m/s^2 (기어 진행 방향 = +) : 지난 DRV_TQ_LIM_ACC_CNT 주기 처음과 지금 속도 차 / 실제 지난 시간
//  주기마다 1번만 부른다. 초기화 뒤 칸이 다 차기 전, 피드백 끊김 중에는 0 (예측 안 함)
static float Torque_Acc_CANOPEN_DRV(uint8_t w, pst_proc_drv_motor drv, float v, uint32_t now)
{
	uint8_t i = _tq_acc_idx_CANOPEN_DRV[w];				// 가장 오래된 칸 (다 찼을 때)
	float acc = 0.0f;
	uint32_t dt_ms;

	if(drv->fb_lost_st == true)	{_tq_acc_idx_CANOPEN_DRV[w] = 0; _tq_acc_cnt_CANOPEN_DRV[w] = 0; return 0.0f;}

	if(_tq_acc_cnt_CANOPEN_DRV[w] >= DRV_TQ_LIM_ACC_CNT)
	{
		dt_ms = CAL_DIFF_TIMER_TICK(_tq_acc_tick_CANOPEN_DRV[w][i], now);
		if(dt_ms > 0U)	{acc = (v - _tq_acc_v_CANOPEN_DRV[w][i]) * 1000.0f / (float)dt_ms;}
	}
	else
	{
		_tq_acc_cnt_CANOPEN_DRV[w]++;
	}
	_tq_acc_v_CANOPEN_DRV[w][i] = v;
	_tq_acc_tick_CANOPEN_DRV[w][i] = now;
	_tq_acc_idx_CANOPEN_DRV[w] = (uint8_t)((i + 1U) % DRV_TQ_LIM_ACC_CNT);
	return acc;
}

// 토크 모드 주행 출력 (크기, 0.01A) : 가속 지령을 바로 출력 + 최대 속도 근처에서만 줄임 (261215)
//  261215 실기 : 비율 줄이기, 속도 제한 PI(Kp 5A/(m/s)) 모두 가벼운 바퀴에서 0.25~0.4초 주기로 출력 0 <-> 수 A 를 반복 (저속 튕김).
//  -> 사용자 방식 : 처음 목표 토크 -> 최대 속도 도달 시 0 이 아닌 바닥 토크로 내림 -> 속도가 낮아지면 서서히 올림.
//     속도가 유지된 토크를 기억해 다음부터는 그 값으로 내림. 무부하 바퀴 모델(이번 로그로 맞춤) / 실차 추정 모델 시뮬레이션으로 값 결정.
//
//  예측 속도 = 속도 + 가속도 x DRV_TQ_LIM_LEAD_S (홀 속도 지연 보상),  예측 오차 = 최대 속도 - 예측 속도
//   켜기 : 꺼진 상태에서 예측 오차 <= 0 (최대 속도에 닿을 것). 켜는 주기에 유지 토크 = 기억값(있으면) 아니면 바닥 토크, 시각 기록, 적분 안 함.
//   유지 토크 : 켜진 다음 주기부터 DRV_TQ_LIM_KI x 예측 오차 x 실제 지난 시간 (DRV_TQ_LIM_DT_MAX_MS 로 제한) 을 더함, 바닥 토크 ~ 가속 지령.
//   순간 부하 : 속도 < 최대 - DRV_TQ_LIM_OFF_MPS 인데 유지 토크 >= 기억값 x DRV_TQ_LIM_FAST_HOLD_PCT % 면 (줄여서 느려진 게 아님)
//               DRV_TQ_LIM_FAST_001A_S 로 빠르게 올림 (바로 목표 토크로 올리면 무부하에서 다시 튕김 - 시뮬레이션 확인)
//   출력 = 유지 토크 + DRV_TQ_LIM_KP x 예측 오차, 바닥 토크 ~ 가속 지령 (가속 지령이 바닥보다 작으면 가속 지령)
//   기억 : |최대 속도 - 속도| < DRV_TQ_LIM_HOLD_BAND_MPS 이면 유지 토크를 DRV_TQ_LIM_HOLD_TC_MS 필터로 기억 (최대 속도가 바뀌면 지움).
//   끄기 : 출력 >= 가속 지령 이고 속도 < 최대 - DRV_TQ_LIM_OFF_MPS -> 제한 끔 (가속 지령 그대로, 기억값은 유지).
//   피드백 끊김 중에는 적분 / 기억 / 빠른 올림 멈춤 (속도가 묵은 값), 시각만 갱신.
//  기어 반대 방향(-) 속도는 오차가 커져 줄지 않음. 드라이버 과속 보호(Torque_Overspeed_Guard) 는 그대로 둔다.
static int16_t Torque_Drive_CANOPEN_DRV(uint8_t w, pst_proc_drv_motor drv, int16_t drive_cmd)
{
	float max_mps = (drv->max_speed_mps_cmd > 0.0f) ? drv->max_speed_mps_cmd : CANOPEN_DRV_DEF_MAX_SPEED_MPS;
	float v = Drv_01Hz_To_Mps(drv->speed_01hz_st);		// 기어 진행 방향 = +
	uint32_t now = HAL_GetTick();
	float acc = Torque_Acc_CANOPEN_DRV(w, drv, v, now);	// 주기마다 1번 (제한 꺼져 있어도 쌓음)
	float err = max_mps - v;
	float err_p = max_mps - (v + acc * DRV_TQ_LIM_LEAD_S);
	float cmd = (float)drive_cmd;
	float floor_tq = (cmd < DRV_TQ_LIM_FLOOR_001A) ? cmd : DRV_TQ_LIM_FLOOR_001A;
	float hold = _tq_lim_hold_001a_CANOPEN_DRV[w];
	float *i_tq = &_tq_lim_i_001a_CANOPEN_DRV[w];
	float out;
	uint32_t dt_ms;
	uint8_t fb_ok = (drv->fb_lost_st != true) ? true : false;

	if(drive_cmd <= 0)	{Torque_Limit_Reset_CANOPEN_DRV(w); return 0;}

	if(_tq_lim_hold_mps_CANOPEN_DRV[w] != max_mps)		// 최대 속도가 바뀜 -> 기억값은 다른 속도의 값
	{
		Torque_Hold_Reset_CANOPEN_DRV(w);
		_tq_lim_hold_mps_CANOPEN_DRV[w] = max_mps;
		hold = 0.0f;
	}

	if(_tq_lim_on_prev_CANOPEN_DRV[w] != true)
	{
		if((err_p > 0.0f) || (fb_ok != true))	{return drive_cmd;}		// 제한 꺼짐 : 가속 지령 그대로
		_tq_lim_on_prev_CANOPEN_DRV[w] = true;					// 켜기 : 기억값 또는 바닥 토크, 이번 주기는 적분 안 함
		*i_tq = (hold > DRV_TQ_LIM_FLOOR_001A) ? hold : floor_tq;
		_tq_lim_tick_CANOPEN_DRV[w] = now;
	}
	else
	{
		dt_ms = CAL_DIFF_TIMER_TICK(_tq_lim_tick_CANOPEN_DRV[w], now);
		_tq_lim_tick_CANOPEN_DRV[w] = now;
		if(dt_ms > DRV_TQ_LIM_DT_MAX_MS)	{dt_ms = DRV_TQ_LIM_DT_MAX_MS;}
		if(fb_ok == true)
		{
			*i_tq += DRV_TQ_LIM_KI * err_p * (float)dt_ms * 0.001f;
			if((err > DRV_TQ_LIM_OFF_MPS) && (hold > DRV_TQ_LIM_FLOOR_001A) &&
			   (*i_tq >= hold * (DRV_TQ_LIM_FAST_HOLD_PCT * 0.01f)))
			{
				*i_tq += DRV_TQ_LIM_FAST_001A_S * (float)dt_ms * 0.001f;		// 순간 부하 : 빠르게 올림
			}
		}
	}
	if(*i_tq > cmd)			{*i_tq = cmd;}
	if(*i_tq < floor_tq)	{*i_tq = floor_tq;}

	out = *i_tq + (DRV_TQ_LIM_KP * err_p);
	if(out > cmd)		{out = cmd;}
	if(out < floor_tq)	{out = floor_tq;}

	if((fb_ok == true) && (err < DRV_TQ_LIM_HOLD_BAND_MPS) && (err > -DRV_TQ_LIM_HOLD_BAND_MPS))
	{
		hold +=(*i_tq - hold) * ((float)DRV_CH_CMD_PERIOD_MS / (float)DRV_TQ_LIM_HOLD_TC_MS);
		_tq_lim_hold_001a_CANOPEN_DRV[w] = hold;
	}

	if((out >= cmd) && (err > DRV_TQ_LIM_OFF_MPS))
	{
		_tq_lim_on_prev_CANOPEN_DRV[w] = false;					// 끄기 : 제한 풀림 + 충분히 느림 (다음에 켤 때 다시 시작값)
		_tq_lim_i_001a_CANOPEN_DRV[w] = 0.0f;
		return drive_cmd;
	}
	return (int16_t)out;
}

// 속도 모드 전환 첫 지령 (현재 실제 속도, 차량 방향 부호) 범위 제한
static int16_t Seed_Clamp_CANOPEN_DRV(int32_t value)
{
	if(value > INT16_MAX)	{return INT16_MAX;}
	if(value < -INT16_MAX)	{return -INT16_MAX;}
	return (int16_t)value;
}

// 채널 모드 전환 확인 : 요청 모드 = 실행 모드 (TPDO3 모드 에코 확인 완료)
static uint8_t Mode_Ready_CANOPEN_DRV(const st_CANOPEN_DRV_PROC *proc, uint8_t mode)
{
	return ((proc->mot_mode_comm == mode) && (proc->mot_mode_run == mode)) ? true : false;
}

// 제동 중 위치 정지 감시 시작 : 기준 시각 / 홀 위치 기록 (lock_wait_* 필드 사용)
static void Brake_Stall_Start_CANOPEN_DRV(pst_proc_drv_motor drv)
{
	drv->lock_wait_tick = HAL_GetTick();
	drv->lock_wait_position_st_prev = drv->position_raw_st;
}

// 제동 중 위치 정지 : 홀 위치 변화 <= DRV_BRK_STALL_POS_CNT 가 DRV_BRK_STALL_MS 동안 이어짐
//  위치가 움직이면 기준을 다시 잡는다. (홀 속도는 정지 근처에서 늦으므로 위치로 판단)
static uint8_t Brake_Stall_CANOPEN_DRV(pst_proc_drv_motor drv)
{
	int32_t move = drv->position_raw_st - drv->lock_wait_position_st_prev;

	if(move < 0)	{move = -move;}
	if(move > DRV_BRK_STALL_POS_CNT)
	{
		Brake_Stall_Start_CANOPEN_DRV(drv);
		return false;
	}
	return (CAL_DIFF_TIMER_TICK(drv->lock_wait_tick, HAL_GetTick()) >= DRV_BRK_STALL_MS) ? true : false;
}

// 제동 상태 초기화 (제동 외 상태)
static void Brake_Clear_CANOPEN_DRV(pst_proc_drv_motor drv)
{
	drv->brake_torque_001a_cmd = 0;
	drv->brake_dir_st_prev = 0;
}

// 평소 감속도 m/s^2 (Ctrl_Set_Limit 값, 0 = 기본값)
static float Dec_Normal_CANOPEN_DRV(pst_proc_drv_motor drv)
{
	return (drv->dec_mps2_cmd > 0.0f) ? drv->dec_mps2_cmd : CANOPEN_DRV_DEF_DEC_MPS2;
}

// 브레이크 감속도 m/s^2 (261215 속도 모드 제동) : 브레이크 % 를 DRV_BRK_DEC_STEP_PCT 단위로 올림
//  -> DRV_BRK_DEC_MIN_MPS2 (0 %) ~ DRV_BRK_DEC_MAX_MPS2 (100 %) 직선, 평소 감속도보다 작으면 평소 감속도
//  단위로 끊는 이유 : 브레이크 값이 조금씩 흔들릴 때마다 RPDO2 를 보내지 않게
static float Dec_Brake_CANOPEN_DRV(pst_proc_drv_motor drv, float brake_pct)
{
	float n = (float)(uint32_t)((brake_pct + DRV_BRK_DEC_STEP_PCT - 0.01f) / DRV_BRK_DEC_STEP_PCT);
	float q = n * DRV_BRK_DEC_STEP_PCT;
	float dec;

	if(q > 100.0f)	{q = 100.0f;}
	dec = DRV_BRK_DEC_MIN_MPS2 + ((DRV_BRK_DEC_MAX_MPS2 - DRV_BRK_DEC_MIN_MPS2) * q / 100.0f);
	return (dec > Dec_Normal_CANOPEN_DRV(drv)) ? dec : Dec_Normal_CANOPEN_DRV(drv);
}

// 저속 제동 감속 줄이기 (261216) : |속도| (DRV_BRK_TAPER_STEP_MPS 단위 올림) 가 DRV_BRK_TAPER_HI_MPS 미만이면
//  LO 까지 직선으로 DRV_BRK_TAPER_RATIO 배까지 줄임. 최소 DRV_BRK_TAPER_MIN_MPS2, 원래 값보다 크게 하지 않음
static float Dec_Taper_CANOPEN_DRV(pst_proc_drv_motor drv, float dec)
{
	float v = (drv->speed_mps_st < 0.0f) ? -drv->speed_mps_st : drv->speed_mps_st;
	float r;
	float out;

	if(DRV_BRK_TAPER_ON == 0)	{return dec;}
	v = (float)(uint32_t)((v + DRV_BRK_TAPER_STEP_MPS - 0.001f) / DRV_BRK_TAPER_STEP_MPS) * DRV_BRK_TAPER_STEP_MPS;
	if(v >= DRV_BRK_TAPER_HI_MPS)	{return dec;}
	if(v <= DRV_BRK_TAPER_LO_MPS)	{r = DRV_BRK_TAPER_RATIO;}
	else	{r = DRV_BRK_TAPER_RATIO + ((1.0f - DRV_BRK_TAPER_RATIO) * (v - DRV_BRK_TAPER_LO_MPS) / (DRV_BRK_TAPER_HI_MPS - DRV_BRK_TAPER_LO_MPS));}

	out = dec * r;
	if(out < DRV_BRK_TAPER_MIN_MPS2)	{out = DRV_BRK_TAPER_MIN_MPS2;}
	return (out < dec) ? out : dec;
}

// 제동 시작 보강 (261215) : 제동 감속도가 작으면 드라이버 속도 제어 응답이 느려 0.3~0.4s 동안 제동이 거의 안 걸림 (무부하 실측)
//  -> 제동 진입부터 속도 모드 확인 후 DRV_BRK_BOOST_MS 까지 DRV_BRK_BOOST_DEC_MPS2 로 시작, 그 뒤 브레이크 % 감속도
//  제동이 아니면 다음 제동을 위해 초기화. 반환 true = 보강 중
static uint8_t Brake_Boost_CANOPEN_DRV(uint8_t w, const st_DRV_CH_CMD_FUNC *ch, uint8_t act_cmd)
{
	if((act_cmd != DRV_ACT_BRAKE) || (DRV_BRK_BOOST_MS == 0U))
	{
		_brk_boost_st_CANOPEN_DRV[w] = 0;
		return false;
	}
	if(_brk_boost_st_CANOPEN_DRV[w] == 0)
	{
		if(Mode_Ready_CANOPEN_DRV(ch->proc, DRV_MOT_MODE_VELOCITY) != true)	{return true;}	// 모드 전환 중 (목표 = 현재 속도라 감속 없음)
		_brk_boost_st_CANOPEN_DRV[w] = 1;
		_brk_boost_tick_CANOPEN_DRV[w] = HAL_GetTick();
	}
	if(_brk_boost_st_CANOPEN_DRV[w] == 1)
	{
		if(CAL_DIFF_TIMER_TICK(_brk_boost_tick_CANOPEN_DRV[w], HAL_GetTick()) < DRV_BRK_BOOST_MS)	{return true;}
		_brk_boost_st_CANOPEN_DRV[w] = 2;
	}
	return false;
}

// 관성 방식 (261215 B1) : 반환 true = 속도 모드 관성 (0 지령 + DRV_COAST_DEC_MPS2), false = 자유 정지 0x12
//  D/R 만 속도 모드. 정지 근처(<= DRV_COAST_FREE_SPD_MPS)는 자유 정지, 다시 > DRV_COAST_RESUME_SPD_MPS 면 속도 모드
static uint8_t Coast_Velocity_CANOPEN_DRV(uint8_t w, pst_proc_drv_motor drv, uint8_t act_cmd)
{
	float v = (drv->speed_mps_st < 0.0f) ? -drv->speed_mps_st : drv->speed_mps_st;

	if((act_cmd != DRV_ACT_COAST) || (DRV_COAST_VEL_ON == 0) ||
	   ((drv->gear_cmd != DRV_CH_GEAR_D) && (drv->gear_cmd != DRV_CH_GEAR_R)))
	{
		_coast_free_prev_CANOPEN_DRV[w] = false;
		return false;
	}
	if(_coast_free_prev_CANOPEN_DRV[w] == true)
	{
		if(v > DRV_COAST_RESUME_SPD_MPS)	{_coast_free_prev_CANOPEN_DRV[w] = false;}
	}
	else if(v <= DRV_COAST_FREE_SPD_MPS)
	{
		_coast_free_prev_CANOPEN_DRV[w] = true;
	}
	return (_coast_free_prev_CANOPEN_DRV[w] != true) ? true : false;
}

// 최대 속도 / 가감속 송신 (m/s, m/s^2 -> 채널에서 0.1Hz 변환, 값이 같으면 송신 생략). 주기마다 1번만 부른다.
static void Limit_CANOPEN_DRV(pst_proc_drv_motor drv, const st_DRV_CH_CMD_FUNC *ch, float dec_mps2)
{
	ch->Set_Limit((drv->max_speed_mps_cmd > 0.0f) ? drv->max_speed_mps_cmd : CANOPEN_DRV_DEF_MAX_SPEED_MPS,
				  (drv->acc_mps2_cmd > 0.0f) ? drv->acc_mps2_cmd : CANOPEN_DRV_DEF_ACC_MPS2,
				  dec_mps2);
}

// 제동 판단 (brake_pct > 0) : 반환 DRV_ACT_BRAKE / LOCK
//  제동 -> 저속 / 0 통과 / 위치 정지 중 먼저 오는 것에서 바로 위치 고정
//  (Drv_Brake_Calc 역토크 값은 긴급정지만 송신, 브레이크 / 파킹 / 밀림 / 명령 끊김은 속도 모드 0 지령)
static uint8_t Brake_Act_CANOPEN_DRV(pst_proc_drv_motor drv, uint8_t act_cmd_prev, float brake_pct)
{
	if(act_cmd_prev != DRV_ACT_BRAKE)	{Brake_Stall_Start_CANOPEN_DRV(drv);}		// 제동 시작 : 위치 정지 감시 시작

	if(Drv_Brake_Calc(drv, brake_pct) != DRV_BRK_RUN)	{return DRV_ACT_LOCK;}
	if(Brake_Stall_CANOPEN_DRV(drv) == true)			{return DRV_ACT_LOCK;}
	return DRV_ACT_BRAKE;
}

// 가속 신호 유지 : 가속 > 0 이 DRV_LOCK_RELEASE_ACC_MS 동안 끊김 없이 이어지면 true
//  리모컨 스틱이 중앙에서 튀어 0 / 0 초과를 오가는 신호로 고정이 풀렸다 걸렸다 하지 않게 함 (261215 실측)
static uint8_t Acc_Hold_CANOPEN_DRV(uint8_t w, int16_t drive_cmd)
{
	if(drive_cmd <= 0)
	{
		_acc_on_prev_CANOPEN_DRV[w] = false;
		return false;
	}
	if(_acc_on_prev_CANOPEN_DRV[w] != true)
	{
		_acc_on_prev_CANOPEN_DRV[w] = true;
		_acc_on_tick_CANOPEN_DRV[w] = HAL_GetTick();
	}
	return (CAL_DIFF_TIMER_TICK(_acc_on_tick_CANOPEN_DRV[w], HAL_GetTick()) >= DRV_LOCK_RELEASE_ACC_MS) ? true : false;
}

// 위치 고정 해제 요청 : 가속 신호 유지 (acc_hold), 또는 기어 N + 브레이크 0 (N 은 관성으로 풀림)
static uint8_t Lock_Release_Req_CANOPEN_DRV(pst_proc_drv_motor drv, uint8_t acc_hold, float brake_pct)
{
	if(acc_hold == true)	{return true;}
	if((drv->gear_cmd == DRV_CH_GEAR_N) && (brake_pct <= 0.0f))	{return true;}
	return false;
}

// drv : 채널 데이터 (proc_comm.drv_motor[w]), ch : 채널 API, w : 채널 번호
static void Proc_Ch_CANOPEN_DRV(pst_proc_drv_motor drv, const st_DRV_CH_CMD_FUNC *ch, uint8_t w)
{
	uint8_t act_cmd_prev = drv->act_cmd;
	uint8_t act_cmd;
	int16_t dir_gear = Gear_Dir_CANOPEN_DRV(drv->gear_cmd);
	int16_t drive_cmd;							// 가속 지령 : 속도 0.1Hz 또는 토크 0.01A (크기)
	float brake_pct = drv->brake_pct_cmd;
	uint8_t release_mode;						// 고정 해제 시 전환할 모드 DRV_MOT_MODE_VELOCITY / TORQUE
	uint8_t drive_mode;							// 주행 모드 DRV_MOT_MODE_VELOCITY / TORQUE (가속 모드)
	int16_t tq_out = 0;							// 토크 모드 주행 출력 (크기, Torque_Drive)
	uint8_t acc_hold;							// 가속 신호 DRV_LOCK_RELEASE_ACC_MS 유지 (고정 해제용)
	float dec_mps2;								// 이번 주기 감속도 (0x2007)
	uint8_t coast_vel;							// 속도 모드 관성 (Coast_Velocity_CANOPEN_DRV)

	if(drv->ready_st != true)
	{
		drv->act_cmd = DRV_ACT_NONE;
		drv->rollback_brk_cmd = false;
		drv->gear_cmd_prev = drv->gear_cmd;
		Brake_Clear_CANOPEN_DRV(drv);
		_stop_cmd_prev_CANOPEN_DRV[w] = false;
		_emg_cmd_prev_CANOPEN_DRV[w] = false;
		_release_fail_prev_CANOPEN_DRV[w] = false;
		_acc_on_prev_CANOPEN_DRV[w] = false;
		_brk_boost_st_CANOPEN_DRV[w] = 0;
		Torque_Limit_Reset_CANOPEN_DRV(w);
		Torque_Hold_Reset_CANOPEN_DRV(w);
		_coast_fail_prev_CANOPEN_DRV[w] = false;
		_coast_free_prev_CANOPEN_DRV[w] = false;
		drv->torque_ramp_001a_cmd = 0;
		return;
	}

	// 명령 끊김 : 상위가 명령 API 를 부르지 않음 -> 가속 0 + 제동 (정지 후 위치 고정)
	drv->cmd_lost_st = (CAL_DIFF_TIMER_TICK(drv->cmd_tick, HAL_GetTick()) >= DRV_CMD_TIMEOUT_MS) ? true : false;
	if((drv->cmd_lost_st == true) && (brake_pct < DRV_CMD_TIMEOUT_BRAKE_PCT))	{brake_pct = DRV_CMD_TIMEOUT_BRAKE_PCT;}

	// 가속 지령 크기 (속도 m/s -> 0.1Hz), 브레이크 > 0 이면 가속 0 강제
	if(brake_pct < 0.0f)	{brake_pct = 0.0f;}
	if(brake_pct > 100.0f)	{brake_pct = 100.0f;}
	drive_cmd = (drv->mode_cmd == DRV_CH_MODE_TORQUE) ? Cmd_Clamp_CANOPEN_DRV(drv->torque_001a_cmd)
													  : Cmd_Clamp_CANOPEN_DRV(Drv_Mps_To_01Hz(drv->speed_mps_cmd));
	if(brake_pct > 0.0f)	{drive_cmd = 0;}
	acc_hold = Acc_Hold_CANOPEN_DRV(w, drive_cmd);
	if(Lock_Release_Req_CANOPEN_DRV(drv, acc_hold, brake_pct) != true)	{_release_fail_prev_CANOPEN_DRV[w] = false;}		// 해제 요청이 없어지면 다시 시도 가능

	drive_mode = (drv->mode_cmd == DRV_CH_MODE_TORQUE) ? DRV_MOT_MODE_TORQUE : DRV_MOT_MODE_VELOCITY;
	release_mode = (drv->gear_cmd == DRV_CH_GEAR_N) ? DRV_MOT_MODE_TORQUE : drive_mode;

	// 기어 변경 : 부호가 바뀌므로 부호 판단(0 통과 / 밀림 / 위치 정지)을 새로 시작. 제동 역토크는 같은 물리 방향 유지
	if(drv->gear_cmd != drv->gear_cmd_prev)
	{
		if(dir_gear != Gear_Dir_CANOPEN_DRV(drv->gear_cmd_prev))	{drv->brake_torque_001a_cmd = -drv->brake_torque_001a_cmd;}
		drv->brake_dir_st_prev = 0;
		drv->rollback_brk_cmd = false;
		Brake_Stall_Start_CANOPEN_DRV(drv);
		Torque_Limit_Reset_CANOPEN_DRV(w);							// 속도 부호 기준이 바뀜
		Torque_Hold_Reset_CANOPEN_DRV(w);							// 방향이 바뀌면 유지 토크도 다름
		drv->gear_cmd_prev = drv->gear_cmd;
	}

	// 0. 긴급정지
#if (DRV_EMG_HW_STOP == 1)
	//  0x11 : 진입 시 1회 (채널에서 모드 에코 확인), 해제 전까지 0x11 유지
	if(drv->emg_cmd != 0)
	{
		if(_emg_cmd_prev_CANOPEN_DRV[w] != true)
		{
			if(ch->Emg_Stop() == true)	{_emg_cmd_prev_CANOPEN_DRV[w] = true;}
		}
		_stop_cmd_prev_CANOPEN_DRV[w] = false;
		drv->rollback_brk_cmd = false;
		_brk_boost_st_CANOPEN_DRV[w] = 0;
		Brake_Clear_CANOPEN_DRV(drv);
		Limit_CANOPEN_DRV(drv, ch, Dec_Normal_CANOPEN_DRV(drv));
		drv->act_cmd = DRV_ACT_EMG;
		return;
	}
#else
	//  역토크 DRV_EMG_BRAKE_PCT (기어 무관) -> 저속 / 0 통과 / 위치 정지에서 위치 고정 -> 해제 전까지 고정 (DRV_ACT_EMG)
	//  드라이버 자체 제동(최대 제동전류 0x406C)을 쓰지 않음 (261215)
	if(drv->emg_cmd != 0)
	{
		_stop_cmd_prev_CANOPEN_DRV[w] = false;
		drv->rollback_brk_cmd = false;
		_brk_boost_st_CANOPEN_DRV[w] = 0;
		Torque_Limit_Reset_CANOPEN_DRV(w);
		drv->torque_ramp_001a_cmd = 0;

		if((act_cmd_prev == DRV_ACT_EMG) || (act_cmd_prev == DRV_ACT_LOCK))
		{
			act_cmd = DRV_ACT_EMG;										// 이미 고정 : 고정점 유지
		}
		else
		{
			act_cmd = Brake_Act_CANOPEN_DRV(drv, act_cmd_prev, DRV_EMG_BRAKE_PCT);
			if(act_cmd == DRV_ACT_LOCK)
			{
				drv->lock_position_cmd = drv->position_raw_st;			// 고정 진입 위치
				act_cmd = DRV_ACT_EMG;
			}
		}

		if(act_cmd == DRV_ACT_BRAKE)
		{
			ch->Torque(dir_gear * drv->brake_torque_001a_cmd);
		}
		else
		{
			Brake_Clear_CANOPEN_DRV(drv);
			ch->Position_Lock(drv->lock_position_cmd, drv->position_speed_01hz_cmd);
		}
		Limit_CANOPEN_DRV(drv, ch, Dec_Normal_CANOPEN_DRV(drv));
		drv->act_cmd = act_cmd;
		return;
	}
#endif
	_emg_cmd_prev_CANOPEN_DRV[w] = false;

	// 1. 정상정지 : 진입 시 1회 (구동 중인 모터 정지만, 정지 후 유지력 없음)
	if(drv->stop_cmd != 0)
	{
		if(_stop_cmd_prev_CANOPEN_DRV[w] != true)
		{
			if(ch->Stop(DRV_HW_MODE_STOP) == true)	{_stop_cmd_prev_CANOPEN_DRV[w] = true;}
		}
		drv->rollback_brk_cmd = false;
		_brk_boost_st_CANOPEN_DRV[w] = 0;
		Brake_Clear_CANOPEN_DRV(drv);
		Limit_CANOPEN_DRV(drv, ch, Dec_Normal_CANOPEN_DRV(drv));
		drv->act_cmd = DRV_ACT_STOP;
		return;
	}
	_stop_cmd_prev_CANOPEN_DRV[w] = false;

	// 2. 지령 종류 판단
	if((drv->gear_cmd != DRV_CH_GEAR_R) && (drv->gear_cmd != DRV_CH_GEAR_N) && (drv->gear_cmd != DRV_CH_GEAR_D))
	{
		// P (또는 잘못된 값) : 가속 무시. 이미 고정이면 고정 유지, 아니면 브레이크 동작 (DRV_PARK_BRAKE_PCT 이상) -> 위치 고정 (261215)
		drv->rollback_brk_cmd = false;
		if((act_cmd_prev == DRV_ACT_LOCK) || (act_cmd_prev == DRV_ACT_EMG) || (act_cmd_prev == DRV_ACT_RELEASE))
		{
			act_cmd = DRV_ACT_LOCK;
		}
		else
		{
			if(brake_pct < DRV_PARK_BRAKE_PCT)	{brake_pct = DRV_PARK_BRAKE_PCT;}
			if(brake_pct >= DRV_BRK_FULL_PCT)	{brake_pct = DRV_EMG_BRAKE_PCT;}		// 브레이크 최대 : 긴급정지 역토크 (261216)
			act_cmd = Brake_Act_CANOPEN_DRV(drv, act_cmd_prev, brake_pct);
		}
	}
	else if((act_cmd_prev == DRV_ACT_LOCK) || (act_cmd_prev == DRV_ACT_EMG) || (act_cmd_prev == DRV_ACT_RELEASE))
	{
		// 고정 / 긴급정지 후 유지 : 가속 신호 DRV_LOCK_RELEASE_ACC_MS 유지 또는 N + 브레이크 0 이면 해제
		//  (긴급정지 후는 가속 신호만, 이 채널 모드 전환 확인 후 주행)
		if((Lock_Release_Req_CANOPEN_DRV(drv, acc_hold, brake_pct) == true) &&
		   ((act_cmd_prev != DRV_ACT_EMG) || (acc_hold == true)) && (_release_fail_prev_CANOPEN_DRV[w] != true))
		{
			act_cmd = DRV_ACT_RELEASE;
			if(Mode_Ready_CANOPEN_DRV(ch->proc, release_mode) == true)
			{
				act_cmd = (drv->gear_cmd == DRV_CH_GEAR_N) ? DRV_ACT_COAST : DRV_ACT_DRIVE;		// 전환 확인 -> 주행 (N 은 관성)
			}
			else if((act_cmd_prev == DRV_ACT_RELEASE) && (ch->proc->mot_mode_comm == release_mode) && (ch->proc->mot_state == DRV_MOT_STATE_ERROR))
			{
				_release_fail_prev_CANOPEN_DRV[w] = true;			// 전환 실패 (200ms x 3회) -> 고정 유지
				act_cmd = DRV_ACT_LOCK;
			}
		}
		else
		{
			act_cmd = (act_cmd_prev == DRV_ACT_EMG) ? DRV_ACT_EMG : DRV_ACT_LOCK;		// 긴급정지 후에는 긴급정지 고정 유지
		}
	}
	else
	{
		// 밀림 자동 제동 : D/R + 가속 0 + 브레이크 0 + 기어 반대 방향(-) 감지 속도 이상 -> 고정까지 유지
		if(((drv->gear_cmd == DRV_CH_GEAR_D) || (drv->gear_cmd == DRV_CH_GEAR_R)) && (drive_cmd == 0) && (brake_pct <= 0.0f) &&
		   (drv->speed_01hz_st < -Drv_Mps_To_01Hz(DRV_ROLLBACK_DETECT_SPD_MPS)))
		{
			drv->rollback_brk_cmd = true;
		}
		if((drive_cmd > 0) || (brake_pct > 0.0f) || (drv->gear_cmd == DRV_CH_GEAR_N))	{drv->rollback_brk_cmd = false;}
		if((drv->rollback_brk_cmd == true) && (brake_pct <= 0.0f))	{brake_pct = DRV_ROLLBACK_BRAKE_PCT;}

		if(brake_pct >= DRV_BRK_FULL_PCT)	{brake_pct = DRV_EMG_BRAKE_PCT;}		// 브레이크 최대 : 긴급정지 역토크와 같은 세기 (261216)
		if(brake_pct > 0.0f)
		{
			act_cmd = Brake_Act_CANOPEN_DRV(drv, act_cmd_prev, brake_pct);
		}
		else if((drive_cmd > 0) && (drv->gear_cmd != DRV_CH_GEAR_N))
		{
			// 가속 모드가 채널 실행 모드와 다르면 (관성/제동/정상정지 후, 속도 <-> 토크) 모드 전환 확인 후 지령 적용
			act_cmd = (Mode_Ready_CANOPEN_DRV(ch->proc, drive_mode) == true) ? DRV_ACT_DRIVE : DRV_ACT_MODE_CHG;
		}
		else
		{
			act_cmd = DRV_ACT_COAST;									// 미정지 + 브레이크 0 + 가속 0 -> 관성 (N 포함)
		}
	}

	// 3. 상태 정리
	//  위치 고정 진입 : 그 순간의 드라이버 원시 절대 위치 캡처 (해제 실패로 돌아올 때는 원래 고정점 유지)
	if((act_cmd == DRV_ACT_LOCK) && (act_cmd_prev != DRV_ACT_LOCK) && (act_cmd_prev != DRV_ACT_RELEASE))
	{
		drv->lock_position_cmd = drv->position_raw_st;
	}
	//  긴급정지 후 해제 시작 : 해제 실패 시 고정할 위치
	if((act_cmd == DRV_ACT_RELEASE) && (act_cmd_prev == DRV_ACT_EMG))
	{
		drv->lock_position_cmd = drv->position_raw_st;
	}
	if(act_cmd != DRV_ACT_BRAKE)	{Brake_Clear_CANOPEN_DRV(drv);}
	if((act_cmd == DRV_ACT_LOCK) || (act_cmd == DRV_ACT_DRIVE))			{drv->rollback_brk_cmd = false;}
	if(act_cmd != DRV_ACT_COAST)	{_coast_fail_prev_CANOPEN_DRV[w] = false;}
	if((drv->mode_cmd == DRV_CH_MODE_TORQUE) && ((act_cmd == DRV_ACT_DRIVE) || (act_cmd == DRV_ACT_MODE_CHG)))
	{
		tq_out = Torque_Drive_CANOPEN_DRV(w, drv, drive_cmd);		// MODE_CHG -> DRIVE 로 넘어갈 때도 제한 상태 이어감
	}
	else
	{
		Torque_Limit_Reset_CANOPEN_DRV(w);
	}

	// 4. 채널 송신 (기어 진행 방향 -> 차량 방향 : x dir_gear)
	//  감속도 : 제동 중 브레이크 감속도 (시작 보강 중이면 더 큰 값), 속도 모드 관성은 관성 감속도, 그 외 (가속 / 고정) 평소 감속도
	coast_vel = Coast_Velocity_CANOPEN_DRV(w, drv, act_cmd);
	if(act_cmd == DRV_ACT_BRAKE)
	{
		dec_mps2 = Dec_Brake_CANOPEN_DRV(drv, brake_pct);
		// 저속 감속 줄이기 : 브레이크 최대(역토크) / 명령 끊김 / 밀림 제동은 제외 (안전)
		if((brake_pct < DRV_BRK_FULL_PCT) && (drv->cmd_lost_st != true) && (drv->rollback_brk_cmd != true))	{dec_mps2 = Dec_Taper_CANOPEN_DRV(drv, dec_mps2);}
	}
	else if(coast_vel == true)		{dec_mps2 = DRV_COAST_DEC_MPS2;}
	else							{dec_mps2 = Dec_Normal_CANOPEN_DRV(drv);}
	if((Brake_Boost_CANOPEN_DRV(w, ch, act_cmd) == true) && (dec_mps2 < DRV_BRK_BOOST_DEC_MPS2))	{dec_mps2 = DRV_BRK_BOOST_DEC_MPS2;}
	Limit_CANOPEN_DRV(drv, ch, dec_mps2);

	switch(act_cmd)
	{
		case DRV_ACT_LOCK:
			{
				ch->Position_Lock(drv->lock_position_cmd, drv->position_speed_01hz_cmd);
			}
			break;
		case DRV_ACT_RELEASE:
			{
				// 설정 모드 전환 : 첫 지령 0
				if(release_mode == DRV_MOT_MODE_TORQUE)	{ch->Torque(0);}
				else									{ch->Velocity(0);}
			}
			break;
		case DRV_ACT_MODE_CHG:
			{
				// 주행 모드 전환 : 속도 = 현재 실제 속도(차량 방향)부터, 토크 = 목표 토크 바로 -> 에코 확인 후 DRIVE
				//  (261215 토크 0 을 먼저 보내면 구르는 중 드라이버가 제동 전류를 흘리고 출력도 늦어짐)
				if(drive_mode == DRV_MOT_MODE_TORQUE)	{ch->Torque(dir_gear * tq_out);}
				else									{ch->Velocity(Seed_Clamp_CANOPEN_DRV(dir_gear * drv->speed_01hz_st));}
			}
			break;
		case DRV_ACT_BRAKE:
			{
				// 속도 모드 제동 (261215) : 목표 0, 드라이버가 브레이크 감속도(0x2007)로 감속
				//  속도 모드가 아니면 (관성 / 토크 주행 후) 현재 실제 속도를 먼저 보내 드라이버 램프 시작점을 맞춘 뒤, 모드 확인 후 0
				//  (바로 0 을 보내면 램프가 0 에서 시작해 감도와 관계없이 급정지할 수 있음)
				//  브레이크 >= DRV_BRK_FULL_PCT : 긴급정지와 같은 역토크 (토크 모드 바로, 속도 모드 PWM 상승 지연 없음) (261216)
				if(brake_pct >= DRV_BRK_FULL_PCT)									{ch->Torque(dir_gear * drv->brake_torque_001a_cmd);}
				else if(Mode_Ready_CANOPEN_DRV(ch->proc, DRV_MOT_MODE_VELOCITY) == true)	{ch->Velocity(0);}
				else																{ch->Velocity(Seed_Clamp_CANOPEN_DRV(dir_gear * drv->speed_01hz_st));}
			}
			break;
		case DRV_ACT_DRIVE:
			{
				if(drv->mode_cmd == DRV_CH_MODE_TORQUE)	{ch->Torque(dir_gear * tq_out);}
				else									{ch->Velocity(dir_gear * drive_cmd);}
			}
			break;
		case DRV_ACT_EMG:
			{
				// 긴급정지 해제 후 가속 전 : 0x11 유지 (송신 없음) / 역토크 방식은 위치 고정 유지
#if (DRV_EMG_HW_STOP == 0)
				ch->Position_Lock(drv->lock_position_cmd, drv->position_speed_01hz_cmd);
#endif
			}
			break;
		default:	// COAST
			{
				// D/R 관성 (261215 B1) : 속도 모드 0 지령 + 관성 감속도 (PWM 유지 -> 브레이크 바로 반응)
				//  속도 모드가 아니면 (토크 주행 / 자유 정지 후) 현재 실제 속도를 먼저 보내고 모드 확인 후 0 (제동과 같은 흐름)
				if(coast_vel == true)
				{
					if(Mode_Ready_CANOPEN_DRV(ch->proc, DRV_MOT_MODE_VELOCITY) == true)	{ch->Velocity(0);}
					else																{ch->Velocity(Seed_Clamp_CANOPEN_DRV(dir_gear * drv->speed_01hz_st));}
					break;
				}
				// 관성 : 자유 정지 0x12 (출력 차단). 261215 토크 0 은 구르는 중 드라이버가 제동 전류(2~6A)를 흘려 확 멈춤
				//  진입 시 / 정지 모드 확인 전까지 송신, 전환 실패 시 토크 0 으로 관성
				if(_coast_fail_prev_CANOPEN_DRV[w] == true)
				{
					ch->Torque(0);
				}
				else if((act_cmd_prev != DRV_ACT_COAST) || (Mode_Ready_CANOPEN_DRV(ch->proc, DRV_MOT_MODE_STOP) != true))
				{
					ch->Stop(DRV_HW_MODE_FREE_STOP);
				}
				else if(ch->proc->mot_state == DRV_MOT_STATE_ERROR)
				{
					_coast_fail_prev_CANOPEN_DRV[w] = true;
					ch->Torque(0);
				}
			}
			break;
	}

	drv->torque_ramp_001a_cmd = (((act_cmd == DRV_ACT_DRIVE) || (act_cmd == DRV_ACT_MODE_CHG)) && (drv->mode_cmd == DRV_CH_MODE_TORQUE)) ? tq_out : 0;
	drv->act_cmd = act_cmd;
}

void Proc_Ch_Cmd_CANOPEN_DRV(void)
{
	uint8_t w;

	switch(_STEP_Active_Ch_Cmd_CANOPEN_DRV)
	{
		case STEP0:
			{
				//Tiemer Waite//
				if(TIMER_END != Check_Wait_Time_Active_Ch_Cmd_CANOPEN_DRV())	{	break;	}

				for(w = 0; w < DRV_CH_CNT; w++)
				{
					Proc_Ch_CANOPEN_DRV(&proc_comm.drv_motor[w], &DRV_CH_CMD_FUNC[w], w);
				}

				Set_Wait_Time_Active_Ch_Cmd_CANOPEN_DRV(DRV_CH_CMD_PERIOD_MS);
			}
			break;
	}
}
