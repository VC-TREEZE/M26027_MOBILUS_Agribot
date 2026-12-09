#include "PAR_RMT_CRSF.h"

// RMT_CRSF : 리모컨 수신 파싱 (ER8GV, CRSF)


st_timer _timer_parsing_RMT_CRSF;
void Set_Wait_Time_Parsing_RMT_CRSF(uint32_t delay)
{
	_timer_parsing_RMT_CRSF.delay_ms = delay;
	_timer_parsing_RMT_CRSF.start_tick = HAL_GetTick();
}
uint8_t Check_Wait_Time_Parsing_RMT_CRSF(void)
{
	uint32_t get_tick = HAL_GetTick();
	uint32_t diff_time = CAL_DIFF_TIMER_TICK(_timer_parsing_RMT_CRSF.start_tick, get_tick);

	if(diff_time < _timer_parsing_RMT_CRSF.delay_ms)
	{
		return TIMER_WAIT;
	}
	return TIMER_END;
}


uint8_t _STEP_RMT_CRSF = 0;

// 수신 끊김 : 수신 데이터를 모두 초기화한다. (다음 RC 프레임 수신 시 IS_READY = true)
void Initialize_RMT_CRSF(void)
{
	uint32_t irq_state = __get_PRIMASK();
	__disable_irq();
	memset((void *)&CRSF_RCV_DATA, 0, sizeof(st_CRSF_RCV));
	__set_PRIMASK(irq_state);

	memset(&CRSF_PAR_DATA, 0, sizeof(st_CRSF_RCV));

	_STEP_RMT_CRSF = STEP0;
	_timer_parsing_RMT_CRSF.start_tick = 0;
	_timer_parsing_RMT_CRSF.delay_ms = 0;
}


uint8_t Receive_Data_Parsing_RMT_CRSF(void)
{
	//Type: UART (RC 프레임 수신 시 SYS_ALIVE_CNT 증가)
	if(CRSF_PAR_DATA.SYS_ALIVE_CNT != CRSF_RCV_DATA.SYS_ALIVE_CNT)
	{
		// 수신 데이터 복사 (ISR 과 동시 접근 방지)
		uint32_t irq_state = __get_PRIMASK();
		__disable_irq();
		memcpy(&CRSF_PAR_DATA, (const void *)&CRSF_RCV_DATA, sizeof(st_CRSF_RCV));
		__set_PRIMASK(irq_state);

		return true;
	}
	return false;
}


uint8_t Data_Parsing_RMT_CRSF(void)
{
	uint8_t rcv_state = true;
	switch(_STEP_RMT_CRSF)
	{
		case STEP0:
			{
				// Data Parsing Timing
				// Fail if response is more than RMT_CRSF_PARSING_TIMEOUT_MS
				Set_Wait_Time_Parsing_RMT_CRSF(RMT_CRSF_PARSING_TIMEOUT_MS);
				_STEP_RMT_CRSF++;
			}
			break;
		case STEP1:
			{
				//Parsing check//
				if(Receive_Data_Parsing_RMT_CRSF())
				{
					_STEP_RMT_CRSF = STEP0;
					break;
				}

				//Tiemer Waite//
				if(TIMER_END != Check_Wait_Time_Parsing_RMT_CRSF())	{	break;	}

				//Data Parsing Error// -> IS_READY = false, 수신 데이터 초기화
				Initialize_RMT_CRSF();

				rcv_state = false;
				_STEP_RMT_CRSF = STEP0;
			}
			break;
	}
	Proc_Parsing_Data_RMT_CRSF(rcv_state);

	return rcv_state;
}
