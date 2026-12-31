#include "ctrl_mode.h"



void Calc_2wheel_Steer_Ackermann_Deg(double _deg, float* inner, float *outer)
{
	float radian = _deg * (PI / 180.0);
	float radian_abs = fabs(radian);

	float inner_ring=0, outer_ring=0;
	float func_1=0, func_2=0, func_3=0;
	float calc_1=0, calc_2=0;

	if(fabs(_deg) < 0.001)
	{
		*inner = 0;
		*outer = 0;
		return;
	}

	func_1 = fabs(tan(radian));
	func_2 = Vehicle_WheelBase_L_mm - (Vehicle_Wheel_Arm_R_mm * sin(radian_abs));
	func_3 = Vehicle_WheelBase_L_mm + (Vehicle_Wheel_Arm_R_mm * sin(radian_abs));

	//inner
	calc_1 = func_2 * func_1;
    //calc_2 = func_2 - (Vehicle_TrackWidth_T_mm / 2 * func_1);
	calc_2 = Vehicle_WheelBase_L_mm - (Vehicle_TrackWidth_T_mm / 2 * func_1);
	inner_ring = calc_1 / calc_2;
	inner_ring = atan(inner_ring);
	inner_ring = inner_ring * (180.0 / PI);
	
	//outer
	calc_1 = func_3 * func_1;
    //calc_2 = func_3 + (Vehicle_TrackWidth_T_mm / 2 * func_1);
	calc_2 = Vehicle_WheelBase_L_mm + (Vehicle_TrackWidth_T_mm / 2 * func_1);
	outer_ring = calc_1 / calc_2;
	outer_ring = atan(outer_ring);
	outer_ring = outer_ring * (180.0 / PI);
	
	*inner = inner_ring;
	*outer = outer_ring;
}


void Calc_4wheel_Steer_Ackermann_Deg(float _deg, float* inner, float *outer)
{
	float radian = _deg * (PI / 180.0);
	float radian_abs = fabs(radian);

	float inner_ring=0, outer_ring=0;
	float func_1=0, func_2=0, func_3=0;
	float calc_1=0, calc_2=0;

	if(fabs(_deg) < 0.001)
	{
		*inner = 0;
		*outer = 0;
		return;
	}

	func_1 = fabs(tan(radian));
	func_2 = Vehicle_WheelBase_L_mm - (2 * Vehicle_Wheel_Arm_R_mm * sin(radian_abs));
	func_3 = Vehicle_WheelBase_L_mm + (2 * Vehicle_Wheel_Arm_R_mm * sin(radian_abs));

	//inner
	calc_1 = func_2 / 2 * func_1;
    //calc_2 = (func_2 / 2) - (Vehicle_TrackWidth_T_mm / 2 * func_1);
	calc_2 = (Vehicle_WheelBase_L_mm / 2) - (Vehicle_TrackWidth_T_mm / 2 * func_1);
	inner_ring = calc_1 / calc_2;
	inner_ring = atan(inner_ring);
	inner_ring = inner_ring * (180.0 / PI);
	
	//outer
	calc_1 = func_3 / 2 * func_1;
    //calc_2 = (func_3 / 2) + (Vehicle_TrackWidth_T_mm / 2 * func_1);
	calc_2 = (Vehicle_WheelBase_L_mm / 2) + (Vehicle_TrackWidth_T_mm / 2 * func_1);
	outer_ring = calc_1 / calc_2;
	outer_ring = atan(outer_ring);
	outer_ring = outer_ring * (180.0 / PI);
	
	*inner = inner_ring;
	*outer = outer_ring;
}

/*
 * 조향 각 목표(_target) -> 명령(_cmd)  (proc_comm.steer)
 *  1. Calc_Steer_Target_Deg : 조향 입력 % -> 차량 대표 각 (차속 감응 없음) -> 조향 모드별 바퀴 목표 각 (아커만 반영)
 *     최대 각 (대표각 입력 제한, Get_Max_Deg_STR_SYNC) : 전륜 · 후륜 · 역위상 = STEER_ACKERMANN_MAX_DEG 30
 *               크랩 = STEER_CRAB_MAX_DEG 90. 바퀴 각 = 대표각의 아커만 (안쪽 바퀴는 더 큼, 바퀴 제한 ±90)
 *  2. Ctrl_Steer_STR_SYNC(steer_mode, deg_target) : 조향 동기화 (2_active/STR_SYNC) 가 전송 주기마다
 *     대표각 다음 위치 -> 아커만 바퀴 각 -> 바퀴별 비율 각속도 · 각가감속도 -> Ctrl_Set_Limit_STR_CH / Ctrl_Steer_STR_CH
 *     (proc_comm.steer._cmd, 구동 바퀴 속도 비율 whl_spd_ratio 도 STR_SYNC 가 기록)
 */

