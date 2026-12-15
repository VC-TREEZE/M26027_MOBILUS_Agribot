#include "DRV_RR_md_initialize.h"


#define TPDO1_COB_CANOPEN_DRV_RR		(CANOPEN_DRV_COB_TPDO1 + CANOPEN_DRV_RR)
#define TPDO2_COB_CANOPEN_DRV_RR		(CANOPEN_DRV_COB_TPDO2 + CANOPEN_DRV_RR)
#define TPDO3_COB_CANOPEN_DRV_RR		(CANOPEN_DRV_COB_TPDO3 + CANOPEN_DRV_RR)
#define RPDO1_COB_CANOPEN_DRV_RR		(CANOPEN_DRV_COB_RPDO1 + CANOPEN_DRV_RR)
#define RPDO2_COB_CANOPEN_DRV_RR		(CANOPEN_DRV_COB_RPDO2 + CANOPEN_DRV_RR)


/*
 * Init SDO 테이블 (Pre-Operational 상태에서 실행, 구동모터 시퀀스 문서 4.2절 44건 + 최대 제동전류 0x406C)
 * PDO 설정 순서 : COB-ID 정지(bit31) -> 매핑 해제 -> 매핑 항목 -> 매핑 개수 -> 전송 타입 -> (Event timer) -> COB-ID 시작
 * 실기 미확인 항목은 Abort 시 대체 요청을 1회 자동 송신한다. (Init_Alt_Make)
 *   - TPDO1 0x2102 32비트 매핑 Abort -> 16비트 매핑 (TPDO1 DLC 6, 수신부에서 부호 확장)
 *   - 2바이트 쓰기(0x2B) 길이 Abort(0x0607001x) -> 4바이트 쓰기(0x23)
 */
