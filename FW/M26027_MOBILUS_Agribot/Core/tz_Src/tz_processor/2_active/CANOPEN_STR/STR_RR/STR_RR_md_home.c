#include "STR_RR_md_home.h"


static uint32_t _home_start_tick_CANOPEN_STR_RR = 0;
static uint8_t _home_cancel_err_CANOPEN_STR_RR = STR_MOT_ERR_NONE;		// 리셋 취소 사유
static uint8_t _home_retry_CANOPEN_STR_RR = 0;		// 원점 명령 거부 후 재시도 횟수
static uint8_t _home_started_CANOPEN_STR_RR = false;	// 0x40CF 가 0 이 아닌 값으로 읽힘 (드라이버가 원점 동작 시작)
static uint8_t _home_sq1_armed_CANOPEN_STR_RR = false;	// 반대편 리미트 안 눌림을 확인함 (이후 눌림 = 원점 실패)

void Reset_Home_State_CANOPEN_STR_RR(void)
{
	_home_start_tick_CANOPEN_STR_RR = 0;
	_home_cancel_err_CANOPEN_STR_RR = STR_MOT_ERR_NONE;
	_home_retry_CANOPEN_STR_RR = 0;
	_home_started_CANOPEN_STR_RR = false;
	_home_sq1_armed_CANOPEN_STR_RR = false;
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
	_home_retry_CANOPEN_STR_RR = 0;
	p->mot_state = STR_MOT_STATE_ERROR;
	p->IS_SET_COMM = false;
	p->test_step = STR_HM_STEP_STOP_SEND;
}

// SQ2 / SQ1 눌림 (TPDO2 limit, Low = 눌림)
static uint8_t IS_SQ2_On_CANOPEN_STR_RR(void)	{return ((CANOPEN_STR_RR_PARSING_DATA.tpdo2.CMD.limit & CANOPEN_STR_LIMIT_SQ2_BIT) == 0U) ? true : false;}
static uint8_t IS_SQ1_On_CANOPEN_STR_RR(void)	{return ((CANOPEN_STR_RR_PARSING_DATA.tpdo2.CMD.limit & CANOPEN_STR_LIMIT_SQ1_BIT) == 0U) ? true : false;}

// 원점 방향 (CANOPEN_STR_HOME_SQ_RR) : 원점 쪽 리미트 / 반대편 리미트
static uint8_t IS_Home_Limit_On_CANOPEN_STR_RR(void)
{
	return (CANOPEN_STR_HOME_SQ_RR == STR_DRV_RESET_SQ1) ? IS_SQ1_On_CANOPEN_STR_RR() : IS_SQ2_On_CANOPEN_STR_RR();
}
static uint8_t IS_Opp_Limit_On_CANOPEN_STR_RR(void)
{
	return (CANOPEN_STR_HOME_SQ_RR == STR_DRV_RESET_SQ1) ? IS_SQ2_On_CANOPEN_STR_RR() : IS_SQ1_On_CANOPEN_STR_RR();
}

// 원점 완료 판정 : 0x40CF 읽기 = 0 + 회전속도 0 + 원점 쪽 리미트 눌림
//  SQ2 감지 순간 위치 0 리셋 후 감속 정지 -> 정지 위치가 0을 지나침 (FL 실측 -205) -> 위치로는 판정하지 않음
//  261215 : |위치| <= 100 도 완료로 보던 조건 삭제. 드라이버가 원점 명령을 거부(EMCY 0x1005, 0x40CF 즉시 0)했을 때
//           SQ1 끝에서 위치 -20 으로 완료 판정되어 중앙 지령이 SQ1 에 막혀 고정됨 (CAN_Log_20261215_190808)
static uint8_t IS_Home_Done_CANOPEN_STR_RR(uint16_t reset_reg)
{
	if(reset_reg != 0)									{return false;}
	if(CANOPEN_STR_RR_PARSING_DATA.tpdo1.CMD.speed_rpm != 0)			{return false;}
	return IS_Home_Limit_On_CANOPEN_STR_RR();
}

void Proc_Home_CANOPEN_STR_RR(void)
{
	pst_CANOPEN_STR_PROC p = &CANOPEN_STR_RR_PROC_DATA;
	uint8_t *step = &p->test_step;
	un_STR_RPDO1 pdo;
	un_STR_SDO req;
	uint8_t result;
	uint16_t reset_reg;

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

				CANOPEN_STR_SDO_Make(&req, CANOPEN_STR_SDO_WRITE_2, STR_OBJ_REG_RESET_CMD, 0x00, CANOPEN_STR_HOME_SQ_RR);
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
				_home_started_CANOPEN_STR_RR = false;
				_home_sq1_armed_CANOPEN_STR_RR = (IS_Opp_Limit_On_CANOPEN_STR_RR() == true) ? false : true;	// 반대편 끝에서 시작하면 벗어난 뒤부터 감시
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
				// 원점 방향 이동 중 반대편 리미트 눌림 -> 방향 / 원점 이상, 리셋 취소
				if(IS_Opp_Limit_On_CANOPEN_STR_RR() != true)	{_home_sq1_armed_CANOPEN_STR_RR = true;}
				else if(_home_sq1_armed_CANOPEN_STR_RR == true)
				{
					_home_cancel_err_CANOPEN_STR_RR = STR_MOT_ERR_HOME_SQ1;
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

				reset_reg = (uint16_t)CANOPEN_STR_SDO_Get_Value(&p->sdo.resp);
				if(reset_reg != 0)	{_home_started_CANOPEN_STR_RR = true;}

				if(CAL_DIFF_TIMER_TICK(_home_start_tick_CANOPEN_STR_RR, HAL_GetTick()) >= CANOPEN_STR_HOME_MIN_MS)
				{
					if(IS_Home_Done_CANOPEN_STR_RR(reset_reg) == true)
					{
						// SQ1 원점 : 위치가 스트로크 끝 값이어야 함 (0 근처면 위치 기준이 예상과 다름 -> 중앙 이동 금지)
						if((CANOPEN_STR_HOME_SQ_RR == STR_DRV_RESET_SQ1) && (p->stroke != 0U)
							&& (CANOPEN_STR_RR_PARSING_DATA.tpdo1.CMD.position < (int32_t)(p->stroke / 2U)))
						{
							Home_Fail_CANOPEN_STR_RR(STR_MOT_ERR_HOME_POS, NULL, CANOPEN_STR_SDO_DONE);
							break;
						}
						*step = STR_HM_STEP_END;
						break;
					}
					// 원점 명령 거부 : 0x40CF 가 한 번도 0 이 아닌 값으로 읽히지 않았고 원점 쪽 리미트도 안 눌림
					//  -> 정지부터 다시 (재시도 간격 = MIN_MS + 정지 확인), 횟수 초과 시 실패
					if((_home_started_CANOPEN_STR_RR != true) && (reset_reg == 0))
					{
						if(_home_retry_CANOPEN_STR_RR < CANOPEN_STR_HOME_RETRY)
						{
							_home_retry_CANOPEN_STR_RR++;
							p->sdo_owner = STR_SDO_OWNER_NONE;
							*step = STR_HM_STEP_STOP_SEND;
							break;
						}
						_home_cancel_err_CANOPEN_STR_RR = STR_MOT_ERR_HOME_REJECT;
						*step = STR_HM_STEP_CANCEL;
						break;
					}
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
				_home_retry_CANOPEN_STR_RR = 0;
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
