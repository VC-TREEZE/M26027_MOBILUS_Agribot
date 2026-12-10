#include "PAR_CANOPEN_DRV.h"


st_timer _timer_parsing_CANOPEN_DRV_RL;
void Set_Wait_Time_Parsing_CANOPEN_DRV_RL(uint32_t delay)
{
	_timer_parsing_CANOPEN_DRV_RL.delay_ms = delay;
	_timer_parsing_CANOPEN_DRV_RL.start_tick = HAL_GetTick();
}
uint8_t Check_Wait_Time_Parsing_CANOPEN_DRV_RL(void)
{
	uint32_t get_tick = HAL_GetTick();
	uint32_t diff_time = CAL_DIFF_TIMER_TICK(_timer_parsing_CANOPEN_DRV_RL.start_tick, get_tick);

	if(diff_time < _timer_parsing_CANOPEN_DRV_RL.delay_ms)
	{
		return TIMER_WAIT;
	}
	return TIMER_END;
}


uint8_t _STEP_CANOPEN_DRV_RL = 0;

// 통신 단절/재연결 : 수신 데이터와 채널 제어 상태를 모두 초기화한다.
void Initialize_CANOPEN_DRV_RL(void)
{
	uint32_t irq_state = __get_PRIMASK();
	__disable_irq();
	memset((void *)&CANOPEN_DRV_RL_RCV_DATA, 0, sizeof(st_CANOPEN_DRV_RCV));
	__set_PRIMASK(irq_state);

	memset(&CANOPEN_DRV_RL_PARSING_DATA, 0, sizeof(st_CANOPEN_DRV_RCV));

	_STEP_CANOPEN_DRV_RL = STEP0;
	_timer_parsing_CANOPEN_DRV_RL.start_tick = 0;
	_timer_parsing_CANOPEN_DRV_RL.delay_ms = 0;

	Reset_Active_CANOPEN_DRV_RL();
}


void Receive_Data_Parsing_ALIVE_tpdo1_CANOPEN_DRV_RL(void)
{
	if(CANOPEN_DRV_RL_PARSING_DATA.ALIVE_tpdo1 != CANOPEN_DRV_RL_RCV_DATA.ALIVE_tpdo1)
	{
		// RCV 는 인터럽트가 쓰므로 막고 복사 (ALIVE 와 데이터를 같은 프레임으로)
		uint32_t irq_state = __get_PRIMASK();
		__disable_irq();
		CANOPEN_DRV_RL_PARSING_DATA.ALIVE_tpdo1 = CANOPEN_DRV_RL_RCV_DATA.ALIVE_tpdo1;
		fast_memory_copy(CANOPEN_DRV_RL_RCV_DATA.tpdo1.b8, CANOPEN_DRV_RL_PARSING_DATA.tpdo1.b8,
			sizeof(CANOPEN_DRV_RL_PARSING_DATA.tpdo1.CMD));
		__set_PRIMASK(irq_state);
		CANOPEN_DRV_RL_PARSING_DATA.IS_RD_tpdo1 = true;
		CANOPEN_DRV_RL_PARSING_DATA.TIMER_tpdo1 = HAL_GetTick();
	}
	else
	{
		uint32_t diff_time = CAL_DIFF_TIMER_TICK(CANOPEN_DRV_RL_PARSING_DATA.TIMER_tpdo1, HAL_GetTick());

		if(diff_time > CANOPEN_DRV_PARSING_TIMEOUT_MS)
		{
			uint32_t irq_state = __get_PRIMASK();
			__disable_irq();
			fast_memory_set_zero(CANOPEN_DRV_RL_RCV_DATA.tpdo1.b8, sizeof(CANOPEN_DRV_RL_RCV_DATA.tpdo1.CMD));
			CANOPEN_DRV_RL_RCV_DATA.IS_RD_tpdo1 = false;
			__set_PRIMASK(irq_state);

			fast_memory_set_zero(CANOPEN_DRV_RL_PARSING_DATA.tpdo1.b8, sizeof(CANOPEN_DRV_RL_PARSING_DATA.tpdo1.CMD));
			CANOPEN_DRV_RL_PARSING_DATA.IS_RD_tpdo1 = false;
		}
	}
}
void Receive_Data_Parsing_ALIVE_tpdo2_CANOPEN_DRV_RL(void)
{
	if(CANOPEN_DRV_RL_PARSING_DATA.ALIVE_tpdo2 != CANOPEN_DRV_RL_RCV_DATA.ALIVE_tpdo2)
	{
		// RCV 는 인터럽트가 쓰므로 막고 복사 (ALIVE 와 데이터를 같은 프레임으로)
		uint32_t irq_state = __get_PRIMASK();
		__disable_irq();
		CANOPEN_DRV_RL_PARSING_DATA.ALIVE_tpdo2 = CANOPEN_DRV_RL_RCV_DATA.ALIVE_tpdo2;
		fast_memory_copy(CANOPEN_DRV_RL_RCV_DATA.tpdo2.b8, CANOPEN_DRV_RL_PARSING_DATA.tpdo2.b8,
			sizeof(CANOPEN_DRV_RL_PARSING_DATA.tpdo2.CMD));
		__set_PRIMASK(irq_state);
		CANOPEN_DRV_RL_PARSING_DATA.IS_RD_tpdo2 = true;
		CANOPEN_DRV_RL_PARSING_DATA.TIMER_tpdo2 = HAL_GetTick();
	}
	else
	{
		uint32_t diff_time = CAL_DIFF_TIMER_TICK(CANOPEN_DRV_RL_PARSING_DATA.TIMER_tpdo2, HAL_GetTick());

		if(diff_time > CANOPEN_DRV_PARSING_TIMEOUT_MS)
		{
			uint32_t irq_state = __get_PRIMASK();
			__disable_irq();
			fast_memory_set_zero(CANOPEN_DRV_RL_RCV_DATA.tpdo2.b8, sizeof(CANOPEN_DRV_RL_RCV_DATA.tpdo2.CMD));
			CANOPEN_DRV_RL_RCV_DATA.IS_RD_tpdo2 = false;
			__set_PRIMASK(irq_state);

			fast_memory_set_zero(CANOPEN_DRV_RL_PARSING_DATA.tpdo2.b8, sizeof(CANOPEN_DRV_RL_PARSING_DATA.tpdo2.CMD));
			CANOPEN_DRV_RL_PARSING_DATA.IS_RD_tpdo2 = false;
		}
	}
}

