#include "PARSING_BAT_SPP121.h"

static st_timer _timer_parsing_BAT_SPP121;

static void Set_Wait_Time_Parsing_BAT_SPP121(uint32_t delay)
{
	_timer_parsing_BAT_SPP121.delay_ms = delay;
	_timer_parsing_BAT_SPP121.start_tick = HAL_GetTick();
}

static uint8_t Check_Wait_Time_Parsing_BAT_SPP121(void)
{
	uint32_t get_tick = HAL_GetTick();
	uint32_t diff_time = CAL_DIFF_TIMER_TICK(_timer_parsing_BAT_SPP121.start_tick, get_tick);

	if(diff_time < _timer_parsing_BAT_SPP121.delay_ms)
	{
		return TIMER_WAIT;
	}
	return TIMER_END;
}

void Initialize_BAT_SPP121(void)
{
	if(BAT_SPP121_RCV_DATA.IS_RD_BMS_Info1_PackStatus_0x501 == true)
	{
		fast_memory_set_zero(BAT_SPP121_RCV_DATA.BMS_Info1_PackStatus_0x501.b8, sizeof(BAT_SPP121_RCV_DATA.BMS_Info1_PackStatus_0x501.CMD));
		fast_memory_set_zero(BAT_SPP121_PAR_DATA.BMS_Info1_PackStatus_0x501.b8, sizeof(BAT_SPP121_PAR_DATA.BMS_Info1_PackStatus_0x501.CMD));
		BAT_SPP121_RCV_DATA.IS_RD_BMS_Info1_PackStatus_0x501 = false;
	}

	if(BAT_SPP121_RCV_DATA.IS_RD_BMS_Info2_PowerControl_0x502 == true)
	{
		fast_memory_set_zero(BAT_SPP121_RCV_DATA.BMS_Info2_PowerControl_0x502.b8, sizeof(BAT_SPP121_RCV_DATA.BMS_Info2_PowerControl_0x502.CMD));
		fast_memory_set_zero(BAT_SPP121_PAR_DATA.BMS_Info2_PowerControl_0x502.b8, sizeof(BAT_SPP121_PAR_DATA.BMS_Info2_PowerControl_0x502.CMD));
		BAT_SPP121_RCV_DATA.IS_RD_BMS_Info2_PowerControl_0x502 = false;
	}

	if(BAT_SPP121_RCV_DATA.IS_RD_BMS_Info3_CellTempMinMax_0x503 == true)
	{
		fast_memory_set_zero(BAT_SPP121_RCV_DATA.BMS_Info3_CellTempMinMax_0x503.b8, sizeof(BAT_SPP121_RCV_DATA.BMS_Info3_CellTempMinMax_0x503.CMD));
		fast_memory_set_zero(BAT_SPP121_PAR_DATA.BMS_Info3_CellTempMinMax_0x503.b8, sizeof(BAT_SPP121_PAR_DATA.BMS_Info3_CellTempMinMax_0x503.CMD));
		BAT_SPP121_RCV_DATA.IS_RD_BMS_Info3_CellTempMinMax_0x503 = false;
	}

	if(BAT_SPP121_RCV_DATA.IS_RD_BMS_Info4_FlagStatus_0x504 == true)
	{
		fast_memory_set_zero(BAT_SPP121_RCV_DATA.BMS_Info4_FlagStatus_0x504.b8, sizeof(BAT_SPP121_RCV_DATA.BMS_Info4_FlagStatus_0x504.CMD));
		fast_memory_set_zero(BAT_SPP121_PAR_DATA.BMS_Info4_FlagStatus_0x504.b8, sizeof(BAT_SPP121_PAR_DATA.BMS_Info4_FlagStatus_0x504.CMD));
		BAT_SPP121_RCV_DATA.IS_RD_BMS_Info4_FlagStatus_0x504 = false;
	}

	if(BAT_SPP121_RCV_DATA.IS_RD_BMS_Info5_Capacity_0x507 == true)
	{
		fast_memory_set_zero(BAT_SPP121_RCV_DATA.BMS_Info5_Capacity_0x507.b8, sizeof(BAT_SPP121_RCV_DATA.BMS_Info5_Capacity_0x507.CMD));
		fast_memory_set_zero(BAT_SPP121_PAR_DATA.BMS_Info5_Capacity_0x507.b8, sizeof(BAT_SPP121_PAR_DATA.BMS_Info5_Capacity_0x507.CMD));
		BAT_SPP121_RCV_DATA.IS_RD_BMS_Info5_Capacity_0x507 = false;
	}

	if(BAT_SPP121_RCV_DATA.IS_RD_BMS_Info6_CellVolt01_04_0x511 == true)
	{
		fast_memory_set_zero(BAT_SPP121_RCV_DATA.BMS_Info6_CellVolt01_04_0x511.b8, sizeof(BAT_SPP121_RCV_DATA.BMS_Info6_CellVolt01_04_0x511.CMD));
		fast_memory_set_zero(BAT_SPP121_PAR_DATA.BMS_Info6_CellVolt01_04_0x511.b8, sizeof(BAT_SPP121_PAR_DATA.BMS_Info6_CellVolt01_04_0x511.CMD));
		BAT_SPP121_RCV_DATA.IS_RD_BMS_Info6_CellVolt01_04_0x511 = false;
	}

	if(BAT_SPP121_RCV_DATA.IS_RD_BMS_Info7_CellVolt05_08_0x512 == true)
	{
		fast_memory_set_zero(BAT_SPP121_RCV_DATA.BMS_Info7_CellVolt05_08_0x512.b8, sizeof(BAT_SPP121_RCV_DATA.BMS_Info7_CellVolt05_08_0x512.CMD));
		fast_memory_set_zero(BAT_SPP121_PAR_DATA.BMS_Info7_CellVolt05_08_0x512.b8, sizeof(BAT_SPP121_PAR_DATA.BMS_Info7_CellVolt05_08_0x512.CMD));
		BAT_SPP121_RCV_DATA.IS_RD_BMS_Info7_CellVolt05_08_0x512 = false;
	}

	if(BAT_SPP121_RCV_DATA.IS_RD_BMS_Info8_CellVolt09_12_0x513 == true)
	{
		fast_memory_set_zero(BAT_SPP121_RCV_DATA.BMS_Info8_CellVolt09_12_0x513.b8, sizeof(BAT_SPP121_RCV_DATA.BMS_Info8_CellVolt09_12_0x513.CMD));
		fast_memory_set_zero(BAT_SPP121_PAR_DATA.BMS_Info8_CellVolt09_12_0x513.b8, sizeof(BAT_SPP121_PAR_DATA.BMS_Info8_CellVolt09_12_0x513.CMD));
		BAT_SPP121_RCV_DATA.IS_RD_BMS_Info8_CellVolt09_12_0x513 = false;
	}

	if(BAT_SPP121_RCV_DATA.IS_RD_BMS_Info9_CellVolt13_14_0x514 == true)
	{
		fast_memory_set_zero(BAT_SPP121_RCV_DATA.BMS_Info9_CellVolt13_14_0x514.b8, sizeof(BAT_SPP121_RCV_DATA.BMS_Info9_CellVolt13_14_0x514.CMD));
		fast_memory_set_zero(BAT_SPP121_PAR_DATA.BMS_Info9_CellVolt13_14_0x514.b8, sizeof(BAT_SPP121_PAR_DATA.BMS_Info9_CellVolt13_14_0x514.CMD));
		BAT_SPP121_RCV_DATA.IS_RD_BMS_Info9_CellVolt13_14_0x514 = false;
	}

	if(BAT_SPP121_RCV_DATA.IS_RD_BMS_Info10_Temp1_3_0x517 == true)
	{
		fast_memory_set_zero(BAT_SPP121_RCV_DATA.BMS_Info10_Temp1_3_0x517.b8, sizeof(BAT_SPP121_RCV_DATA.BMS_Info10_Temp1_3_0x517.CMD));
		fast_memory_set_zero(BAT_SPP121_PAR_DATA.BMS_Info10_Temp1_3_0x517.b8, sizeof(BAT_SPP121_PAR_DATA.BMS_Info10_Temp1_3_0x517.CMD));
		BAT_SPP121_RCV_DATA.IS_RD_BMS_Info10_Temp1_3_0x517 = false;
	}

	if(BAT_SPP121_RCV_DATA.IS_RD_BMS_Info11_Temp4_6_0x518 == true)
	{
		fast_memory_set_zero(BAT_SPP121_RCV_DATA.BMS_Info11_Temp4_6_0x518.b8, sizeof(BAT_SPP121_RCV_DATA.BMS_Info11_Temp4_6_0x518.CMD));
		fast_memory_set_zero(BAT_SPP121_PAR_DATA.BMS_Info11_Temp4_6_0x518.b8, sizeof(BAT_SPP121_PAR_DATA.BMS_Info11_Temp4_6_0x518.CMD));
		BAT_SPP121_RCV_DATA.IS_RD_BMS_Info11_Temp4_6_0x518 = false;
	}

	if(BAT_SPP121_RCV_DATA.IS_RD_BMS_Info12_Temp7_8_0x519 == true)
	{
		fast_memory_set_zero(BAT_SPP121_RCV_DATA.BMS_Info12_Temp7_8_0x519.b8, sizeof(BAT_SPP121_RCV_DATA.BMS_Info12_Temp7_8_0x519.CMD));
		fast_memory_set_zero(BAT_SPP121_PAR_DATA.BMS_Info12_Temp7_8_0x519.b8, sizeof(BAT_SPP121_PAR_DATA.BMS_Info12_Temp7_8_0x519.CMD));
		BAT_SPP121_RCV_DATA.IS_RD_BMS_Info12_Temp7_8_0x519 = false;
	}

}


