#include "PAR_USER_CMD.h"

// USER_CMD : 데모(시험용) 명령 패킷 파싱 (CAN2 0x010 조향 / 0x011 구동) ※ 검증 후 삭제 예정

st_timer _timer_parsing_USER_CMD;
void Set_Wait_Time_Parsing_USER_CMD(uint32_t delay)
{
	_timer_parsing_USER_CMD.delay_ms = delay;
	_timer_parsing_USER_CMD.start_tick = HAL_GetTick();
}
uint8_t Check_Wait_Time_Parsing_USER_CMD(void)
{
	uint32_t get_tick = HAL_GetTick();
	uint32_t diff_time = CAL_DIFF_TIMER_TICK(_timer_parsing_USER_CMD.start_tick, get_tick);

	if(diff_time < _timer_parsing_USER_CMD.delay_ms)
	{
		return TIMER_WAIT;
	}
	return TIMER_END;
}


uint8_t _STEP_USER_CMD = 0;

// 통신 단절 : 수신 데이터를 모두 초기화한다.
void Initialize_USER_CMD(void)
{
	uint32_t irq_state = __get_PRIMASK();
	__disable_irq();
	memset((void *)&USER_CMD_RCV_DATA, 0, sizeof(st_USER_CMD_RCV));
	__set_PRIMASK(irq_state);

	memset(&USER_CMD_PARSING_DATA, 0, sizeof(st_USER_CMD_RCV));

	_STEP_USER_CMD = STEP0;
	_timer_parsing_USER_CMD.start_tick = 0;
	_timer_parsing_USER_CMD.delay_ms = 0;
}


//cmd_0x010
void Receive_Data_Parsing_ALIVE_cmd_0x010_USER_CMD(void)
{
	if(USER_CMD_PARSING_DATA.ALIVE_cmd_0x010 != USER_CMD_RCV_DATA.ALIVE_cmd_0x010)
	{
		// 8byte 복사 (ISR 과 동시 접근 방지)
		uint32_t irq_state = __get_PRIMASK();
		__disable_irq();
		USER_CMD_PARSING_DATA.cmd_0x010 = USER_CMD_RCV_DATA.cmd_0x010;
		USER_CMD_PARSING_DATA.ALIVE_cmd_0x010 = USER_CMD_RCV_DATA.ALIVE_cmd_0x010;
		__set_PRIMASK(irq_state);

		USER_CMD_PARSING_DATA.IS_RD_cmd_0x010 = true;
		USER_CMD_PARSING_DATA.TIMER_cmd_0x010 = HAL_GetTick();
	}
	else
	{
		uint32_t diff_time = CAL_DIFF_TIMER_TICK(USER_CMD_PARSING_DATA.TIMER_cmd_0x010, HAL_GetTick());

		if(diff_time > USER_CMD_PARSING_TIMEOUT_MS)
		{
			fast_memory_set_zero((uint8_t *)USER_CMD_RCV_DATA.cmd_0x010.b8, sizeof(USER_CMD_RCV_DATA.cmd_0x010.CMD));
			fast_memory_set_zero(USER_CMD_PARSING_DATA.cmd_0x010.b8, sizeof(USER_CMD_PARSING_DATA.cmd_0x010.CMD));
			USER_CMD_RCV_DATA.IS_RD_cmd_0x010 = false;
			USER_CMD_PARSING_DATA.IS_RD_cmd_0x010 = false;
		}
	}
}
//cmd_0x011
void Receive_Data_Parsing_ALIVE_cmd_0x011_USER_CMD(void)
{
	if(USER_CMD_PARSING_DATA.ALIVE_cmd_0x011 != USER_CMD_RCV_DATA.ALIVE_cmd_0x011)
	{
		// 8byte 복사 (ISR 과 동시 접근 방지)
		uint32_t irq_state = __get_PRIMASK();
		__disable_irq();
		USER_CMD_PARSING_DATA.cmd_0x011 = USER_CMD_RCV_DATA.cmd_0x011;
		USER_CMD_PARSING_DATA.ALIVE_cmd_0x011 = USER_CMD_RCV_DATA.ALIVE_cmd_0x011;
		__set_PRIMASK(irq_state);

		USER_CMD_PARSING_DATA.IS_RD_cmd_0x011 = true;
		USER_CMD_PARSING_DATA.TIMER_cmd_0x011 = HAL_GetTick();
	}
	else
	{
		uint32_t diff_time = CAL_DIFF_TIMER_TICK(USER_CMD_PARSING_DATA.TIMER_cmd_0x011, HAL_GetTick());

		if(diff_time > USER_CMD_PARSING_TIMEOUT_MS)
		{
			fast_memory_set_zero((uint8_t *)USER_CMD_RCV_DATA.cmd_0x011.b8, sizeof(USER_CMD_RCV_DATA.cmd_0x011.CMD));
			fast_memory_set_zero(USER_CMD_PARSING_DATA.cmd_0x011.b8, sizeof(USER_CMD_PARSING_DATA.cmd_0x011.CMD));
			USER_CMD_RCV_DATA.IS_RD_cmd_0x011 = false;
			USER_CMD_PARSING_DATA.IS_RD_cmd_0x011 = false;
		}
	}
}


