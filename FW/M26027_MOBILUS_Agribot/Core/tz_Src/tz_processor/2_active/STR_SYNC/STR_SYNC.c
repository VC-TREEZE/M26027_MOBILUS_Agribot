#include "STR_SYNC.h"

// STR_SYNC : 조향 동기화 · 아커만 연산 (설명은 STR_SYNC.h)


st_timer _timer_active_STR_SYNC;
void Set_Wait_Time_Active_STR_SYNC(uint32_t delay)
{
	_timer_active_STR_SYNC.delay_ms = delay;
	_timer_active_STR_SYNC.start_tick = HAL_GetTick();
}
uint8_t Check_Wait_Time_Active_STR_SYNC(void)
{
	uint32_t get_tick = HAL_GetTick();
	uint32_t diff_time = CAL_DIFF_TIMER_TICK(_timer_active_STR_SYNC.start_tick, get_tick);

	if(diff_time < _timer_active_STR_SYNC.delay_ms)
	{
		return TIMER_WAIT;
	}
	return TIMER_END;
}
uint8_t _STEP_Active_STR_SYNC = 0;


// 입력 (명령 API 에서만 씀)
static uint8_t _is_cmd_STR_SYNC = false;			// Ctrl_Steer_STR_SYNC 한 번이라도 호출
static uint8_t _cmd_mode_STR_SYNC = 0;				// 조향 모드 (STEER_MD_*)
static float _cmd_deg_STR_SYNC = 0.0f;				// 대표각 목표 deg
static float _lim_dps_STR_SYNC = 0.0f;				// 대표각 각속도 (0 = 기본값)
static float _lim_acc_STR_SYNC = 0.0f;				// 대표각 각가속도 (0 = 기본값)
static float _lim_dec_STR_SYNC = 0.0f;				// 대표각 각감속도 (0 = 기본값)

// 동기 상태
static uint8_t _state_STR_SYNC = STR_SYNC_STATE_NONE;
static uint8_t _mode_STR_SYNC = 0;					// 처리 중인 조향 모드
static uint8_t _ready_mask_STR_SYNC = 0;			// 조향 준비된 바퀴 (bit = PROC_CH_*)
static uint32_t _run_tick_STR_SYNC = 0;				// 지난 처리 시각 (dt)
static float _rep_deg_STR_SYNC = 0.0f;				// 대표각 명령 위치 deg
static float _rep_dps_STR_SYNC = 0.0f;				// 대표각 명령 속도 deg/s (부호 = 방향)
static float _whl_deg_STR_SYNC[PROC_CH_CNT];		// 바퀴별 마지막 명령 각 deg

// MOVE : 시작 각 -> 목표 각, 이동 거리(가장 먼 바퀴) 를 0 -> _mv_dist 로 프로파일
static float _mv_start_STR_SYNC[PROC_CH_CNT];
static float _mv_goal_STR_SYNC[PROC_CH_CNT];
static float _mv_rep_goal_STR_SYNC = 0.0f;
static float _mv_dist_STR_SYNC = 0.0f;
static float _mv_pos_STR_SYNC = 0.0f;
static float _mv_dps_STR_SYNC = 0.0f;
static uint8_t _mv_done_STR_SYNC = false;

// 대표각 최대 (아커만 안쪽 바퀴 = STEER_ACKERMANN_MAX_DEG), Initialize 에서 계산
static float _max_deg_2ws_STR_SYNC = 0.0f;
static float _max_deg_4ws_STR_SYNC = 0.0f;


/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// 계산 (차량 치수)
/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#define STR_SYNC_DEG2RAD			(PI / 180.0f)
#define STR_SYNC_RAD2DEG			(180.0f / PI)

static float Abs_STR_SYNC(float v)		{return (v < 0.0f) ? -v : v;}
static float Clamp_STR_SYNC(float v, float lo, float hi)
{
	if(v < lo)	{return lo;}
	if(v > hi)	{return hi;}
	return v;
}

static uint8_t IS_Ackermann_Mode_STR_SYNC(uint8_t steer_mode)
{
	return ((steer_mode == STEER_MD_FRONT) || (steer_mode == STEER_MD_REAR) || (steer_mode == STEER_MD_OPPOSITE)) ? true : false;
}
// 대표각을 따라가는 모드 (아커만 + 크랩) / 아니면 고정 각 모드 (제로턴 · 셀프 파킹)
static uint8_t IS_Track_Mode_STR_SYNC(uint8_t steer_mode)
{
	return ((IS_Ackermann_Mode_STR_SYNC(steer_mode) == true) || (steer_mode == STEER_MD_CRAB)) ? true : false;
}