void Receive_Data_Parsing_BMS_Info1_PackStatus_0x501(void)
{
	if(BAT_SPP121_PAR_DATA.ALIVE_BMS_Info1_PackStatus_0x501 != BAT_SPP121_RCV_DATA.ALIVE_BMS_Info1_PackStatus_0x501)
	{
		BAT_SPP121_PAR_DATA.ALIVE_BMS_Info1_PackStatus_0x501 = BAT_SPP121_RCV_DATA.ALIVE_BMS_Info1_PackStatus_0x501;
		fast_memory_copy(BAT_SPP121_RCV_DATA.BMS_Info1_PackStatus_0x501.b8, BAT_SPP121_PAR_DATA.BMS_Info1_PackStatus_0x501.b8, sizeof(BAT_SPP121_PAR_DATA.BMS_Info1_PackStatus_0x501.CMD));
		BAT_SPP121_PAR_DATA.TIMER_BMS_Info1_PackStatus_0x501 = HAL_GetTick();
	}
	else
	{
		uint32_t get_tick = HAL_GetTick();
		uint32_t diff_time = CAL_DIFF_TIMER_TICK(BAT_SPP121_PAR_DATA.TIMER_BMS_Info1_PackStatus_0x501, get_tick);
		if(diff_time > 1000U)
		{
			fast_memory_set_zero(BAT_SPP121_RCV_DATA.BMS_Info1_PackStatus_0x501.b8, sizeof(BAT_SPP121_RCV_DATA.BMS_Info1_PackStatus_0x501.CMD));
			fast_memory_set_zero(BAT_SPP121_PAR_DATA.BMS_Info1_PackStatus_0x501.b8, sizeof(BAT_SPP121_PAR_DATA.BMS_Info1_PackStatus_0x501.CMD));
			BAT_SPP121_RCV_DATA.IS_RD_BMS_Info1_PackStatus_0x501 = false;
		}
	}
}

