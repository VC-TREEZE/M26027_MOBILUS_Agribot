#include "STR_FL_md_initialize.h"


#define TPDO1_COB_CANOPEN_STR_FL		(CANOPEN_STR_COB_TPDO1 + CANOPEN_STR_FL)
#define TPDO2_COB_CANOPEN_STR_FL		(CANOPEN_STR_COB_TPDO2 + CANOPEN_STR_FL)
#define RPDO1_COB_CANOPEN_STR_FL		(CANOPEN_STR_COB_RPDO1 + CANOPEN_STR_FL)
#define RPDO2_COB_CANOPEN_STR_FL		(CANOPEN_STR_COB_RPDO2 + CANOPEN_STR_FL)


/*
 * Init SDO 테이블 (Pre-Operational 상태에서 실행, docx 2장 3~5 / 3장)
 * PDO 설정 순서 : COB-ID 정지(bit31) -> 매핑 해제 -> 매핑 항목 -> 매핑 개수 -> 전송 타입 -> (Event timer) -> COB-ID 시작
 */
static const un_STR_SDO INIT_SDO_CANOPEN_STR_FL[] =
{
	// 감시 기능 OFF / 안전 초기 모드
	{{CANOPEN_STR_SDO_WRITE_4, 0x1016, 0x01, CANOPEN_STR_U32_BYTES(0)}},							// 마스터 하트비트 감시 OFF
	{{CANOPEN_STR_SDO_WRITE_4, 0x1006, 0x00, CANOPEN_STR_U32_BYTES(0)}},							// SYNC 감시 OFF
	{{CANOPEN_STR_SDO_WRITE_2, STR_OBJ_REG_COMM_STOP_TIME, 0x00, CANOPEN_STR_U32_BYTES(0)}},		// 통신 단절 정지 시간 = 0 (OFF)
	{{CANOPEN_STR_SDO_WRITE_1, STR_OBJ_CTRL_MODE, 0x00, CANOPEN_STR_U32_BYTES(STR_DRV_MODE_STOP)}},	// 제어 모드 = 정상 정지

	// TPDO1 (0x180+N) : 0x2105 위치(32) / 0x210A 회전속도(32), 20ms
	{{CANOPEN_STR_SDO_WRITE_4, 0x1800, 0x01, CANOPEN_STR_U32_BYTES(TPDO1_COB_CANOPEN_STR_FL | CANOPEN_STR_PDO_COB_INVALID)}},
	{{CANOPEN_STR_SDO_WRITE_1, 0x1A00, 0x00, CANOPEN_STR_U32_BYTES(0)}},
	{{CANOPEN_STR_SDO_WRITE_4, 0x1A00, 0x01, CANOPEN_STR_U32_BYTES(CANOPEN_STR_PDO_MAP(0x2105, 0, 32))}},
	{{CANOPEN_STR_SDO_WRITE_4, 0x1A00, 0x02, CANOPEN_STR_U32_BYTES(CANOPEN_STR_PDO_MAP(0x210A, 0, 32))}},
	{{CANOPEN_STR_SDO_WRITE_1, 0x1A00, 0x00, CANOPEN_STR_U32_BYTES(2)}},
	{{CANOPEN_STR_SDO_WRITE_1, 0x1800, 0x02, CANOPEN_STR_U32_BYTES(0xFF)}},
	{{CANOPEN_STR_SDO_WRITE_2, 0x1800, 0x05, CANOPEN_STR_U32_BYTES(CANOPEN_STR_TPDO1_EVENT_MS)}},
	{{CANOPEN_STR_SDO_WRITE_4, 0x1800, 0x01, CANOPEN_STR_U32_BYTES(TPDO1_COB_CANOPEN_STR_FL)}},

	// TPDO2 (0x280+N) : 0x2100 전류(16) / 0x2106 위치완료 / 0x2111 스톨 / 0x2112 고장 / 0x2114 리밋 / 0x2000 모드 / 0x1001 오류(각 8), 50ms
	{{CANOPEN_STR_SDO_WRITE_4, 0x1801, 0x01, CANOPEN_STR_U32_BYTES(TPDO2_COB_CANOPEN_STR_FL | CANOPEN_STR_PDO_COB_INVALID)}},
	{{CANOPEN_STR_SDO_WRITE_1, 0x1A01, 0x00, CANOPEN_STR_U32_BYTES(0)}},
	{{CANOPEN_STR_SDO_WRITE_4, 0x1A01, 0x01, CANOPEN_STR_U32_BYTES(CANOPEN_STR_PDO_MAP(0x2100, 0, 16))}},
	{{CANOPEN_STR_SDO_WRITE_4, 0x1A01, 0x02, CANOPEN_STR_U32_BYTES(CANOPEN_STR_PDO_MAP(0x2106, 0, 8))}},
	{{CANOPEN_STR_SDO_WRITE_4, 0x1A01, 0x03, CANOPEN_STR_U32_BYTES(CANOPEN_STR_PDO_MAP(0x2111, 0, 8))}},
	{{CANOPEN_STR_SDO_WRITE_4, 0x1A01, 0x04, CANOPEN_STR_U32_BYTES(CANOPEN_STR_PDO_MAP(0x2112, 0, 8))}},
	{{CANOPEN_STR_SDO_WRITE_4, 0x1A01, 0x05, CANOPEN_STR_U32_BYTES(CANOPEN_STR_PDO_MAP(0x2114, 0, 8))}},
	{{CANOPEN_STR_SDO_WRITE_4, 0x1A01, 0x06, CANOPEN_STR_U32_BYTES(CANOPEN_STR_PDO_MAP(0x2000, 0, 8))}},
	{{CANOPEN_STR_SDO_WRITE_4, 0x1A01, 0x07, CANOPEN_STR_U32_BYTES(CANOPEN_STR_PDO_MAP(0x1001, 0, 8))}},
	{{CANOPEN_STR_SDO_WRITE_1, 0x1A01, 0x00, CANOPEN_STR_U32_BYTES(7)}},
	{{CANOPEN_STR_SDO_WRITE_1, 0x1801, 0x02, CANOPEN_STR_U32_BYTES(0xFF)}},
	{{CANOPEN_STR_SDO_WRITE_2, 0x1801, 0x05, CANOPEN_STR_U32_BYTES(CANOPEN_STR_TPDO2_EVENT_MS)}},
	{{CANOPEN_STR_SDO_WRITE_4, 0x1801, 0x01, CANOPEN_STR_U32_BYTES(TPDO2_COB_CANOPEN_STR_FL)}},

	// RPDO1 (0x200+N) : 0x2000 모드(8) / 0x2001 지령값(16) / 0x2002 위치기준(8) / 0x2003 목표위치(32)
	{{CANOPEN_STR_SDO_WRITE_4, 0x1400, 0x01, CANOPEN_STR_U32_BYTES(RPDO1_COB_CANOPEN_STR_FL | CANOPEN_STR_PDO_COB_INVALID)}},
	{{CANOPEN_STR_SDO_WRITE_1, 0x1600, 0x00, CANOPEN_STR_U32_BYTES(0)}},
	{{CANOPEN_STR_SDO_WRITE_4, 0x1600, 0x01, CANOPEN_STR_U32_BYTES(CANOPEN_STR_PDO_MAP(STR_OBJ_CTRL_MODE, 0, 8))}},
	{{CANOPEN_STR_SDO_WRITE_4, 0x1600, 0x02, CANOPEN_STR_U32_BYTES(CANOPEN_STR_PDO_MAP(STR_OBJ_CTRL_VALUE, 0, 16))}},
	{{CANOPEN_STR_SDO_WRITE_4, 0x1600, 0x03, CANOPEN_STR_U32_BYTES(CANOPEN_STR_PDO_MAP(STR_OBJ_POS_REF, 0, 8))}},
	{{CANOPEN_STR_SDO_WRITE_4, 0x1600, 0x04, CANOPEN_STR_U32_BYTES(CANOPEN_STR_PDO_MAP(STR_OBJ_TARGET_POS, 0, 32))}},
	{{CANOPEN_STR_SDO_WRITE_1, 0x1600, 0x00, CANOPEN_STR_U32_BYTES(4)}},
	{{CANOPEN_STR_SDO_WRITE_1, 0x1400, 0x02, CANOPEN_STR_U32_BYTES(0xFF)}},
	{{CANOPEN_STR_SDO_WRITE_4, 0x1400, 0x01, CANOPEN_STR_U32_BYTES(RPDO1_COB_CANOPEN_STR_FL)}},

	// RPDO2 (0x300+N) : 0x2006 가속(16) / 0x2007 감속(16) / 0x2008 최대속도(16)
	{{CANOPEN_STR_SDO_WRITE_4, 0x1401, 0x01, CANOPEN_STR_U32_BYTES(RPDO2_COB_CANOPEN_STR_FL | CANOPEN_STR_PDO_COB_INVALID)}},
	{{CANOPEN_STR_SDO_WRITE_1, 0x1601, 0x00, CANOPEN_STR_U32_BYTES(0)}},
	{{CANOPEN_STR_SDO_WRITE_4, 0x1601, 0x01, CANOPEN_STR_U32_BYTES(CANOPEN_STR_PDO_MAP(STR_OBJ_ACC, 0, 16))}},
	{{CANOPEN_STR_SDO_WRITE_4, 0x1601, 0x02, CANOPEN_STR_U32_BYTES(CANOPEN_STR_PDO_MAP(STR_OBJ_DEC, 0, 16))}},
	{{CANOPEN_STR_SDO_WRITE_4, 0x1601, 0x03, CANOPEN_STR_U32_BYTES(CANOPEN_STR_PDO_MAP(STR_OBJ_MAX_SPEED, 0, 16))}},
	{{CANOPEN_STR_SDO_WRITE_1, 0x1601, 0x00, CANOPEN_STR_U32_BYTES(3)}},
	{{CANOPEN_STR_SDO_WRITE_1, 0x1401, 0x02, CANOPEN_STR_U32_BYTES(0xFF)}},
	{{CANOPEN_STR_SDO_WRITE_4, 0x1401, 0x01, CANOPEN_STR_U32_BYTES(RPDO2_COB_CANOPEN_STR_FL)}},
};
#define INIT_SDO_CNT_CANOPEN_STR_FL		(sizeof(INIT_SDO_CANOPEN_STR_FL) / sizeof(INIT_SDO_CANOPEN_STR_FL[0]))