// 조향 입력 % (-100 ~ +100, 왼쪽 +, ISO 8855 261231) -> 대표각 + 바퀴별 목표 각 (Node 1 FL, 2 FR, 3 RL, 4 RR)
//  전륜 : 1 · 2 = 아커만, 3 · 4 = 0 / 후륜 : 1 · 2 = 0, 3 · 4 = -아커만 / 크랩 : 4 바퀴 = 각 (R 에서 뒤집음)
//  역위상 : 1 · 2 = 아커만 4륜, 3 · 4 = 앞의 반대 / 제로턴 : FL +, FR -, RL -, RR + (atan(L/T)) / 셀프 파킹 : FL -, FR +, RL +, RR - (구동 불가)
//  바퀴 각 계산은 Calc_Wheel_Deg_STR_SYNC (STR_SYNC 와 같은 식 -> IS_Steer_Aligned 비교 기준이 명령과 같음)
void Calc_Steer_Target_Deg(uint8_t steer_mode, uint8_t gear, float steer_pct, pst_proc_steer steer)
{
	float deg;

	if(steer_pct > 100.0f)			{steer_pct = 100.0f;}
	else if(steer_pct < -100.0f)	{steer_pct = -100.0f;}

	deg = steer_pct * Get_Max_Deg_STR_SYNC(steer_mode) / 100.0f;

	// 크랩 동위상 : R 에서는 진행 방향 기준으로 뒤집음 (VCU 와 같음)
	if((steer_mode == STEER_MD_CRAB) && (gear == 1))	{deg = -deg;}

	steer->pct_target = steer_pct;
	steer->deg_target = deg;
	Calc_Wheel_Deg_STR_SYNC(steer_mode, deg, steer->whl_deg_target);
}

// 제로턴 바퀴별 기어 (차량 기준 0:P, 1:R, 2:N, 3:D, 채널 API 기어와 같음)
//  우회전 FL D / FR R / RL D / RR R, 좌회전 FL R / FR D / RL R / RR D, 방향 없음(스틱 중앙) = N (관성 회전)
//  장착 방향(CANOPEN_DRV_DIR_xx 앞 +1 / 뒤 -1)이 채널 안에서 곱해져 모터 입력은
//  우회전 Node 5 + / 6 - / 7 - / 8 + (5 · 8 과 6 · 7 반대)
//  조건 (ctrl_mode) : 차량 기어 D 일 때만, 방향 바꿈은 4축 정지 + 기어 변경 완료 후,
//                     회전 속도 = 가속 % x ZERO_TURN_MAX_SPD_MPS (최대 속도 설정 무관), 멈출 때 = 브레이크
void Calc_Zero_Turn_Gear(int8_t dir, uint8_t gear[PROC_CH_CNT])
{
	if(dir == ZERO_TURN_DIR_RIGHT)
	{
		gear[PROC_CH_FL] = 3;	gear[PROC_CH_FR] = 1;
		gear[PROC_CH_RL] = 3;	gear[PROC_CH_RR] = 1;
	}
	else if(dir == ZERO_TURN_DIR_LEFT)
	{
		gear[PROC_CH_FL] = 1;	gear[PROC_CH_FR] = 3;
		gear[PROC_CH_RL] = 1;	gear[PROC_CH_RR] = 3;
	}
	else
	{
		gear[PROC_CH_FL] = 2;	gear[PROC_CH_FR] = 2;
		gear[PROC_CH_RL] = 2;	gear[PROC_CH_RR] = 2;
	}
}

// 조향 정렬 확인 : 4 바퀴 현재 각이 목표 각 ±STEER_ALIGN_TOL_DEG 안 (각도 유효 채널만 true 가능)
//  모드 변경 · 제로턴 · 셀프 파킹 정렬 전에는 구동 금지
uint8_t IS_Steer_Aligned(pst_proc_steer steer)
{
	uint8_t ch;
	float diff;

	for(ch = 0; ch < PROC_CH_CNT; ch++)
	{
#if (CTRL_DEBUG_MODE == 1)
		if((CTRL_DEBUG_CH_MASK & (1U << ch)) == 0U)	{continue;}		// 디버깅 모드 : 연결 안 된 채널 제외
#endif
		if(IS_Angle_Valid_STR_CH(ch) != true)	{return false;}

		diff = Get_Angle_Deg_STR_CH(ch) - steer->whl_deg_target[ch];
		if(diff < 0.0f)	{diff = -diff;}
		if(diff > STEER_ALIGN_TOL_DEG)	{return false;}
	}
	return true;
}


/**
 * @brief  조향 모드와 각도에 따라 4개 바퀴의 개별 목표 속도 제한을 계산합니다.
 * @param  steer_mode: 현재 조향 모드 (0:전륜, 1:후륜, 2:크랩, 3:역위상)
 * @param  center_speed_mps: 차량 중심의 목표 주행 속도 (m/s)
 * @param  steer_angle_deg: 전륜 기준 대표 조향각 (deg, +:우회전, -:좌회전)  ※ M26016 참고 함수 (호출 안 함), VCU 부호(+ = 좌)와 다름
 * @param  spd_fl, spd_fr, spd_rl, spd_rr: 계산된 각 바퀴의 목표 속도 (m/s)가 저장될 포인터
 */
