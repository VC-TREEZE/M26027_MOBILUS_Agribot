#include "tz_1ms_proc.h"

#define true 	1
#define false 	0

volatile uint32_t gb_is_notify_timer_enable = false;

//TIME TICK
extern uint32_t _time_tick_us;

void HAL_SYSTICK_Callback(void)
{
    //__disable_irq();

	gb_is_notify_timer_enable = true;

	isr_io_input_key();
	isr_io_output_key();

#if (USED_TIM_us != ENABLE)
	_time_tick_us += 1000;
	IO_output_control_process();
#endif

	//__enable_irq();
}
