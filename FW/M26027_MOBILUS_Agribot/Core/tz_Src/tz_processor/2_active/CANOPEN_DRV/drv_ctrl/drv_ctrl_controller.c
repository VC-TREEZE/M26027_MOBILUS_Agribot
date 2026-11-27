#include "drv_ctrl_core.h"


DrvCtrlInput_t  drvc_in;
DrvCtrlOutput_t drvc_out;

#ifndef PI
#define PI 		(3.14159265358979323846f)
#endif

// 내부 상태
static uint8_t _st = DRVC_ST_INIT;
static uint8_t _standstill = 1;
static uint32_t _still_ms = 0;					// 정지 속도 미만 유지 시간
static uint8_t _emg_latched = 0;

static uint8_t _v_init = 0;
static float _v_lpf = 0.0f;
static float _v_prev = 0.0f;
static float _acc_lpf = 0.0f;

static float _tq[DRVC_WHEEL_CNT];				// 변화율 제한 후 토크 출력 (A, 차량 전진 = +)
static float _spd_target_mps = 0.0f;			// 속도 모드 목표 (변화율 제한 후)

static int32_t _hold_pos0[DRVC_WHEEL_CNT];		// HOLD 진입 위치
static float _hold_i[DRVC_WHEEL_CNT];			// HOLD 적분 (경사 부하)
static uint32_t _park_ms = 0;					// P단 HOLD 안정 유지 시간
static uint8_t _park_inhibit = 0;				// PARK 중 밀림 발생 -> P단 해제 전까지 HOLD(토크 유지) 고정

static float _hill_a[DRVC_WHEEL_CNT];			// 언덕 출발 보조 토크 (HOLD 출력 저장)
static uint8_t _hill_active = 0;
static uint32_t _hill_ms = 0;					// 보조 시작 후 시간
static uint32_t _hill_fade_ms = 0;				// 주행 판정 후 시간

static float _decel_i = 0.0f;					// 감속도 피드백 적분

static uint8_t _hold_active = 0;				// 직전 주기 HOLD 제어 출력 여부
static uint8_t _spd_active = 0;					// 직전 주기 속도 모드 출력 여부
static uint8_t _wheel_lost[DRVC_WHEEL_CNT];		// 통신 단절 바퀴 (재연결 시 기준 위치 재설정)


/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// 유틸리티

static float Clamp(float value, float min, float max)
{
	if(value > max) return max;
	if(value < min) return min;
	return value;
}

static float Abs(float value)
{
	return (value < 0.0f) ? -value : value;
}

static float Sign(float value)
{
	return (value < 0.0f) ? -1.0f : 1.0f;
}

static float Slew(float cur, float target, float step)
{
	if(target > cur + step)	return cur + step;
	if(target < cur - step)	return cur - step;
	return target;
}

static int16_t Amp_To_001A(float a)
{
	float v = Clamp(a * 100.0f, -(float)CANOPEN_DRV_TORQUE_CMD_MAX, (float)CANOPEN_DRV_TORQUE_CMD_MAX);
	return (int16_t)((v >= 0.0f) ? (v + 0.5f) : (v - 0.5f));
}

// m/s -> 속도 지령 0.1Hz (int16 범위 제한, 변환은 Drv_Mps_To_01Hz)
static int16_t Mps_To_Cmd_01Hz(float mps)
{
	int32_t c = Drv_Mps_To_01Hz(mps);
	if(c > INT16_MAX)	{c = INT16_MAX;}
	if(c < -INT16_MAX)	{c = -INT16_MAX;}
	return (int16_t)c;
}


/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// Reset