void Receive_Data_Parsing_ALIVE_tpdo3_CANOPEN_DRV_RL(void)
{
	if(CANOPEN_DRV_RL_PARSING_DATA.ALIVE_tpdo3 != CANOPEN_DRV_RL_RCV_DATA.ALIVE_tpdo3)
	{
		// RCV 는 인터럽트가 쓰므로 막고 복사 (ALIVE 와 데이터를 같은 프레임으로)
		uint32_t irq_state = __get_PRIMASK();
		__disable_irq();
		CANOPEN_DRV_RL_PARSING_DATA.ALIVE_tpdo3 = CANOPEN_DRV_RL_RCV_DATA.ALIVE_tpdo3;
		fast_memory_copy(CANOPEN_DRV_RL_RCV_DATA.tpdo3.b8, CANOPEN_DRV_RL_PARSING_DATA.tpdo3.b8,
			sizeof(CANOPEN_DRV_RL_PARSING_DATA.tpdo3.CMD));
		__set_PRIMASK(irq_state);
		CANOPEN_DRV_RL_PARSING_DATA.IS_RD_tpdo3 = true;
		CANOPEN_DRV_RL_PARSING_DATA.TIMER_tpdo3 = HAL_GetTick();
	}
	else
	{
		uint32_t diff_time = CAL_DIFF_TIMER_TICK(CANOPEN_DRV_RL_PARSING_DATA.TIMER_tpdo3, HAL_GetTick());

		if(diff_time > CANOPEN_DRV_PARSING_TIMEOUT_MS)
		{
			uint32_t irq_state = __get_PRIMASK();
			__disable_irq();
			fast_memory_set_zero(CANOPEN_DRV_RL_RCV_DATA.tpdo3.b8, sizeof(CANOPEN_DRV_RL_RCV_DATA.tpdo3.CMD));
			CANOPEN_DRV_RL_RCV_DATA.IS_RD_tpdo3 = false;
			__set_PRIMASK(irq_state);

			fast_memory_set_zero(CANOPEN_DRV_RL_PARSING_DATA.tpdo3.b8, sizeof(CANOPEN_DRV_RL_PARSING_DATA.tpdo3.CMD));
			CANOPEN_DRV_RL_PARSING_DATA.IS_RD_tpdo3 = false;
		}
	}
}

