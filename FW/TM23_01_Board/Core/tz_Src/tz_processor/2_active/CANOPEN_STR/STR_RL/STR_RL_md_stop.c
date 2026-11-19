#include "STR_RL_md_stop.h"


static uint8_t _stop_fail_CANOPEN_STR_RL = false;			// 정지 모드 확인 실패

void Reset_Stop_State_CANOPEN_STR_RL(void)
{
	_stop_fail_CANOPEN_STR_RL = false;
}

void Proc_Stop_CANOPEN_STR_RL(void)
{
	pst_CANOPEN_STR_PROC p = &CANOPEN_STR_RL_PROC_DATA;
	uint8_t *step = &p->test_step;
	uint8_t stop_mode = p->set_stop.STOP_Mode;
	un_STR_RPDO1 pdo;

	switch(*step)
	{
		case STR_ST_STEP_MODE_SET_SEND:
			{
				// 원점 SDO 진행 중이면 중단 (정지 우선)
				if(p->sdo_owner == STR_SDO_OWNER_HOME)
				{
					CANOPEN_STR_SDO_Reset(&p->sdo);
					p->sdo_owner = STR_SDO_OWNER_NONE;
				}

				RPDO1_Make_CANOPEN_STR_RL(&pdo, stop_mode, 0);
				if(RPDO1_Send_CANOPEN_STR_RL(&pdo, true) != true)	{	break;	}

				Set_Wait_Time_Active_CANOPEN_STR_RL(CANOPEN_STR_MODE_SET_WAIT_MS);
				*step = STR_ST_STEP_MODE_SET_WAIT;
			}
			break;
		case STR_ST_STEP_MODE_SET_WAIT:
			{
				if(IS_Drv_Mode_CANOPEN_STR_RL(stop_mode) == true)
				{
					_stop_fail_CANOPEN_STR_RL = false;
					p->retry = 0;
					*step = STR_ST_STEP_HOME_CANCEL;
					break;
				}
				if(TIMER_END != Check_Wait_Time_Active_CANOPEN_STR_RL())	{	break;	}

				if(p->retry < CANOPEN_STR_MODE_SET_RETRY)
				{
					p->retry++;
					*step = STR_ST_STEP_MODE_SET_SEND;
					break;
				}
				p->retry = 0;
				p->err_code = STR_MOT_ERR_MODE_SET;
				_stop_fail_CANOPEN_STR_RL = true;
				*step = STR_ST_STEP_HOME_CANCEL;		// 정지 확인 실패해도 원점 취소는 진행
			}
			break;
		case STR_ST_STEP_HOME_CANCEL:
			{
				if(p->IS_HOME_ACTIVE != true)
				{
					*step = STR_ST_STEP_END;
					break;
				}
				if((p->sdo_owner != STR_SDO_OWNER_NONE) && (p->sdo_owner != STR_SDO_OWNER_HOME))	{	break;	}
				p->sdo_owner = STR_SDO_OWNER_HOME;

				un_STR_SDO req;
				CANOPEN_STR_SDO_Make(&req, CANOPEN_STR_SDO_WRITE_2, STR_OBJ_REG_RESET_CMD, 0x00, STR_DRV_RESET_CANCEL);
				uint8_t result = CANOPEN_STR_SDO_Transfer(CANOPEN_STR_RL, &p->sdo, &req, &CANOPEN_STR_RL_PARSING_DATA);
				if(result == CANOPEN_STR_SDO_BUSY)	{	break;	}

				if(result != CANOPEN_STR_SDO_DONE)
				{
					p->err_code = STR_MOT_ERR_HOME_SDO;
					p->sdo_err_index = req.CMD.index;
					p->sdo_err_sub = req.CMD.sub;
					p->sdo_err_abort = (result == CANOPEN_STR_SDO_ABORT) ? p->sdo.abort_code : 0;
				}
				p->sdo_owner = STR_SDO_OWNER_NONE;
				p->IS_HOME_ACTIVE = false;
				*step = STR_ST_STEP_END;
			}
			break;
		case STR_ST_STEP_END:
			{
				p->mot_state = (_stop_fail_CANOPEN_STR_RL == true) ? STR_MOT_STATE_ERROR : STR_MOT_STATE_IDLE;
				p->IS_SET_COMM = false;
			}
			break;
		default:
			{
				*step = STR_ST_STEP_MODE_SET_SEND;
			}
			break;
	}
}
