#include "proc_notify_W7_EPB.h"

uint8_t _Retry_Notify_W7_EPB_REAR = 0;


st_timer _timer_notify_W7_EPB_REAR;
void Set_Wait_Time_Notify_W7_EPB_REAR(uint32_t delay)
{
	_timer_notify_W7_EPB_REAR.delay_ms = delay;
	_timer_notify_W7_EPB_REAR.start_tick = HAL_GetTick();
}
uint8_t Check_Wait_Time_Notify_W7_EPB_REAR(void)
{
	uint32_t get_tick = HAL_GetTick();
	uint32_t diff_time = CAL_DIFF_TIMER_TICK(_timer_notify_W7_EPB_REAR.start_tick, get_tick);

	if(diff_time < _timer_notify_W7_EPB_REAR.delay_ms)
	{
		return TIMER_WAIT;
	}
	return TIMER_END;
}



uint8_t _STEP_NOTIFY_W7_EPB_REAR = 0;
uint8_t Notify_Data_W7_EPB_REAR(void)
{
	uint8_t comm_result = true;

    //if(W7_EPB_REAR_RCV_DATA.IS_READY != true) {return false;}

	switch(_STEP_NOTIFY_W7_EPB_REAR)
	{
		case STEP0:
			{
				if(TIMER_END != Check_Wait_Time_Notify_W7_EPB_REAR())	{	break;	}

				Set_Wait_Time_Notify_W7_EPB_REAR(5);
				_STEP_NOTIFY_W7_EPB_REAR++;
			}
			break;
		case STEP1:
			{
				//Tiemer Waite//
				if(TIMER_END != Check_Wait_Time_Notify_W7_EPB_REAR())	{	break;	}
				
//				comm_result = Notify_W7_EPB_REAR_REQUEST_0x311();
//				if(comm_result != true)
//				{
//					_Retry_Notify_W7_EPB_REAR++;
//					if(_Retry_Notify_W7_EPB_REAR < 5)
//					{
//						Set_Wait_Time_Notify_W7_EPB_REAR(1);
//						break;
//					}
//				}
				_Retry_Notify_W7_EPB_REAR = 0;

				Set_Wait_Time_Notify_W7_EPB_REAR(45);
				_STEP_NOTIFY_W7_EPB_REAR = STEP0;
			}
			break;
	}
	return comm_result;
}
