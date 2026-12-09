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
 *     최대 각 : 전륜 · 후륜 · 역위상 = 안쪽 바퀴가 STEER_ACKERMANN_MAX_DEG 30 이 되는 대표각 (Get_Max_Deg_STR_SYNC)
 *               크랩 = STEER_CRAB_MAX_DEG
 *  2. Ctrl_Steer_STR_SYNC(steer_mode, deg_target) : 조향 동기화 (2_active/STR_SYNC) 가 전송 주기마다
 *     대표각 다음 위치 -> 아커만 바퀴 각 -> 바퀴별 비율 각속도 · 각가감속도 -> Ctrl_Set_Limit_STR_CH / Ctrl_Steer_STR_CH
 *     (proc_comm.steer._cmd, 구동 바퀴 속도 비율 whl_spd_ratio 도 STR_SYNC 가 기록)
 */

// 조향 입력 % (-100 ~ +100, 오른쪽 +) -> 대표각 + 바퀴별 목표 각 (Node 1 FL, 2 FR, 3 RL, 4 RR)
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
 * @param  steer_angle_deg: 전륜 기준 대표 조향각 (deg, +:우회전, -:좌회전)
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

uint32_t stop_cmd_proc_time_tick = 0;
void Processor_Ctrl_Mode(void)
{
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

//	//Emergency Stop
//	if(proc_comm.emergency_stop_cmd != 0)
//	{
//        //EMS 상태 처리 1. 주행 상태 확인 -> 정지 시퀀스 진행 (브레이크 + 4.0%)
//        if(proc_comm.is_drv_mt_fl_busy_state == true
//			|| proc_comm.is_drv_mt_fr_busy_state == true
//			|| proc_comm.is_drv_mt_rl_busy_state == true
//			|| proc_comm.is_drv_mt_rr_busy_state == true)
//        {
//			uint32_t diff_tick = 0;
//			if(stop_cmd_proc_time_tick == 0)
//			{
//				stop_cmd_proc_time_tick = HAL_GetTick();
//			}
//			diff_tick = CAL_DIFF_TIMER_TICK(stop_cmd_proc_time_tick, HAL_GetTick());
//			if(diff_tick >= 20)
//			{
//				stop_cmd_proc_time_tick = HAL_GetTick();
//				proc_comm.vcu_brake_press_target += 4.0;
//				if(proc_comm.vcu_brake_press_target > VCU_BULK_BRAKE_MAX_PERCENT)
//				{
//					proc_comm.vcu_brake_press_target = VCU_BULK_BRAKE_MAX_PERCENT;
//				}
//			}
//
//			// 속도 값을 0 으로 설정
//			// #### CODE ####
//        }
//        //EMS 상태 처리 2. 정지 상태 확인 -> EPB(Brake) 진행
//        else if(false)	//epb_fl_st != 1 || epb_fr_st != 1 || epb_rl_st != 1 || epb_rr_st != 1)
//        {
//
//            proc_comm.vcu_ctrl_mode = 0;
//            proc_comm.vcu_gear_mode = 0;
//        }
//        // EMS 상태 처리 3. EPB(Brake) 상태 확인 -> 브레이크값0, 속도값0
//		else
//		{
//            proc_comm.vcu_ctrl_mode = 0;					// 0:bulk, 1:individual
//            proc_comm.vcu_gear_mode = 0;
//			// 브레이크 값 0, 속도 값 0 으로 설정
//			// #### CODE ####
//		}
//
//		return;
//	}
//
//	if(proc_comm.stop_cmd != 0)
//	{
//        if(proc_comm.is_drv_mt_fl_busy_state == true
//			|| proc_comm.is_drv_mt_fr_busy_state == true
//			|| proc_comm.is_drv_mt_rl_busy_state == true
//			|| proc_comm.is_drv_mt_rr_busy_state == true)
//        {
//			// 정지 모드 - 일정 시간에 따라 브레이크 값을 올린다. (x + 1.0)%
//			uint32_t diff_tick = 0;
//			if(stop_cmd_proc_time_tick == 0)
//			{
//				stop_cmd_proc_time_tick = HAL_GetTick();
//			}
//			diff_tick = CAL_DIFF_TIMER_TICK(stop_cmd_proc_time_tick, HAL_GetTick());
//			if(diff_tick >= 20)
//			{
//				stop_cmd_proc_time_tick = HAL_GetTick();
//				proc_comm.vcu_brake_press_target += 1.0;
//				if(proc_comm.vcu_brake_press_target > VCU_BULK_BRAKE_MAX_PERCENT)
//				{
//					proc_comm.vcu_brake_press_target = VCU_BULK_BRAKE_MAX_PERCENT;
//				}
//			}
//
//			// 속도 값을 0 으로 설정
//			// #### CODE ####
//
//        }
//        // 정지모드 상태 처리 2. 정지 상태 확인 -> EPB(Brake) 진행
//        else if(false)	//epb_fl_st != 1 || epb_fr_st != 1 || epb_rl_st != 1 || epb_rr_st != 1)
//        {
//			//2. EPB = 1;
//            proc_comm.vcu_ctrl_mode = 0;					// 0:bulk, 1:individual
//            proc_comm.vcu_gear_mode = 0;
//        }
//        // 정지모드 상태 처리 3. EPB(Brake) 상태 확인 -> 브레이크값0, 속도값
//		else
//		{
//			proc_comm.stop_cmd = 0;
//            proc_comm.vcu_ctrl_mode = 0;					// 0:bulk, 1:individual
//            proc_comm.vcu_gear_mode = 0;
//			// 브레이크 값 0, 속도 값 0 으로 설정
//			// #### CODE ####
//		}
//
//		return;
//	}
//	stop_cmd_proc_time_tick = 0;

	//0:None, 1:Remote, 2:CmdCtrl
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
			}
			break;
		case 2:
			{
				//Command Control
			}
			break;
	}

}