static uint8_t _init_idx_CANOPEN_STR_FL = 0;
static uint8_t _init_retry_CANOPEN_STR_FL = 0;
static uint16_t _stroke_h_CANOPEN_STR_FL = 0;
static uint8_t _stroke_ok_CANOPEN_STR_FL = false;
static uint8_t _alive_tpdo1_CANOPEN_STR_FL = 0;
static uint8_t _alive_tpdo2_CANOPEN_STR_FL = 0;

void Reset_Initialize_CANOPEN_STR_FL(void)
{
	_init_idx_CANOPEN_STR_FL = 0;
	_init_retry_CANOPEN_STR_FL = 0;
	_stroke_h_CANOPEN_STR_FL = 0;
}


static void Init_Record_Err_CANOPEN_STR_FL(uint8_t err, const un_STR_SDO *req, uint32_t abort_code)
{
	CANOPEN_STR_FL_PROC_DATA.err_code = err;
	CANOPEN_STR_FL_PROC_DATA.sdo_err_index = req->CMD.index;
	CANOPEN_STR_FL_PROC_DATA.sdo_err_sub = req->CMD.sub;
	CANOPEN_STR_FL_PROC_DATA.sdo_err_abort = abort_code;
}

// 드라이버 무응답 : 통신 단절로 보고 Heartbeat/Boot-up 수신부터 다시 시작
static void Init_Fail_CANOPEN_STR_FL(uint8_t err)
{
	CANOPEN_STR_FL_PROC_DATA.err_code = err;
	CANOPEN_STR_FL_PROC_DATA.sdo_owner = STR_SDO_OWNER_NONE;
	CANOPEN_STR_FL_PROC_DATA.test_step = STR_INIT_STEP_DELAY;
	CANOPEN_STR_SDO_Reset(&CANOPEN_STR_FL_PROC_DATA.sdo);
	Reset_Initialize_CANOPEN_STR_FL();
	CANOPEN_STR_FL_RCV_DATA.IS_READY = false;
}