// 아커만 안쪽 · 바깥쪽 바퀴 각 (크기, deg >= 0) : 참고 M25035 Calc_2wheel / 4wheel_Steer_Ackermann_Deg 와 같은 식
//  2륜 (is_4ws = 0) : 회전 중심 = 조향 안 하는 축 연장선, 길이 Lx = L
//  4륜 (is_4ws = 1) : 회전 중심 = 차량 중심 가로선,      길이 Lx = L/2  (참고 식 (L - 2R sin)/2 = L/2 - R sin)
//  inner = atan((Lx - R sin|d|) tan|d| / (Lx - T/2 tan|d|)), outer = atan((Lx + R sin|d|) tan|d| / (Lx + T/2 tan|d|))
void Calc_Ackermann_Deg_STR_SYNC(float deg, uint8_t is_4ws, float *inner, float *outer)
{
	float a = Abs_STR_SYNC(deg);
	float lx = (is_4ws == true) ? (STR_SYNC_WHEEL_BASE_MM * 0.5f) : STR_SYNC_WHEEL_BASE_MM;
	float arm = STR_SYNC_WHEEL_ARM_MM;
	float t, s, den;

	if(a < 0.001f)
	{
		*inner = 0.0f;
		*outer = 0.0f;
		return;
	}
	if(a > 89.0f)	{a = 89.0f;}

	t = tanf(a * STR_SYNC_DEG2RAD);
	s = sinf(a * STR_SYNC_DEG2RAD);

	den = lx - (STR_SYNC_TRACK_WIDTH_MM * 0.5f * t);
	if(den <= 0.0f)	{*inner = 90.0f;}		// 안쪽 바퀴 90 도 이상 (대표각 최대 밖)
	else			{*inner = atanf((lx - (arm * s)) * t / den) * STR_SYNC_RAD2DEG;}

	den = lx + (STR_SYNC_TRACK_WIDTH_MM * 0.5f * t);
	*outer = atanf((lx + (arm * s)) * t / den) * STR_SYNC_RAD2DEG;
}

// 대표각 최대 : 안쪽 바퀴가 STEER_ACKERMANN_MAX_DEG 가 되는 대표각 (이분법)
static float Calc_Max_Deg_STR_SYNC(uint8_t is_4ws)
{
	float lo = 0.0f, hi = STEER_ACKERMANN_MAX_DEG, mid = 0.0f;
	float inner, outer;
	uint8_t i;

	for(i = 0; i < 30; i++)
	{
		mid = (lo + hi) * 0.5f;
		Calc_Ackermann_Deg_STR_SYNC(mid, is_4ws, &inner, &outer);
		if(inner > STEER_ACKERMANN_MAX_DEG)	{hi = mid;}
		else								{lo = mid;}
	}
	return lo;
}

// 조향 모드별 대표각 최대 deg (조향 입력 100 % 에 해당)
float Get_Max_Deg_STR_SYNC(uint8_t steer_mode)
{
	switch(steer_mode)
	{
		case STEER_MD_FRONT:
		case STEER_MD_REAR:		return _max_deg_2ws_STR_SYNC;
		case STEER_MD_OPPOSITE:	return _max_deg_4ws_STR_SYNC;
		case STEER_MD_CRAB:		return STEER_CRAB_MAX_DEG;
		default:				return 0.0f;
	}
}

// 제로턴 바퀴 각 : 바퀴가 차량 중심을 도는 원의 접선 = atan(L / T)  (L = T 이면 45 도)
float Get_Zero_Turn_Deg_STR_SYNC(void)
{
	return atanf(STR_SYNC_WHEEL_BASE_MM / STR_SYNC_TRACK_WIDTH_MM) * STR_SYNC_RAD2DEG;
}

// 셀프 파킹 바퀴 각 : 바퀴가 차량 중심을 향함 (X 자) = atan(T / L) = 90 - 제로턴 각  (L = T 이면 45 도)
float Get_Self_Parking_Deg_STR_SYNC(void)
{
	return atanf(STR_SYNC_TRACK_WIDTH_MM / STR_SYNC_WHEEL_BASE_MM) * STR_SYNC_RAD2DEG;
}