static const un_DRV_SDO INIT_SDO_CANOPEN_DRV_RR[] =
{
	// 감시 기능 OFF / 안전 초기 모드
	{{CANOPEN_DRV_SDO_WRITE_4, 0x1016, 0x01, CANOPEN_DRV_U32_BYTES(0)}},							// 마스터 하트비트 감시 OFF
	{{CANOPEN_DRV_SDO_WRITE_4, 0x1006, 0x00, CANOPEN_DRV_U32_BYTES(0)}},							// SYNC 감시 OFF
	{{CANOPEN_DRV_SDO_WRITE_2, DRV_OBJ_REG_COMM_STOP_TIME, 0x00, CANOPEN_DRV_U32_BYTES(CANOPEN_DRV_COMM_STOP_TIME)}},	// 통신 단절 정지 시간
	{{CANOPEN_DRV_SDO_WRITE_2, DRV_OBJ_REG_BRAKE_CURRENT, 0x00, CANOPEN_DRV_U32_BYTES(CANOPEN_DRV_BRAKE_CURRENT_001A)}},	// 최대 제동전류 (CANOPEN_DRV_BRAKE_CURRENT_PCT)
	{{CANOPEN_DRV_SDO_WRITE_1, DRV_OBJ_CTRL_MODE, 0x00, CANOPEN_DRV_U32_BYTES(DRV_HW_MODE_STOP)}},	// 제어 모드 = 정상 정지

	// TPDO1 (0x180+N) : 0x2105 위치(32) / 0x2102 정류주파수(32), 10ms
	{{CANOPEN_DRV_SDO_WRITE_4, 0x1800, 0x01, CANOPEN_DRV_U32_BYTES(TPDO1_COB_CANOPEN_DRV_RR | CANOPEN_DRV_PDO_COB_INVALID)}},
	{{CANOPEN_DRV_SDO_WRITE_1, 0x1A00, 0x00, CANOPEN_DRV_U32_BYTES(0)}},
	{{CANOPEN_DRV_SDO_WRITE_4, 0x1A00, 0x01, CANOPEN_DRV_U32_BYTES(CANOPEN_DRV_PDO_MAP(DRV_OBJ_POSITION, 0, 32))}},
	{{CANOPEN_DRV_SDO_WRITE_4, 0x1A00, 0x02, CANOPEN_DRV_U32_BYTES(CANOPEN_DRV_PDO_MAP(DRV_OBJ_COMM_FREQ, 0, 32))}},
	{{CANOPEN_DRV_SDO_WRITE_1, 0x1A00, 0x00, CANOPEN_DRV_U32_BYTES(2)}},
	{{CANOPEN_DRV_SDO_WRITE_1, 0x1800, 0x02, CANOPEN_DRV_U32_BYTES(0xFF)}},
	{{CANOPEN_DRV_SDO_WRITE_2, 0x1800, 0x05, CANOPEN_DRV_U32_BYTES(CANOPEN_DRV_TPDO1_EVENT_MS)}},
	{{CANOPEN_DRV_SDO_WRITE_4, 0x1800, 0x01, CANOPEN_DRV_U32_BYTES(TPDO1_COB_CANOPEN_DRV_RR)}},

	// TPDO2 (0x280+N) : 0x2100 상전류(16) / 0x210C 전원전류(16) / 0x2101 출력 PWM(16) / 0x210F 온도(16), 10ms
	{{CANOPEN_DRV_SDO_WRITE_4, 0x1801, 0x01, CANOPEN_DRV_U32_BYTES(TPDO2_COB_CANOPEN_DRV_RR | CANOPEN_DRV_PDO_COB_INVALID)}},
	{{CANOPEN_DRV_SDO_WRITE_1, 0x1A01, 0x00, CANOPEN_DRV_U32_BYTES(0)}},
	{{CANOPEN_DRV_SDO_WRITE_4, 0x1A01, 0x01, CANOPEN_DRV_U32_BYTES(CANOPEN_DRV_PDO_MAP(DRV_OBJ_PHASE_CURRENT, 0, 16))}},
	{{CANOPEN_DRV_SDO_WRITE_4, 0x1A01, 0x02, CANOPEN_DRV_U32_BYTES(CANOPEN_DRV_PDO_MAP(DRV_OBJ_BUS_CURRENT, 0, 16))}},
	{{CANOPEN_DRV_SDO_WRITE_4, 0x1A01, 0x03, CANOPEN_DRV_U32_BYTES(CANOPEN_DRV_PDO_MAP(DRV_OBJ_OUTPUT_PWM, 0, 16))}},
	{{CANOPEN_DRV_SDO_WRITE_4, 0x1A01, 0x04, CANOPEN_DRV_U32_BYTES(CANOPEN_DRV_PDO_MAP(DRV_OBJ_TEMP, 0, 16))}},
	{{CANOPEN_DRV_SDO_WRITE_1, 0x1A01, 0x00, CANOPEN_DRV_U32_BYTES(4)}},
	{{CANOPEN_DRV_SDO_WRITE_1, 0x1801, 0x02, CANOPEN_DRV_U32_BYTES(0xFF)}},
	{{CANOPEN_DRV_SDO_WRITE_2, 0x1801, 0x05, CANOPEN_DRV_U32_BYTES(CANOPEN_DRV_TPDO2_EVENT_MS)}},
	{{CANOPEN_DRV_SDO_WRITE_4, 0x1801, 0x01, CANOPEN_DRV_U32_BYTES(TPDO2_COB_CANOPEN_DRV_RR)}},

	// TPDO3 (0x380+N) : 0x2112 고장 / 0x2111 스톨 / 0x2000 모드 / 0x1001 오류 (각 8), 50ms
	{{CANOPEN_DRV_SDO_WRITE_4, 0x1802, 0x01, CANOPEN_DRV_U32_BYTES(TPDO3_COB_CANOPEN_DRV_RR | CANOPEN_DRV_PDO_COB_INVALID)}},
	{{CANOPEN_DRV_SDO_WRITE_1, 0x1A02, 0x00, CANOPEN_DRV_U32_BYTES(0)}},
	{{CANOPEN_DRV_SDO_WRITE_4, 0x1A02, 0x01, CANOPEN_DRV_U32_BYTES(CANOPEN_DRV_PDO_MAP(DRV_OBJ_FAULT, 0, 8))}},
	{{CANOPEN_DRV_SDO_WRITE_4, 0x1A02, 0x02, CANOPEN_DRV_U32_BYTES(CANOPEN_DRV_PDO_MAP(DRV_OBJ_STALL, 0, 8))}},
	{{CANOPEN_DRV_SDO_WRITE_4, 0x1A02, 0x03, CANOPEN_DRV_U32_BYTES(CANOPEN_DRV_PDO_MAP(DRV_OBJ_CTRL_MODE, 0, 8))}},
	{{CANOPEN_DRV_SDO_WRITE_4, 0x1A02, 0x04, CANOPEN_DRV_U32_BYTES(CANOPEN_DRV_PDO_MAP(DRV_OBJ_ERR_REGISTER, 0, 8))}},
	{{CANOPEN_DRV_SDO_WRITE_1, 0x1A02, 0x00, CANOPEN_DRV_U32_BYTES(4)}},
	{{CANOPEN_DRV_SDO_WRITE_1, 0x1802, 0x02, CANOPEN_DRV_U32_BYTES(0xFF)}},
	{{CANOPEN_DRV_SDO_WRITE_2, 0x1802, 0x05, CANOPEN_DRV_U32_BYTES(CANOPEN_DRV_TPDO3_EVENT_MS)}},
	{{CANOPEN_DRV_SDO_WRITE_4, 0x1802, 0x01, CANOPEN_DRV_U32_BYTES(TPDO3_COB_CANOPEN_DRV_RR)}},

	// RPDO1 (0x200+N) : 0x2000 모드(8) / 0x2001 지령값(16) / 0x2002 위치기준(8) / 0x2003 목표위치(32)
	{{CANOPEN_DRV_SDO_WRITE_4, 0x1400, 0x01, CANOPEN_DRV_U32_BYTES(RPDO1_COB_CANOPEN_DRV_RR | CANOPEN_DRV_PDO_COB_INVALID)}},
	{{CANOPEN_DRV_SDO_WRITE_1, 0x1600, 0x00, CANOPEN_DRV_U32_BYTES(0)}},
	{{CANOPEN_DRV_SDO_WRITE_4, 0x1600, 0x01, CANOPEN_DRV_U32_BYTES(CANOPEN_DRV_PDO_MAP(DRV_OBJ_CTRL_MODE, 0, 8))}},
	{{CANOPEN_DRV_SDO_WRITE_4, 0x1600, 0x02, CANOPEN_DRV_U32_BYTES(CANOPEN_DRV_PDO_MAP(DRV_OBJ_CTRL_VALUE, 0, 16))}},
	{{CANOPEN_DRV_SDO_WRITE_4, 0x1600, 0x03, CANOPEN_DRV_U32_BYTES(CANOPEN_DRV_PDO_MAP(DRV_OBJ_POS_REF, 0, 8))}},
	{{CANOPEN_DRV_SDO_WRITE_4, 0x1600, 0x04, CANOPEN_DRV_U32_BYTES(CANOPEN_DRV_PDO_MAP(DRV_OBJ_TARGET_POS, 0, 32))}},
	{{CANOPEN_DRV_SDO_WRITE_1, 0x1600, 0x00, CANOPEN_DRV_U32_BYTES(4)}},
	{{CANOPEN_DRV_SDO_WRITE_1, 0x1400, 0x02, CANOPEN_DRV_U32_BYTES(0xFF)}},
	{{CANOPEN_DRV_SDO_WRITE_4, 0x1400, 0x01, CANOPEN_DRV_U32_BYTES(RPDO1_COB_CANOPEN_DRV_RR)}},

	// RPDO2 (0x300+N) : 0x2006 가속(16) / 0x2007 감속(16) / 0x2008 최대속도(16)
	{{CANOPEN_DRV_SDO_WRITE_4, 0x1401, 0x01, CANOPEN_DRV_U32_BYTES(RPDO2_COB_CANOPEN_DRV_RR | CANOPEN_DRV_PDO_COB_INVALID)}},
	{{CANOPEN_DRV_SDO_WRITE_1, 0x1601, 0x00, CANOPEN_DRV_U32_BYTES(0)}},
	{{CANOPEN_DRV_SDO_WRITE_4, 0x1601, 0x01, CANOPEN_DRV_U32_BYTES(CANOPEN_DRV_PDO_MAP(DRV_OBJ_ACC, 0, 16))}},
	{{CANOPEN_DRV_SDO_WRITE_4, 0x1601, 0x02, CANOPEN_DRV_U32_BYTES(CANOPEN_DRV_PDO_MAP(DRV_OBJ_DEC, 0, 16))}},
	{{CANOPEN_DRV_SDO_WRITE_4, 0x1601, 0x03, CANOPEN_DRV_U32_BYTES(CANOPEN_DRV_PDO_MAP(DRV_OBJ_MAX_SPEED, 0, 16))}},
	{{CANOPEN_DRV_SDO_WRITE_1, 0x1601, 0x00, CANOPEN_DRV_U32_BYTES(3)}},
	{{CANOPEN_DRV_SDO_WRITE_1, 0x1401, 0x02, CANOPEN_DRV_U32_BYTES(0xFF)}},
	{{CANOPEN_DRV_SDO_WRITE_4, 0x1401, 0x01, CANOPEN_DRV_U32_BYTES(RPDO2_COB_CANOPEN_DRV_RR)}},
};
#define INIT_SDO_CNT_CANOPEN_DRV_RR		(sizeof(INIT_SDO_CANOPEN_DRV_RR) / sizeof(INIT_SDO_CANOPEN_DRV_RR[0]))