void Drv_Ctrl_Reset(void)
{
	uint8_t w;

	_st = DRVC_ST_INIT;
	_standstill = 1;
	_still_ms = 0;
	_emg_latched = 0;
	_v_init = 0;
	_v_lpf = 0.0f;
	_v_prev = 0.0f;
	_acc_lpf = 0.0f;
	_spd_target_mps = 0.0f;
	_park_ms = 0;
	_park_inhibit = 0;
	_hill_active = 0;
	_hill_ms = 0;
	_hill_fade_ms = 0;
	_decel_i = 0.0f;
	_hold_active = 0;
	_spd_active = 0;

	for(w = 0; w < DRVC_WHEEL_CNT; w++)
	{
		_tq[w] = 0.0f;
		_hold_pos0[w] = 0;
		_hold_i[w] = 0.0f;
		_hill_a[w] = 0.0f;
		_wheel_lost[w] = 0;
	}
	memset(&drvc_out, 0, sizeof(drvc_out));
}


/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// 상태 판단

// 차속 / 가속도 / 정지 판정
static void Update_Vehicle_State(const DrvCtrlInput_t *in, float dt, float v_raw)
{
	if(_v_init == 0)
	{
		_v_lpf = v_raw;
		_v_prev = v_raw;
		_acc_lpf = 0.0f;
		_v_init = 1;
	}
	_v_lpf += DRVC_SPEED_LPF_ALPHA * (v_raw - _v_lpf);

	float acc = (_v_lpf - _v_prev) / dt;
	_acc_lpf += DRVC_ACC_LPF_ALPHA * (acc - _acc_lpf);
	_v_prev = _v_lpf;

	float abs_v = Abs(_v_lpf);
	if(abs_v < DRVC_V_HOLD_ENTER_MPS)
	{
		_still_ms += (uint32_t)(dt * 1000.0f);
		if(_still_ms >= DRVC_HOLD_ENTER_MS)	{_standstill = 1;}
	}
	else
	{
		_still_ms = 0;
	}
	if(abs_v > DRVC_V_MOVE_MPS)	{_standstill = 0;}
}

// HOLD 진입 : 현재 위치를 기준으로 잡고 적분을 직전 토크로 시작 (무충격)
static void Hold_Enter(const DrvCtrlInput_t *in)
{
	uint8_t w;
	for(w = 0; w < DRVC_WHEEL_CNT; w++)
	{
		_hold_pos0[w] = in->wheel[w].position;
		_hold_i[w] = Clamp(_tq[w], -DRVC_HOLD_I_MAX_A, DRVC_HOLD_I_MAX_A);
	}
	_park_ms = 0;
}

// 위치 오차 (차량 전진 = +, 기준 위치보다 뒤로 밀리면 + -> 전진 토크)
static float Hold_Error(const DrvCtrlInput_t *in, uint8_t w)
{
	return (float)(_hold_pos0[w] - in->wheel[w].position);
}

static uint8_t Select_State(const DrvCtrlInput_t *in, float gear_dir, float thr, float brk_eff)
{
	uint8_t drive_req = ((gear_dir != 0.0f) && (thr > 0.0f) && (brk_eff <= 0.0f)) ? 1 : 0;
	uint8_t w;

	if(in->gear != DRVC_GEAR_P)	{_park_inhibit = 0;}
	if(_emg_latched)	{return DRVC_ST_EMG;}

	if(_standstill)
	{
		if(drive_req)	{return DRVC_ST_DRIVE;}

#if (DRVC_NEUTRAL_HOLD == 0)
		if(in->gear == DRVC_GEAR_N)	{return DRVC_ST_NEUTRAL;}
#endif
		if(in->gear == DRVC_GEAR_P)
		{
			if(_st == DRVC_ST_PARK)
			{
				// 자가잠금 전류로 못 버티고 밀리면 HOLD(토크 유지)로 복귀
				for(w = 0; w < DRVC_WHEEL_CNT; w++)
				{
					if(Abs(Hold_Error(in, w)) > DRVC_ROLLBACK_CNT)
					{
						_park_inhibit = 1;
						return DRVC_ST_HOLD;
					}
				}
				return DRVC_ST_PARK;
			}
			if((_st == DRVC_ST_HOLD) && (_park_ms >= DRVC_PARK_DELAY_MS) && (_park_inhibit == 0))	{return DRVC_ST_PARK;}
		}
		return DRVC_ST_HOLD;
	}

	if(brk_eff > 0.0f)				{return DRVC_ST_BRAKE;}
	if(drive_req)					{return DRVC_ST_DRIVE;}
	if(in->gear == DRVC_GEAR_N)		{return DRVC_ST_NEUTRAL;}
	return DRVC_ST_COAST;
}