// 조향 모드 + 대표각 -> 바퀴별 각 (FL, FR, RL, RR), 오른쪽 +
//  전륜 : FL · FR 아커만 2륜, RL · RR 0           (우회전 = FR 안쪽)
//  후륜 : RL · RR = -(아커만 2륜), FL · FR 0      (우회전 = RR 안쪽, 뒤 바퀴는 반대 방향)
//  역위상 : FL · FR 아커만 4륜, RL · RR = 앞의 반대
//  크랩 : 4 바퀴 = 대표각 (R 반전은 Calc_Steer_Target_Deg 에서)
//  제로턴 : FL +z, FR -z, RL -z, RR +z (z = atan(L/T)) / 셀프 파킹 : FL -P, FR +P, RL +P, RR -P (P = atan(T/L))
void Calc_Wheel_Deg_STR_SYNC(uint8_t steer_mode, float deg, float whl_deg[PROC_CH_CNT])
{
	float inner, outer, left, right, z, p;
	uint8_t is_4ws = (steer_mode == STEER_MD_OPPOSITE) ? true : false;

	whl_deg[PROC_CH_FL] = 0.0f;
	whl_deg[PROC_CH_FR] = 0.0f;
	whl_deg[PROC_CH_RL] = 0.0f;
	whl_deg[PROC_CH_RR] = 0.0f;

	if(IS_Ackermann_Mode_STR_SYNC(steer_mode) == true)
	{
		Calc_Ackermann_Deg_STR_SYNC(deg, is_4ws, &inner, &outer);
		if(deg >= 0.0f)	{left = outer;		right = inner;}		// 우회전 : 오른쪽이 안쪽
		else			{left = -inner;		right = -outer;}	// 좌회전 : 왼쪽이 안쪽

		switch(steer_mode)
		{
			case STEER_MD_FRONT:
				whl_deg[PROC_CH_FL] = left;
				whl_deg[PROC_CH_FR] = right;
				break;
			case STEER_MD_REAR:
				whl_deg[PROC_CH_RL] = -left;
				whl_deg[PROC_CH_RR] = -right;
				break;
			default:	// STEER_MD_OPPOSITE
				whl_deg[PROC_CH_FL] = left;
				whl_deg[PROC_CH_FR] = right;
				whl_deg[PROC_CH_RL] = -left;
				whl_deg[PROC_CH_RR] = -right;
				break;
		}
		return;
	}

	switch(steer_mode)
	{
		case STEER_MD_CRAB:
			whl_deg[PROC_CH_FL] = deg;
			whl_deg[PROC_CH_FR] = deg;
			whl_deg[PROC_CH_RL] = deg;
			whl_deg[PROC_CH_RR] = deg;
			break;
		case STEER_MD_ZERO_TURN:
			z = Get_Zero_Turn_Deg_STR_SYNC();
			whl_deg[PROC_CH_FL] = z;
			whl_deg[PROC_CH_FR] = -z;
			whl_deg[PROC_CH_RL] = -z;
			whl_deg[PROC_CH_RR] = z;
			break;
		case STEER_MD_SELF_PARKING:
			p = Get_Self_Parking_Deg_STR_SYNC();
			whl_deg[PROC_CH_FL] = -p;
			whl_deg[PROC_CH_FR] = p;
			whl_deg[PROC_CH_RL] = p;
			whl_deg[PROC_CH_RR] = -p;
			break;
		default:
			break;
	}
}