// 반환 : BUSY / DONE / ABORT(기록됨, 호출 측은 다음 항목 진행) / TIMEOUT
static uint8_t Init_SDO_CANOPEN_STR_FL(const un_STR_SDO *req)
{
	CANOPEN_STR_FL_PROC_DATA.sdo_owner = STR_SDO_OWNER_INIT;

	uint8_t result = CANOPEN_STR_SDO_Transfer(CANOPEN_STR_FL, &CANOPEN_STR_FL_PROC_DATA.sdo, req, &CANOPEN_STR_FL_PARSING_DATA);
	if(result == CANOPEN_STR_SDO_ABORT)
	{
		// 0x06040041 : PDO 매핑 불가 객체 (TPDO2 항목은 매뉴얼 미명시) -> 기록 후 다음 항목 진행
		Init_Record_Err_CANOPEN_STR_FL(STR_MOT_ERR_INIT_SDO_ABORT, req, CANOPEN_STR_FL_PROC_DATA.sdo.abort_code);
#if (CANOPEN_STR_LOG_ENABLE == 1)
		printf("[CANOPEN_STR_FL] SDO ABORT %04X-%02X : %08lX\r\n", req->CMD.index, req->CMD.sub, (unsigned long)CANOPEN_STR_FL_PROC_DATA.sdo.abort_code);
#endif
	}
	if(result == CANOPEN_STR_SDO_TIMEOUT)
	{
		Init_Record_Err_CANOPEN_STR_FL(STR_MOT_ERR_INIT_SDO_TIMEOUT, req, 0);
	}
	return result;
}

