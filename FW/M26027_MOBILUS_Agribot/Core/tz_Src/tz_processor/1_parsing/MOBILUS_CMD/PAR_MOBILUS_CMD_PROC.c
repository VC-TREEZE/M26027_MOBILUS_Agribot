#include "PAR_MOBILUS_CMD.h"

/*
 * MOBILUS_CMD : 명령제어 명령 처리
 *  수신한 명령을 제어 입력(proc_comm)에 넣는다. (제어권 · EMS · 기어 · 구동 · 조향)
 *  처리 기준 : Doc/261201_M26027_제어흐름_설계.md
 *  수신 끊김(rcv_state = false : 전체 MOBILUS_CMD_PARSING_TIMEOUT_MS 미수신) : 처리 방식 미정 (설계 확정 후 작성)
 *  메시지별 수신 상태 : MOBILUS_CMD_PARSING_DATA.IS_RD_XXX (제어권 · EMS 연결 = IS_RD_VCU_SYS_CMD_0x0CFF0081)
 */


uint8_t Proc_Parsing_Data_MOBILUS_CMD(uint8_t rcv_state)
{
	if(rcv_state != true)	{return false;}

	return true;
}