// 구동 바퀴 속도 비율 (차량 중심 속도 x 비율 = 바퀴 속도) : 바퀴 ~ 회전 중심 거리 / 차량 중심 ~ 회전 중심 거리
//  참고 M26016 VCU Calc_Wheel_Speed_Limits (R = L / tan, 좌우 (R +- T/2) / R) 를 바퀴 위치 기준으로 계산
//  회전 중심 (x, y) : 전륜 (-L/2, L/tan d), 후륜 (+L/2, L/tan d), 역위상 (0, (L/2)/tan d)   (y 부호 = 회전 방향)
//  휠 암은 반영하지 않음 (이 차량 0)
void Calc_Wheel_Spd_Ratio_STR_SYNC(uint8_t steer_mode, float deg, float ratio[PROC_CH_CNT])
{
	static const float whl_x[PROC_CH_CNT] = { 0.5f,  0.5f, -0.5f, -0.5f};		// x L 배
	static const float whl_y[PROC_CH_CNT] = {-0.5f,  0.5f, -0.5f,  0.5f};		// x T 배
	float icr_x, icr_y, t, dc, dx, dy;
	uint8_t ch;

	for(ch = 0; ch < PROC_CH_CNT; ch++)	{ratio[ch] = 1.0f;}

	if(steer_mode == STEER_MD_SELF_PARKING)
	{
		for(ch = 0; ch < PROC_CH_CNT; ch++)	{ratio[ch] = 0.0f;}
		return;
	}
	if((IS_Ackermann_Mode_STR_SYNC(steer_mode) != true) || (Abs_STR_SYNC(deg) < 0.01f))	{return;}

	t = tanf(Clamp_STR_SYNC(deg, -89.0f, 89.0f) * STR_SYNC_DEG2RAD);
	switch(steer_mode)
	{
		case STEER_MD_FRONT:	icr_x = -0.5f * STR_SYNC_WHEEL_BASE_MM;	icr_y = STR_SYNC_WHEEL_BASE_MM / t;			break;
		case STEER_MD_REAR:		icr_x = 0.5f * STR_SYNC_WHEEL_BASE_MM;	icr_y = STR_SYNC_WHEEL_BASE_MM / t;			break;
		default:				icr_x = 0.0f;							icr_y = 0.5f * STR_SYNC_WHEEL_BASE_MM / t;	break;
	}

	dc = sqrtf((icr_x * icr_x) + (icr_y * icr_y));
	if(dc < 1.0f)	{return;}

	for(ch = 0; ch < PROC_CH_CNT; ch++)
	{
		dx = (whl_x[ch] * STR_SYNC_WHEEL_BASE_MM) - icr_x;
		dy = (whl_y[ch] * STR_SYNC_TRACK_WIDTH_MM) - icr_y;
		ratio[ch] = sqrtf((dx * dx) + (dy * dy)) / dc;
	}
}


/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// 프로파일
/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// 사다리꼴 한 주기 : 남은 거리에서 감속도로 멈출 수 있는 속도 이하로, 가속도 / 감속도로 속도를 바꾼 뒤 위치 이동
//  반대 방향으로 움직이는 중이면 먼저 감속 (참고 M25035 ECM_Return_Step_Angle)
static void Step_Profile_STR_SYNC(float target, float *pos, float *vel, float vmax, float acc, float dec, float dt)
{
	float err = target - *pos;
	float stop_v = sqrtf(2.0f * dec * Abs_STR_SYNC(err));
	float want = (stop_v < vmax) ? stop_v : vmax;
	float rate, change, move;

	if(err < 0.0f)	{want = -want;}

	// 속도 크기를 줄이거나 방향이 반대면 감속도, 아니면 가속도
	rate = (((*vel) * want < 0.0f) || (Abs_STR_SYNC(want) < Abs_STR_SYNC(*vel))) ? dec : acc;
	change = Clamp_STR_SYNC(want - (*vel), -rate * dt, rate * dt);
	*vel += change;

	move = (*vel) * dt;
	if((err * move >= 0.0f) && (Abs_STR_SYNC(move) >= Abs_STR_SYNC(err)))
	{
		*pos = target;
		*vel = 0.0f;
	}
	else
	{
		*pos += move;
	}
}

static float Lim_STR_SYNC(float v, float def)	{return (v > 0.0f) ? v : def;}


/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// 처리
/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

static uint8_t Get_Ready_Mask_STR_SYNC(void)
{
	uint8_t ch, mask = 0;

	for(ch = 0; ch < PROC_CH_CNT; ch++)
	{
		if((IS_Ready_STR_CH(ch) == true) && (IS_Homed_STR_CH(ch) == true) && (IS_Angle_Valid_STR_CH(ch) == true))
		{
			mask |= (uint8_t)(1U << ch);
		}
	}
	return mask;
}