void Calc_Wheel_Speed_Limits(uint8_t steer_mode, double center_speed_mps, double steer_angle_deg, double* spd_fl, double* spd_fr, double* spd_rl, double* spd_rr)
{
    // 조향각이 거의 0이면 모든 바퀴에 동일한 속도 할당
    if (fabs(steer_angle_deg) < 0.1)
    {
        *spd_fl = center_speed_mps; *spd_fr = center_speed_mps;
        *spd_rl = center_speed_mps; *spd_rr = center_speed_mps;
        return;
    }

    double turn_radius = 0.0;
    double steer_rad = steer_angle_deg * (PI / 180.0);
    double tan_steer = tan(steer_rad);

    // tan(90도)는 무한대이므로 예외 처리
    if (fabs(tan_steer) < 0.001)
    {
        *spd_fl = center_speed_mps; *spd_fr = center_speed_mps;
        *spd_rl = center_speed_mps; *spd_rr = center_speed_mps;
        return;
    }

    switch (steer_mode)
    {
        case 0: // Front Steer (2WS)
        case 1: // Rear Steer (2WS)
            // 2륜 조향 자전거 모델: R = L / tan(delta)
            turn_radius = (double)Vehicle_WheelBase_L_mm / fabs(tan_steer);
            break;

        case 3: // Opposite Steer (4WS)
            // 4륜 조향 자전거 모델: R = L / (2 * tan(delta))
            turn_radius = (double)Vehicle_WheelBase_L_mm / (2.0 * fabs(tan_steer));
            break;

        case 2: // Crab Steer
        default: // 그 외 모드 (Zero Turn 등)는 차등 속도 미적용
            *spd_fl = center_speed_mps; *spd_fr = center_speed_mps;
            *spd_rl = center_speed_mps; *spd_rr = center_speed_mps;
            return;
    }

    // 선회 반경이 0보다 작거나 같으면 (계산 오류) 차등 속도 미적용
    if (turn_radius <= 0) { *spd_fl = *spd_fr = *spd_rl = *spd_rr = center_speed_mps; return; }

    // 내측/외측 바퀴의 속도 비율 계산
    double ratio_inner = (turn_radius - (double)Vehicle_TrackWidth_T_mm / 2.0) / turn_radius;
    double ratio_outer = (turn_radius + (double)Vehicle_TrackWidth_T_mm / 2.0) / turn_radius;

    // 선회 반경이 매우 작아 내측 비율이 음수가 되는 경우 0으로 처리 (제자리 회전 방지)
    if (ratio_inner < 0) ratio_inner = 0;

    if (steer_angle_deg < 0) // 좌회전 (좌측이 내측, 우측이 외측)
    {
        *spd_fl = center_speed_mps * ratio_inner;   *spd_fr = center_speed_mps * ratio_outer;
        *spd_rl = center_speed_mps * ratio_inner;   *spd_rr = center_speed_mps * ratio_outer;
    }
    else // 우회전 (우측이 내측, 좌측이 외측)
    {
        *spd_fl = center_speed_mps * ratio_outer;   *spd_fr = center_speed_mps * ratio_inner;
        *spd_rl = center_speed_mps * ratio_outer;   *spd_rr = center_speed_mps * ratio_inner;
    }
}

/*
 * EMS / 정지 시퀀스 (VCU 교통정리 sys_control 결과 처리, 제어 권한보다 먼저)
 *
 *  EMS (proc_comm.emergency_stop_cmd != 0 : 차량 EMS 버튼 · 리모컨 SF · J1939 Emergency, 같은 과정)
 *   CTRL_EMS_STEP_IDLE       : EMS 들어오면 직전 조향 명령 저장 (Get_Cmd_STR_SYNC)
 *   CTRL_EMS_STEP_STOP_WAIT  : 구동 긴급정지 (Ctrl_Emg_Stop_DRV_CH : 역토크 100 % -> 위치 고정, DRV_EMG_HW_STOP) -> 4륜 정지 확인 (IS_Stopped_DRV_CH, 준비된 채널만)
 *   CTRL_EMS_STEP_PARKING    : 셀프 파킹 (Ctrl_Steer_STR_SYNC(STEER_MD_SELF_PARKING), X자) + 긴급정지 유지
 *   EMS 해제                 : 구동 해제 (Ctrl_Release_DRV_CH, 가속 0 을 한 번 받아야 출발)
 *                              조향 = EMS 직전 명령 (직전 명령 없으면 전륜 직진 0)
 *
 *  정지 (proc_comm.stop_cmd = 1 : 제어 권한이 없어질 때 sys_control 이 1)
 *   CTRL_STOP_BRK_PERIOD_MS 마다 브레이크 CTRL_STOP_BRK_STEP_PCT 증가 (최대 100 %) -> 명령 API 가 역토크 제동 -> 정지 -> 위치 고정
 *   준비된 4륜 위치 고정 (IS_Lock_DRV_CH) 이면 stop_cmd = 0, 브레이크 0 (끝)
 *
 *  EMS 중 · 정지 중에는 제어 권한별 처리를 하지 않는다. (USER_CMD 데모도 파싱에서 막음)
 */

