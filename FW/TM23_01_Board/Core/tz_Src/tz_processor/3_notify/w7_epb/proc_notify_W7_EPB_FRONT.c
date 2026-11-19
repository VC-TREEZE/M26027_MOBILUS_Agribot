#include "proc_notify_W7_EPB.h"

uint8_t _Retry_Notify_W7_EPB_FRONT = 0;

st_timer _timer_notify_W7_EPB_FRONT;
void Set_Wait_Time_Notify_W7_EPB_FRONT(uint32_t delay)
{
	_timer_notify_W7_EPB_FRONT.delay_ms = delay;
	_timer_notify_W7_EPB_FRONT.start_tick = HAL_GetTick();
}
uint8_t Check_Wait_Time_Notify_W7_EPB_FRONT(void)
{
	uint32_t get_tick = HAL_GetTick();
	uint32_t diff_time = CAL_DIFF_TIMER_TICK(_timer_notify_W7_EPB_FRONT.start_tick, get_tick);

	if(diff_time < _timer_notify_W7_EPB_FRONT.delay_ms)
	{
		return TIMER_WAIT;
	}
	return TIMER_END;
}


uint8_t _STEP_NOTIFY_W7_EPB_FRONT = 0;
uint8_t Notify_Data_W7_EPB_FRONT(void)
{
	uint8_t comm_result = true;

    //if(W7_EPB_FRONT_RCV_DATA.IS_READY != true) {return false;}

	switch(_STEP_NOTIFY_W7_EPB_FRONT)
	{
		case STEP0:
			{
				if(TIMER_END != Check_Wait_Time_Notify_W7_EPB_FRONT())	{	break;	}

				Set_Wait_Time_Notify_W7_EPB_FRONT(2);
				_STEP_NOTIFY_W7_EPB_FRONT++;
			}
			break;
		case STEP1:
			{
				//Tiemer Waite//
				if(TIMER_END != Check_Wait_Time_Notify_W7_EPB_FRONT())	{	break;	}
				
//				comm_result = Notify_W7_EPB_FRONT_REQUEST_0x311();
//				if(comm_result != true)
//				{
//					_Retry_Notify_W7_EPB_FRONT++;
//					if(_Retry_Notify_W7_EPB_FRONT < 5)
//					{
//						Set_Wait_Time_Notify_W7_EPB_FRONT(1);
//						break;
//					}
//				}
				_Retry_Notify_W7_EPB_FRONT = 0;

				Set_Wait_Time_Notify_W7_EPB_FRONT(48);
				_STEP_NOTIFY_W7_EPB_FRONT = STEP0;
			}
			break;
	}
	return comm_result;
}