// 파라미터 SDO (제한값) : 0 최대속도 / 1 가속 / 2 감속 / 3 전류 제한(0이면 생략)
static uint8_t Init_Param_Make_CANOPEN_STR_FL(uint8_t idx, un_STR_SDO *req)
{
	st_STR_limit_comm *l = &CANOPEN_STR_FL_PROC_DATA.set_limit;

	switch(idx)
	{
		case 0:	CANOPEN_STR_SDO_Make(req, CANOPEN_STR_SDO_WRITE_2, STR_OBJ_MAX_SPEED, 0x00, l->MaxSpeed);	return true;
		case 1:	CANOPEN_STR_SDO_Make(req, CANOPEN_STR_SDO_WRITE_2, STR_OBJ_ACC, 0x00, l->Acc);				return true;
		case 2:	CANOPEN_STR_SDO_Make(req, CANOPEN_STR_SDO_WRITE_2, STR_OBJ_DEC, 0x00, l->Dec);				return true;
		case 3:
			if(l->CurrentLimit == 0)	{return false;}
			CANOPEN_STR_SDO_Make(req, CANOPEN_STR_SDO_WRITE_2, STR_OBJ_REG_WORK_CURRENT, 0x00, l->CurrentLimit);
			return true;
	}
	return false;
}