#define INIT_PARAM_CNT_CANOPEN_DRV_RR	(4U)

// 대체 요청 종류
#define INIT_ALT_NONE					0
#define INIT_ALT_SPEED_16BIT			1		// TPDO1 0x2102 16비트 매핑
#define INIT_ALT_WRITE_4BYTE			2		// 2바이트 -> 4바이트 쓰기


static uint8_t _init_idx_CANOPEN_DRV_RR = 0;
static uint8_t _init_retry_CANOPEN_DRV_RR = 0;
static uint8_t _init_alt_CANOPEN_DRV_RR = INIT_ALT_NONE;
static un_DRV_SDO _init_alt_req_CANOPEN_DRV_RR;
static uint8_t _alive_tpdo1_CANOPEN_DRV_RR = 0;
static uint8_t _alive_tpdo2_CANOPEN_DRV_RR = 0;
static uint8_t _alive_tpdo3_CANOPEN_DRV_RR = 0;

void Reset_Initialize_CANOPEN_DRV_RR(void)
{
	_init_idx_CANOPEN_DRV_RR = 0;
	_init_retry_CANOPEN_DRV_RR = 0;
	_init_alt_CANOPEN_DRV_RR = INIT_ALT_NONE;
}


static void Init_Record_Err_CANOPEN_DRV_RR(uint8_t err, const un_DRV_SDO *req, uint32_t abort_code)
{
	CANOPEN_DRV_RR_PROC_DATA.err_code = err;
	CANOPEN_DRV_RR_PROC_DATA.sdo_err_index = req->CMD.index;
	CANOPEN_DRV_RR_PROC_DATA.sdo_err_sub = req->CMD.sub;
	CANOPEN_DRV_RR_PROC_DATA.sdo_err_abort = abort_code;
#if (CANOPEN_DRV_LOG_ENABLE == 1)
	printf("[CANOPEN_DRV_RR] SDO ERR %u %04X-%02X : %08lX\r\n", err, req->CMD.index, req->CMD.sub, (unsigned long)abort_code);
#endif
}