static st_timer _timer_active_Ctrl_Mode;
static uint8_t _STEP_Ctrl_Mode = STEP0;
static void Set_Wait_Time_Active_Ctrl_Mode(uint32_t delay)
{
	_timer_active_Ctrl_Mode.delay_ms = delay;
	_timer_active_Ctrl_Mode.start_tick = HAL_GetTick();
}
static uint8_t Check_Wait_Time_Active_Ctrl_Mode(void)
{
	uint32_t diff_time = CAL_DIFF_TIMER_TICK(_timer_active_Ctrl_Mode.start_tick, HAL_GetTick());

	if(diff_time < _timer_active_Ctrl_Mode.delay_ms)	{return TIMER_WAIT;}
	return TIMER_END;
}

static st_timer _timer_stop_Ctrl_Mode;
static void Set_Wait_Time_Stop_Ctrl_Mode(uint32_t delay)
{
	_timer_stop_Ctrl_Mode.delay_ms = delay;
	_timer_stop_Ctrl_Mode.start_tick = HAL_GetTick();
}
static uint8_t Check_Wait_Time_Stop_Ctrl_Mode(void)
{
	uint32_t diff_time = CAL_DIFF_TIMER_TICK(_timer_stop_Ctrl_Mode.start_tick, HAL_GetTick());

	if(diff_time < _timer_stop_Ctrl_Mode.delay_ms)	{return TIMER_WAIT;}
	return TIMER_END;
}

static uint8_t _STEP_ems_Ctrl_Mode = CTRL_EMS_STEP_IDLE;
static uint8_t _is_steer_saved_Ctrl_Mode = false;			// EMS 직전 조향 명령 있음
static uint8_t _steer_md_saved_Ctrl_Mode = STEER_MD_FRONT;	// EMS 직전 조향 모드
static float _steer_deg_saved_Ctrl_Mode = 0.0f;				// EMS 직전 대표각 deg
static uint8_t _is_stop_run_Ctrl_Mode = false;				// 정지 시퀀스 진행 중
static float _stop_brk_pct_Ctrl_Mode = 0.0f;				// 정지 시퀀스 브레이크 %


// 준비된 구동 채널이 모두 정지 (준비 안 된 채널은 제외)
uint8_t IS_Drv_All_Stopped_Ctrl_Mode(void)
{
	uint8_t ch;

	for(ch = 0; ch < PROC_CH_CNT; ch++)
	{
		if(IS_Ready_DRV_CH(ch) != true)		{continue;}
		if(IS_Stopped_DRV_CH(ch) != true)	{return false;}
	}
	return true;
}

// 준비된 구동 채널이 모두 위치 고정 (준비 안 된 채널은 제외)
uint8_t IS_Drv_All_Lock_Ctrl_Mode(void)
{
	uint8_t ch;

	for(ch = 0; ch < PROC_CH_CNT; ch++)
	{
		if(IS_Ready_DRV_CH(ch) != true)	{continue;}
		if(IS_Lock_DRV_CH(ch) != true)	{return false;}
	}
	return true;
}

// EMS : 반환 true = EMS 처리 중 (제어 권한별 처리 안 함)
static uint8_t Proc_Emergency_Ctrl_Mode(void)
{
	if(proc_comm.emergency_stop_cmd == 0U)
	{
		// EMS 해제 : 구동 해제 + 조향 EMS 직전 명령으로 복귀
		if(_STEP_ems_Ctrl_Mode != CTRL_EMS_STEP_IDLE)
		{
			(void)Ctrl_Release_DRV_CH(DRV_CH_ALL);
			if(_is_steer_saved_Ctrl_Mode == true)	{Ctrl_Steer_STR_SYNC(_steer_md_saved_Ctrl_Mode, _steer_deg_saved_Ctrl_Mode);}
			else									{Ctrl_Steer_STR_SYNC(STEER_MD_FRONT, 0.0f);}
			_STEP_ems_Ctrl_Mode = CTRL_EMS_STEP_IDLE;
		}
		return false;
	}

	switch(_STEP_ems_Ctrl_Mode)
	{
		case CTRL_EMS_STEP_IDLE:
			{
				// EMS 들어옴 : 직전 조향 명령 저장, 정지 시퀀스 중단 (해제 후 stop_cmd 남아 있으면 처음부터)
				_is_steer_saved_Ctrl_Mode = Get_Cmd_STR_SYNC(&_steer_md_saved_Ctrl_Mode, &_steer_deg_saved_Ctrl_Mode);
				_is_stop_run_Ctrl_Mode = false;
				_stop_brk_pct_Ctrl_Mode = 0.0f;

				(void)Ctrl_Emg_Stop_DRV_CH(DRV_CH_ALL);
				_STEP_ems_Ctrl_Mode = CTRL_EMS_STEP_STOP_WAIT;
			}
			break;
		case CTRL_EMS_STEP_STOP_WAIT:
			{
				// 긴급정지 유지 (매 주기, 채널 재초기화 후에도 다시 적용)
				(void)Ctrl_Emg_Stop_DRV_CH(DRV_CH_ALL);
				if(IS_Drv_All_Stopped_Ctrl_Mode() != true)	{break;}

				// 4륜 정지 -> 셀프 파킹 (X자)
				Ctrl_Steer_STR_SYNC(STEER_MD_SELF_PARKING, 0.0f);
				_STEP_ems_Ctrl_Mode = CTRL_EMS_STEP_PARKING;
			}
			break;
		case CTRL_EMS_STEP_PARKING:
			{
				(void)Ctrl_Emg_Stop_DRV_CH(DRV_CH_ALL);
			}
			break;
		default:
			{
				_STEP_ems_Ctrl_Mode = CTRL_EMS_STEP_IDLE;
			}
			break;
	}
	return true;
}

