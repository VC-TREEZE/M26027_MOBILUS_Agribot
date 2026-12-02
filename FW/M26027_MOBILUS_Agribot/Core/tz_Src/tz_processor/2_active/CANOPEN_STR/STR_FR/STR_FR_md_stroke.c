#include "STR_FR_md_stroke.h"

/*
 * 스트로크 측정 모드 (STR_MOT_MODE_STROKE)
 *  1. 정상 정지 (RPDO1 0x10)
 *  2. 0x40CF = 4 : 드라이버 스트로크 측정 (SQ1 <-> SQ2 왕복, 결과는 드라이버 0x40C2에 저장)
 *  3. 0x40CF 읽기 = 0 + 회전속도 0 -> 측정 종료
 *  4. 0x40C2 읽기 -> stroke 갱신 (0 이면 실패)
 *  5. 원점 모드로 전환 (측정 후 위치 기준이 정해지지 않았으므로 SQ2 원점을 다시 잡는다)
 *  ※ 측정 중 이동 방향 / 종료 위치 / 0x40CF 복귀 시점은 매뉴얼 미명시 - 실차 확인 필요
 */

static uint32_t _stroke_start_tick_CANOPEN_STR_FR = 0;
static uint8_t _stroke_cancel_err_CANOPEN_STR_FR = STR_MOT_ERR_NONE;		// 측정 취소 사유

void Reset_Stroke_State_CANOPEN_STR_FR(void)
{
	_stroke_start_tick_CANOPEN_STR_FR = 0;
	_stroke_cancel_err_CANOPEN_STR_FR = STR_MOT_ERR_NONE;
}


static void Stroke_Fail_CANOPEN_STR_FR(uint8_t err, const un_STR_SDO *req, uint8_t result)
{
	pst_CANOPEN_STR_PROC p = &CANOPEN_STR_FR_PROC_DATA;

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
	p->test_step = STR_SK_STEP_STOP_SEND;
}