// 드라이버 무응답 : 통신 단절로 보고 Heartbeat/Boot-up 수신부터 다시 시작
static void Init_Fail_CANOPEN_DRV_RR(uint8_t err)
{
	CANOPEN_DRV_RR_PROC_DATA.err_code = err;
	CANOPEN_DRV_RR_PROC_DATA.sdo_owner = DRV_SDO_OWNER_NONE;
	CANOPEN_DRV_RR_PROC_DATA.test_step = DRV_INIT_STEP_DELAY;
	CANOPEN_DRV_SDO_Reset(&CANOPEN_DRV_RR_PROC_DATA.sdo);
	Reset_Initialize_CANOPEN_DRV_RR();
	CANOPEN_DRV_RR_RCV_DATA.IS_READY = false;
}

// Abort 시 대체 요청 생성 (반환 : INIT_ALT_* , NONE = 대체 없음)
static uint8_t Init_Alt_Make_CANOPEN_DRV_RR(const un_DRV_SDO *req, uint32_t abort_code, un_DRV_SDO *alt)
{
	uint32_t value = CANOPEN_DRV_SDO_Get_Value(req);

	// TPDO1 정류주파수 32비트 매핑 불가 -> 16비트 (제조사 CAN 예제 사례)
	if((req->CMD.index == 0x1A00) && (req->CMD.sub == 0x02) && (value == CANOPEN_DRV_PDO_MAP(DRV_OBJ_COMM_FREQ, 0, 32)))
	{
		CANOPEN_DRV_SDO_Make(alt, CANOPEN_DRV_SDO_WRITE_4, 0x1A00, 0x02, CANOPEN_DRV_PDO_MAP(DRV_OBJ_COMM_FREQ, 0, 16));
		return INIT_ALT_SPEED_16BIT;
	}

	// 데이터 길이 불일치 -> 4바이트 쓰기 (조향 드라이버 0x2006~0x2008 실측 사례)
	if((req->CMD.cs == CANOPEN_DRV_SDO_WRITE_2) &&
	   ((abort_code == CANOPEN_DRV_ABORT_LEN) || (abort_code == CANOPEN_DRV_ABORT_LEN_HIGH) || (abort_code == CANOPEN_DRV_ABORT_LEN_LOW)))
	{
		*alt = *req;
		alt->CMD.cs = CANOPEN_DRV_SDO_WRITE_4;
		return INIT_ALT_WRITE_4BYTE;
	}
	return INIT_ALT_NONE;
}