// SDO 응답 / Heartbeat : Init 진행에 필요하므로 항상 복사 (8byte 응답은 ISR과 동시 접근 방지)
void Receive_Data_Parsing_sdo_hb_CANOPEN_DRV_RL(void)
{
	if(CANOPEN_DRV_RL_PARSING_DATA.ALIVE_sdo_resp != CANOPEN_DRV_RL_RCV_DATA.ALIVE_sdo_resp)
	{
		uint32_t irq_state = __get_PRIMASK();
		__disable_irq();
		CANOPEN_DRV_RL_PARSING_DATA.sdo_resp.CMD = CANOPEN_DRV_RL_RCV_DATA.sdo_resp.CMD;
		CANOPEN_DRV_RL_PARSING_DATA.ALIVE_sdo_resp = CANOPEN_DRV_RL_RCV_DATA.ALIVE_sdo_resp;
		__set_PRIMASK(irq_state);
		CANOPEN_DRV_RL_PARSING_DATA.IS_RD_sdo_resp = true;
	}

	CANOPEN_DRV_RL_PARSING_DATA.IS_READY = CANOPEN_DRV_RL_RCV_DATA.IS_READY;
	CANOPEN_DRV_RL_PARSING_DATA.nmt_state = CANOPEN_DRV_RL_RCV_DATA.nmt_state;
	CANOPEN_DRV_RL_PARSING_DATA.ALIVE_heartbeat = CANOPEN_DRV_RL_RCV_DATA.ALIVE_heartbeat;
}


uint8_t Receive_Data_Parsing_CANOPEN_DRV_RL(void)
{
	Receive_Data_Parsing_sdo_hb_CANOPEN_DRV_RL();

	//tpdo1 : 위치 / 정류주파수(속도)
	if(CANOPEN_DRV_RL_RCV_DATA.IS_RD_tpdo1 == true)
	{
		Receive_Data_Parsing_ALIVE_tpdo1_CANOPEN_DRV_RL();
	}
	//tpdo2 : 상전류 / 전원전류 / 출력 PWM / 온도
	if(CANOPEN_DRV_RL_RCV_DATA.IS_RD_tpdo2 == true)
	{
		Receive_Data_Parsing_ALIVE_tpdo2_CANOPEN_DRV_RL();
	}
	//tpdo3 : 고장 / 스톨 / 모드 / 오류
	if(CANOPEN_DRV_RL_RCV_DATA.IS_RD_tpdo3 == true)
	{
		Receive_Data_Parsing_ALIVE_tpdo3_CANOPEN_DRV_RL();
	}

	// 오류 레지스터(0x1001) / 고장(0x2112) != 0 이어도 재초기화하지 않는다. (Active에서 고장 처리)
	//   치명 고장 시 드라이버가 Pre-Op로 전환되어 TPDO가 끊기므로 아래 타임아웃으로 재초기화된다.
	if(CANOPEN_DRV_RL_RCV_DATA.IS_RD_tpdo1 == false &&
		CANOPEN_DRV_RL_RCV_DATA.IS_RD_tpdo2 == false &&
		CANOPEN_DRV_RL_RCV_DATA.IS_RD_tpdo3 == false)
	{
		return false;
	}

	//Type: CAN
	if(CANOPEN_DRV_RL_PARSING_DATA.live_count != CANOPEN_DRV_RL_RCV_DATA.live_count)
	{
		CANOPEN_DRV_RL_PARSING_DATA.live_count = CANOPEN_DRV_RL_RCV_DATA.live_count;
		return true;
	}
	return false;
}


uint8_t Data_Parsing_CANOPEN_DRV_RL(void)
{
	uint8_t rcv_state = true;
	uint8_t is_live = Receive_Data_Parsing_CANOPEN_DRV_RL();

	// Init 완료 전(Pre-Op)에는 TPDO가 없으므로 수신 감시 안 함 (Init 자체 타임아웃으로 처리)
	if(CANOPEN_DRV_RL_PROC_DATA.IS_SET_MOT_INIT == false)
	{
		_STEP_CANOPEN_DRV_RL = STEP0;
		Proc_Parsing_Data_CANOPEN_DRV_RL(false);
		return false;
	}

	switch(_STEP_CANOPEN_DRV_RL)
	{
		case STEP0:
			{
				// Data Parsing Timing
				// Fail if response is more than CANOPEN_DRV_PARSING_TIMEOUT_MS
				Set_Wait_Time_Parsing_CANOPEN_DRV_RL(CANOPEN_DRV_PARSING_TIMEOUT_MS);
				_STEP_CANOPEN_DRV_RL++;
			}
			break;
		case STEP1:
			{
				//Parsing check//
				if(is_live)
				{
					_STEP_CANOPEN_DRV_RL = STEP0;
					break;
				}

				//Tiemer Waite//
				if(TIMER_END != Check_Wait_Time_Parsing_CANOPEN_DRV_RL())	{	break;	}

				//Data Parsing Error// -> IS_READY = false, 채널 재초기화
				Initialize_CANOPEN_DRV_RL();

				rcv_state = false;
				_STEP_CANOPEN_DRV_RL = STEP0;
			}
			break;
	}
	Proc_Parsing_Data_CANOPEN_DRV_RL(rcv_state);

	return rcv_state;
}