void Receive_Data_Parsing_BMS_Info2_PowerControl_0x502(void)
{
	if(BAT_SPP121_PAR_DATA.ALIVE_BMS_Info2_PowerControl_0x502 != BAT_SPP121_RCV_DATA.ALIVE_BMS_Info2_PowerControl_0x502)
	{
		BAT_SPP121_PAR_DATA.ALIVE_BMS_Info2_PowerControl_0x502 = BAT_SPP121_RCV_DATA.ALIVE_BMS_Info2_PowerControl_0x502;
		fast_memory_copy(BAT_SPP121_RCV_DATA.BMS_Info2_PowerControl_0x502.b8, BAT_SPP121_PAR_DATA.BMS_Info2_PowerControl_0x502.b8, sizeof(BAT_SPP121_PAR_DATA.BMS_Info2_PowerControl_0x502.CMD));
		BAT_SPP121_PAR_DATA.TIMER_BMS_Info2_PowerControl_0x502 = HAL_GetTick();
	}
	else
	{
		uint32_t get_tick = HAL_GetTick();
		uint32_t diff_time = CAL_DIFF_TIMER_TICK(BAT_SPP121_PAR_DATA.TIMER_BMS_Info2_PowerControl_0x502, get_tick);
		if(diff_time > 1000U)
		{
			fast_memory_set_zero(BAT_SPP121_RCV_DATA.BMS_Info2_PowerControl_0x502.b8, sizeof(BAT_SPP121_RCV_DATA.BMS_Info2_PowerControl_0x502.CMD));
			fast_memory_set_zero(BAT_SPP121_PAR_DATA.BMS_Info2_PowerControl_0x502.b8, sizeof(BAT_SPP121_PAR_DATA.BMS_Info2_PowerControl_0x502.CMD));
			BAT_SPP121_RCV_DATA.IS_RD_BMS_Info2_PowerControl_0x502 = false;
		}
	}
}