// MOVE 시작 : from_feedback = 1 이면 시작 각 = 현재 바퀴 각 (시작 · 준비 바퀴 변경), 0 이면 마지막 명령 각 (모드 변경)
static void Start_Move_STR_SYNC(uint8_t from_feedback)
{
	uint8_t ch;
	float d;

	_mode_STR_SYNC = _cmd_mode_STR_SYNC;
	_mv_rep_goal_STR_SYNC = IS_Track_Mode_STR_SYNC(_mode_STR_SYNC) ?
			Clamp_STR_SYNC(_cmd_deg_STR_SYNC, -Get_Max_Deg_STR_SYNC(_mode_STR_SYNC), Get_Max_Deg_STR_SYNC(_mode_STR_SYNC)) : 0.0f;
	Calc_Wheel_Deg_STR_SYNC(_mode_STR_SYNC, _mv_rep_goal_STR_SYNC, _mv_goal_STR_SYNC);

	_mv_dist_STR_SYNC = 0.0f;
	for(ch = 0; ch < PROC_CH_CNT; ch++)
	{
		if(from_feedback == true)	{_whl_deg_STR_SYNC[ch] = Get_Angle_Deg_STR_CH(ch);}
		_mv_start_STR_SYNC[ch] = _whl_deg_STR_SYNC[ch];

		if((_ready_mask_STR_SYNC & (1U << ch)) == 0U)	{continue;}
		d = Abs_STR_SYNC(_mv_goal_STR_SYNC[ch] - _mv_start_STR_SYNC[ch]);
		if(d > _mv_dist_STR_SYNC)	{_mv_dist_STR_SYNC = d;}
	}
	_mv_pos_STR_SYNC = 0.0f;
	_mv_dps_STR_SYNC = 0.0f;
	_mv_done_STR_SYNC = false;
	_rep_dps_STR_SYNC = 0.0f;
	_state_STR_SYNC = STR_SYNC_STATE_MOVE;
}

// MOVE 한 주기 : 가장 먼 바퀴 기준 프로파일, 바퀴별 비율 = 이동 거리 / 가장 먼 거리
static void Run_Move_STR_SYNC(float dt, float whl_dps[PROC_CH_CNT], float whl_acc[PROC_CH_CNT], float whl_dec[PROC_CH_CNT])
{
	float vmax = Lim_STR_SYNC(_lim_dps_STR_SYNC, STR_SYNC_DEF_DPS);
	float acc = Lim_STR_SYNC(_lim_acc_STR_SYNC, STR_SYNC_DEF_ACC_DPS2);
	float dec = Lim_STR_SYNC(_lim_dec_STR_SYNC, STR_SYNC_DEF_DEC_DPS2);
	float frac = 1.0f, r;
	uint8_t ch;

	if(vmax > STR_SYNC_WHL_MAX_DPS)	{vmax = STR_SYNC_WHL_MAX_DPS;}

	if(_mv_dist_STR_SYNC > STR_SYNC_DONE_DEG)
	{
		Step_Profile_STR_SYNC(_mv_dist_STR_SYNC, &_mv_pos_STR_SYNC, &_mv_dps_STR_SYNC, vmax, acc, dec, dt);
		frac = _mv_pos_STR_SYNC / _mv_dist_STR_SYNC;
	}
	else
	{
		_mv_pos_STR_SYNC = _mv_dist_STR_SYNC;
		_mv_dps_STR_SYNC = 0.0f;
	}

	for(ch = 0; ch < PROC_CH_CNT; ch++)
	{
		_whl_deg_STR_SYNC[ch] = _mv_start_STR_SYNC[ch] + ((_mv_goal_STR_SYNC[ch] - _mv_start_STR_SYNC[ch]) * frac);
		r = (_mv_dist_STR_SYNC > STR_SYNC_DONE_DEG) ? (Abs_STR_SYNC(_mv_goal_STR_SYNC[ch] - _mv_start_STR_SYNC[ch]) / _mv_dist_STR_SYNC) : 0.0f;
		whl_dps[ch] = Abs_STR_SYNC(_mv_dps_STR_SYNC) * r;
		whl_acc[ch] = acc * r;
		whl_dec[ch] = dec * r;
	}
	_rep_deg_STR_SYNC = _mv_rep_goal_STR_SYNC * frac;		// 구동 속도 비율용 (근사)

	if(_mv_pos_STR_SYNC >= _mv_dist_STR_SYNC)
	{
		_mv_done_STR_SYNC = true;
		if(IS_Track_Mode_STR_SYNC(_mode_STR_SYNC) == true)
		{
			_rep_deg_STR_SYNC = _mv_rep_goal_STR_SYNC;
			_rep_dps_STR_SYNC = 0.0f;
			_state_STR_SYNC = STR_SYNC_STATE_TRACK;
		}
	}
}