// SDO 1건 처리 (대체 요청 포함)
// 반환 : BUSY / DONE / ABORT(기록됨, 호출 측은 다음 항목 진행) / TIMEOUT
static uint8_t Init_SDO_CANOPEN_DRV_RR(const un_DRV_SDO *req)
{
	pst_CANOPEN_DRV_PROC p = &CANOPEN_DRV_RR_PROC_DATA;
	const un_DRV_SDO *tx = (_init_alt_CANOPEN_DRV_RR != INIT_ALT_NONE) ? &_init_alt_req_CANOPEN_DRV_RR : req;

	p->sdo_owner = DRV_SDO_OWNER_INIT;

	uint8_t result = CANOPEN_DRV_SDO_Transfer(CANOPEN_DRV_RR, &p->sdo, tx, &CANOPEN_DRV_RR_PARSING_DATA);
	if(result == CANOPEN_DRV_SDO_BUSY)	{return result;}

	if(result == CANOPEN_DRV_SDO_ABORT)
	{
		if(_init_alt_CANOPEN_DRV_RR == INIT_ALT_NONE)
		{
			_init_alt_CANOPEN_DRV_RR = Init_Alt_Make_CANOPEN_DRV_RR(req, p->sdo.abort_code, &_init_alt_req_CANOPEN_DRV_RR);
			if(_init_alt_CANOPEN_DRV_RR != INIT_ALT_NONE)
			{
				return CANOPEN_DRV_SDO_BUSY;		// 다음 루프에 대체 요청 송신
			}
		}
		// 0x06040041 : PDO 매핑 불가 객체 등 -> 기록 후 다음 항목 진행
		Init_Record_Err_CANOPEN_DRV_RR(DRV_MOT_ERR_INIT_SDO_ABORT, tx, p->sdo.abort_code);
	}
	else if(result == CANOPEN_DRV_SDO_DONE)
	{
		if(_init_alt_CANOPEN_DRV_RR == INIT_ALT_SPEED_16BIT)	{p->IS_SPEED_16BIT = true;}
		if((_init_alt_CANOPEN_DRV_RR == INIT_ALT_WRITE_4BYTE) &&
		   ((req->CMD.index == DRV_OBJ_ACC) || (req->CMD.index == DRV_OBJ_DEC) || (req->CMD.index == DRV_OBJ_MAX_SPEED)))
		{
			p->IS_PARAM_4BYTE = true;		// 나머지 운전 파라미터는 처음부터 4바이트로 송신
		}
	}
	else	// TIMEOUT
	{
		Init_Record_Err_CANOPEN_DRV_RR(DRV_MOT_ERR_INIT_SDO_TIMEOUT, tx, 0);
	}

	_init_alt_CANOPEN_DRV_RR = INIT_ALT_NONE;
	return result;
}