void Receive_Data_Parsing_BMS_Info3_CellTempMinMax_0x503(void)
{
	if(BAT_SPP121_PAR_DATA.ALIVE_BMS_Info3_CellTempMinMax_0x503 != BAT_SPP121_RCV_DATA.ALIVE_BMS_Info3_CellTempMinMax_0x503)
	{
		BAT_SPP121_PAR_DATA.ALIVE_BMS_Info3_CellTempMinMax_0x503 = BAT_SPP121_RCV_DATA.ALIVE_BMS_Info3_CellTempMinMax_0x503;
		fast_memory_copy(BAT_SPP121_RCV_DATA.BMS_Info3_CellTempMinMax_0x503.b8, BAT_SPP121_PAR_DATA.BMS_Info3_CellTempMinMax_0x503.b8, sizeof(BAT_SPP121_PAR_DATA.BMS_Info3_CellTempMinMax_0x503.CMD));
		BAT_SPP121_PAR_DATA.TIMER_BMS_Info3_CellTempMinMax_0x503 = HAL_GetTick();
	}
	else
	{
		uint32_t get_tick = HAL_GetTick();
		uint32_t diff_time = CAL_DIFF_TIMER_TICK(BAT_SPP121_PAR_DATA.TIMER_BMS_Info3_CellTempMinMax_0x503, get_tick);
		if(diff_time > 1000U)
		{
			fast_memory_set_zero(BAT_SPP121_RCV_DATA.BMS_Info3_CellTempMinMax_0x503.b8, sizeof(BAT_SPP121_RCV_DATA.BMS_Info3_CellTempMinMax_0x503.CMD));
			fast_memory_set_zero(BAT_SPP121_PAR_DATA.BMS_Info3_CellTempMinMax_0x503.b8, sizeof(BAT_SPP121_PAR_DATA.BMS_Info3_CellTempMinMax_0x503.CMD));
			BAT_SPP121_RCV_DATA.IS_RD_BMS_Info3_CellTempMinMax_0x503 = false;
		}
	}
}

void Receive_Data_Parsing_BMS_Info4_FlagStatus_0x504(void)
{
	if(BAT_SPP121_PAR_DATA.ALIVE_BMS_Info4_FlagStatus_0x504 != BAT_SPP121_RCV_DATA.ALIVE_BMS_Info4_FlagStatus_0x504)
	{
		BAT_SPP121_PAR_DATA.ALIVE_BMS_Info4_FlagStatus_0x504 = BAT_SPP121_RCV_DATA.ALIVE_BMS_Info4_FlagStatus_0x504;
		fast_memory_copy(BAT_SPP121_RCV_DATA.BMS_Info4_FlagStatus_0x504.b8, BAT_SPP121_PAR_DATA.BMS_Info4_FlagStatus_0x504.b8, sizeof(BAT_SPP121_PAR_DATA.BMS_Info4_FlagStatus_0x504.CMD));
		BAT_SPP121_PAR_DATA.TIMER_BMS_Info4_FlagStatus_0x504 = HAL_GetTick();
	}
	else
	{
		uint32_t get_tick = HAL_GetTick();
		uint32_t diff_time = CAL_DIFF_TIMER_TICK(BAT_SPP121_PAR_DATA.TIMER_BMS_Info4_FlagStatus_0x504, get_tick);
		if(diff_time > 1000U)
		{
			fast_memory_set_zero(BAT_SPP121_RCV_DATA.BMS_Info4_FlagStatus_0x504.b8, sizeof(BAT_SPP121_RCV_DATA.BMS_Info4_FlagStatus_0x504.CMD));
			fast_memory_set_zero(BAT_SPP121_PAR_DATA.BMS_Info4_FlagStatus_0x504.b8, sizeof(BAT_SPP121_PAR_DATA.BMS_Info4_FlagStatus_0x504.CMD));
			BAT_SPP121_RCV_DATA.IS_RD_BMS_Info4_FlagStatus_0x504 = false;
		}
	}
}

void Receive_Data_Parsing_BMS_Info5_Capacity_0x507(void)
{
	if(BAT_SPP121_PAR_DATA.ALIVE_BMS_Info5_Capacity_0x507 != BAT_SPP121_RCV_DATA.ALIVE_BMS_Info5_Capacity_0x507)
	{
		BAT_SPP121_PAR_DATA.ALIVE_BMS_Info5_Capacity_0x507 = BAT_SPP121_RCV_DATA.ALIVE_BMS_Info5_Capacity_0x507;
		fast_memory_copy(BAT_SPP121_RCV_DATA.BMS_Info5_Capacity_0x507.b8, BAT_SPP121_PAR_DATA.BMS_Info5_Capacity_0x507.b8, sizeof(BAT_SPP121_PAR_DATA.BMS_Info5_Capacity_0x507.CMD));
		BAT_SPP121_PAR_DATA.TIMER_BMS_Info5_Capacity_0x507 = HAL_GetTick();
	}
	else
	{
		uint32_t get_tick = HAL_GetTick();
		uint32_t diff_time = CAL_DIFF_TIMER_TICK(BAT_SPP121_PAR_DATA.TIMER_BMS_Info5_Capacity_0x507, get_tick);
		if(diff_time > 1000U)
		{
			fast_memory_set_zero(BAT_SPP121_RCV_DATA.BMS_Info5_Capacity_0x507.b8, sizeof(BAT_SPP121_RCV_DATA.BMS_Info5_Capacity_0x507.CMD));
			fast_memory_set_zero(BAT_SPP121_PAR_DATA.BMS_Info5_Capacity_0x507.b8, sizeof(BAT_SPP121_PAR_DATA.BMS_Info5_Capacity_0x507.CMD));
			BAT_SPP121_RCV_DATA.IS_RD_BMS_Info5_Capacity_0x507 = false;
		}
	}
}