// 바퀴별 비율 |d바퀴각 / d대표각| (중앙 차분)
static void Calc_Wheel_Rate_STR_SYNC(uint8_t steer_mode, float deg, float rate[PROC_CH_CNT])
{
	float hi[PROC_CH_CNT], lo[PROC_CH_CNT];
	uint8_t ch;

	Calc_Wheel_Deg_STR_SYNC(steer_mode, deg + STR_SYNC_RATIO_H_DEG, hi);
	Calc_Wheel_Deg_STR_SYNC(steer_mode, deg - STR_SYNC_RATIO_H_DEG, lo);
	for(ch = 0; ch < PROC_CH_CNT; ch++)
	{
		rate[ch] = Abs_STR_SYNC(hi[ch] - lo[ch]) / (2.0f * STR_SYNC_RATIO_H_DEG);
	}
}

// TRACK 한 주기 : 대표각 프로파일 -> 아커만 -> 바퀴별 비율로 각속도 · 각가감속도
static void Run_Track_STR_SYNC(float dt, float whl_dps[PROC_CH_CNT], float whl_acc[PROC_CH_CNT], float whl_dec[PROC_CH_CNT])
{
	float max_deg = Get_Max_Deg_STR_SYNC(_mode_STR_SYNC);
	float target = Clamp_STR_SYNC(_cmd_deg_STR_SYNC, -max_deg, max_deg);
	float vmax = Lim_STR_SYNC(_lim_dps_STR_SYNC, STR_SYNC_DEF_DPS);
	float acc = Lim_STR_SYNC(_lim_acc_STR_SYNC, STR_SYNC_DEF_ACC_DPS2);
	float dec = Lim_STR_SYNC(_lim_dec_STR_SYNC, STR_SYNC_DEF_DEC_DPS2);
	float rate[PROC_CH_CNT], rate_max = 0.0f;
	uint8_t ch;

	// 가장 빠른 바퀴가 조향 최대 각속도를 넘지 않게 대표 각속도 제한
	Calc_Wheel_Rate_STR_SYNC(_mode_STR_SYNC, _rep_deg_STR_SYNC, rate);
	for(ch = 0; ch < PROC_CH_CNT; ch++)
	{
		if((_ready_mask_STR_SYNC & (1U << ch)) == 0U)	{continue;}
		if(rate[ch] > rate_max)	{rate_max = rate[ch];}
	}
	if((rate_max > 0.0f) && ((vmax * rate_max) > STR_SYNC_WHL_MAX_DPS))	{vmax = STR_SYNC_WHL_MAX_DPS / rate_max;}

	// 1. 대표각 다음 위치
	Step_Profile_STR_SYNC(target, &_rep_deg_STR_SYNC, &_rep_dps_STR_SYNC, vmax, acc, dec, dt);

	// 2. 아커만 바퀴 각, 3. 바퀴별 비율로 각속도 · 각가감속도
	Calc_Wheel_Deg_STR_SYNC(_mode_STR_SYNC, _rep_deg_STR_SYNC, _whl_deg_STR_SYNC);
	Calc_Wheel_Rate_STR_SYNC(_mode_STR_SYNC, _rep_deg_STR_SYNC, rate);
	for(ch = 0; ch < PROC_CH_CNT; ch++)
	{
		whl_dps[ch] = Abs_STR_SYNC(_rep_dps_STR_SYNC) * rate[ch];
		whl_acc[ch] = acc * rate[ch];
		whl_dec[ch] = dec * rate[ch];
	}
}

// 송신 값 정리 : 하한 (0 = 조향 API 기본값이라 보내지 않음), 가감속 단위 자름 (값이 바뀔 때만 RPDO2 송신)
static float Out_Dps_STR_SYNC(float v)
{
	if(v < STR_SYNC_MIN_DPS)		{v = STR_SYNC_MIN_DPS;}
	if(v > STR_SYNC_WHL_MAX_DPS)	{v = STR_SYNC_WHL_MAX_DPS;}
	return v;
}
static float Out_Acc_STR_SYNC(float v)
{
	v = (float)((int32_t)((v / STR_SYNC_ACC_STEP_DPS2) + 0.5f)) * STR_SYNC_ACC_STEP_DPS2;
	if(v < STR_SYNC_MIN_ACC_DPS2)	{v = STR_SYNC_MIN_ACC_DPS2;}
	return v;
}

