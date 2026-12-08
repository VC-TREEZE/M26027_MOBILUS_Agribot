#include "DRV_FR_md_emg_stop.h"


static uint8_t _emg_stop_fail_CANOPEN_DRV_FR = false;		// 긴급정지 모드 확인 실패

void Reset_Emg_Stop_State_CANOPEN_DRV_FR(void)
{
	_emg_stop_fail_CANOPEN_DRV_FR = false;
}

// 긴급정지 : 0x11 비상 제동 (드라이버 최대 제동전류 0x406C 로 역토크 제동)
//  긴급정지 명령만 송신한다. 정지 후 NMT 리셋 · 위치 고정은 하지 않으며, 다른 명령이 올 때까지 0x11 을 유지한다.
void Proc_Emg_Stop_CANOPEN_DRV_FR(void)
{
	pst_CANOPEN_DRV_PROC p = &CANOPEN_DRV_FR_PROC_DATA;
	uint8_t *step = &p->test_step;
	un_DRV_RPDO1 pdo;

	switch(*step)
	{
		case DRV_ES_STEP_MODE_SET_SEND:
			{
				RPDO1_Make_CANOPEN_DRV_FR(&pdo, DRV_HW_MODE_EMG_STOP, 0);
				if(RPDO1_Send_CANOPEN_DRV_FR(&pdo, true) != true)	{	break;	}

				Set_Wait_Time_Active_CANOPEN_DRV_FR(CANOPEN_DRV_MODE_SET_WAIT_MS);
				*step = DRV_ES_STEP_MODE_SET_WAIT;
			}
			break;
		case DRV_ES_STEP_MODE_SET_WAIT:
			{
				if(IS_Drv_Mode_CANOPEN_DRV_FR(DRV_HW_MODE_EMG_STOP) == true)
				{
					_emg_stop_fail_CANOPEN_DRV_FR = false;
					p->retry = 0;
					*step = DRV_ES_STEP_END;
					break;
				}
				if(TIMER_END != Check_Wait_Time_Active_CANOPEN_DRV_FR())	{	break;	}

				if(p->retry < CANOPEN_DRV_MODE_SET_RETRY)
				{
					p->retry++;
					*step = DRV_ES_STEP_MODE_SET_SEND;
					break;
				}
				p->retry = 0;
				p->err_code = DRV_MOT_ERR_MODE_SET;
				_emg_stop_fail_CANOPEN_DRV_FR = true;
				*step = DRV_ES_STEP_END;
			}
			break;
		case DRV_ES_STEP_END:
			{
				p->mot_mode_run = DRV_MOT_MODE_EMG_STOP;
				p->mot_state = (_emg_stop_fail_CANOPEN_DRV_FR == true) ? DRV_MOT_STATE_ERROR : DRV_MOT_STATE_IDLE;
				p->IS_SET_COMM = false;
			}
			break;
		default:
			{
				*step = DRV_ES_STEP_MODE_SET_SEND;
			}
			break;
	}
}
