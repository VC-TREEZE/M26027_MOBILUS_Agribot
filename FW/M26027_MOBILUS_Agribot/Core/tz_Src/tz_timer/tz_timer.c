
#include "tz_timer.h"

#define TIM_1msec_TimerCount	1000 / OT_TM_INT_CLK_us()

uint32_t _time_tick_us = 0;
volatile uint32_t gn_1ms_time_tick = 0;


void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
	//__disable_irq();
	if (htim->Instance==htim6.Instance)
	{
		timer6_callback();
	}
}

void timer6_callback(void)
{
	gn_1ms_time_tick++;
	if(gn_1ms_time_tick >= TIM_1msec_TimerCount)
	{
		gn_1ms_time_tick = 0;
		HAL_SYSTICK_IRQHandler();
	}

	_time_tick_us += OT_TM_INT_CLK_us();

	IO_output_control_process();
}


