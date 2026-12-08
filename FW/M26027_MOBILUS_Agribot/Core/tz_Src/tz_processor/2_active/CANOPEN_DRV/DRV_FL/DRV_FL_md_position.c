#include "DRV_FL_md_position.h"


void Reset_Position_State_CANOPEN_DRV_FL(void)
{
}

// 위치 고정 RPDO1 : 모드 03(위치 폐루프) / 이동 속도 0.1Hz / 절대(0x2002 = 0) / 고정 위치(0x2003)
//  고정 위치는 드라이버 원시 절대 위치 (바퀴 장착 방향 · 기어 부호 연산 전 값) 그대로 송신
static void Position_Make_CANOPEN_DRV_FL(un_DRV_RPDO1 *pdo)
{
	st_DRV_position_comm *pos = &CANOPEN_DRV_FL_PROC_DATA.set_position;

	pdo->CMD.mode = DRV_HW_MODE_POSITION;
	pdo->CMD.value = (int16_t)pos->Speed;
	pdo->CMD.pos_ref = DRV_HW_POS_REF_ABS;
	pdo->CMD.target_pos = pos->LockPosition;
}

void Proc_Position_CANOPEN_DRV_FL(void)
{
	pst_CANOPEN_DRV_PROC p = &CANOPEN_DRV_FL_PROC_DATA;
	uint8_t *step = &p->test_step;
	un_DRV_RPDO1 pdo;

	switch(*step)
	{
		case DRV_PP_STEP_MODE_SET_SEND:
			{
				// 토크/속도 모드에서 0x10 을 거치지 않고 바로 위치 모드로 전환 (전환 순간 유지력 빠짐 방지)
				Position_Make_CANOPEN_DRV_FL(&pdo);
				if(RPDO1_Send_CANOPEN_DRV_FL(&pdo, true) != true)	{	break;	}

				Set_Wait_Time_Active_CANOPEN_DRV_FL(CANOPEN_DRV_MODE_SET_WAIT_MS);
				*step = DRV_PP_STEP_MODE_SET_WAIT;
			}
			break;
		case DRV_PP_STEP_MODE_SET_WAIT:
			{
				if(IS_Drv_Mode_CANOPEN_DRV_FL(DRV_HW_MODE_POSITION) == true)
				{
					p->retry = 0;
					p->mot_mode_run = DRV_MOT_MODE_POSITION;
					Set_Wait_Time_Active_CANOPEN_DRV_FL(CANOPEN_DRV_RPDO_MIN_PERIOD_MS);
					*step = DRV_PP_STEP_IDLE;
					break;
				}
				if(TIMER_END != Check_Wait_Time_Active_CANOPEN_DRV_FL())	{	break;	}

				if(p->retry < CANOPEN_DRV_MODE_SET_RETRY)
				{
					p->retry++;
					*step = DRV_PP_STEP_MODE_SET_SEND;
					break;
				}
				p->retry = 0;
				p->err_code = DRV_MOT_ERR_MODE_SET;
				p->mot_state = DRV_MOT_STATE_ERROR;
				p->IS_SET_COMM = false;
				*step = DRV_PP_STEP_MODE_SET_SEND;
			}
			break;
		case DRV_PP_STEP_IDLE:
			{
				if(p->mot_state == DRV_MOT_STATE_START)
				{
					p->mot_state = DRV_MOT_STATE_OPERATION;
					*step = DRV_PP_STEP_COMM_SEND;
				}
				else
				{
					p->mot_state = DRV_MOT_STATE_IDLE;
					p->IS_SET_COMM = false;
				}
			}
			break;
		case DRV_PP_STEP_COMM_SEND:
			{
				if(TIMER_END != Check_Wait_Time_Active_CANOPEN_DRV_FL())	{	break;	}

				// 같은 절대 위치 재송신 (REFRESH 시간 이내 같은 값은 생략) : 목표가 바뀌지 않으므로 이동 누적 없음
				Position_Make_CANOPEN_DRV_FL(&pdo);
				if(RPDO1_Send_CANOPEN_DRV_FL(&pdo, false) != true)	{	break;	}

				Set_Wait_Time_Active_CANOPEN_DRV_FL(CANOPEN_DRV_RPDO_MIN_PERIOD_MS);
				*step = DRV_PP_STEP_IDLE;
			}
			break;
		default:
			{
				*step = DRV_PP_STEP_MODE_SET_SEND;
			}
			break;
	}
}
