#include "STR_FL_md_position.h"


void Reset_Position_State_CANOPEN_STR_FL(void)
{
}

// 위치 지령 RPDO1 : 모드 03 / 이동 속도 / 절대 / 목표 위치 (소프트 리밋 적용)
static void Position_Make_CANOPEN_STR_FL(un_STR_RPDO1 *pdo)
{
	pst_CANOPEN_STR_PROC p = &CANOPEN_STR_FL_PROC_DATA;
	int32_t pos = p->set_position.PP_Position;

	if(p->stroke > (uint32_t)(2 * CANOPEN_STR_POS_MARGIN))
	{
		int32_t pos_min = CANOPEN_STR_POS_MARGIN;
		int32_t pos_max = (int32_t)p->stroke - CANOPEN_STR_POS_MARGIN;
		if(pos < pos_min)	{pos = pos_min;}
		if(pos > pos_max)	{pos = pos_max;}
	}

	RPDO1_Make_CANOPEN_STR_FL(pdo, STR_DRV_MODE_POSITION, (int16_t)p->set_position.PP_Speed);
	pdo->CMD.pos_ref = STR_DRV_POS_REF_ABS;
	pdo->CMD.target_pos = pos;
}

void Proc_Position_CANOPEN_STR_FL(void)
{
	pst_CANOPEN_STR_PROC p = &CANOPEN_STR_FL_PROC_DATA;
	uint8_t *step = &p->test_step;
	un_STR_RPDO1 pdo;

	switch(*step)
	{
		case STR_PP_STEP_MODE_SET_SEND:
			{
				Position_Make_CANOPEN_STR_FL(&pdo);
				if(RPDO1_Send_CANOPEN_STR_FL(&pdo, true) != true)	{	break;	}		// Tx FIFO 여유 없음 -> 재시도

				Set_Wait_Time_Active_CANOPEN_STR_FL(CANOPEN_STR_MODE_SET_WAIT_MS);
				*step = STR_PP_STEP_MODE_SET_WAIT;
			}
			break;
		case STR_PP_STEP_MODE_SET_WAIT:
			{
				if(IS_Drv_Mode_CANOPEN_STR_FL(STR_DRV_MODE_POSITION) == true)
				{
					p->retry = 0;
					Set_Wait_Time_Active_CANOPEN_STR_FL(CANOPEN_STR_RPDO_MIN_PERIOD_MS);
					*step = STR_PP_STEP_IDLE;
					break;
				}
				if(TIMER_END != Check_Wait_Time_Active_CANOPEN_STR_FL())	{	break;	}

				if(p->retry < CANOPEN_STR_MODE_SET_RETRY)
				{
					p->retry++;
					*step = STR_PP_STEP_MODE_SET_SEND;
					break;
				}
				p->retry = 0;
				p->err_code = STR_MOT_ERR_MODE_SET;
				p->mot_state = STR_MOT_STATE_ERROR;
				p->IS_SET_COMM = false;
				*step = STR_PP_STEP_MODE_SET_SEND;
			}
			break;
		case STR_PP_STEP_IDLE:
			{
				if(p->mot_state == STR_MOT_STATE_START)
				{
					p->mot_state = STR_MOT_STATE_OPERATION;
					*step = STR_PP_STEP_COMM_SEND;
				}
				else
				{
					p->mot_state = STR_MOT_STATE_IDLE;
					p->IS_SET_COMM = false;
				}
			}
			break;
		case STR_PP_STEP_COMM_SEND:
			{
				if(TIMER_END != Check_Wait_Time_Active_CANOPEN_STR_FL())	{	break;	}

				// 목표가 바뀌었거나 REFRESH 시간이 지났으면 송신 (도달 전 새 목표 송신 가능)
				Position_Make_CANOPEN_STR_FL(&pdo);
				if(RPDO1_Send_CANOPEN_STR_FL(&pdo, false) != true)	{	break;	}

				Set_Wait_Time_Active_CANOPEN_STR_FL(CANOPEN_STR_RPDO_MIN_PERIOD_MS);
				*step = STR_PP_STEP_IDLE;
			}
			break;
		default:
			{
				*step = STR_PP_STEP_MODE_SET_SEND;
			}
			break;
	}
}