static void Proc_STR_SYNC(void)
{
	pst_proc_steer steer = &proc_comm.steer;
	float whl_dps[PROC_CH_CNT], whl_acc[PROC_CH_CNT], whl_dec[PROC_CH_CNT];
	uint32_t get_tick = HAL_GetTick();
	uint32_t diff_time;
	uint8_t mask, ch;
	float dt;

	if(_is_cmd_STR_SYNC != true)	{return;}

	// 조향 준비된 바퀴 : 바뀌면 현재 바퀴 각에서 다시 시작
	mask = Get_Ready_Mask_STR_SYNC();
	if(mask == 0U)
	{
		_ready_mask_STR_SYNC = 0U;
		_state_STR_SYNC = STR_SYNC_STATE_NONE;
		return;
	}

	diff_time = CAL_DIFF_TIMER_TICK(_run_tick_STR_SYNC, get_tick);
	_run_tick_STR_SYNC = get_tick;

	if((_state_STR_SYNC == STR_SYNC_STATE_NONE) || (mask != _ready_mask_STR_SYNC))
	{
		_ready_mask_STR_SYNC = mask;
		Start_Move_STR_SYNC(true);
		diff_time = 0U;
	}
	else if(_cmd_mode_STR_SYNC != _mode_STR_SYNC)
	{
		Start_Move_STR_SYNC(false);
	}

	if(diff_time > STR_SYNC_DT_MAX_MS)	{diff_time = STR_SYNC_DT_MAX_MS;}
	dt = (float)diff_time * 0.001f;

	if(_state_STR_SYNC == STR_SYNC_STATE_TRACK)	{Run_Track_STR_SYNC(dt, whl_dps, whl_acc, whl_dec);}
	else										{Run_Move_STR_SYNC(dt, whl_dps, whl_acc, whl_dec);}

	// 4. 송신 (준비된 바퀴만)
	for(ch = 0; ch < PROC_CH_CNT; ch++)
	{
		if((_ready_mask_STR_SYNC & (1U << ch)) == 0U)	{continue;}

		steer->whl_deg_cmd[ch] = _whl_deg_STR_SYNC[ch];
		steer->whl_dps_cmd[ch] = Out_Dps_STR_SYNC(whl_dps[ch]);
		steer->whl_acc_dps2_cmd[ch] = Out_Acc_STR_SYNC(whl_acc[ch]);
		steer->whl_dec_dps2_cmd[ch] = Out_Acc_STR_SYNC(whl_dec[ch]);

		(void)Ctrl_Set_Limit_STR_CH(ch, steer->whl_acc_dps2_cmd[ch], steer->whl_dec_dps2_cmd[ch]);
		(void)Ctrl_Steer_STR_CH(ch, steer->whl_deg_cmd[ch], steer->whl_dps_cmd[ch]);
	}

	// 구동 바퀴 속도 비율 (현재 명령 대표각 기준)
	steer->deg_cmd = _rep_deg_STR_SYNC;
	Calc_Wheel_Spd_Ratio_STR_SYNC(_mode_STR_SYNC, _rep_deg_STR_SYNC, steer->whl_spd_ratio);
	steer->cmd_tick = get_tick;
}


void Initialize_STR_SYNC(void)
{
	uint8_t ch;

	_max_deg_2ws_STR_SYNC = Calc_Max_Deg_STR_SYNC(false);
	_max_deg_4ws_STR_SYNC = Calc_Max_Deg_STR_SYNC(true);

	_is_cmd_STR_SYNC = false;
	_cmd_mode_STR_SYNC = STEER_MD_FRONT;
	_cmd_deg_STR_SYNC = 0.0f;
	_lim_dps_STR_SYNC = 0.0f;
	_lim_acc_STR_SYNC = 0.0f;
	_lim_dec_STR_SYNC = 0.0f;

	_state_STR_SYNC = STR_SYNC_STATE_NONE;
	_mode_STR_SYNC = STEER_MD_FRONT;
	_ready_mask_STR_SYNC = 0U;
	_run_tick_STR_SYNC = HAL_GetTick();
	_rep_deg_STR_SYNC = 0.0f;
	_rep_dps_STR_SYNC = 0.0f;
	_mv_done_STR_SYNC = false;
	for(ch = 0; ch < PROC_CH_CNT; ch++)
	{
		_whl_deg_STR_SYNC[ch] = 0.0f;
		proc_comm.steer.whl_spd_ratio[ch] = 1.0f;
	}

	_STEP_Active_STR_SYNC = STEP0;
	Set_Wait_Time_Active_STR_SYNC(STR_SYNC_PERIOD_MS);
}

