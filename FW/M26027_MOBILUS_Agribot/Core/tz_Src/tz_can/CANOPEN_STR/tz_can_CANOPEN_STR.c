#include "common_ot_util.h"
#include "tz_can_CANOPEN_STR.h"


volatile st_CANOPEN_STR_RCV CANOPEN_STR_FL_RCV_DATA;
st_CANOPEN_STR_RCV CANOPEN_STR_FL_PARSING_DATA;
volatile st_CANOPEN_STR_RCV CANOPEN_STR_FR_RCV_DATA;
st_CANOPEN_STR_RCV CANOPEN_STR_FR_PARSING_DATA;
volatile st_CANOPEN_STR_RCV CANOPEN_STR_RL_RCV_DATA;
st_CANOPEN_STR_RCV CANOPEN_STR_RL_PARSING_DATA;
volatile st_CANOPEN_STR_RCV CANOPEN_STR_RR_RCV_DATA;
st_CANOPEN_STR_RCV CANOPEN_STR_RR_PARSING_DATA;


/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// Rx (전륜 FL/FR = CAN2, 후륜 RL/RR = CAN3)

static void RXCAN_CANOPEN_STR(volatile st_CANOPEN_STR_RCV *rcv, uint8_t node, FDCAN_RxHeaderTypeDef *head, uint8_t *receive)
{
	if((head->IdType != FDCAN_STANDARD_ID) || (head->RxFrameType != FDCAN_DATA_FRAME))	{return;}

	uint32_t id = head->Identifier;

	if((id == CANOPEN_STR_COB_TPDO1 + node) && (head->DataLength == FDCAN_DLC_BYTES_8))
	{
		//0x2105	4byte	위치 (count)
		//0x210A	4byte	모터 회전속도 (RPM)
		fast_memory_copy(receive, rcv->tpdo1.b8, 8);
		rcv->IS_RD_tpdo1 = true;
		rcv->ALIVE_tpdo1++;
		rcv->live_count++;
	}
	else if((id == CANOPEN_STR_COB_TPDO2 + node) && (head->DataLength == FDCAN_DLC_BYTES_8))
	{
		//0x2100	2byte	상전류 0.01A
		//0x2106/0x2111/0x2112/0x2114/0x2000/0x1001	각 1byte
		fast_memory_copy(receive, rcv->tpdo2.b8, 8);
		rcv->IS_RD_tpdo2 = true;
		rcv->ALIVE_tpdo2++;
		rcv->live_count++;
	}
	else if((id == CANOPEN_STR_COB_SDO_RESP + node) && (head->DataLength == FDCAN_DLC_BYTES_8))
	{
		fast_memory_copy(receive, rcv->sdo_resp.b8, 8);
		rcv->IS_RD_sdo_resp = true;
		rcv->ALIVE_sdo_resp++;
	}
	else if((id == CANOPEN_STR_COB_HEARTBEAT + node) && (head->DataLength == FDCAN_DLC_BYTES_1))
	{
		// 00:Boot-up / 04:Stopped / 05:Operational / 7F:Pre-Operational
		rcv->nmt_state = receive[0];
		rcv->ALIVE_heartbeat++;
		rcv->IS_READY = true;
	}
}

void RXCAN_CANOPEN_STR_FL(FDCAN_RxHeaderTypeDef *head, uint8_t *receive)
{
	RXCAN_CANOPEN_STR(&CANOPEN_STR_FL_RCV_DATA, CANOPEN_STR_FL, head, receive);
}
void RXCAN_CANOPEN_STR_FR(FDCAN_RxHeaderTypeDef *head, uint8_t *receive)
{
	RXCAN_CANOPEN_STR(&CANOPEN_STR_FR_RCV_DATA, CANOPEN_STR_FR, head, receive);
}
void RXCAN_CANOPEN_STR_RL(FDCAN_RxHeaderTypeDef *head, uint8_t *receive)
{
	RXCAN_CANOPEN_STR(&CANOPEN_STR_RL_RCV_DATA, CANOPEN_STR_RL, head, receive);
}
void RXCAN_CANOPEN_STR_RR(FDCAN_RxHeaderTypeDef *head, uint8_t *receive)
{
	RXCAN_CANOPEN_STR(&CANOPEN_STR_RR_RCV_DATA, CANOPEN_STR_RR, head, receive);
}


