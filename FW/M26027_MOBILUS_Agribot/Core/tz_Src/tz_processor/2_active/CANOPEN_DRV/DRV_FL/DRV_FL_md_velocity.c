#include "DRV_FL_md_velocity.h"


void Reset_Velocity_State_CANOPEN_DRV_FL(void)
{
}

// 정/역 반전 보호 : 목표와 실제 회전 방향이 반대이고 아직 회전 중이면 0 지령 (드라이버 감속도로 정지 후 반전)
static int16_t Velocity_Zero_Cross_Guard_CANOPEN_DRV_FL(int16_t target)
{
	int32_t act = Get_Speed_01Hz_CANOPEN_DRV_FL();
	int32_t zero_cross = Drv_Mps_To_01Hz(CANOPEN_DRV_ZERO_CROSS_MPS);

	if(((target > 0) && (act < -zero_cross)) ||
	   ((target < 0) && (act > zero_cross)))
	{
		return 0;
	}
	return target;
}

// 속도 지령 RPDO1 : 모드 01(속도 폐루프) / 목표 0.1Hz
static void Velocity_Make_CANOPEN_DRV_FL(un_DRV_RPDO1 *pdo, int16_t value)
{
	CANOPEN_DRV_FL_PROC_DATA.set_velocity.PV_Velocity_Out = value;
	RPDO1_Make_CANOPEN_DRV_FL(pdo, DRV_HW_MODE_SPEED, value);
}

void Proc_Velocity_CANOPEN_DRV_FL(void)
{
	pst_CANOPEN_DRV_PROC p = &CANOPEN_DRV_FL_PROC_DATA;
	st_DRV_velocity_comm *v = &p->set_velocity;
	uint8_t *step = &p->test_step;
	un_DRV_RPDO1 pdo;
	int16_t value;

	switch(*step)
	{
		case DRV_PV_STEP_MODE_SET_SEND:
			{
				// 무충격 전환 : 토크 모드에서 넘어오면 현재 실제 속도를 첫 지령으로 보내 드라이버 램프 시작점을 맞춘다.
				if(p->mot_mode_run == DRV_MOT_MODE_TORQUE)
				{
					int32_t act = Get_Speed_01Hz_CANOPEN_DRV_FL();
					if(act > INT16_MAX)			{act = INT16_MAX;}
					else if(act < -INT16_MAX)	{act = -INT16_MAX;}
					value = (int16_t)act;
				}
				else
				{
					value = Velocity_Zero_Cross_Guard_CANOPEN_DRV_FL(v->PV_Velocity);
				}

				Velocity_Make_CANOPEN_DRV_FL(&pdo, value);
				if(RPDO1_Send_CANOPEN_DRV_FL(&pdo, true) != true)	{	break;	}

				Set_Wait_Time_Active_CANOPEN_DRV_FL(CANOPEN_DRV_MODE_SET_WAIT_MS);
				*step = DRV_PV_STEP_MODE_SET_WAIT;
			}
			break;
		case DRV_PV_STEP_MODE_SET_WAIT:
			{
				if(IS_Drv_Mode_CANOPEN_DRV_FL(DRV_HW_MODE_SPEED) == true)
				{
					p->retry = 0;
					p->mot_mode_run = DRV_MOT_MODE_VELOCITY;
					Set_Wait_Time_Active_CANOPEN_DRV_FL(CANOPEN_DRV_RPDO_MIN_PERIOD_MS);
					*step = DRV_PV_STEP_IDLE;
					break;
				}
				if(TIMER_END != Check_Wait_Time_Active_CANOPEN_DRV_FL())	{	break;	}

				if(p->retry < CANOPEN_DRV_MODE_SET_RETRY)
				{
					p->retry++;
					*step = DRV_PV_STEP_MODE_SET_SEND;
					break;
				}
				p->retry = 0;
				p->err_code = DRV_MOT_ERR_MODE_SET;
				p->mot_state = DRV_MOT_STATE_ERROR;
				p->IS_SET_COMM = false;
				*step = DRV_PV_STEP_MODE_SET_SEND;
			}
			break;
		case DRV_PV_STEP_IDLE:
			{
				if(p->mot_state == DRV_MOT_STATE_START)
				{
					p->mot_state = DRV_MOT_STATE_OPERATION;
					*step = DRV_PV_STEP_COMM_SEND;
				}
				else
				{
					p->mot_state = DRV_MOT_STATE_IDLE;
					p->IS_SET_COMM = false;
				}
			}
			break;
		case DRV_PV_STEP_COMM_SEND:
			{
				if(TIMER_END != Check_Wait_Time_Active_CANOPEN_DRV_FL())	{	break;	}

				value = Velocity_Zero_Cross_Guard_CANOPEN_DRV_FL(v->PV_Velocity);
				Velocity_Make_CANOPEN_DRV_FL(&pdo, value);
				if(RPDO1_Send_CANOPEN_DRV_FL(&pdo, false) != true)	{	break;	}

				// 반전 보호로 0 지령 중이면 명령 입력이 없어도 정지 확인 후 목표 방향으로 재송신
				if(value != v->PV_Velocity)
				{
					p->mot_state = DRV_MOT_STATE_START;
				}
				Set_Wait_Time_Active_CANOPEN_DRV_FL(CANOPEN_DRV_RPDO_MIN_PERIOD_MS);
				*step = DRV_PV_STEP_IDLE;
			}
			break;
		default:
			{
				*step = DRV_PV_STEP_MODE_SET_SEND;
			}
			break;
	}
}