void Processor_STR_SYNC(void)
{
	switch(_STEP_Active_STR_SYNC)
	{
		case STEP0:
			{
				//Tiemer Waite//
				if(TIMER_END != Check_Wait_Time_Active_STR_SYNC())	{	break;	}

				Proc_STR_SYNC();

				Set_Wait_Time_Active_STR_SYNC(STR_SYNC_PERIOD_MS);
			}
			break;
		default:
			{
				_STEP_Active_STR_SYNC = STEP0;
			}
			break;
	}
}


/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// 명령 API · 상태
/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// 조향 모드 + 대표각 목표 (매 루프 호출 가능). 대표각은 모드별 최대(Get_Max_Deg_STR_SYNC)로 제한해 사용
void Ctrl_Steer_STR_SYNC(uint8_t steer_mode, float deg)
{
	_cmd_mode_STR_SYNC = steer_mode;
	_cmd_deg_STR_SYNC = deg;
	_is_cmd_STR_SYNC = true;
}

// 대표각 각속도 deg/s · 각가감속도 deg/s^2 (0 = 기본값). 바퀴 값 = 대표값 x 바퀴별 비율
void Ctrl_Set_Limit_STR_SYNC(float dps, float acc_dps2, float dec_dps2)
{
	_lim_dps_STR_SYNC = (dps > 0.0f) ? dps : 0.0f;
	_lim_acc_STR_SYNC = (acc_dps2 > 0.0f) ? acc_dps2 : 0.0f;
	_lim_dec_STR_SYNC = (dec_dps2 > 0.0f) ? dec_dps2 : 0.0f;
}

// 동기 명령 해제 : 송신 멈춤 (Individual 바퀴별 직접 명령). 다음 Ctrl_Steer_STR_SYNC 는 현재 바퀴 각에서 다시 시작
void Ctrl_Release_STR_SYNC(void)
{
	_is_cmd_STR_SYNC = false;
	_state_STR_SYNC = STR_SYNC_STATE_NONE;
	_ready_mask_STR_SYNC = 0U;
}

// 마지막 입력 명령 (Ctrl_Steer_STR_SYNC) : 반환 true = 입력 있음 (EMS 해제 후 복귀용)
uint8_t Get_Cmd_STR_SYNC(uint8_t *steer_mode, float *deg)
{
	*steer_mode = _cmd_mode_STR_SYNC;
	*deg = _cmd_deg_STR_SYNC;
	return _is_cmd_STR_SYNC;
}

// 명령 목표 도착 (TRACK : 대표각 = 목표 · 정지, MOVE : 고정 각 모드 이동 끝). 실제 바퀴 각은 IS_Steer_Aligned 로 확인
uint8_t IS_Done_STR_SYNC(void)
{
	float max_deg, target;

	if(_state_STR_SYNC == STR_SYNC_STATE_TRACK)
	{
		if(_cmd_mode_STR_SYNC != _mode_STR_SYNC)	{return false;}
		max_deg = Get_Max_Deg_STR_SYNC(_mode_STR_SYNC);
		target = Clamp_STR_SYNC(_cmd_deg_STR_SYNC, -max_deg, max_deg);
		return ((Abs_STR_SYNC(target - _rep_deg_STR_SYNC) <= STR_SYNC_DONE_DEG) && (_rep_dps_STR_SYNC == 0.0f)) ? true : false;
	}
	if(_state_STR_SYNC == STR_SYNC_STATE_MOVE)
	{
		return ((_mv_done_STR_SYNC == true) && (_cmd_mode_STR_SYNC == _mode_STR_SYNC)) ? true : false;
	}
	return false;
}

uint8_t Get_State_STR_SYNC(void)
{
	return _state_STR_SYNC;
}