/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// 상태별 토크 계산

// 정지 유지 : 위치 PID (적분 = 경사 부하), 반환 : 밀림 여부
static uint8_t Calc_Hold(const DrvCtrlInput_t *in, DrvCtrlOutput_t *out, float dt)
{
	uint8_t w, n = 0, rollback = 0;
	float sum_i = 0.0f, sum_t = 0.0f;

	for(w = 0; w < DRVC_WHEEL_CNT; w++)
	{
		if(in->wheel[w].valid != true)	{continue;}

		float e = Hold_Error(in, w);
		if(Abs(e) > DRVC_ROLLBACK_CNT)	{rollback = 1;}
		if(Abs(e) < DRVC_HOLD_DEADBAND_CNT)	{e = 0.0f;}

		_hold_i[w] = Clamp(_hold_i[w] + (DRVC_HOLD_KI_A_PER_CNT_S * e * dt), -DRVC_HOLD_I_MAX_A, DRVC_HOLD_I_MAX_A);

		float t = (DRVC_HOLD_KP_A_PER_CNT * e) + _hold_i[w] - (DRVC_HOLD_KD_A_PER_MPS * in->wheel[w].speed_mps);
		_tq[w] = Clamp(t, -DRVC_HOLD_MAX_A, DRVC_HOLD_MAX_A);
		_hill_a[w] = _tq[w];

		out->cmd[w] = DRVC_CMD_TORQUE;
		sum_i += _hold_i[w];
		sum_t += _tq[w];
		n++;
	}
	if(n > 0)
	{
		out->slope_load_a = sum_i / (float)n;
		out->tq_hold_a = sum_t / (float)n;
	}
	return rollback;
}

// 주행 (속도 모드)
static void Calc_Drive_Speed(const DrvCtrlInput_t *in, DrvCtrlOutput_t *out, float dt, float gear_dir, float thr, uint8_t entry)
{
	uint8_t w;
	float vmax = (gear_dir > 0.0f) ? DRVC_SPEED_MAX_FWD_MPS : DRVC_SPEED_MAX_REV_MPS;
	float target = gear_dir * (thr / 100.0f) * vmax;

	if(entry)	{_spd_target_mps = _v_lpf;}		// 속도 모드 진입 : 현재 차속부터 시작
	_spd_target_mps = Slew(_spd_target_mps, target, DRVC_SPEED_SLEW_MPS2 * dt);

	int16_t c = Mps_To_Cmd_01Hz(_spd_target_mps);
	for(w = 0; w < DRVC_WHEEL_CNT; w++)
	{
		if(in->wheel[w].valid != true)	{continue;}
		out->cmd[w] = DRVC_CMD_SPEED;
		out->value[w] = c;
	}
}