void Receive_Data_Parsing_BMS_Info6_CellVolt01_04_0x511(void)
{
	if(BAT_SPP121_PAR_DATA.ALIVE_BMS_Info6_CellVolt01_04_0x511 != BAT_SPP121_RCV_DATA.ALIVE_BMS_Info6_CellVolt01_04_0x511)
	{
		BAT_SPP121_PAR_DATA.ALIVE_BMS_Info6_CellVolt01_04_0x511 = BAT_SPP121_RCV_DATA.ALIVE_BMS_Info6_CellVolt01_04_0x511;
		fast_memory_copy(BAT_SPP121_RCV_DATA.BMS_Info6_CellVolt01_04_0x511.b8, BAT_SPP121_PAR_DATA.BMS_Info6_CellVolt01_04_0x511.b8, sizeof(BAT_SPP121_PAR_DATA.BMS_Info6_CellVolt01_04_0x511.CMD));
		BAT_SPP121_PAR_DATA.TIMER_BMS_Info6_CellVolt01_04_0x511 = HAL_GetTick();
	}
	else
	{
		uint32_t get_tick = HAL_GetTick();
		uint32_t diff_time = CAL_DIFF_TIMER_TICK(BAT_SPP121_PAR_DATA.TIMER_BMS_Info6_CellVolt01_04_0x511, get_tick);
		if(diff_time > 1000U)
		{
			fast_memory_set_zero(BAT_SPP121_RCV_DATA.BMS_Info6_CellVolt01_04_0x511.b8, sizeof(BAT_SPP121_RCV_DATA.BMS_Info6_CellVolt01_04_0x511.CMD));
			fast_memory_set_zero(BAT_SPP121_PAR_DATA.BMS_Info6_CellVolt01_04_0x511.b8, sizeof(BAT_SPP121_PAR_DATA.BMS_Info6_CellVolt01_04_0x511.CMD));
			BAT_SPP121_RCV_DATA.IS_RD_BMS_Info6_CellVolt01_04_0x511 = false;
		}
	}
}

void Receive_Data_Parsing_BMS_Info7_CellVolt05_08_0x512(void)
{
	if(BAT_SPP121_PAR_DATA.ALIVE_BMS_Info7_CellVolt05_08_0x512 != BAT_SPP121_RCV_DATA.ALIVE_BMS_Info7_CellVolt05_08_0x512)
	{
		BAT_SPP121_PAR_DATA.ALIVE_BMS_Info7_CellVolt05_08_0x512 = BAT_SPP121_RCV_DATA.ALIVE_BMS_Info7_CellVolt05_08_0x512;
		fast_memory_copy(BAT_SPP121_RCV_DATA.BMS_Info7_CellVolt05_08_0x512.b8, BAT_SPP121_PAR_DATA.BMS_Info7_CellVolt05_08_0x512.b8, sizeof(BAT_SPP121_PAR_DATA.BMS_Info7_CellVolt05_08_0x512.CMD));
		BAT_SPP121_PAR_DATA.TIMER_BMS_Info7_CellVolt05_08_0x512 = HAL_GetTick();
	}
	else
	{
		uint32_t get_tick = HAL_GetTick();
		uint32_t diff_time = CAL_DIFF_TIMER_TICK(BAT_SPP121_PAR_DATA.TIMER_BMS_Info7_CellVolt05_08_0x512, get_tick);
		if(diff_time > 1000U)
		{
			fast_memory_set_zero(BAT_SPP121_RCV_DATA.BMS_Info7_CellVolt05_08_0x512.b8, sizeof(BAT_SPP121_RCV_DATA.BMS_Info7_CellVolt05_08_0x512.CMD));
			fast_memory_set_zero(BAT_SPP121_PAR_DATA.BMS_Info7_CellVolt05_08_0x512.b8, sizeof(BAT_SPP121_PAR_DATA.BMS_Info7_CellVolt05_08_0x512.CMD));
			BAT_SPP121_RCV_DATA.IS_RD_BMS_Info7_CellVolt05_08_0x512 = false;
		}
	}
}

