#ifndef __ot_timer_H
#define __ot_timer_H

#include "common_ot_util.h"

#define OT_TIMER_USE	ENABLE
#define USED_TIM_us		ENABLE


extern TIM_HandleTypeDef htim6;				// Only USED APB1 Timer ( 2 3 4 5 6 7 12 13 14 )
#define OT_TIM				htim6

extern uint32_t _time_tick_us;




//#define OT_TM_INT_CLK_us()		(1000000 * (OT_TIM.Init.Prescaler+1) * (OT_TIM.Init.Period+1) / (HAL_RCC_GetPCLK1Freq()*2) )
#define OT_TM_INT_CLK_us()		(( (OT_TIM.Init.Prescaler+1) * (OT_TIM.Init.Period+1)) / (HAL_RCC_GetPCLK1Freq() / 1000000))	//


void timer6_callback(void);


#endif /*__ot_timer_H*/
