#include "STR_FL_md_velocity.h"


void Reset_Velocity_State_CANOPEN_STR_FL(void)
{
}

// 속도 지령 RPDO1 : 모드 01(엔코더 폐루프 속도) / 목표 RPM
// ※ 0x2001 속도 단위(RPM / 0.1Hz)는 피드백 설정(0x0068)에 따름 - 실차 확인 필요
static void Velocity_Make_CANOPEN_STR_FL(un_STR_RPDO1 *pdo)
{
	RPDO1_Make_CANOPEN_STR_FL(pdo, STR_DRV_MODE_SPEED, CANOPEN_STR_FL_PROC_DATA.set_velocity.PV_Velocity);
}

void Proc_Velocity_CANOPEN_STR_FL(void)
{
	pst_CANOPEN_STR_PROC p = &CANOPEN_STR_FL_PROC_DATA;
	uint8_t *step = &p->test_step;
	un_STR_RPDO1 pdo;

	switch(*step)
	{
		case STR_PV_STEP_MODE_SET_SEND:
			{
				Velocity_Make_CANOPEN_STR_FL(&pdo);
				if(RPDO1_Send_CANOPEN_STR_FL(&pdo, true) != true)	{	break;	}

				Set_Wait_Time_Active_CANOPEN_STR_FL(CANOPEN_STR_MODE_SET_WAIT_MS);
				*step = STR_PV_STEP_MODE_SET_WAIT;
			}
			break;
		case STR_PV_STEP_MODE_SET_WAIT:
			{
				if(IS_Drv_Mode_CANOPEN_STR_FL(STR_DRV_MODE_SPEED) == true)
				{
					p->retry = 0;
					Set_Wait_Time_Active_CANOPEN_STR_FL(CANOPEN_STR_RPDO_MIN_PERIOD_MS);
					*step = STR_PV_STEP_IDLE;
					break;
				}
				if(TIMER_END != Check_Wait_Time_Active_CANOPEN_STR_FL())	{	break;	}

				if(p->retry < CANOPEN_STR_MODE_SET_RETRY)
				{
					p->retry++;
					*step = STR_PV_STEP_MODE_SET_SEND;
					break;
				}
				p->retry = 0;
				p->err_code = STR_MOT_ERR_MODE_SET;
				p->mot_state = STR_MOT_STATE_ERROR;
				p->IS_SET_COMM = false;
				*step = STR_PV_STEP_MODE_SET_SEND;
			}
			break;
		case STR_PV_STEP_IDLE:
			{
				if(p->mot_state == STR_MOT_STATE_START)
				{
					p->mot_state = STR_MOT_STATE_OPERATION;
					*step = STR_PV_STEP_COMM_SEND;
				}
				else
				{
					p->mot_state = STR_MOT_STATE_IDLE;
					p->IS_SET_COMM = false;
				}
			}
			break;
		case STR_PV_STEP_COMM_SEND:
			{
				if(TIMER_END != Check_Wait_Time_Active_CANOPEN_STR_FL())	{	break;	}

				Velocity_Make_CANOPEN_STR_FL(&pdo);
				if(RPDO1_Send_CANOPEN_STR_FL(&pdo, false) != true)	{	break;	}

				Set_Wait_Time_Active_CANOPEN_STR_FL(CANOPEN_STR_RPDO_MIN_PERIOD_MS);
				*step = STR_PV_STEP_IDLE;
			}
			break;
		default:
			{
				*step = STR_PV_STEP_MODE_SET_SEND;
			}
			break;
	}
}