void Receive_Data_Parsing_BMS_Info8_CellVolt09_12_0x513(void)
{
	if(BAT_SPP121_PAR_DATA.ALIVE_BMS_Info8_CellVolt09_12_0x513 != BAT_SPP121_RCV_DATA.ALIVE_BMS_Info8_CellVolt09_12_0x513)
	{
		BAT_SPP121_PAR_DATA.ALIVE_BMS_Info8_CellVolt09_12_0x513 = BAT_SPP121_RCV_DATA.ALIVE_BMS_Info8_CellVolt09_12_0x513;
		fast_memory_copy(BAT_SPP121_RCV_DATA.BMS_Info8_CellVolt09_12_0x513.b8, BAT_SPP121_PAR_DATA.BMS_Info8_CellVolt09_12_0x513.b8, sizeof(BAT_SPP121_PAR_DATA.BMS_Info8_CellVolt09_12_0x513.CMD));
		BAT_SPP121_PAR_DATA.TIMER_BMS_Info8_CellVolt09_12_0x513 = HAL_GetTick();
	}
	else
	{
		uint32_t get_tick = HAL_GetTick();
		uint32_t diff_time = CAL_DIFF_TIMER_TICK(BAT_SPP121_PAR_DATA.TIMER_BMS_Info8_CellVolt09_12_0x513, get_tick);
		if(diff_time > 1000U)
		{
			fast_memory_set_zero(BAT_SPP121_RCV_DATA.BMS_Info8_CellVolt09_12_0x513.b8, sizeof(BAT_SPP121_RCV_DATA.BMS_Info8_CellVolt09_12_0x513.CMD));
			fast_memory_set_zero(BAT_SPP121_PAR_DATA.BMS_Info8_CellVolt09_12_0x513.b8, sizeof(BAT_SPP121_PAR_DATA.BMS_Info8_CellVolt09_12_0x513.CMD));
			BAT_SPP121_RCV_DATA.IS_RD_BMS_Info8_CellVolt09_12_0x513 = false;
		}
	}
}

void Receive_Data_Parsing_BMS_Info9_CellVolt13_14_0x514(void)
{
	if(BAT_SPP121_PAR_DATA.ALIVE_BMS_Info9_CellVolt13_14_0x514 != BAT_SPP121_RCV_DATA.ALIVE_BMS_Info9_CellVolt13_14_0x514)
	{
		BAT_SPP121_PAR_DATA.ALIVE_BMS_Info9_CellVolt13_14_0x514 = BAT_SPP121_RCV_DATA.ALIVE_BMS_Info9_CellVolt13_14_0x514;
		fast_memory_copy(BAT_SPP121_RCV_DATA.BMS_Info9_CellVolt13_14_0x514.b8, BAT_SPP121_PAR_DATA.BMS_Info9_CellVolt13_14_0x514.b8, sizeof(BAT_SPP121_PAR_DATA.BMS_Info9_CellVolt13_14_0x514.CMD));
		BAT_SPP121_PAR_DATA.TIMER_BMS_Info9_CellVolt13_14_0x514 = HAL_GetTick();
	}
	else
	{
		uint32_t get_tick = HAL_GetTick();
		uint32_t diff_time = CAL_DIFF_TIMER_TICK(BAT_SPP121_PAR_DATA.TIMER_BMS_Info9_CellVolt13_14_0x514, get_tick);
		if(diff_time > 1000U)
		{
			fast_memory_set_zero(BAT_SPP121_RCV_DATA.BMS_Info9_CellVolt13_14_0x514.b8, sizeof(BAT_SPP121_RCV_DATA.BMS_Info9_CellVolt13_14_0x514.CMD));
			fast_memory_set_zero(BAT_SPP121_PAR_DATA.BMS_Info9_CellVolt13_14_0x514.b8, sizeof(BAT_SPP121_PAR_DATA.BMS_Info9_CellVolt13_14_0x514.CMD));
			BAT_SPP121_RCV_DATA.IS_RD_BMS_Info9_CellVolt13_14_0x514 = false;
		}
	}
}