// 주행 (토크 모드) : 가속 토크 + 과속 감소 + 밀림 보상 + 언덕 출발 보조
static void Calc_Drive_Torque(const DrvCtrlInput_t *in, DrvCtrlOutput_t *out, float dt, float gear_dir, float thr)
{
	uint8_t w;
	float imax = (gear_dir > 0.0f) ? DRVC_DRIVE_MAX_A : DRVC_DRIVE_REV_MAX_A;
	float vmax = (gear_dir > 0.0f) ? DRVC_SPEED_MAX_FWD_MPS : DRVC_SPEED_MAX_REV_MPS;
	float v_dir = _v_lpf * gear_dir;						// 기어 방향 속도 (+ = 정상 진행)
	float t_drv = gear_dir * (thr / 100.0f) * imax;

	// 최대 속도 초과 구간 구동 토크 감소
	if(v_dir > vmax)
	{
		t_drv *= Clamp(1.0f - ((v_dir - vmax) / DRVC_OVERSPEED_MARGIN_MPS), 0.0f, 1.0f);
	}

	// 밀림 보상 : 기어 반대 방향으로 밀리는 중 (DRVC_V_DIR_CONFLICT_MPS 이상이면 BRAKE 상태로 넘어감)
	float t_rb = 0.0f;
	if(v_dir < 0.0f)
	{
		t_rb = gear_dir * Clamp(DRVC_K_ROLLBACK_A_PER_MPS * (-v_dir), 0.0f, DRVC_ROLLBACK_MAX_A);
	}

	// 언덕 출발 보조 : HOLD 토크를 바닥값으로 유지하다 주행 판정 후 페이드
	float hill_factor = 0.0f;
#if (DRVC_HILL_ASSIST_ENABLE == 1)
	if(_hill_active)
	{
		uint32_t dt_ms = (uint32_t)(dt * 1000.0f);
		_hill_ms += dt_ms;
		if(v_dir > DRVC_V_MOVE_MPS)	{_hill_fade_ms += dt_ms;}

		hill_factor = 1.0f - ((float)_hill_fade_ms / (float)DRVC_HILL_FADE_MS);
		if((hill_factor <= 0.0f) || (_hill_ms >= DRVC_HILL_MAX_MS))
		{
			hill_factor = 0.0f;
			_hill_active = 0;
		}
	}
#endif

	for(w = 0; w < DRVC_WHEEL_CNT; w++)
	{
		if(in->wheel[w].valid != true)	{continue;}

		float target = t_drv + t_rb;
		float floor_a = _hill_a[w] * hill_factor;
		if((gear_dir > 0.0f) && (target < floor_a))	{target = floor_a;}
		if((gear_dir < 0.0f) && (target > floor_a))	{target = floor_a;}

		// 제동 역토크가 남아 있으면 제동 변화율로 빠르게 해제, 이후 구동 변화율
		float rate = ((_tq[w] * gear_dir) < 0.0f) ? DRVC_BRK_RATE_A_S : DRVC_DRIVE_RATE_A_S;
		_tq[w] = Slew(_tq[w], target, rate * dt);
		if(floor_a * gear_dir > _tq[w] * gear_dir)	{_tq[w] = floor_a;}		// 보조 토크는 변화율 제한 없이 유지

		out->cmd[w] = DRVC_CMD_TORQUE;
	}
	out->tq_drive_a = t_drv + t_rb;
}

// 가속 해제 주행 : 약한 회생 역토크
static void Calc_Coast(const DrvCtrlInput_t *in, DrvCtrlOutput_t *out, float dt, float k, float max_a)
{
	uint8_t w;
	for(w = 0; w < DRVC_WHEEL_CNT; w++)
	{
		if(in->wheel[w].valid != true)	{continue;}

		float v = in->wheel[w].speed_mps;
		float target = -Sign(v) * Clamp(k * Abs(v), 0.0f, max_a);
		_tq[w] = Slew(_tq[w], target, DRVC_COAST_RATE_A_S * dt);
		out->cmd[w] = DRVC_CMD_TORQUE;
	}
}

