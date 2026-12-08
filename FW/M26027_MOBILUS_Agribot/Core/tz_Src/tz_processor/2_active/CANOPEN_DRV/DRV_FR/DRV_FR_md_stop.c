#include "DRV_FR_md_stop.h"


static uint8_t _stop_fail_CANOPEN_DRV_FR = false;			// 정지 모드 확인 실패

void Reset_Stop_State_CANOPEN_DRV_FR(void)
{
	_stop_fail_CANOPEN_DRV_FR = false;
}

// 정상정지 : 0x10 정상 정지(감속도 0x2007로 구동 중인 모터를 정지. 정지 후 유지력 없음 -> 밀면 밀림)
//            0x12 자유 정지(출력 차단)
//  ※ 0x11 비상 제동은 긴급정지 시퀀스(DRV_FR_md_emg_stop.c)에서 처리한다.
void Proc_Stop_CANOPEN_DRV_FR(void)
{
	pst_CANOPEN_DRV_PROC p = &CANOPEN_DRV_FR_PROC_DATA;
	uint8_t *step = &p->test_step;
	uint8_t stop_mode = p->set_stop.STOP_Mode;
	un_DRV_RPDO1 pdo;

	switch(*step)
	{
		case DRV_ST_STEP_MODE_SET_SEND:
			{
				RPDO1_Make_CANOPEN_DRV_FR(&pdo, stop_mode, 0);
				if(RPDO1_Send_CANOPEN_DRV_FR(&pdo, true) != true)	{	break;	}

				Set_Wait_Time_Active_CANOPEN_DRV_FR(CANOPEN_DRV_MODE_SET_WAIT_MS);
				*step = DRV_ST_STEP_MODE_SET_WAIT;
			}
			break;
		case DRV_ST_STEP_MODE_SET_WAIT:
			{
				if(IS_Drv_Mode_CANOPEN_DRV_FR(stop_mode) == true)
				{
					_stop_fail_CANOPEN_DRV_FR = false;
					p->retry = 0;
					*step = DRV_ST_STEP_END;
					break;
				}
				if(TIMER_END != Check_Wait_Time_Active_CANOPEN_DRV_FR())	{	break;	}

				if(p->retry < CANOPEN_DRV_MODE_SET_RETRY)
				{
					p->retry++;
					*step = DRV_ST_STEP_MODE_SET_SEND;
					break;
				}
				p->retry = 0;
				p->err_code = DRV_MOT_ERR_MODE_SET;
				_stop_fail_CANOPEN_DRV_FR = true;
				*step = DRV_ST_STEP_END;
			}
			break;
		case DRV_ST_STEP_END:
			{
				p->mot_mode_run = DRV_MOT_MODE_STOP;
				p->mot_state = (_stop_fail_CANOPEN_DRV_FR == true) ? DRV_MOT_STATE_ERROR : DRV_MOT_STATE_IDLE;
				p->IS_SET_COMM = false;
			}
			break;
		default:
			{
				*step = DRV_ST_STEP_MODE_SET_SEND;
			}
			break;
	}
}
