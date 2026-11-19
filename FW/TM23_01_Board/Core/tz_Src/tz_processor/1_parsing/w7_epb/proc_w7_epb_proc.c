#include "proc_w7_epb.h"

#define EMB_EPB_ACTIVE_TIMEOUT 1000 // Example timeout value in milliseconds

uint8_t Proc_Parsing_Data_W7_EPB_FRONT(uint8_t rcv_state)
{
	
	return true;
}


uint8_t Proc_Parsing_Data_W7_EPB_REAR(uint8_t rcv_state)
{
	uint8_t epb_l_st = W7_EPB_REAR_PARSING_DATA.EPB_STATUS_0x376.CMD.EPB_FINAL_STATES_L;
	uint8_t epb_r_st = W7_EPB_REAR_PARSING_DATA.EPB_STATUS_0x376.CMD.EPB_FINAL_STATES_R;

	if(rcv_state)
	{
		if(proc_comm.is_emb_epb_boot == 0)
		{
			if(proc_comm.emb_epb_active_timer_tick == 0)
			{
				proc_comm.emb_epb_active_timer_tick = HAL_GetTick();
			}
			else
			{
				uint32_t diff_time = CAL_DIFF_TIMER_TICK(proc_comm.emb_epb_active_timer_tick, HAL_GetTick());
				if(diff_time >= EMB_EPB_ACTIVE_TIMEOUT)
				{
					proc_comm.is_emb_epb_boot = 1;
					if(epb_l_st == 1 || epb_r_st == 1)
					{
						proc_comm.vcu_gear_mode = 0;
					}	
				}
			}
		}	
	}
	else
	{
		proc_comm.emb_epb_active_timer_tick = 0;
		proc_comm.is_emb_epb_boot = 0;
	}

	return true;
}