void Receive_Data_Parsing_BMS_Info10_Temp1_3_0x517(void)
{
	if(BAT_SPP121_PAR_DATA.ALIVE_BMS_Info10_Temp1_3_0x517 != BAT_SPP121_RCV_DATA.ALIVE_BMS_Info10_Temp1_3_0x517)
	{
		BAT_SPP121_PAR_DATA.ALIVE_BMS_Info10_Temp1_3_0x517 = BAT_SPP121_RCV_DATA.ALIVE_BMS_Info10_Temp1_3_0x517;
		fast_memory_copy(BAT_SPP121_RCV_DATA.BMS_Info10_Temp1_3_0x517.b8, BAT_SPP121_PAR_DATA.BMS_Info10_Temp1_3_0x517.b8, sizeof(BAT_SPP121_PAR_DATA.BMS_Info10_Temp1_3_0x517.CMD));
		BAT_SPP121_PAR_DATA.TIMER_BMS_Info10_Temp1_3_0x517 = HAL_GetTick();
	}
	else
	{
		uint32_t get_tick = HAL_GetTick();
		uint32_t diff_time = CAL_DIFF_TIMER_TICK(BAT_SPP121_PAR_DATA.TIMER_BMS_Info10_Temp1_3_0x517, get_tick);
		if(diff_time > 1000U)
		{
			fast_memory_set_zero(BAT_SPP121_RCV_DATA.BMS_Info10_Temp1_3_0x517.b8, sizeof(BAT_SPP121_RCV_DATA.BMS_Info10_Temp1_3_0x517.CMD));
			fast_memory_set_zero(BAT_SPP121_PAR_DATA.BMS_Info10_Temp1_3_0x517.b8, sizeof(BAT_SPP121_PAR_DATA.BMS_Info10_Temp1_3_0x517.CMD));
			BAT_SPP121_RCV_DATA.IS_RD_BMS_Info10_Temp1_3_0x517 = false;
		}
	}
}

void Receive_Data_Parsing_BMS_Info11_Temp4_6_0x518(void)
{
	if(BAT_SPP121_PAR_DATA.ALIVE_BMS_Info11_Temp4_6_0x518 != BAT_SPP121_RCV_DATA.ALIVE_BMS_Info11_Temp4_6_0x518)
	{
		BAT_SPP121_PAR_DATA.ALIVE_BMS_Info11_Temp4_6_0x518 = BAT_SPP121_RCV_DATA.ALIVE_BMS_Info11_Temp4_6_0x518;
		fast_memory_copy(BAT_SPP121_RCV_DATA.BMS_Info11_Temp4_6_0x518.b8, BAT_SPP121_PAR_DATA.BMS_Info11_Temp4_6_0x518.b8, sizeof(BAT_SPP121_PAR_DATA.BMS_Info11_Temp4_6_0x518.CMD));
		BAT_SPP121_PAR_DATA.TIMER_BMS_Info11_Temp4_6_0x518 = HAL_GetTick();
	}
	else
	{
		uint32_t get_tick = HAL_GetTick();
		uint32_t diff_time = CAL_DIFF_TIMER_TICK(BAT_SPP121_PAR_DATA.TIMER_BMS_Info11_Temp4_6_0x518, get_tick);
		if(diff_time > 1000U)
		{
			fast_memory_set_zero(BAT_SPP121_RCV_DATA.BMS_Info11_Temp4_6_0x518.b8, sizeof(BAT_SPP121_RCV_DATA.BMS_Info11_Temp4_6_0x518.CMD));
			fast_memory_set_zero(BAT_SPP121_PAR_DATA.BMS_Info11_Temp4_6_0x518.b8, sizeof(BAT_SPP121_PAR_DATA.BMS_Info11_Temp4_6_0x518.CMD));
			BAT_SPP121_RCV_DATA.IS_RD_BMS_Info11_Temp4_6_0x518 = false;
		}
	}
}

void Receive_Data_Parsing_BMS_Info12_Temp7_8_0x519(void)
{
	if(BAT_SPP121_PAR_DATA.ALIVE_BMS_Info12_Temp7_8_0x519 != BAT_SPP121_RCV_DATA.ALIVE_BMS_Info12_Temp7_8_0x519)
	{
		BAT_SPP121_PAR_DATA.ALIVE_BMS_Info12_Temp7_8_0x519 = BAT_SPP121_RCV_DATA.ALIVE_BMS_Info12_Temp7_8_0x519;
		fast_memory_copy(BAT_SPP121_RCV_DATA.BMS_Info12_Temp7_8_0x519.b8, BAT_SPP121_PAR_DATA.BMS_Info12_Temp7_8_0x519.b8, sizeof(BAT_SPP121_PAR_DATA.BMS_Info12_Temp7_8_0x519.CMD));
		BAT_SPP121_PAR_DATA.TIMER_BMS_Info12_Temp7_8_0x519 = HAL_GetTick();
	}
	else
	{
		uint32_t get_tick = HAL_GetTick();
		uint32_t diff_time = CAL_DIFF_TIMER_TICK(BAT_SPP121_PAR_DATA.TIMER_BMS_Info12_Temp7_8_0x519, get_tick);
		if(diff_time > 1000U)
		{
			fast_memory_set_zero(BAT_SPP121_RCV_DATA.BMS_Info12_Temp7_8_0x519.b8, sizeof(BAT_SPP121_RCV_DATA.BMS_Info12_Temp7_8_0x519.CMD));
			fast_memory_set_zero(BAT_SPP121_PAR_DATA.BMS_Info12_Temp7_8_0x519.b8, sizeof(BAT_SPP121_PAR_DATA.BMS_Info12_Temp7_8_0x519.CMD));
			BAT_SPP121_RCV_DATA.IS_RD_BMS_Info12_Temp7_8_0x519 = false;
		}
	}
}