void Proc_Stroke_CANOPEN_STR_FR(void)
{
	pst_CANOPEN_STR_PROC p = &CANOPEN_STR_FR_PROC_DATA;
	uint8_t *step = &p->test_step;
	un_STR_RPDO1 pdo;
	un_STR_SDO req;
	uint8_t result;
	uint32_t value;

	switch(*step)
	{
		case STR_SK_STEP_STOP_SEND:
			{
				RPDO1_Make_CANOPEN_STR_FR(&pdo, STR_DRV_MODE_STOP, 0);
				if(RPDO1_Send_CANOPEN_STR_FR(&pdo, true) != true)	{	break;	}

				Set_Wait_Time_Active_CANOPEN_STR_FR(CANOPEN_STR_MODE_SET_WAIT_MS);
				*step = STR_SK_STEP_STOP_WAIT;
			}
			break;
		case STR_SK_STEP_STOP_WAIT:
			{
				if(IS_Drv_Mode_CANOPEN_STR_FR(STR_DRV_MODE_STOP) == true)
				{
					p->retry = 0;
					*step = STR_SK_STEP_MEASURE_SEND;
					break;
				}
				if(TIMER_END != Check_Wait_Time_Active_CANOPEN_STR_FR())	{	break;	}

				if(p->retry < CANOPEN_STR_MODE_SET_RETRY)
				{
					p->retry++;
					*step = STR_SK_STEP_STOP_SEND;
					break;
				}
				p->retry = 0;
				Stroke_Fail_CANOPEN_STR_FR(STR_MOT_ERR_MODE_SET, NULL, CANOPEN_STR_SDO_DONE);
			}
			break;
		case STR_SK_STEP_MEASURE_SEND:
			{
				// 전류 제한 SDO 진행 중이면 완료 대기 (0x40CF 는 원점과 같은 레지스터 -> HOME 소유로 사용)
				if((p->sdo_owner != STR_SDO_OWNER_NONE) && (p->sdo_owner != STR_SDO_OWNER_HOME))	{	break;	}
				p->sdo_owner = STR_SDO_OWNER_HOME;

				CANOPEN_STR_SDO_Make(&req, CANOPEN_STR_SDO_WRITE_2, STR_OBJ_REG_RESET_CMD, 0x00, STR_DRV_RESET_MEASURE_STROKE);
				result = CANOPEN_STR_SDO_Transfer(CANOPEN_STR_FR, &p->sdo, &req, &CANOPEN_STR_FR_PARSING_DATA);
				if(result == CANOPEN_STR_SDO_BUSY)	{	break;	}
				if(result != CANOPEN_STR_SDO_DONE)
				{
					Stroke_Fail_CANOPEN_STR_FR(STR_MOT_ERR_STROKE_SDO, &req, result);
					break;
				}

				p->IS_HOMED = false;					// 측정 중 위치 기준 변경 -> 원점 다시 필요
				p->IS_HOME_ACTIVE = true;				// 정지 명령 시 리셋 취소 대상
				p->mot_state = STR_MOT_STATE_OPERATION;
				_stroke_start_tick_CANOPEN_STR_FR = HAL_GetTick();
				Set_Wait_Time_Active_CANOPEN_STR_FR(CANOPEN_STR_HOME_POLL_MS);
				*step = STR_SK_STEP_POLL_WAIT;
			}
			break;
		case STR_SK_STEP_POLL_WAIT:
			{
				if(CAL_DIFF_TIMER_TICK(_stroke_start_tick_CANOPEN_STR_FR, HAL_GetTick()) > CANOPEN_STR_STROKE_TIMEOUT_MS)
				{
					_stroke_cancel_err_CANOPEN_STR_FR = STR_MOT_ERR_STROKE_TIMEOUT;
					*step = STR_SK_STEP_CANCEL;
					break;
				}
				if(TIMER_END != Check_Wait_Time_Active_CANOPEN_STR_FR())	{	break;	}

				*step = STR_SK_STEP_POLL_READ;
			}
			break;
		case STR_SK_STEP_POLL_READ:
			{
				CANOPEN_STR_SDO_Make(&req, CANOPEN_STR_SDO_READ, STR_OBJ_REG_RESET_CMD, 0x00, 0);
				result = CANOPEN_STR_SDO_Transfer(CANOPEN_STR_FR, &p->sdo, &req, &CANOPEN_STR_FR_PARSING_DATA);
				if(result == CANOPEN_STR_SDO_BUSY)	{	break;	}
				if(result != CANOPEN_STR_SDO_DONE)
				{
					p->sdo_err_index = req.CMD.index;
					p->sdo_err_sub = req.CMD.sub;
					p->sdo_err_abort = (result == CANOPEN_STR_SDO_ABORT) ? p->sdo.abort_code : 0;
					_stroke_cancel_err_CANOPEN_STR_FR = STR_MOT_ERR_STROKE_SDO;
					*step = STR_SK_STEP_CANCEL;
					break;
				}

				// 측정 종료 : 0x40CF = 0 + 회전속도 0
				if((CAL_DIFF_TIMER_TICK(_stroke_start_tick_CANOPEN_STR_FR, HAL_GetTick()) >= CANOPEN_STR_HOME_MIN_MS) &&
				   ((uint16_t)CANOPEN_STR_SDO_Get_Value(&p->sdo.resp) == 0U) &&
				   (CANOPEN_STR_FR_PARSING_DATA.tpdo1.CMD.speed_rpm == 0))
				{
					p->IS_HOME_ACTIVE = false;
					*step = STR_SK_STEP_STROKE_READ;
					break;
				}
				Set_Wait_Time_Active_CANOPEN_STR_FR(CANOPEN_STR_HOME_POLL_MS);
				*step = STR_SK_STEP_POLL_WAIT;
			}
			break;
		case STR_SK_STEP_STROKE_READ:
			{
				// 0x40C2 읽기 1회로 32비트 전체 스트로크 수신 (응답 0x43)
				CANOPEN_STR_SDO_Make(&req, CANOPEN_STR_SDO_READ, STR_OBJ_REG_STROKE, 0x00, 0);
				result = CANOPEN_STR_SDO_Transfer(CANOPEN_STR_FR, &p->sdo, &req, &CANOPEN_STR_FR_PARSING_DATA);
				if(result == CANOPEN_STR_SDO_BUSY)	{	break;	}
				if(result != CANOPEN_STR_SDO_DONE)
				{
					Stroke_Fail_CANOPEN_STR_FR(STR_MOT_ERR_STROKE_SDO, &req, result);
					break;
				}

				value = CANOPEN_STR_SDO_Get_Value(&p->sdo.resp);
				if(value == 0U)
				{
					Stroke_Fail_CANOPEN_STR_FR(STR_MOT_ERR_STROKE_INVALID, NULL, CANOPEN_STR_SDO_DONE);
					break;
				}
				p->stroke = value;
				*step = STR_SK_STEP_END;
			}
			break;
		case STR_SK_STEP_CANCEL:
			{
				CANOPEN_STR_SDO_Make(&req, CANOPEN_STR_SDO_WRITE_2, STR_OBJ_REG_RESET_CMD, 0x00, STR_DRV_RESET_CANCEL);
				p->sdo_owner = STR_SDO_OWNER_HOME;
				result = CANOPEN_STR_SDO_Transfer(CANOPEN_STR_FR, &p->sdo, &req, &CANOPEN_STR_FR_PARSING_DATA);
				if(result == CANOPEN_STR_SDO_BUSY)	{	break;	}

				// 취소 SDO 실패 시 해당 SDO 기록, 성공 시 직전 실패 기록 유지
				Stroke_Fail_CANOPEN_STR_FR(_stroke_cancel_err_CANOPEN_STR_FR, (result != CANOPEN_STR_SDO_DONE) ? &req : NULL, result);
			}
			break;
		case STR_SK_STEP_END:
			{
				// 원점 모드로 전환 (Processor 에서 모드 변경 감지 -> 원점 STEP0 부터 진행)
				p->sdo_owner = STR_SDO_OWNER_NONE;
				p->retry = 0;
				p->mot_mode_comm = STR_MOT_MODE_HOME;
				p->mot_state = STR_MOT_STATE_START;
			}
			break;
		default:
			{
				*step = STR_SK_STEP_STOP_SEND;
			}
			break;
	}
}
