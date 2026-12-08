#include "proc_notify.h"

#define NOTIFY_INTERVAL 2000  // Example interval, adjust as needed

void Notify_Data_Initialize(void)
{
	Initialize_Notify_MOBILUS_MON();
	Initialize_Notify_RMT_CRSF();
}

uint32_t _time_tick_notify = 0;
uint8_t  _is_notify_en = false;
void Notify_Communication_Data(void)
{
	if(_is_notify_en == false)
	{
		if(_time_tick_notify == 0)
		{
			_time_tick_notify = HAL_GetTick();
			return;
		}
		uint32_t diff_time = CAL_DIFF_TIMER_TICK(_time_tick_notify, HAL_GetTick());
		if(diff_time < NOTIFY_INTERVAL)
		{
			return;
		}
		_is_notify_en = true;
		_time_tick_notify = 0;
	}

	// VCU	 - 예제
	// if(true != Notify_Data_VCU())
	// {
	// 	//Data Send Error//
	// }


	// CAN2,3 - W7_EPB
	if(true != Notify_Data_W7_EPB_FRONT())
	{
		//Data Send Error//
	}
	if(true != Notify_Data_W7_EPB_REAR())
	{
		//Data Send Error//
	}

	// CAN1 - MOBILUS_MON (J1939 VCU -> 모니터링)
	if(true != Notify_Data_MOBILUS_MON())
	{
		//Data Send Error//
	}

	// LPUART1 - RMT_CRSF (VCU -> ER8GV 텔레메트리, 0x7F AGRIBOT 200ms)
	if(true != Notify_Data_RMT_CRSF())
	{
		//Data Send Error//
	}

}


