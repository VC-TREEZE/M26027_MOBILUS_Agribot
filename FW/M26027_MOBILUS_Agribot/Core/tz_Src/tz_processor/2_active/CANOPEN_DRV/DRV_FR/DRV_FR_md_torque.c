#include "DRV_FR_md_torque.h"


static uint32_t _pt_ramp_residue_CANOPEN_DRV_FR = 0;		// 변화율 계산 소수부 누적 (0.01A * ms)

void Reset_Torque_State_CANOPEN_DRV_FR(void)
{
	_pt_ramp_residue_CANOPEN_DRV_FR = 0;
}

// 토크(전류) 지령 변화율 제한 : CurrentRate 0.01A/s (0 = 제한 없음)
static void Torque_Ramp_Update_CANOPEN_DRV_FR(void)
{
	st_DRV_torque_comm *t = &CANOPEN_DRV_FR_PROC_DATA.set_torque;
	uint32_t rate = CANOPEN_DRV_FR_PROC_DATA.set_limit.CurrentRate;
	uint32_t get_tick = HAL_GetTick();
	uint32_t dt = CAL_DIFF_TIMER_TICK(t->PT_Ramp_Tick, get_tick);
	int32_t diff = (int32_t)t->PT_Current - (int32_t)t->PT_Current_Ramp;
	int32_t max_step;

	t->PT_Ramp_Tick = get_tick;

	if((rate == 0) || (diff == 0))
	{
		t->PT_Current_Ramp = t->PT_Current;
		_pt_ramp_residue_CANOPEN_DRV_FR = 0;
		return;
	}

	if(dt > CANOPEN_DRV_PT_RAMP_DT_MAX_MS)	{dt = CANOPEN_DRV_PT_RAMP_DT_MAX_MS;}

	_pt_ramp_residue_CANOPEN_DRV_FR += rate * dt;
	max_step = (int32_t)(_pt_ramp_residue_CANOPEN_DRV_FR / 1000U);
	_pt_ramp_residue_CANOPEN_DRV_FR %= 1000U;

	if(diff > max_step)				{diff = max_step;}
	else if(diff < -max_step)		{diff = -max_step;}

	t->PT_Current_Ramp = (int16_t)((int32_t)t->PT_Current_Ramp + diff);
}

// 과속 보호 : 무부하/슬립 시 토크 제어 폭주 방지 - 최대 속도(0x2008) 초과 방향의 구동 토크는 최소 구동 토크까지만
//  (역방향 토크 = 제동은 허용). 261215 : 0 을 보내면 드라이버가 제동 전류(5~7A)를 흘려 바퀴가 확 멈춤 -> 최소 구동 토크로 바꿈
static int16_t Torque_Overspeed_Guard_CANOPEN_DRV_FR(int16_t current)
{
	int32_t act = Get_Speed_01Hz_CANOPEN_DRV_FR();
	int32_t max_speed = (int32_t)CANOPEN_DRV_FR_PROC_DATA.set_limit.MaxSpeed;

	if((act > max_speed) && (current > CANOPEN_DRV_TORQUE_MIN_DRIVE))
	{
		return CANOPEN_DRV_TORQUE_MIN_DRIVE;
	}
	if((act < -max_speed) && (current < -CANOPEN_DRV_TORQUE_MIN_DRIVE))
	{
		return -CANOPEN_DRV_TORQUE_MIN_DRIVE;
	}
	return current;
}

// 토크 지령 RPDO1 : 모드 02(전류) / 전류 0.01A (상한 = 최대 부하전류 0x406B)
static void Torque_Make_CANOPEN_DRV_FR(un_DRV_RPDO1 *pdo)
{
	int16_t value = Torque_Overspeed_Guard_CANOPEN_DRV_FR(CANOPEN_DRV_FR_PROC_DATA.set_torque.PT_Current_Ramp);
	RPDO1_Make_CANOPEN_DRV_FR(pdo, DRV_HW_MODE_CURRENT, value);
}