uint8_t Receive_Data_Parsing_USER_CMD(void)
{
	//cmd_0x010 : 조향
	if(USER_CMD_RCV_DATA.IS_RD_cmd_0x010 == true)
	{
		Receive_Data_Parsing_ALIVE_cmd_0x010_USER_CMD();
	}
	//cmd_0x011 : 구동
	if(USER_CMD_RCV_DATA.IS_RD_cmd_0x011 == true)
	{
		Receive_Data_Parsing_ALIVE_cmd_0x011_USER_CMD();
	}

	//Type: CAN
	if(USER_CMD_PARSING_DATA.live_count != USER_CMD_RCV_DATA.live_count)
	{
		USER_CMD_PARSING_DATA.live_count = USER_CMD_RCV_DATA.live_count;
		return true;
	}
	return false;
}


uint8_t Data_Parsing_USER_CMD(void)
{
	uint8_t rcv_state = true;
	switch(_STEP_USER_CMD)
	{
		case STEP0:
			{
				// Data Parsing Timing
				// Fail if response is more than USER_CMD_PARSING_TIMEOUT_MS
				Set_Wait_Time_Parsing_USER_CMD(USER_CMD_PARSING_TIMEOUT_MS);
				_STEP_USER_CMD++;
			}
			break;
		case STEP1:
			{
				//Parsing check//
				if(Receive_Data_Parsing_USER_CMD())
				{
					_STEP_USER_CMD = STEP0;
					break;
				}

				//Tiemer Waite//
				if(TIMER_END != Check_Wait_Time_Parsing_USER_CMD())	{	break;	}

				//Data Parsing Error// -> IS_READY = false, 수신 데이터 초기화
				Initialize_USER_CMD();

				rcv_state = false;
				_STEP_USER_CMD = STEP0;
			}
			break;
	}
	// 제어 권한 : 아무도 권한이 없을 때(vcu_ctrl_priority = 0 None)만 유저 명령을 명령 API 로 넣는다.
	//  EMS(emergency_stop_cmd) · 정지 시퀀스(stop_cmd) · 충전 중 구동 차단(charge_block_st) 중에도 막는다. (ctrl_mode 가 처리)
	//  막히면 수신 끊김과 같이 처리 (조향 마지막 지령 유지 / 구동 명령 끊김 -> 제동 -> 위치 고정)
	uint8_t is_free = ((proc_comm.vcu_ctrl_priority == 0U) && (proc_comm.emergency_stop_cmd == 0U) && (proc_comm.stop_cmd == 0U) &&
					   (proc_comm.charge_block_st == 0U)) ? true : false;

	// 메시지별 수신 상태 (IS_RD : 메시지별 USER_CMD_PARSING_TIMEOUT_MS 미수신 시 false)
	Proc_Parsing_Data_USER_CMD_STR(((is_free == true) && (rcv_state == true) && (USER_CMD_PARSING_DATA.IS_RD_cmd_0x010 == true)) ? true : false);
	Proc_Parsing_Data_USER_CMD_DRV(((is_free == true) && (rcv_state == true) && (USER_CMD_PARSING_DATA.IS_RD_cmd_0x011 == true)) ? true : false);

	return rcv_state;
}
