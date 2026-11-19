#include "proc_w7_epb.h"


st_timer _timer_parsing_W7_EPB_REAR;
void Set_Wait_Time_Parsing_W7_EPB_REAR(uint32_t delay)
{
	_timer_parsing_W7_EPB_REAR.delay_ms = delay;
	_timer_parsing_W7_EPB_REAR.start_tick = HAL_GetTick();
}
uint8_t Check_Wait_Time_Parsing_W7_EPB_REAR(void)
{
	uint32_t get_tick = HAL_GetTick();
	uint32_t diff_time = CAL_DIFF_TIMER_TICK(_timer_parsing_W7_EPB_REAR.start_tick, get_tick);

	if(diff_time < _timer_parsing_W7_EPB_REAR.delay_ms)
	{
		return TIMER_WAIT;
	}
	return TIMER_END;
}


void Initialize_W7_EPB_REAR(void)
{
	if(W7_EPB_REAR_RCV_DATA.IS_RD_EPB_STATUS_0x376 == true)
	{
		fast_memory_set_zero(W7_EPB_REAR_RCV_DATA.EPB_STATUS_0x376.b8, sizeof(W7_EPB_REAR_RCV_DATA.EPB_STATUS_0x376.CMD));	
		fast_memory_set_zero(W7_EPB_REAR_PARSING_DATA.EPB_STATUS_0x376.b8, sizeof(W7_EPB_REAR_PARSING_DATA.EPB_STATUS_0x376.CMD));	
		W7_EPB_REAR_RCV_DATA.IS_RD_EPB_STATUS_0x376 = false;
	}
	
}

void Receive_Data_Parsing_ALIVE_EPB_STATUS_0x376_REAR(void)
{
	if(W7_EPB_REAR_PARSING_DATA.ALIVE_EPB_STATUS_0x376 != W7_EPB_REAR_RCV_DATA.ALIVE_EPB_STATUS_0x376)
	{
		W7_EPB_REAR_PARSING_DATA.ALIVE_EPB_STATUS_0x376 = W7_EPB_REAR_RCV_DATA.ALIVE_EPB_STATUS_0x376;
		
		fast_memory_copy(W7_EPB_REAR_RCV_DATA.EPB_STATUS_0x376.b8, W7_EPB_REAR_PARSING_DATA.EPB_STATUS_0x376.b8,
			sizeof(W7_EPB_REAR_PARSING_DATA.EPB_STATUS_0x376.CMD));
		W7_EPB_REAR_PARSING_DATA.TIMER_EPB_STATUS_0x376 = HAL_GetTick();
	}
	else
	{
		uint32_t get_tick = HAL_GetTick();
		uint32_t diff_time = CAL_DIFF_TIMER_TICK(W7_EPB_REAR_PARSING_DATA.TIMER_EPB_STATUS_0x376, get_tick);

		if(diff_time > 1000)
		{
			fast_memory_set_zero(W7_EPB_REAR_RCV_DATA.EPB_STATUS_0x376.b8, sizeof(W7_EPB_REAR_RCV_DATA.EPB_STATUS_0x376.CMD));
			fast_memory_set_zero(W7_EPB_REAR_PARSING_DATA.EPB_STATUS_0x376.b8, sizeof(W7_EPB_REAR_PARSING_DATA.EPB_STATUS_0x376.CMD));
			W7_EPB_REAR_RCV_DATA.IS_RD_EPB_STATUS_0x376 = false;
		}
	}
}





uint8_t Receive_Data_Parsing_W7_EPB_REAR(void)
{
	//EPB_STATUS_0x376_REAR
	if(W7_EPB_REAR_RCV_DATA.IS_RD_EPB_STATUS_0x376 == true)
	{
		Receive_Data_Parsing_ALIVE_EPB_STATUS_0x376_REAR();
	}

	//Type: CAN
	if(W7_EPB_REAR_PARSING_DATA.SYS_ALIVE_CNT != W7_EPB_REAR_RCV_DATA.SYS_ALIVE_CNT)
	{
		W7_EPB_REAR_PARSING_DATA.SYS_ALIVE_CNT = W7_EPB_REAR_RCV_DATA.SYS_ALIVE_CNT;

		return true;
	}
	return false;
}


uint8_t _STEP_W7_EPB_REAR = 0;
uint8_t Data_Parsing_W7_EPB_REAR(void)
{
	uint8_t rcv_state = true;
	switch(_STEP_W7_EPB_REAR)
	{
		case STEP0:
			{
				// Data Parsing Timing
				// Pass if response is less than 2000 milliseconds
				Set_Wait_Time_Parsing_W7_EPB_REAR(2000);
				_STEP_W7_EPB_REAR++;
				break;
			}
			break;
		case STEP1:
			{
				//Parsing check//
				if(Receive_Data_Parsing_W7_EPB_REAR())
				{
					_STEP_W7_EPB_REAR = 0;
					break;
				}
                
				//Tiemer Waite//
				if(TIMER_END != Check_Wait_Time_Parsing_W7_EPB_REAR())	{	break;	}

				//Data Parsing Error//
				W7_EPB_REAR_RCV_DATA.IS_READY = false;
				Initialize_W7_EPB_REAR();

				rcv_state = false;
				_STEP_W7_EPB_REAR = 0;
			}
			break;
	}
	Proc_Parsing_Data_W7_EPB_REAR(W7_EPB_REAR_RCV_DATA.IS_READY);

	return rcv_state;
}







