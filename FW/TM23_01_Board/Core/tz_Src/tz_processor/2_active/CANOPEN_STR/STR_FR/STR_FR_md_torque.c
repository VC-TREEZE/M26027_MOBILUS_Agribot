#include "STR_FR_md_torque.h"


static uint32_t _pt_ramp_residue_CANOPEN_STR_FR = 0;		// 변화율 계산 소수부 누적 (0.01A * ms)

void Reset_Torque_State_CANOPEN_STR_FR(void)
{
	_pt_ramp_residue_CANOPEN_STR_FR = 0;
}

// 토크(전류) 지령 변화율 제한 : CurrentRate 0.01A/s (0 = 제한 없음)
static void Torque_Ramp_Update_CANOPEN_STR_FR(void)
{
	st_STR_torque_comm *t = &CANOPEN_STR_FR_PROC_DATA.set_torque;
	uint32_t rate = CANOPEN_STR_FR_PROC_DATA.set_limit.CurrentRate;
	uint32_t get_tick = HAL_GetTick();
	uint32_t dt = CAL_DIFF_TIMER_TICK(t->PT_Ramp_Tick, get_tick);
	int32_t diff = (int32_t)t->PT_Current - (int32_t)t->PT_Current_Ramp;
	int32_t max_step;

	t->PT_Ramp_Tick = get_tick;

	if((rate == 0) || (diff == 0))
	{
		t->PT_Current_Ramp = t->PT_Current;
		_pt_ramp_residue_CANOPEN_STR_FR = 0;
		return;
	}

	if(dt > CANOPEN_STR_PT_RAMP_DT_MAX_MS)	{dt = CANOPEN_STR_PT_RAMP_DT_MAX_MS;}

	_pt_ramp_residue_CANOPEN_STR_FR += rate * dt;
	max_step = (int32_t)(_pt_ramp_residue_CANOPEN_STR_FR / 1000U);
	_pt_ramp_residue_CANOPEN_STR_FR %= 1000U;

	if(diff > max_step)				{diff = max_step;}
	else if(diff < -max_step)		{diff = -max_step;}

	t->PT_Current_Ramp = (int16_t)((int32_t)t->PT_Current_Ramp + diff);
}

// 토크 지령 RPDO1 : 모드 02(전류) / 전류 0.01A (상한 = 작업 전류 0x0087)
static void Torque_Make_CANOPEN_STR_FR(un_STR_RPDO1 *pdo)
{
	RPDO1_Make_CANOPEN_STR_FR(pdo, STR_DRV_MODE_CURRENT, CANOPEN_STR_FR_PROC_DATA.set_torque.PT_Current_Ramp);
}

void Proc_Torque_CANOPEN_STR_FR(void)
{
	pst_CANOPEN_STR_PROC p = &CANOPEN_STR_FR_PROC_DATA;
	st_STR_torque_comm *t = &p->set_torque;
	uint8_t *step = &p->test_step;
	un_STR_RPDO1 pdo;

	switch(*step)
	{
		case STR_PT_STEP_MODE_SET_SEND:
			{
				if(p->retry == 0)
				{
					// 모드 진입 : 변화율 제한 시 0A부터 시작
					t->PT_Current_Ramp = (p->set_limit.CurrentRate == 0) ? t->PT_Current : 0;
					t->PT_Ramp_Tick = HAL_GetTick();
					_pt_ramp_residue_CANOPEN_STR_FR = 0;
				}

				Torque_Make_CANOPEN_STR_FR(&pdo);
				if(RPDO1_Send_CANOPEN_STR_FR(&pdo, true) != true)	{	break;	}

				Set_Wait_Time_Active_CANOPEN_STR_FR(CANOPEN_STR_MODE_SET_WAIT_MS);
				*step = STR_PT_STEP_MODE_SET_WAIT;
			}
			break;
		case STR_PT_STEP_MODE_SET_WAIT:
			{
				if(IS_Drv_Mode_CANOPEN_STR_FR(STR_DRV_MODE_CURRENT) == true)
				{
					p->retry = 0;
					Set_Wait_Time_Active_CANOPEN_STR_FR(CANOPEN_STR_RPDO_MIN_PERIOD_MS);
					*step = STR_PT_STEP_IDLE;
					break;
				}
				if(TIMER_END != Check_Wait_Time_Active_CANOPEN_STR_FR())	{	break;	}

				if(p->retry < CANOPEN_STR_MODE_SET_RETRY)
				{
					p->retry++;
					*step = STR_PT_STEP_MODE_SET_SEND;
					break;
				}
				p->retry = 0;
				p->err_code = STR_MOT_ERR_MODE_SET;
				p->mot_state = STR_MOT_STATE_ERROR;
				p->IS_SET_COMM = false;
				*step = STR_PT_STEP_MODE_SET_SEND;
			}
			break;
		case STR_PT_STEP_IDLE:
			{
				if(p->mot_state == STR_MOT_STATE_START)
				{
					p->mot_state = STR_MOT_STATE_OPERATION;
					*step = STR_PT_STEP_COMM_SEND;
				}
				else
				{
					p->mot_state = STR_MOT_STATE_IDLE;
					p->IS_SET_COMM = false;
				}
			}
			break;
		case STR_PT_STEP_COMM_SEND:
			{
				if(TIMER_END != Check_Wait_Time_Active_CANOPEN_STR_FR())	{	break;	}

				Torque_Ramp_Update_CANOPEN_STR_FR();
				Torque_Make_CANOPEN_STR_FR(&pdo);
				if(RPDO1_Send_CANOPEN_STR_FR(&pdo, false) != true)	{	break;	}

				// 램프 진행 중이면 명령 입력이 없어도 목표 도달까지 계속 송신
				if(t->PT_Current_Ramp != t->PT_Current)
				{
					p->mot_state = STR_MOT_STATE_START;
				}
				Set_Wait_Time_Active_CANOPEN_STR_FR(CANOPEN_STR_RPDO_MIN_PERIOD_MS);
				*step = STR_PT_STEP_IDLE;
			}
			break;
		default:
			{
				*step = STR_PT_STEP_MODE_SET_SEND;
			}
			break;
	}
}