// 역토크 제동 : 브레이크% + 속도 감쇠 + 감속도 피드백 + 경사 보상
static void Calc_Brake(const DrvCtrlInput_t *in, DrvCtrlOutput_t *out, float dt, float brk_pct, float t_slope)
{
	uint8_t w;
	float pct = Clamp(brk_pct / 100.0f, 0.0f, 1.0f);
	float t_fb = 0.0f;

#if (DRVC_DECEL_FB_ENABLE == 1)
	{
		float decel_target = pct * DRVC_DECEL_MAX_MPS2;
		float decel_meas = -_acc_lpf * Sign(_v_lpf);		// 진행 방향 감속도 (+)
		float err = decel_target - decel_meas;
		_decel_i = Clamp(_decel_i + (DRVC_DECEL_KI_A * err * dt), -DRVC_DECEL_I_MAX_A, DRVC_DECEL_I_MAX_A);
		t_fb = (DRVC_DECEL_KP_A * err) + _decel_i;
	}
#endif

	float sum = 0.0f;
	uint8_t n = 0;
	for(w = 0; w < DRVC_WHEEL_CNT; w++)
	{
		if(in->wheel[w].valid != true)	{continue;}

		float v = in->wheel[w].speed_mps;
		float av = Abs(v);
		// 바퀴 속도가 거의 0이면 차량 진행 방향 기준
		float dir = (av > (DRVC_V_HOLD_ENTER_MPS * 0.5f)) ? Sign(v) : Sign(_v_lpf);
		float fade = (av >= DRVC_BRK_FADE_MPS) ? 1.0f : Clamp(av / DRVC_BRK_FADE_MPS, DRVC_BRK_FADE_MIN, 1.0f);

		float mag = (DRVC_BRK_MAX_A * pct * fade) + (DRVC_K_BRK_DAMP_A_PER_MPS * av) + t_fb;
		mag = Clamp(mag, 0.0f, DRVC_EMG_BRK_A);

		float target = (-dir * mag) + t_slope;
		_tq[w] = Slew(_tq[w], target, DRVC_BRK_RATE_A_S * dt);
		out->cmd[w] = DRVC_CMD_TORQUE;

		sum += -dir * mag;
		n++;
	}
	if(n > 0)	{out->tq_brake_a = sum / (float)n;}
}

// 비상 정지 : 최대 역토크 (피드백 없는 바퀴는 드라이버 비상제동 0x11)
static void Calc_Emg(const DrvCtrlInput_t *in, DrvCtrlOutput_t *out, float dt)
{
	uint8_t w;
	for(w = 0; w < DRVC_WHEEL_CNT; w++)
	{
		if(in->wheel[w].valid != true)
		{
			out->cmd[w] = DRVC_CMD_EMG_STOP;
			continue;
		}
		float v = in->wheel[w].speed_mps;
		float dir = (Abs(v) > (DRVC_V_HOLD_ENTER_MPS * 0.5f)) ? Sign(v) : Sign(_v_lpf);
		_tq[w] = Slew(_tq[w], -dir * DRVC_EMG_BRK_A, DRVC_EMG_RATE_A_S * dt);
		out->cmd[w] = DRVC_CMD_TORQUE;
	}
	out->tq_brake_a = -Sign(_v_lpf) * DRVC_EMG_BRK_A;
}


/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// Update (10ms)

