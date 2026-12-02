#include "STR_RR_md_home.h"


static uint32_t _home_start_tick_CANOPEN_STR_RR = 0;
static uint8_t _home_cancel_err_CANOPEN_STR_RR = STR_MOT_ERR_NONE;		// 리셋 취소 사유

void Reset_Home_State_CANOPEN_STR_RR(void)
{
	_home_start_tick_CANOPEN_STR_RR = 0;
	_home_cancel_err_CANOPEN_STR_RR = STR_MOT_ERR_NONE;
}


static void Home_Fail_CANOPEN_STR_RR(uint8_t err, const un_STR_SDO *req, uint8_t result)
{
	pst_CANOPEN_STR_PROC p = &CANOPEN_STR_RR_PROC_DATA;

	p->err_code = err;
	if(req != NULL)
	{
		p->sdo_err_index = req->CMD.index;
		p->sdo_err_sub = req->CMD.sub;
		p->sdo_err_abort = (result == CANOPEN_STR_SDO_ABORT) ? p->sdo.abort_code : 0;
	}
	p->sdo_owner = STR_SDO_OWNER_NONE;
	p->IS_HOME_ACTIVE = false;
	p->mot_state = STR_MOT_STATE_ERROR;
	p->IS_SET_COMM = false;
	p->test_step = STR_HM_STEP_STOP_SEND;
}

// 원점 완료 판정 (매뉴얼 미명시, docx 5.1 후보 조건 - 실차 확인 후 조정)
//  0x40CF 읽기 = 0 + 회전속도 0 + (SQ2 눌림 또는 |위치| <= CANOPEN_STR_HOME_POS_TOL)
//  SQ2 감지 순간 위치 0 리셋 후 감속 정지 -> 정지 위치가 0을 지나침 (FL 실측 -205)
static uint8_t IS_Home_Done_CANOPEN_STR_RR(uint16_t reset_reg)
{
	int32_t pos = CANOPEN_STR_RR_PARSING_DATA.tpdo1.CMD.position;

	if(reset_reg != 0)									{return false;}
	if(CANOPEN_STR_RR_PARSING_DATA.tpdo1.CMD.speed_rpm != 0)			{return false;}
	if((CANOPEN_STR_RR_PARSING_DATA.tpdo2.CMD.limit & CANOPEN_STR_LIMIT_SQ2_BIT) == 0U)	{return true;}		// SQ2 눌림 (Low)
	if((pos > CANOPEN_STR_HOME_POS_TOL) || (pos < -CANOPEN_STR_HOME_POS_TOL))	{return false;}
	return true;
}