// 정지 : 반환 true = 정지 시퀀스 처리 중 (제어 권한별 처리 안 함)
static uint8_t Proc_Stop_Ctrl_Mode(void)
{
	if(proc_comm.stop_cmd == 0U)
	{
		_is_stop_run_Ctrl_Mode = false;
		_stop_brk_pct_Ctrl_Mode = 0.0f;
		return false;
	}

	if(_is_stop_run_Ctrl_Mode != true)
	{
		_is_stop_run_Ctrl_Mode = true;
		_stop_brk_pct_Ctrl_Mode = 0.0f;
		Set_Wait_Time_Stop_Ctrl_Mode(0U);
	}

	// 브레이크 순차 증가
	if(TIMER_END == Check_Wait_Time_Stop_Ctrl_Mode())
	{
		_stop_brk_pct_Ctrl_Mode += CTRL_STOP_BRK_STEP_PCT;
		if(_stop_brk_pct_Ctrl_Mode > 100.0f)	{_stop_brk_pct_Ctrl_Mode = 100.0f;}
		Set_Wait_Time_Stop_Ctrl_Mode(CTRL_STOP_BRK_PERIOD_MS);
	}

	// 4륜 위치 고정 -> 정지 끝
	if((_stop_brk_pct_Ctrl_Mode > 0.0f) && (IS_Drv_All_Lock_Ctrl_Mode() == true))
	{
		proc_comm.stop_cmd = 0;
		_is_stop_run_Ctrl_Mode = false;
		_stop_brk_pct_Ctrl_Mode = 0.0f;
		return false;
	}

	proc_comm.vcu_brk_pct_cmd = _stop_brk_pct_Ctrl_Mode;
	(void)Ctrl_Brake_DRV_CH(DRV_CH_ALL, _stop_brk_pct_Ctrl_Mode);
	return true;
}


/*
 * 전원 ON 조향 원점 순서 (261231) : proc_comm.str_motor[ch].home_permit_cmd 를 켠다 (설명 ctrl_mode.h STR_HOME_*)
 *  조향 채널(STR_XX_common.c Proc_Default)은 허가가 켜진 뒤에만 자동 원점(리미트 -> 홈)을 시작한다.
 *  구동 모터가 브레이크 없는 타입이라 4 바퀴 동시 리미트 찍기 중 차량이 밀리지 않게, 구동 위치 고정 후 묶음별로 시작
 *  묶음 A = FL · FR, B = RL · RR
 */
static uint8_t _STEP_home_Ctrl_Mode = CTRL_HOME_STEP_BOOT;
static uint32_t _home_boot_tick_Ctrl_Mode = 0;			// 시작 기준 시각 (첫 호출)
static uint8_t _is_home_boot_set_Ctrl_Mode = false;
static uint32_t _home_last_tick_Ctrl_Mode = 0;			// 마지막 원점 허가 시각
static uint32_t _home_grp_tick_Ctrl_Mode[2];			// 묶음 준비 완료 시각 (대기 중 처음)
static uint8_t _home_grp_ready_Ctrl_Mode[2];			// 대기 중 묶음 준비 완료 기록
static uint8_t _home_next_mask_Ctrl_Mode = 0;			// 다음 차례 채널 (bit = PROC_CH_*)
static uint32_t _home_str_tick_Ctrl_Mode[PROC_CH_CNT];	// 조향 Init 완료 시각 (구동 위치 고정 대기 제한용)
static uint8_t _home_str_prev_Ctrl_Mode[PROC_CH_CNT];	// 지난 주기 조향 ready_st

static const uint8_t HOME_GRP_MASK_Ctrl_Mode[2] = {
	(uint8_t)((1U << PROC_CH_FL) | (1U << PROC_CH_FR)),		// A
	(uint8_t)((1U << PROC_CH_RL) | (1U << PROC_CH_RR)),		// B
};