/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// Tx (전륜 FL/FR = CAN2, 후륜 RL/RR = CAN3)

// node 로 버스 선택
static uint8_t CANOPEN_STR_CAN_Write(uint8_t node, uint32_t id, uint32_t len, uint8_t *dt)
{
	if(CANOPEN_STR_IS_FRONT(node))	{return CANOPEN_STR_FRONT_CAN_WRITE(id, len, dt);}
	return CANOPEN_STR_REAR_CAN_WRITE(id, len, dt);
}

// STM32G4 FDCAN Tx FIFO는 3개. 같은 축의 조향/구동이 동시에 송신하므로 여유가 없으면 송신하지 않고 재시도한다.
// (FIFO Full로 TXCANx가 실패하면 CAN 에러 카운트가 증가하므로 사전 확인)
uint8_t CANOPEN_STR_Tx_Ready(uint8_t node)
{
	FDCAN_HandleTypeDef *hfdcan = CANOPEN_STR_IS_FRONT(node) ? &CANOPEN_STR_FRONT_CAN_HANDLE : &CANOPEN_STR_REAR_CAN_HANDLE;
	return (HAL_FDCAN_GetTxFifoFreeLevel(hfdcan) > 0U) ? true : false;
}

// NMT 는 노드 지정 송신만 사용 (node 0 = 전체 송신 금지 : 한쪽 버스에만 나감)
uint8_t CANOPEN_STR_NMT_Write(uint8_t node, uint8_t nmt_cmd)
{
	uint8_t dt[2] = {nmt_cmd, node};
	if(CANOPEN_STR_Tx_Ready(node) != true)	{return false;}
	return CANOPEN_STR_CAN_Write(node, CANOPEN_STR_COB_NMT, FDCAN_DLC_BYTES_2, dt);
}

uint8_t CANOPEN_STR_SDO_Write(uint8_t node, const un_STR_SDO *cmd)
{
	uint8_t dt[8];
	if(CANOPEN_STR_Tx_Ready(node) != true)	{return false;}
	memcpy(dt, cmd->b8, 8);
	return CANOPEN_STR_CAN_Write(node, CANOPEN_STR_COB_SDO_REQ + node, FDCAN_DLC_BYTES_8, dt);
}

uint8_t CANOPEN_STR_RPDO1_Write(uint8_t node, const un_STR_RPDO1 *pdo)
{
	uint8_t dt[8];
	if(CANOPEN_STR_Tx_Ready(node) != true)	{return false;}
	memcpy(dt, pdo->b8, 8);
	return CANOPEN_STR_CAN_Write(node, CANOPEN_STR_COB_RPDO1 + node, FDCAN_DLC_BYTES_8, dt);
}

uint8_t CANOPEN_STR_RPDO2_Write(uint8_t node, const un_STR_RPDO2 *pdo)
{
	uint8_t dt[6];
	if(CANOPEN_STR_Tx_Ready(node) != true)	{return false;}
	memcpy(dt, pdo->b8, 6);
	return CANOPEN_STR_CAN_Write(node, CANOPEN_STR_COB_RPDO2 + node, FDCAN_DLC_BYTES_6, dt);
}


/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// SDO

void CANOPEN_STR_SDO_Make(un_STR_SDO *cmd, uint8_t cs, uint16_t index, uint8_t sub, uint32_t value)
{
	cmd->CMD.cs = cs;
	cmd->CMD.index = index;
	cmd->CMD.sub = sub;
	cmd->CMD.data[0] = (uint8_t)(value);
	cmd->CMD.data[1] = (uint8_t)(value >> 8);
	cmd->CMD.data[2] = (uint8_t)(value >> 16);
	cmd->CMD.data[3] = (uint8_t)(value >> 24);
}