// 무충격 전환 시작값 : 속도 모드에서 넘어오면 현재 상전류(부호 없음)에 회전 방향 부호를 붙인다.
static int16_t Torque_Seed_CANOPEN_DRV_FR(void)
{
	pst_CANOPEN_DRV_PROC p = &CANOPEN_DRV_FR_PROC_DATA;
	int32_t act = Get_Speed_01Hz_CANOPEN_DRV_FR();
	int32_t curr = (int32_t)Get_Phase_Current_CANOPEN_DRV_FR();
	int32_t zero_cross = Drv_Mps_To_01Hz(CANOPEN_DRV_ZERO_CROSS_MPS);
	int32_t sign;

	if(p->mot_mode_run != DRV_MOT_MODE_VELOCITY)	{return 0;}

	if(act > zero_cross)			{sign = 1;}
	else if(act < -zero_cross)		{sign = -1;}
	else											{sign = (p->set_velocity.PV_Velocity_Out >= 0) ? 1 : -1;}

	curr *= sign;
	if(curr > CANOPEN_DRV_TORQUE_CMD_MAX)			{curr = CANOPEN_DRV_TORQUE_CMD_MAX;}
	else if(curr < -CANOPEN_DRV_TORQUE_CMD_MAX)		{curr = -CANOPEN_DRV_TORQUE_CMD_MAX;}
	return (int16_t)curr;
}

void Proc_Torque_CANOPEN_DRV_FR(void)
{
	pst_CANOPEN_DRV_PROC p = &CANOPEN_DRV_FR_PROC_DATA;
	st_DRV_torque_comm *t = &p->set_torque;
	uint8_t *step = &p->test_step;
	un_DRV_RPDO1 pdo;

	switch(*step)
	{
		case DRV_PT_STEP_MODE_SET_SEND:
			{
				if(p->retry == 0)
				{
					// 모드 진입 : 변화율 제한 시 현재 상전류(속도 모드에서 전환) 또는 0A부터 시작
					t->PT_Current_Ramp = (p->set_limit.CurrentRate == 0) ? t->PT_Current : Torque_Seed_CANOPEN_DRV_FR();
					t->PT_Ramp_Tick = HAL_GetTick();
					_pt_ramp_residue_CANOPEN_DRV_FR = 0;
				}

				Torque_Make_CANOPEN_DRV_FR(&pdo);
				if(RPDO1_Send_CANOPEN_DRV_FR(&pdo, true) != true)	{	break;	}

				Set_Wait_Time_Active_CANOPEN_DRV_FR(CANOPEN_DRV_MODE_SET_WAIT_MS);
				*step = DRV_PT_STEP_MODE_SET_WAIT;
			}
			break;
		case DRV_PT_STEP_MODE_SET_WAIT:
			{
				if(IS_Drv_Mode_CANOPEN_DRV_FR(DRV_HW_MODE_CURRENT) == true)
				{
					p->retry = 0;
					p->mot_mode_run = DRV_MOT_MODE_TORQUE;
					Set_Wait_Time_Active_CANOPEN_DRV_FR(CANOPEN_DRV_RPDO_MIN_PERIOD_MS);
					*step = DRV_PT_STEP_IDLE;
					break;
				}
				if(TIMER_END != Check_Wait_Time_Active_CANOPEN_DRV_FR())	{	break;	}

				if(p->retry < CANOPEN_DRV_MODE_SET_RETRY)
				{
					p->retry++;
					*step = DRV_PT_STEP_MODE_SET_SEND;
					break;
				}
				p->retry = 0;
				p->err_code = DRV_MOT_ERR_MODE_SET;
				p->mot_state = DRV_MOT_STATE_ERROR;
				p->IS_SET_COMM = false;
				*step = DRV_PT_STEP_MODE_SET_SEND;
			}
			break;
		case DRV_PT_STEP_IDLE:
			{
				if(p->mot_state == DRV_MOT_STATE_START)
				{
					p->mot_state = DRV_MOT_STATE_OPERATION;
					*step = DRV_PT_STEP_COMM_SEND;
				}
				else
				{
					p->mot_state = DRV_MOT_STATE_IDLE;
					p->IS_SET_COMM = false;
				}
			}
			break;
		case DRV_PT_STEP_COMM_SEND:
			{
				if(TIMER_END != Check_Wait_Time_Active_CANOPEN_DRV_FR())	{	break;	}

				Torque_Ramp_Update_CANOPEN_DRV_FR();
				Torque_Make_CANOPEN_DRV_FR(&pdo);
				if(RPDO1_Send_CANOPEN_DRV_FR(&pdo, false) != true)	{	break;	}

				// 램프 진행 중이면 명령 입력이 없어도 목표 도달까지 계속 송신
				if(t->PT_Current_Ramp != t->PT_Current)
				{
					p->mot_state = DRV_MOT_STATE_START;
				}
				Set_Wait_Time_Active_CANOPEN_DRV_FR(CANOPEN_DRV_RPDO_MIN_PERIOD_MS);
				*step = DRV_PT_STEP_IDLE;
			}
			break;
		default:
			{
				*step = DRV_PT_STEP_MODE_SET_SEND;
			}
			break;
	}
}