void Proc_Initialize_CANOPEN_STR_FL(void)
{
	pst_CANOPEN_STR_PROC p = &CANOPEN_STR_FL_PROC_DATA;
	uint8_t *step = &p->test_step;
	un_STR_SDO req;
	uint8_t result;

	switch(*step)
	{
		case STR_INIT_STEP_DELAY:
			{
				if(TIMER_END != Check_Wait_Time_Active_CANOPEN_STR_FL())	{	break;	}

				Reset_Initialize_CANOPEN_STR_FL();
				*step = STR_INIT_STEP_NMT_PRE_OPERATION;
			}
			break;
		case STR_INIT_STEP_NMT_PRE_OPERATION:
			{
				if(CANOPEN_STR_NMT_Write(CANOPEN_STR_FL, CANOPEN_STR_NMT_PRE_OPERATION) != true)	{	break;	}

				Set_Wait_Time_Active_CANOPEN_STR_FL(CANOPEN_STR_NMT_WAIT_MS);
				*step = STR_INIT_STEP_SDO_TABLE;
			}
			break;
		case STR_INIT_STEP_SDO_TABLE:
			{
				if(TIMER_END != Check_Wait_Time_Active_CANOPEN_STR_FL())	{	break;	}

				if(_init_idx_CANOPEN_STR_FL < INIT_SDO_CNT_CANOPEN_STR_FL)
				{
					result = Init_SDO_CANOPEN_STR_FL(&INIT_SDO_CANOPEN_STR_FL[_init_idx_CANOPEN_STR_FL]);
					if(result == CANOPEN_STR_SDO_BUSY)		{	break;	}
					if(result == CANOPEN_STR_SDO_TIMEOUT)	{	Init_Fail_CANOPEN_STR_FL(STR_MOT_ERR_INIT_SDO_TIMEOUT);	break;	}
					_init_idx_CANOPEN_STR_FL++;
					break;
				}
				_init_idx_CANOPEN_STR_FL = 0;
				*step = STR_INIT_STEP_PARAM;
			}
			break;
		case STR_INIT_STEP_PARAM:
			{
				if(_init_idx_CANOPEN_STR_FL < 4)
				{
					if(Init_Param_Make_CANOPEN_STR_FL(_init_idx_CANOPEN_STR_FL, &req) != true)
					{
						_init_idx_CANOPEN_STR_FL++;
						break;
					}
					result = Init_SDO_CANOPEN_STR_FL(&req);
					if(result == CANOPEN_STR_SDO_BUSY)		{	break;	}
					if(result == CANOPEN_STR_SDO_TIMEOUT)	{	Init_Fail_CANOPEN_STR_FL(STR_MOT_ERR_INIT_SDO_TIMEOUT);	break;	}
					_init_idx_CANOPEN_STR_FL++;
					break;
				}
				_init_idx_CANOPEN_STR_FL = 0;
				*step = STR_INIT_STEP_STROKE_H;
			}
			break;
		case STR_INIT_STEP_STROKE_H:
			{
				CANOPEN_STR_SDO_Make(&req, CANOPEN_STR_SDO_READ, STR_OBJ_REG_STROKE_H, 0x00, 0);
				result = Init_SDO_CANOPEN_STR_FL(&req);
				if(result == CANOPEN_STR_SDO_BUSY)		{	break;	}
				if(result == CANOPEN_STR_SDO_TIMEOUT)	{	Init_Fail_CANOPEN_STR_FL(STR_MOT_ERR_INIT_SDO_TIMEOUT);	break;	}

				_stroke_ok_CANOPEN_STR_FL = (result == CANOPEN_STR_SDO_DONE) ? true : false;
				_stroke_h_CANOPEN_STR_FL = (uint16_t)CANOPEN_STR_SDO_Get_Value(&p->sdo.resp);
				*step = STR_INIT_STEP_STROKE_L;
			}
			break;
		case STR_INIT_STEP_STROKE_L:
			{
				CANOPEN_STR_SDO_Make(&req, CANOPEN_STR_SDO_READ, STR_OBJ_REG_STROKE_L, 0x00, 0);
				result = Init_SDO_CANOPEN_STR_FL(&req);
				if(result == CANOPEN_STR_SDO_BUSY)		{	break;	}
				if(result == CANOPEN_STR_SDO_TIMEOUT)	{	Init_Fail_CANOPEN_STR_FL(STR_MOT_ERR_INIT_SDO_TIMEOUT);	break;	}

				if((_stroke_ok_CANOPEN_STR_FL == true) && (result == CANOPEN_STR_SDO_DONE))
				{
					p->stroke = ((uint32_t)_stroke_h_CANOPEN_STR_FL << 16) | (CANOPEN_STR_SDO_Get_Value(&p->sdo.resp) & 0xFFFFU);
				}
				else
				{
					p->stroke = 0;		// 스트로크 미확인 -> 위치 소프트 리밋 미적용
				}
				p->sdo_owner = STR_SDO_OWNER_NONE;
				_init_retry_CANOPEN_STR_FL = 0;
				*step = STR_INIT_STEP_NMT_OPERATION;
			}
			break;
		case STR_INIT_STEP_NMT_OPERATION:
			{
				_alive_tpdo1_CANOPEN_STR_FL = CANOPEN_STR_FL_PARSING_DATA.ALIVE_tpdo1;
				_alive_tpdo2_CANOPEN_STR_FL = CANOPEN_STR_FL_PARSING_DATA.ALIVE_tpdo2;
				if(CANOPEN_STR_NMT_Write(CANOPEN_STR_FL, CANOPEN_STR_NMT_START) != true)	{	break;	}

				Set_Wait_Time_Active_CANOPEN_STR_FL(CANOPEN_STR_OPERATIONAL_WAIT_MS);
				*step = STR_INIT_STEP_OPERATION_WAIT;
			}
			break;
		case STR_INIT_STEP_OPERATION_WAIT:
			{
				// TPDO1, TPDO2 모두 수신되면 Operational 완료
				if((_alive_tpdo1_CANOPEN_STR_FL != CANOPEN_STR_FL_PARSING_DATA.ALIVE_tpdo1) && (_alive_tpdo2_CANOPEN_STR_FL != CANOPEN_STR_FL_PARSING_DATA.ALIVE_tpdo2))
				{
					*step = STR_INIT_STEP_END;
					break;
				}
				if(TIMER_END != Check_Wait_Time_Active_CANOPEN_STR_FL())	{	break;	}

				if(_init_retry_CANOPEN_STR_FL < 2)
				{
					_init_retry_CANOPEN_STR_FL++;
					*step = STR_INIT_STEP_NMT_OPERATION;
					break;
				}
				Init_Fail_CANOPEN_STR_FL(STR_MOT_ERR_INIT_OPERATIONAL);
			}
			break;
		case STR_INIT_STEP_END:
			{
				p->IS_SET_MOT_INIT = true;
				p->IS_SET_COMM = false;
				p->mot_mode_comm = STR_MOT_MODE_NONE;
				p->mot_mode_state = STR_MOT_MODE_NONE;
				p->mot_state = STR_MOT_STATE_IDLE;
				p->sdo_owner = STR_SDO_OWNER_NONE;
				p->set_limit.IS_SET_RPDO2 = false;			// Init 파라미터 단계에서 송신 완료
				p->set_limit.IS_SET_CURRENT_LIMIT = false;
				_init_idx_CANOPEN_STR_FL = 0;
				*step = STEP0;
			}
			break;
		default:
			{
				*step = STR_INIT_STEP_DELAY;
			}
			break;
	}
}
