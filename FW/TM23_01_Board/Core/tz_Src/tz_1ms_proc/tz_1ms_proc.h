#ifndef __OT_1MS_PROC_H_
#define __OT_1MS_PROC_H_

#include "common_ot_util.h"

extern volatile uint32_t gb_is_notify_timer_enable ;


#define _32TIMER_MAX	0xFFFFFFFF
#define _16TIMER_MAX	0xFFFF
#define _8TIMER_MAX		0xFF

#define CAL_INTERVAL_32TIME(s, e)        (((s) <= (e)) ? (e)-(s) : (_32TIMER_MAX - (s)) + (e))
#define CAL_INTERVAL_16TIME(s, e)        (((s) <= (e)) ? (e)-(s) : (_16TIMER_MAX - (s)) + (e))
#define CAL_INTERVAL_8TIME(s, e)         (((s) <= (e)) ? (e)-(s) : (_8TIMER_MAX - (s)) + (e))

#define GET_ms_TIMER_TICK()				(HAL_GetTick())
#define CAL_DIFF_TIMER_TICK(start, end)	CAL_INTERVAL_32TIME(start, end)

#define	JJ_GetTick_us()		_time_tick_us

#endif // __OT_1MS_PROC_H_