// 파라미터 SDO (제한값) : 0 최대속도 / 1 가속 / 2 감속 / 3 최대 부하전류(0이면 생략)
//  0x2008 : 실측 확정 4바이트(0x23). 0x2006/0x2007 : 2바이트, 길이 Abort 시 4바이트 대체
static uint8_t Init_Param_Make_CANOPEN_DRV_RR(uint8_t idx, un_DRV_SDO *req)
{
	st_DRV_limit_comm *l = &CANOPEN_DRV_RR_PROC_DATA.set_limit;
	uint8_t cs = (CANOPEN_DRV_RR_PROC_DATA.IS_PARAM_4BYTE == true) ? CANOPEN_DRV_SDO_WRITE_4 : CANOPEN_DRV_SDO_WRITE_2;

	switch(idx)
	{
		case 0:	CANOPEN_DRV_SDO_Make(req, CANOPEN_DRV_SDO_WRITE_4, DRV_OBJ_MAX_SPEED, 0x00, l->MaxSpeed);	return true;
		case 1:	CANOPEN_DRV_SDO_Make(req, cs, DRV_OBJ_ACC, 0x00, l->Acc);				return true;
		case 2:	CANOPEN_DRV_SDO_Make(req, cs, DRV_OBJ_DEC, 0x00, l->Dec);				return true;
		case 3:
			if(l->CurrentLimit == 0)	{return false;}
			CANOPEN_DRV_SDO_Make(req, CANOPEN_DRV_SDO_WRITE_2, DRV_OBJ_REG_MAX_CURRENT, 0x00, l->CurrentLimit);
			return true;
	}
	return false;
}