void Proc_Home_CANOPEN_STR_RR(void)
{
	pst_CANOPEN_STR_PROC p = &CANOPEN_STR_RR_PROC_DATA;
	uint8_t *step = &p->test_step;
	un_STR_RPDO1 pdo;
	un_STR_SDO req;
	uint8_t result;

	switch(*step)
	{
		case STR_HM_STEP_STOP_SEND:
			{
				RPDO1_Make_CANOPEN_STR_RR(&pdo, STR_DRV_MODE_STOP, 0);
				if(RPDO1_Send_CANOPEN_STR_RR(&pdo, true) != true)	{	break;	}

				Set_Wait_Time_Active_CANOPEN_STR_RR(CANOPEN_STR_MODE_SET_WAIT_MS);
				*step = STR_HM_STEP_STOP_WAIT;
			}
			break;
		case STR_HM_STEP_STOP_WAIT:
			{
				if(IS_Drv_Mode_CANOPEN_STR_RR(STR_DRV_MODE_STOP) == true)
				{
					p->retry = 0;
					*step = STR_HM_STEP_RESET_SEND;
					break;
				}
				if(TIMER_END != Check_Wait_Time_Active_CANOPEN_STR_RR())	{	break;	}

				if(p->retry < CANOPEN_STR_MODE_SET_RETRY)
				{
					p->retry++;
					*step = STR_HM_STEP_STOP_SEND;
					break;
				}
				p->retry = 0;
				Home_Fail_CANOPEN_STR_RR(STR_MOT_ERR_MODE_SET, NULL, CANOPEN_STR_SDO_DONE);
			}
			break;
		case STR_HM_STEP_RESET_SEND:
			{
				// 전류 제한 SDO 진행 중이면 완료 대기
				if((p->sdo_owner != STR_SDO_OWNER_NONE) && (p->sdo_owner != STR_SDO_OWNER_HOME))	{	break;	}
				p->sdo_owner = STR_SDO_OWNER_HOME;

				CANOPEN_STR_SDO_Make(&req, CANOPEN_STR_SDO_WRITE_2, STR_OBJ_REG_RESET_CMD, 0x00, STR_DRV_RESET_SQ2);
				result = CANOPEN_STR_SDO_Transfer(CANOPEN_STR_RR, &p->sdo, &req, &CANOPEN_STR_RR_PARSING_DATA);
				if(result == CANOPEN_STR_SDO_BUSY)	{	break;	}
				if(result != CANOPEN_STR_SDO_DONE)
				{
					Home_Fail_CANOPEN_STR_RR(STR_MOT_ERR_HOME_SDO, &req, result);
					break;
				}

				p->IS_HOMED = false;
				p->IS_HOME_ACTIVE = true;
				p->mot_state = STR_MOT_STATE_OPERATION;
				_home_start_tick_CANOPEN_STR_RR = HAL_GetTick();
				Set_Wait_Time_Active_CANOPEN_STR_RR(CANOPEN_STR_HOME_POLL_MS);
				*step = STR_HM_STEP_POLL_WAIT;
			}
			break;
		case STR_HM_STEP_POLL_WAIT:
			{
				if(CAL_DIFF_TIMER_TICK(_home_start_tick_CANOPEN_STR_RR, HAL_GetTick()) > CANOPEN_STR_HOME_TIMEOUT_MS)
				{
					_home_cancel_err_CANOPEN_STR_RR = STR_MOT_ERR_HOME_TIMEOUT;
					*step = STR_HM_STEP_CANCEL;
					break;
				}
				if(TIMER_END != Check_Wait_Time_Active_CANOPEN_STR_RR())	{	break;	}

				*step = STR_HM_STEP_POLL_READ;
			}
			break;
		case STR_HM_STEP_POLL_READ:
			{
				CANOPEN_STR_SDO_Make(&req, CANOPEN_STR_SDO_READ, STR_OBJ_REG_RESET_CMD, 0x00, 0);
				result = CANOPEN_STR_SDO_Transfer(CANOPEN_STR_RR, &p->sdo, &req, &CANOPEN_STR_RR_PARSING_DATA);
				if(result == CANOPEN_STR_SDO_BUSY)	{	break;	}
				if(result != CANOPEN_STR_SDO_DONE)
				{
					// 조회 실패 : 기록 후 리셋 취소 송신
					p->sdo_err_index = req.CMD.index;
					p->sdo_err_sub = req.CMD.sub;
					p->sdo_err_abort = (result == CANOPEN_STR_SDO_ABORT) ? p->sdo.abort_code : 0;
					_home_cancel_err_CANOPEN_STR_RR = STR_MOT_ERR_HOME_SDO;
					*step = STR_HM_STEP_CANCEL;
					break;
				}

				if((CAL_DIFF_TIMER_TICK(_home_start_tick_CANOPEN_STR_RR, HAL_GetTick()) >= CANOPEN_STR_HOME_MIN_MS) &&
				   (IS_Home_Done_CANOPEN_STR_RR((uint16_t)CANOPEN_STR_SDO_Get_Value(&p->sdo.resp)) == true))
				{
					*step = STR_HM_STEP_END;
					break;
				}
				Set_Wait_Time_Active_CANOPEN_STR_RR(CANOPEN_STR_HOME_POLL_MS);
				*step = STR_HM_STEP_POLL_WAIT;
			}
			break;
		case STR_HM_STEP_CANCEL:
			{
				CANOPEN_STR_SDO_Make(&req, CANOPEN_STR_SDO_WRITE_2, STR_OBJ_REG_RESET_CMD, 0x00, STR_DRV_RESET_CANCEL);
				p->sdo_owner = STR_SDO_OWNER_HOME;
				result = CANOPEN_STR_SDO_Transfer(CANOPEN_STR_RR, &p->sdo, &req, &CANOPEN_STR_RR_PARSING_DATA);
				if(result == CANOPEN_STR_SDO_BUSY)	{	break;	}

				// 취소 SDO 실패 시 해당 SDO 기록, 성공 시 직전 실패 기록 유지
				Home_Fail_CANOPEN_STR_RR(_home_cancel_err_CANOPEN_STR_RR, (result != CANOPEN_STR_SDO_DONE) ? &req : NULL, result);
			}
			break;
		case STR_HM_STEP_END:
			{
				p->IS_HOMED = true;
				p->IS_HOME_ACTIVE = false;
				p->sdo_owner = STR_SDO_OWNER_NONE;
				p->mot_state = STR_MOT_STATE_IDLE;
				p->IS_SET_COMM = false;
			}
			break;
		default:
			{
				*step = STR_HM_STEP_STOP_SEND;
			}
			break;
	}
}