// 정상 준비 : 조향 Init + 구동 Init + 구동 위치 고정 (묶음 순서 판단)
static uint8_t IS_Home_Full_Ready_Ctrl_Mode(uint8_t ch)
{
	if(proc_comm.str_motor[ch].ready_st != true)	{return false;}
#if (STR_HOME_NEED_DRV_LOCK == 1)
	if((proc_comm.drv_motor[ch].ready_st != true) || (proc_comm.drv_motor[ch].lock_st != true))	{return false;}
#endif
	return true;
}

// 구동 이상 : 조향은 Init 됐는데 같은 바퀴 구동이 Init 안 됨 (대기 시간 뒤에 판단)
//  되는 조향은 써야 하므로 원점은 한다 (구동은 Fail Safe 제한 속도로 사용 예정)
static uint8_t IS_Home_Drv_Fault_Ctrl_Mode(uint8_t ch)
{
#if (STR_HOME_NEED_DRV_LOCK == 1)
	return ((proc_comm.str_motor[ch].ready_st == true) && (proc_comm.drv_motor[ch].ready_st != true)) ? true : false;
#else
	(void)ch;
	return false;
#endif
}

// 원점 허가 가능 : 조향이 이상 없으면 구동 상태와 관계없이 반드시 원점에 들어간다 (시점만 다름, 261231)
//  정상 준비 (구동 위치 고정)        -> 바로
//  구동 Init 안 됨                   -> 바로 (기다려도 고정 안 됨)
//  구동 Init 됐는데 위치 고정 안 됨  -> 조향 Init 완료 후 STR_HOME_LOCK_WAIT_MS 까지만 기다린 뒤
static uint8_t IS_Home_Ready_Ctrl_Mode(uint8_t ch)
{
	if(proc_comm.str_motor[ch].ready_st != true)		{return false;}
	if(IS_Home_Full_Ready_Ctrl_Mode(ch) == true)		{return true;}
	if(IS_Home_Drv_Fault_Ctrl_Mode(ch) == true)			{return true;}
	return (CAL_DIFF_TIMER_TICK(_home_str_tick_Ctrl_Mode[ch], HAL_GetTick()) >= STR_HOME_LOCK_WAIT_MS) ? true : false;
}

static uint8_t Get_Home_Mask_Ctrl_Mode(uint8_t (*is_func)(uint8_t))
{
	uint8_t ch, mask = 0;

	for(ch = 0; ch < PROC_CH_CNT; ch++)
	{
		if(is_func(ch) == true)	{mask |= (uint8_t)(1U << ch);}
	}
	return mask;
}

// mask 채널 원점 허가 (준비된 채널만), 허가한 채널 있으면 true
static uint8_t Permit_Home_Ctrl_Mode(uint8_t mask, uint32_t get_tick)
{
	uint8_t ch, done = false;

	for(ch = 0; ch < PROC_CH_CNT; ch++)
	{
		if((mask & (1U << ch)) == 0U)							{continue;}
		if(proc_comm.str_motor[ch].home_permit_cmd == true)		{continue;}
		if(IS_Home_Ready_Ctrl_Mode(ch) != true)					{continue;}
		proc_comm.str_motor[ch].home_permit_cmd = true;
		done = true;
	}
	if(done == true)	{_home_last_tick_Ctrl_Mode = get_tick;}
	return done;
}