uint32_t CANOPEN_STR_SDO_Get_Value(const un_STR_SDO *resp)
{
	return ((uint32_t)resp->CMD.data[0])
		| ((uint32_t)resp->CMD.data[1] << 8)
		| ((uint32_t)resp->CMD.data[2] << 16)
		| ((uint32_t)resp->CMD.data[3] << 24);
}

void CANOPEN_STR_SDO_Reset(pst_CANOPEN_STR_SDO_CTX ctx)
{
	ctx->step = STEP0;
	ctx->retry = 0;
	ctx->alive = 0;
	ctx->start_tick = 0;
}

/*
 * SDO 요청 1건 송신 후 응답(0x580+N) 대기. 매 루프 호출한다.
 *  - BUSY    : 진행 중
 *  - DONE    : 쓰기 0x60 / 읽기 0x4x 응답 수신 (ctx->resp)
 *  - ABORT   : 0x80 응답 (ctx->abort_code, 재시도 안 함)
 *  - TIMEOUT : 응답 없음 (재시도 CANOPEN_STR_SDO_RETRY_MAX 회 초과)
 * par : 채널 PARSING_DATA (응답은 Parsing 단계에서 복사된다)
 */
uint8_t CANOPEN_STR_SDO_Transfer(uint8_t node, pst_CANOPEN_STR_SDO_CTX ctx, const un_STR_SDO *req, const st_CANOPEN_STR_RCV *par)
{
	switch(ctx->step)
	{
		case STEP0:		// SEND
			{
				ctx->alive = par->ALIVE_sdo_resp;
				if(CANOPEN_STR_SDO_Write(node, req) != true)	{	break;	}

				ctx->start_tick = HAL_GetTick();
				ctx->step = STEP1;
			}
			break;
		case STEP1:		// WAIT
			{
				if(ctx->alive != par->ALIVE_sdo_resp)
				{
					ctx->alive = par->ALIVE_sdo_resp;

					// 다른 객체의 응답은 무시
					if((par->sdo_resp.CMD.index == req->CMD.index) && (par->sdo_resp.CMD.sub == req->CMD.sub))
					{
						uint8_t cs = par->sdo_resp.CMD.cs;

						if(cs == CANOPEN_STR_SDO_RESP_ABORT)
						{
							ctx->abort_code = CANOPEN_STR_SDO_Get_Value(&par->sdo_resp);
							ctx->step = STEP0;
							ctx->retry = 0;
							return CANOPEN_STR_SDO_ABORT;
						}

						if(((req->CMD.cs == CANOPEN_STR_SDO_READ) && ((cs & CANOPEN_STR_SDO_RESP_READ_MASK) == CANOPEN_STR_SDO_RESP_READ_OK)) ||
						   ((req->CMD.cs != CANOPEN_STR_SDO_READ) && (cs == CANOPEN_STR_SDO_RESP_WRITE_OK)))
						{
							ctx->resp = par->sdo_resp;
							ctx->step = STEP0;
							ctx->retry = 0;
							return CANOPEN_STR_SDO_DONE;
						}
					}
				}

				if(CAL_DIFF_TIMER_TICK(ctx->start_tick, HAL_GetTick()) < CANOPEN_STR_SDO_TIMEOUT_MS)	{	break;	}

				ctx->step = STEP0;
				if(ctx->retry < CANOPEN_STR_SDO_RETRY_MAX)
				{
					ctx->retry++;
					break;
				}
				ctx->retry = 0;
				return CANOPEN_STR_SDO_TIMEOUT;
			}
			break;
		default:
			{
				ctx->step = STEP0;
			}
			break;
	}
	return CANOPEN_STR_SDO_BUSY;
}