void Drv_Ctrl_Update(const DrvCtrlInput_t *in, DrvCtrlOutput_t *out)
{
	uint8_t w, n = 0;
	uint8_t any_fault = 0, any_invalid = 0;
	float sum_v = 0.0f;
	float dt = Clamp(in->dt, DRVC_DT_MIN_SEC, DRVC_DT_MAX_SEC);

	for(w = 0; w < DRVC_WHEEL_CNT; w++)
	{
		out->cmd[w] = DRVC_CMD_NONE;
		out->value[w] = 0;

		// 통신 단절 바퀴 : 바퀴별 제어 변수 초기화
		if(in->wheel[w].valid != true)
		{
			any_invalid = 1;
			_tq[w] = 0.0f;
			_hold_i[w] = 0.0f;
			_hill_a[w] = 0.0f;
			_wheel_lost[w] = 1;
			continue;
		}
		// 재연결 : 드라이버 위치 카운트가 바뀌었을 수 있으므로 HOLD 기준 위치를 현재 위치로 재설정
		if(_wheel_lost[w] == 1)
		{
			_wheel_lost[w] = 0;
			_hold_pos0[w] = in->wheel[w].position;
		}
		if(in->wheel[w].fault != 0)		{any_fault = 1;}
		sum_v += in->wheel[w].speed_mps;
		n++;

		// 무충격 전환 : 직전 지령이 토크가 아니면 실제 상전류로 토크 출력 시작값을 맞춘다.
		if(in->wheel[w].last_cmd == DRVC_CMD_SPEED)
		{
			_tq[w] = Sign(in->wheel[w].speed_mps) * in->wheel[w].phase_current_a;
		}
		else if(in->wheel[w].last_cmd != DRVC_CMD_TORQUE)
		{
			_tq[w] = 0.0f;
		}
	}
	out->tq_drive_a = 0.0f;
	out->tq_brake_a = 0.0f;
	out->tq_hold_a = 0.0f;
	out->rollback = 0;

	// 0. 유효 바퀴 없음 -> 지령 없음
	if(n == 0)
	{
		_st = DRVC_ST_INIT;
		_v_init = 0;
		_standstill = 1;
		_hill_active = 0;
		_hold_active = 0;
		_spd_active = 0;
		out->state = _st;
		out->vehicle_speed_mps = 0.0f;
		out->vehicle_acc_mps2 = 0.0f;
		out->standstill = 1;
		return;
	}

	// 1. 차량 상태 (속도 / 가속도 / 정지)
	Update_Vehicle_State(in, dt, sum_v / (float)n);

	// 2. 요청 정리
	float gear_dir = (in->gear == DRVC_GEAR_D) ? 1.0f : ((in->gear == DRVC_GEAR_R) ? -1.0f : 0.0f);
	float thr = (in->throttle_pct > DRVC_THROTTLE_DEADBAND) ? Clamp(in->throttle_pct, 0.0f, 100.0f) : 0.0f;
	float brk = (in->brake_pct > DRVC_BRAKE_DEADBAND) ? Clamp(in->brake_pct, 0.0f, 100.0f) : 0.0f;

	if(in->emg_req)	{_emg_latched = 1;}
	if(_emg_latched && (in->emg_req == 0) && _standstill && (thr <= 0.0f))	{_emg_latched = 0;}

	uint8_t conflict = ((gear_dir != 0.0f) && (_standstill == 0) && ((_v_lpf * gear_dir) < -DRVC_V_DIR_CONFLICT_MPS)) ? 1 : 0;
	uint8_t p_moving = ((in->gear == DRVC_GEAR_P) && (_standstill == 0)) ? 1 : 0;
#if (DRVC_REQUIRE_ALL_WHEELS == 1)
	uint8_t stop_req = (in->stop_req || any_fault || any_invalid) ? 1 : 0;
#else
	uint8_t stop_req = (in->stop_req || any_fault) ? 1 : 0;
#endif

	float brk_eff = brk;
	if((stop_req || conflict || p_moving) && (brk_eff < DRVC_STOP_BRAKE_PCT))	{brk_eff = DRVC_STOP_BRAKE_PCT;}
	if(stop_req)	{thr = 0.0f;}

	if(conflict)	{out->rollback = 1;}

	// 경사 보상 (IMU 피치 연결 시)
	float t_slope = 0.0f;
	if(in->slope_valid)
	{
		float pitch = Clamp(in->slope_deg, -DRVC_SLOPE_MAX_DEG, DRVC_SLOPE_MAX_DEG) * (PI / 180.0f);
		t_slope = DRVC_SLOPE_FF_A * sinf(pitch);
	}
	out->tq_slope_a = t_slope;

	// 3. 상태 선택 + 진입 처리
	uint8_t prev = _st;
	_st = Select_State(in, gear_dir, thr, brk_eff);

	uint8_t hold_now = ((_st == DRVC_ST_HOLD) || ((_st == DRVC_ST_EMG) && _standstill)) ? 1 : 0;
	uint8_t hold_prev = _hold_active;
	if(hold_now && ((hold_prev == 0) || (prev == DRVC_ST_PARK)))
	{
		// 토크 지령이 아니던 바퀴(정지/속도)는 경사 보상값부터 시작
		for(w = 0; w < DRVC_WHEEL_CNT; w++)
		{
			if((in->wheel[w].last_cmd != DRVC_CMD_TORQUE) && (in->wheel[w].last_cmd != DRVC_CMD_SPEED))	{_tq[w] = t_slope;}
		}
		Hold_Enter(in);
	}
	if((_st == DRVC_ST_PARK) && (prev != DRVC_ST_PARK))
	{
		for(w = 0; w < DRVC_WHEEL_CNT; w++)	{_hold_pos0[w] = in->wheel[w].position;}
	}
	if((_st == DRVC_ST_DRIVE) && (prev != DRVC_ST_DRIVE))
	{
		_hill_active = (hold_prev && (in->drive_mode == DRVC_MODE_TORQUE)) ? 1 : 0;
		_hill_ms = 0;
		_hill_fade_ms = 0;
	}
	_hold_active = hold_now;
	if(_st != DRVC_ST_BRAKE)	{_decel_i = 0.0f;}

	// 4. 상태별 토크 / 지령
	switch(_st)
	{
		case DRVC_ST_PARK:
			{
				for(w = 0; w < DRVC_WHEEL_CNT; w++)
				{
					if(in->wheel[w].valid != true)	{continue;}
					out->cmd[w] = DRVC_CMD_STOP;
					_tq[w] = 0.0f;
				}
			}
			break;
		case DRVC_ST_HOLD:
			{
				if(Calc_Hold(in, out, dt))	{out->rollback = 1;}

				// P단 안정 유지 시간 (PARK 전환 판단)
				uint8_t settled = (in->gear == DRVC_GEAR_P) ? 1 : 0;
				for(w = 0; w < DRVC_WHEEL_CNT; w++)
				{
					if((in->wheel[w].valid == true) && (Abs(Hold_Error(in, w)) > DRVC_PARK_SETTLE_CNT))	{settled = 0;}
				}
				_park_ms = settled ? (_park_ms + (uint32_t)(dt * 1000.0f)) : 0;
			}
			break;
		case DRVC_ST_NEUTRAL:
			{
				Calc_Coast(in, out, dt, 0.0f, 0.0f);		// 토크 0으로 수렴 (관성 주행)
			}
			break;
		case DRVC_ST_DRIVE:
			{
				if(in->drive_mode == DRVC_MODE_SPEED)
				{
					Calc_Drive_Speed(in, out, dt, gear_dir, thr, (_spd_active == 0) ? 1 : 0);
				}
				else
				{
					Calc_Drive_Torque(in, out, dt, gear_dir, thr);
				}
			}
			break;
		case DRVC_ST_COAST:
			{
				Calc_Coast(in, out, dt, DRVC_K_COAST_A_PER_MPS, DRVC_COAST_MAX_A);
			}
			break;
		case DRVC_ST_BRAKE:
			{
				Calc_Brake(in, out, dt, brk_eff, t_slope);
			}
			break;
		case DRVC_ST_EMG:
			{
				if(_standstill)
				{
					if(Calc_Hold(in, out, dt))	{out->rollback = 1;}
				}
				else
				{
					Calc_Emg(in, out, dt);
				}
			}
			break;
		default:
			break;
	}

	_spd_active = ((_st == DRVC_ST_DRIVE) && (in->drive_mode == DRVC_MODE_SPEED)) ? 1 : 0;

	// 5. 토크 지령 변환 / 고장 바퀴는 드라이버 정상정지
	for(w = 0; w < DRVC_WHEEL_CNT; w++)
	{
		if(out->cmd[w] == DRVC_CMD_TORQUE)	{out->value[w] = Amp_To_001A(_tq[w]);}
		if((in->wheel[w].valid == true) && (in->wheel[w].fault != 0))
		{
			out->cmd[w] = DRVC_CMD_STOP;
			out->value[w] = 0;
			_tq[w] = 0.0f;
		}
	}

	if(out->rollback)	{out->rollback_cnt++;}
	out->state = _st;
	out->vehicle_speed_mps = _v_lpf;
	out->vehicle_acc_mps2 = _acc_lpf;
	out->standstill = _standstill;
}