static void Proc_Home_Order_Ctrl_Mode(void)
{
	uint32_t get_tick = HAL_GetTick();
	uint8_t ready, usable;
	uint8_t g, ch, first, wait_mask;

	// 조향 Init 완료 시각 (구동 위치 고정 대기 제한 기준)
	for(ch = 0; ch < PROC_CH_CNT; ch++)
	{
		uint8_t str_ready = proc_comm.str_motor[ch].ready_st;
		if((str_ready == true) && (_home_str_prev_Ctrl_Mode[ch] != true))	{_home_str_tick_Ctrl_Mode[ch] = get_tick;}
		_home_str_prev_Ctrl_Mode[ch] = str_ready;
	}
	ready = Get_Home_Mask_Ctrl_Mode(IS_Home_Full_Ready_Ctrl_Mode);		// 정상 준비 (묶음 순서 판단)
	usable = Get_Home_Mask_Ctrl_Mode(IS_Home_Ready_Ctrl_Mode);			// 허가 가능 (조향 이상 없음 : 정상 + 구동 이상 + 고정 대기 끝)

	if(_is_home_boot_set_Ctrl_Mode != true)
	{
		_home_boot_tick_Ctrl_Mode = get_tick;
		_home_last_tick_Ctrl_Mode = get_tick;
		_is_home_boot_set_Ctrl_Mode = true;
	}

	// 조향 통신 끊김 (재연결 시 다시 Init -> 원점) : 허가 해제, 다시 준비 확인 후 허가
	for(ch = 0; ch < PROC_CH_CNT; ch++)
	{
		if(proc_comm.str_motor[ch].ready_st != true)	{proc_comm.str_motor[ch].home_permit_cmd = false;}
	}

	switch(_STEP_home_Ctrl_Mode)
	{
		case CTRL_HOME_STEP_BOOT:
			{
				// 대기 중 묶음 준비 완료 시각 기록 (먼저 끝난 묶음이 먼저)
				for(g = 0; g < 2U; g++)
				{
					if((_home_grp_ready_Ctrl_Mode[g] != true) && ((ready & HOME_GRP_MASK_Ctrl_Mode[g]) == HOME_GRP_MASK_Ctrl_Mode[g]))
					{
						_home_grp_ready_Ctrl_Mode[g] = true;
						_home_grp_tick_Ctrl_Mode[g] = get_tick;
					}
				}
				if(CAL_DIFF_TIMER_TICK(_home_boot_tick_Ctrl_Mode, get_tick) < STR_HOME_BOOT_WAIT_MS)	{break;}

				uint8_t ok_a = ((ready & HOME_GRP_MASK_Ctrl_Mode[0]) == HOME_GRP_MASK_Ctrl_Mode[0]) ? true : false;
				uint8_t ok_b = ((ready & HOME_GRP_MASK_Ctrl_Mode[1]) == HOME_GRP_MASK_Ctrl_Mode[1]) ? true : false;

				// 묶음 정상 = 두 채널 모두 조향 Init + 구동 Init + 구동 위치 고정. 구동 Init 안 된 채널이 있는 묶음은 미완
				//  미완 묶음의 조향은 버리지 않는다 : 조향이 되는 채널(usable)은 아래 2 · 3 에서 원점
				if((ok_a == true) && (ok_b == true))
				{
					// 1. 두 묶음 정상 : 먼저 준비된 묶음 -> 3 초 뒤 다른 묶음
					first = (CAL_DIFF_TIMER_TICK(_home_grp_tick_Ctrl_Mode[0], _home_grp_tick_Ctrl_Mode[1]) < 0x80000000U) ? 0U : 1U;
					(void)Permit_Home_Ctrl_Mode(HOME_GRP_MASK_Ctrl_Mode[first], get_tick);
					_home_next_mask_Ctrl_Mode = HOME_GRP_MASK_Ctrl_Mode[1U - first];
					_STEP_home_Ctrl_Mode = CTRL_HOME_STEP_NEXT;
				}
				else if((ok_a == true) || (ok_b == true))
				{
					// 2. 한 묶음만 정상 : 그 묶음 -> 3 초 뒤 다른(미완) 묶음에서 조향이 되는 채널 (정상 낱개 채널, 구동만 Init 안 된 채널의 조향)
					first = (ok_a == true) ? 0U : 1U;
					(void)Permit_Home_Ctrl_Mode(HOME_GRP_MASK_Ctrl_Mode[first], get_tick);
					wait_mask = usable & HOME_GRP_MASK_Ctrl_Mode[1U - first];
					_home_next_mask_Ctrl_Mode = wait_mask;
					_STEP_home_Ctrl_Mode = (wait_mask != 0U) ? CTRL_HOME_STEP_NEXT : CTRL_HOME_STEP_RUN;
				}
				else
				{
					// 3. 두 묶음 모두 미완 : 조향이 되는 채널 모두 함께 (구동만 Init 안 된 채널의 조향 포함)
					(void)Permit_Home_Ctrl_Mode(usable, get_tick);
					_STEP_home_Ctrl_Mode = CTRL_HOME_STEP_RUN;
				}
			}
			break;
		case CTRL_HOME_STEP_NEXT:
			{
				if(CAL_DIFF_TIMER_TICK(_home_last_tick_Ctrl_Mode, get_tick) < STR_HOME_GROUP_GAP_MS)	{break;}

				(void)Permit_Home_Ctrl_Mode(_home_next_mask_Ctrl_Mode, get_tick);
				_home_next_mask_Ctrl_Mode = 0U;
				_STEP_home_Ctrl_Mode = CTRL_HOME_STEP_RUN;
			}
			break;
		case CTRL_HOME_STEP_RUN:
			{
				// 늦게 준비된 채널 · 재연결 채널 (구동 이상 바퀴 포함) : 마지막 허가 3 초 뒤 함께
				wait_mask = 0U;
				for(ch = 0; ch < PROC_CH_CNT; ch++)
				{
					if((proc_comm.str_motor[ch].home_permit_cmd != true) && ((usable & (1U << ch)) != 0U))	{wait_mask |= (uint8_t)(1U << ch);}
				}
				if(wait_mask == 0U)	{break;}
				if(CAL_DIFF_TIMER_TICK(_home_last_tick_Ctrl_Mode, get_tick) < STR_HOME_GROUP_GAP_MS)	{break;}

				(void)Permit_Home_Ctrl_Mode(wait_mask, get_tick);
			}
			break;
		default:
			{
				_STEP_home_Ctrl_Mode = CTRL_HOME_STEP_BOOT;
			}
			break;
	}
}