void Proc_Initialize_CANOPEN_DRV_RR(void)
{
	pst_CANOPEN_DRV_PROC p = &CANOPEN_DRV_RR_PROC_DATA;
	uint8_t *step = &p->test_step;
	un_DRV_SDO req;
	uint8_t result;

	switch(*step)
	{
		case DRV_INIT_STEP_DELAY:
			{
				if(TIMER_END != Check_Wait_Time_Active_CANOPEN_DRV_RR())	{	break;	}

				Reset_Initialize_CANOPEN_DRV_RR();
				p->IS_SPEED_16BIT = false;
				p->IS_PARAM_4BYTE = false;
				*step = DRV_INIT_STEP_NMT_PRE_OPERATION;
			}
			break;
		case DRV_INIT_STEP_NMT_PRE_OPERATION:
			{
				if(CANOPEN_DRV_NMT_Write(CANOPEN_DRV_RR, CANOPEN_DRV_NMT_PRE_OPERATION) != true)	{	break;	}

				Set_Wait_Time_Active_CANOPEN_DRV_RR(CANOPEN_DRV_NMT_WAIT_MS);
				*step = DRV_INIT_STEP_SDO_TABLE;
			}
			break;
		case DRV_INIT_STEP_SDO_TABLE:
			{
				if(TIMER_END != Check_Wait_Time_Active_CANOPEN_DRV_RR())	{	break;	}

				if(_init_idx_CANOPEN_DRV_RR < INIT_SDO_CNT_CANOPEN_DRV_RR)
				{
					result = Init_SDO_CANOPEN_DRV_RR(&INIT_SDO_CANOPEN_DRV_RR[_init_idx_CANOPEN_DRV_RR]);
					if(result == CANOPEN_DRV_SDO_BUSY)		{	break;	}
					if(result == CANOPEN_DRV_SDO_TIMEOUT)	{	Init_Fail_CANOPEN_DRV_RR(DRV_MOT_ERR_INIT_SDO_TIMEOUT);	break;	}
					_init_idx_CANOPEN_DRV_RR++;
					break;
				}
				_init_idx_CANOPEN_DRV_RR = 0;
				*step = DRV_INIT_STEP_PARAM;
			}
			break;
		case DRV_INIT_STEP_PARAM:
			{
				if(_init_idx_CANOPEN_DRV_RR < INIT_PARAM_CNT_CANOPEN_DRV_RR)
				{
					if(Init_Param_Make_CANOPEN_DRV_RR(_init_idx_CANOPEN_DRV_RR, &req) != true)
					{
						_init_idx_CANOPEN_DRV_RR++;
						break;
					}
					result = Init_SDO_CANOPEN_DRV_RR(&req);
					if(result == CANOPEN_DRV_SDO_BUSY)		{	break;	}
					if(result == CANOPEN_DRV_SDO_TIMEOUT)	{	Init_Fail_CANOPEN_DRV_RR(DRV_MOT_ERR_INIT_SDO_TIMEOUT);	break;	}
					_init_idx_CANOPEN_DRV_RR++;
					break;
				}
				_init_idx_CANOPEN_DRV_RR = 0;
				p->sdo_owner = DRV_SDO_OWNER_NONE;
				_init_retry_CANOPEN_DRV_RR = 0;
				*step = DRV_INIT_STEP_NMT_OPERATION;
			}
			break;
		case DRV_INIT_STEP_NMT_OPERATION:
			{
				_alive_tpdo1_CANOPEN_DRV_RR = CANOPEN_DRV_RR_PARSING_DATA.ALIVE_tpdo1;
				_alive_tpdo2_CANOPEN_DRV_RR = CANOPEN_DRV_RR_PARSING_DATA.ALIVE_tpdo2;
				_alive_tpdo3_CANOPEN_DRV_RR = CANOPEN_DRV_RR_PARSING_DATA.ALIVE_tpdo3;
				if(CANOPEN_DRV_NMT_Write(CANOPEN_DRV_RR, CANOPEN_DRV_NMT_START) != true)	{	break;	}

				Set_Wait_Time_Active_CANOPEN_DRV_RR(CANOPEN_DRV_OPERATIONAL_WAIT_MS);
				*step = DRV_INIT_STEP_OPERATION_WAIT;
			}
			break;
		case DRV_INIT_STEP_OPERATION_WAIT:
			{
				// TPDO1, TPDO2, TPDO3 모두 수신되면 Operational 완료
				if((_alive_tpdo1_CANOPEN_DRV_RR != CANOPEN_DRV_RR_PARSING_DATA.ALIVE_tpdo1) &&
				   (_alive_tpdo2_CANOPEN_DRV_RR != CANOPEN_DRV_RR_PARSING_DATA.ALIVE_tpdo2) &&
				   (_alive_tpdo3_CANOPEN_DRV_RR != CANOPEN_DRV_RR_PARSING_DATA.ALIVE_tpdo3))
				{
					*step = DRV_INIT_STEP_END;
					break;
				}
				if(TIMER_END != Check_Wait_Time_Active_CANOPEN_DRV_RR())	{	break;	}

				if(_init_retry_CANOPEN_DRV_RR < 2)
				{
					_init_retry_CANOPEN_DRV_RR++;
					*step = DRV_INIT_STEP_NMT_OPERATION;
					break;
				}
				Init_Fail_CANOPEN_DRV_RR(DRV_MOT_ERR_INIT_OPERATIONAL);
			}
			break;
		case DRV_INIT_STEP_END:
			{
				p->IS_SET_MOT_INIT = true;
				p->IS_SET_COMM = false;
				p->mot_mode_comm = DRV_MOT_MODE_NONE;
				p->mot_mode_state = DRV_MOT_MODE_NONE;
				p->mot_mode_run = DRV_MOT_MODE_STOP;			// 드라이버는 정상 정지(0x10) 상태
				p->mot_state = DRV_MOT_STATE_IDLE;
				p->sdo_owner = DRV_SDO_OWNER_NONE;
				p->set_limit.IS_SET_RPDO2 = false;			// Init 파라미터 단계에서 송신 완료
				p->set_limit.IS_SET_CURRENT_LIMIT = false;
				_init_idx_CANOPEN_DRV_RR = 0;
				*step = STEP0;
			}
			break;
		default:
			{
				*step = DRV_INIT_STEP_DELAY;
			}
			break;
	}
}