uint8_t Receive_Data_Parsing_BAT_SPP121(void)
{
	if(BAT_SPP121_RCV_DATA.IS_RD_BMS_Info1_PackStatus_0x501 == true)
	{
		Receive_Data_Parsing_BMS_Info1_PackStatus_0x501();
	}
	if(BAT_SPP121_RCV_DATA.IS_RD_BMS_Info2_PowerControl_0x502 == true)
	{
		Receive_Data_Parsing_BMS_Info2_PowerControl_0x502();
	}
	if(BAT_SPP121_RCV_DATA.IS_RD_BMS_Info3_CellTempMinMax_0x503 == true)
	{
		Receive_Data_Parsing_BMS_Info3_CellTempMinMax_0x503();
	}
	if(BAT_SPP121_RCV_DATA.IS_RD_BMS_Info4_FlagStatus_0x504 == true)
	{
		Receive_Data_Parsing_BMS_Info4_FlagStatus_0x504();
	}
	if(BAT_SPP121_RCV_DATA.IS_RD_BMS_Info5_Capacity_0x507 == true)
	{
		Receive_Data_Parsing_BMS_Info5_Capacity_0x507();
	}
	if(BAT_SPP121_RCV_DATA.IS_RD_BMS_Info6_CellVolt01_04_0x511 == true)
	{
		Receive_Data_Parsing_BMS_Info6_CellVolt01_04_0x511();
	}
	if(BAT_SPP121_RCV_DATA.IS_RD_BMS_Info7_CellVolt05_08_0x512 == true)
	{
		Receive_Data_Parsing_BMS_Info7_CellVolt05_08_0x512();
	}
	if(BAT_SPP121_RCV_DATA.IS_RD_BMS_Info8_CellVolt09_12_0x513 == true)
	{
		Receive_Data_Parsing_BMS_Info8_CellVolt09_12_0x513();
	}
	if(BAT_SPP121_RCV_DATA.IS_RD_BMS_Info9_CellVolt13_14_0x514 == true)
	{
		Receive_Data_Parsing_BMS_Info9_CellVolt13_14_0x514();
	}
	if(BAT_SPP121_RCV_DATA.IS_RD_BMS_Info10_Temp1_3_0x517 == true)
	{
		Receive_Data_Parsing_BMS_Info10_Temp1_3_0x517();
	}
	if(BAT_SPP121_RCV_DATA.IS_RD_BMS_Info11_Temp4_6_0x518 == true)
	{
		Receive_Data_Parsing_BMS_Info11_Temp4_6_0x518();
	}
	if(BAT_SPP121_RCV_DATA.IS_RD_BMS_Info12_Temp7_8_0x519 == true)
	{
		Receive_Data_Parsing_BMS_Info12_Temp7_8_0x519();
	}

	if(BAT_SPP121_PAR_DATA.SYS_ALIVE_CNT != BAT_SPP121_RCV_DATA.SYS_ALIVE_CNT)
	{
		BAT_SPP121_PAR_DATA.SYS_ALIVE_CNT = BAT_SPP121_RCV_DATA.SYS_ALIVE_CNT;
		return true;
	}
	return false;
}

uint8_t _STEP_PARSING_BAT_SPP121 = 0;

uint8_t Data_Parsing_BAT_SPP121(void)
{
	uint8_t rcv_state = true;

	switch(_STEP_PARSING_BAT_SPP121)
	{
		case STEP0:
			{
				Set_Wait_Time_Parsing_BAT_SPP121(2000);
				_STEP_PARSING_BAT_SPP121 = STEP1;
			}
			break;

		case STEP1:
			{
				if(Receive_Data_Parsing_BAT_SPP121())
				{
					_STEP_PARSING_BAT_SPP121 = STEP0;
					break;
				}
				if(TIMER_END != Check_Wait_Time_Parsing_BAT_SPP121())
				{
					break;
				}
				BAT_SPP121_RCV_DATA.IS_READY = false;
				Initialize_BAT_SPP121();
				rcv_state = false;
				_STEP_PARSING_BAT_SPP121 = STEP0;
			}
			break;
	}

	// Proc_Parsing_Data_BAT_SPP121(BAT_SPP121_RCV_DATA.IS_READY);
	return rcv_state;
}