static void Proc_Ctrl_Mode(void)
{
	// 전원 ON 조향 원점 순서 (EMS · 정지 중에도 허가 판단, 원점 동작 자체는 조향 채널이 주행 중이면 기다림)
	Proc_Home_Order_Ctrl_Mode();

//	uint8_t epb_fl_st = W7_EPB_FRONT_PARSING_DATA.EPB_STATUS_0x376.CMD.EPB_FINAL_STATES_L;
//	uint8_t epb_fr_st = W7_EPB_FRONT_PARSING_DATA.EPB_STATUS_0x376.CMD.EPB_FINAL_STATES_R;
//	uint8_t epb_rl_st = W7_EPB_REAR_PARSING_DATA.EPB_STATUS_0x376.CMD.EPB_FINAL_STATES_L;
//	uint8_t epb_rr_st = W7_EPB_REAR_PARSING_DATA.EPB_STATUS_0x376.CMD.EPB_FINAL_STATES_R;

	// Steer zero turn mode - 제로턴 모드 처리 프로세스
//    /* One shared interlock: never inherit RUN across control owners. */
//    static uint8_t zero_turn_owner_prev = 0;
//    uint8_t zero_turn_owner = 0;
//    if(proc_comm.vcu_ctrl_priority == 1 && proc_comm.remote_key_gear_cmd == 3 &&
//       proc_comm.remote_key_parking_cmd != 1)
//        zero_turn_owner = 1;
//    else if(proc_comm.vcu_ctrl_priority == 2 &&
//            CMD_CTRL_RCV_PARSING.VCU_CTRL_MD_CMD_0x100.CMD.Control_Mode == 0 &&
//            CMD_CTRL_RCV_PARSING.VCU_CTRL_MD_CMD_0x100.CMD.DrvMot_Gear == 3)
//        zero_turn_owner = 2;
//
//    /* Cancel before emergency/stop branches can return without calling the owner. */
//    if(zero_turn_owner == 0 || zero_turn_owner != zero_turn_owner_prev ||
//       proc_comm.vcu_steer_mode != 4 || proc_comm.emergency_stop_cmd != 0 ||
//       proc_comm.stop_cmd != 0 || proc_comm.soft_stop_cmd != 0)
//        Reset_Command_Zero_Turn();
//    zero_turn_owner_prev = zero_turn_owner;

	// 적용 가속 · 브레이크 (MON) : 제어 권한별 처리 · 정지 시퀀스에서 다시 씀
	proc_comm.vcu_acc_pct_cmd = 0.0f;
	proc_comm.vcu_brk_pct_cmd = 0.0f;

	if((Proc_Emergency_Ctrl_Mode() == true) || (Proc_Stop_Ctrl_Mode() == true))
	{
		Reset_Remote_Ctrl_Mode();
		Reset_Command_Ctrl_Mode_Bulk();
		Reset_Command_Ctrl_Mode_Individual();
		return;
	}

	//0:None, 1:Remote, 2:CmdCtrl
	if(proc_comm.vcu_ctrl_priority != 1)	{Reset_Remote_Ctrl_Mode();}
	// 명령 제어 모드 바뀜 : 다른 모드의 제어 변수 초기화 (Bulk <-> Individual, 다시 들어올 때 처음부터)
	if((proc_comm.vcu_ctrl_priority != 2) || (proc_comm.vcu_ctrl_mode != 0U))	{Reset_Command_Ctrl_Mode_Bulk();}
	if((proc_comm.vcu_ctrl_priority != 2) || (proc_comm.vcu_ctrl_mode != 1U))	{Reset_Command_Ctrl_Mode_Individual();}

	switch(proc_comm.vcu_ctrl_priority)
	{
		case 0:
			{
				//None
			}
			break;
		case 1:
			{
				//Remote Controller
				Proc_Remote_Ctrl_Mode();
			}
			break;
		case 2:
			{
				//Command Control : 0 Bulk, 1 Individual
				if(proc_comm.vcu_ctrl_mode == 0U)	{Proc_Command_Ctrl_Mode_Bulk();}
				else								{Proc_Command_Ctrl_Mode_Individual();}
			}
			break;
	}
}

// 제어 모드 처리 : CTRL_MODE_PERIOD_MS 주기
void Processor_Ctrl_Mode(void)
{
	switch(_STEP_Ctrl_Mode)
	{
		case STEP0:
			{
				if(TIMER_END != Check_Wait_Time_Active_Ctrl_Mode())	{	break;	}

				Proc_Ctrl_Mode();
				Set_Wait_Time_Active_Ctrl_Mode(CTRL_MODE_PERIOD_MS);
			}
			break;
		default:
			{
				_STEP_Ctrl_Mode = STEP0;
			}
			break;
	}
}
