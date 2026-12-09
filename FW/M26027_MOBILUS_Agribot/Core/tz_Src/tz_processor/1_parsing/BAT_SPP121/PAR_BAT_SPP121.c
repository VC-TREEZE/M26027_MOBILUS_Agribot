#include "PAR_BAT_SPP121.h"

// BAT_SPP121 : 배터리 BMS 수신 파싱 (CAN1)

st_timer _timer_parsing_BAT_SPP121;
void Set_Wait_Time_Parsing_BAT_SPP121(uint32_t delay)
{
	_timer_parsing_BAT_SPP121.delay_ms = delay;
	_timer_parsing_BAT_SPP121.start_tick = HAL_GetTick();
}
uint8_t Check_Wait_Time_Parsing_BAT_SPP121(void)
{
	uint32_t get_tick = HAL_GetTick();
	uint32_t diff_time = CAL_DIFF_TIMER_TICK(_timer_parsing_BAT_SPP121.start_tick, get_tick);

	if(diff_time < _timer_parsing_BAT_SPP121.delay_ms)
	{
		return TIMER_WAIT;
	}
	return TIMER_END;
}


uint8_t _STEP_BAT_SPP121 = 0;

// 통신 단절 : 수신 데이터를 모두 초기화한다.
void Initialize_BAT_SPP121(void)
{
	uint32_t irq_state = __get_PRIMASK();
	__disable_irq();
	memset((void *)&BAT_SPP121_RCV_DATA, 0, sizeof(st_BAT_SPP121_RCV));
	__set_PRIMASK(irq_state);

	memset(&BAT_SPP121_PARSING_DATA, 0, sizeof(st_BAT_SPP121_RCV));

	_STEP_BAT_SPP121 = STEP0;
	_timer_parsing_BAT_SPP121.start_tick = 0;
	_timer_parsing_BAT_SPP121.delay_ms = 0;
}


//BMS_Info1_PackStatus_0x501
void Receive_Data_Parsing_ALIVE_BMS_Info1_PackStatus_0x501_BAT_SPP121(void)
{
	if(BAT_SPP121_PARSING_DATA.ALIVE_BMS_Info1_PackStatus_0x501 != BAT_SPP121_RCV_DATA.ALIVE_BMS_Info1_PackStatus_0x501)
	{
		// 8byte 복사 (ISR 과 동시 접근 방지)
		uint32_t irq_state = __get_PRIMASK();
		__disable_irq();
		BAT_SPP121_PARSING_DATA.BMS_Info1_PackStatus_0x501 = BAT_SPP121_RCV_DATA.BMS_Info1_PackStatus_0x501;
		BAT_SPP121_PARSING_DATA.ALIVE_BMS_Info1_PackStatus_0x501 = BAT_SPP121_RCV_DATA.ALIVE_BMS_Info1_PackStatus_0x501;
		__set_PRIMASK(irq_state);

		BAT_SPP121_PARSING_DATA.IS_RD_BMS_Info1_PackStatus_0x501 = true;
		BAT_SPP121_PARSING_DATA.TIMER_BMS_Info1_PackStatus_0x501 = HAL_GetTick();
	}
	else
	{
		uint32_t diff_time = CAL_DIFF_TIMER_TICK(BAT_SPP121_PARSING_DATA.TIMER_BMS_Info1_PackStatus_0x501, HAL_GetTick());

		if(diff_time > BAT_SPP121_MSG_TIMEOUT_MS)
		{
			fast_memory_set_zero((uint8_t *)BAT_SPP121_RCV_DATA.BMS_Info1_PackStatus_0x501.b8, sizeof(BAT_SPP121_RCV_DATA.BMS_Info1_PackStatus_0x501.CMD));
			fast_memory_set_zero(BAT_SPP121_PARSING_DATA.BMS_Info1_PackStatus_0x501.b8, sizeof(BAT_SPP121_PARSING_DATA.BMS_Info1_PackStatus_0x501.CMD));
			BAT_SPP121_RCV_DATA.IS_RD_BMS_Info1_PackStatus_0x501 = false;
			BAT_SPP121_PARSING_DATA.IS_RD_BMS_Info1_PackStatus_0x501 = false;
		}
	}
}

//BMS_Info2_PowerControl_0x502
void Receive_Data_Parsing_ALIVE_BMS_Info2_PowerControl_0x502_BAT_SPP121(void)
{
	if(BAT_SPP121_PARSING_DATA.ALIVE_BMS_Info2_PowerControl_0x502 != BAT_SPP121_RCV_DATA.ALIVE_BMS_Info2_PowerControl_0x502)
	{
		// 8byte 복사 (ISR 과 동시 접근 방지)
		uint32_t irq_state = __get_PRIMASK();
		__disable_irq();
		BAT_SPP121_PARSING_DATA.BMS_Info2_PowerControl_0x502 = BAT_SPP121_RCV_DATA.BMS_Info2_PowerControl_0x502;
		BAT_SPP121_PARSING_DATA.ALIVE_BMS_Info2_PowerControl_0x502 = BAT_SPP121_RCV_DATA.ALIVE_BMS_Info2_PowerControl_0x502;
		__set_PRIMASK(irq_state);

		BAT_SPP121_PARSING_DATA.IS_RD_BMS_Info2_PowerControl_0x502 = true;
		BAT_SPP121_PARSING_DATA.TIMER_BMS_Info2_PowerControl_0x502 = HAL_GetTick();
	}
	else
	{
		uint32_t diff_time = CAL_DIFF_TIMER_TICK(BAT_SPP121_PARSING_DATA.TIMER_BMS_Info2_PowerControl_0x502, HAL_GetTick());

		if(diff_time > BAT_SPP121_MSG_TIMEOUT_MS)
		{
			fast_memory_set_zero((uint8_t *)BAT_SPP121_RCV_DATA.BMS_Info2_PowerControl_0x502.b8, sizeof(BAT_SPP121_RCV_DATA.BMS_Info2_PowerControl_0x502.CMD));
			fast_memory_set_zero(BAT_SPP121_PARSING_DATA.BMS_Info2_PowerControl_0x502.b8, sizeof(BAT_SPP121_PARSING_DATA.BMS_Info2_PowerControl_0x502.CMD));
			BAT_SPP121_RCV_DATA.IS_RD_BMS_Info2_PowerControl_0x502 = false;
			BAT_SPP121_PARSING_DATA.IS_RD_BMS_Info2_PowerControl_0x502 = false;
		}
	}
}

//BMS_Info3_CellTempMinMax_0x503
void Receive_Data_Parsing_ALIVE_BMS_Info3_CellTempMinMax_0x503_BAT_SPP121(void)
{
	if(BAT_SPP121_PARSING_DATA.ALIVE_BMS_Info3_CellTempMinMax_0x503 != BAT_SPP121_RCV_DATA.ALIVE_BMS_Info3_CellTempMinMax_0x503)
	{
		// 8byte 복사 (ISR 과 동시 접근 방지)
		uint32_t irq_state = __get_PRIMASK();
		__disable_irq();
		BAT_SPP121_PARSING_DATA.BMS_Info3_CellTempMinMax_0x503 = BAT_SPP121_RCV_DATA.BMS_Info3_CellTempMinMax_0x503;
		BAT_SPP121_PARSING_DATA.ALIVE_BMS_Info3_CellTempMinMax_0x503 = BAT_SPP121_RCV_DATA.ALIVE_BMS_Info3_CellTempMinMax_0x503;
		__set_PRIMASK(irq_state);

		BAT_SPP121_PARSING_DATA.IS_RD_BMS_Info3_CellTempMinMax_0x503 = true;
		BAT_SPP121_PARSING_DATA.TIMER_BMS_Info3_CellTempMinMax_0x503 = HAL_GetTick();
	}
	else
	{
		uint32_t diff_time = CAL_DIFF_TIMER_TICK(BAT_SPP121_PARSING_DATA.TIMER_BMS_Info3_CellTempMinMax_0x503, HAL_GetTick());

		if(diff_time > BAT_SPP121_MSG_TIMEOUT_MS)
		{
			fast_memory_set_zero((uint8_t *)BAT_SPP121_RCV_DATA.BMS_Info3_CellTempMinMax_0x503.b8, sizeof(BAT_SPP121_RCV_DATA.BMS_Info3_CellTempMinMax_0x503.CMD));
			fast_memory_set_zero(BAT_SPP121_PARSING_DATA.BMS_Info3_CellTempMinMax_0x503.b8, sizeof(BAT_SPP121_PARSING_DATA.BMS_Info3_CellTempMinMax_0x503.CMD));
			BAT_SPP121_RCV_DATA.IS_RD_BMS_Info3_CellTempMinMax_0x503 = false;
			BAT_SPP121_PARSING_DATA.IS_RD_BMS_Info3_CellTempMinMax_0x503 = false;
		}
	}
}

//BMS_Info4_FlagStatus_0x504
void Receive_Data_Parsing_ALIVE_BMS_Info4_FlagStatus_0x504_BAT_SPP121(void)
{
	if(BAT_SPP121_PARSING_DATA.ALIVE_BMS_Info4_FlagStatus_0x504 != BAT_SPP121_RCV_DATA.ALIVE_BMS_Info4_FlagStatus_0x504)
	{
		// 8byte 복사 (ISR 과 동시 접근 방지)
		uint32_t irq_state = __get_PRIMASK();
		__disable_irq();
		BAT_SPP121_PARSING_DATA.BMS_Info4_FlagStatus_0x504 = BAT_SPP121_RCV_DATA.BMS_Info4_FlagStatus_0x504;
		BAT_SPP121_PARSING_DATA.ALIVE_BMS_Info4_FlagStatus_0x504 = BAT_SPP121_RCV_DATA.ALIVE_BMS_Info4_FlagStatus_0x504;
		__set_PRIMASK(irq_state);

		BAT_SPP121_PARSING_DATA.IS_RD_BMS_Info4_FlagStatus_0x504 = true;
		BAT_SPP121_PARSING_DATA.TIMER_BMS_Info4_FlagStatus_0x504 = HAL_GetTick();
	}
	else
	{
		uint32_t diff_time = CAL_DIFF_TIMER_TICK(BAT_SPP121_PARSING_DATA.TIMER_BMS_Info4_FlagStatus_0x504, HAL_GetTick());

		if(diff_time > BAT_SPP121_MSG_TIMEOUT_MS)
		{
			fast_memory_set_zero((uint8_t *)BAT_SPP121_RCV_DATA.BMS_Info4_FlagStatus_0x504.b8, sizeof(BAT_SPP121_RCV_DATA.BMS_Info4_FlagStatus_0x504.CMD));
			fast_memory_set_zero(BAT_SPP121_PARSING_DATA.BMS_Info4_FlagStatus_0x504.b8, sizeof(BAT_SPP121_PARSING_DATA.BMS_Info4_FlagStatus_0x504.CMD));
			BAT_SPP121_RCV_DATA.IS_RD_BMS_Info4_FlagStatus_0x504 = false;
			BAT_SPP121_PARSING_DATA.IS_RD_BMS_Info4_FlagStatus_0x504 = false;
		}
	}
}

//BMS_Info5_Capacity_0x507
void Receive_Data_Parsing_ALIVE_BMS_Info5_Capacity_0x507_BAT_SPP121(void)
{
	if(BAT_SPP121_PARSING_DATA.ALIVE_BMS_Info5_Capacity_0x507 != BAT_SPP121_RCV_DATA.ALIVE_BMS_Info5_Capacity_0x507)
	{
		// 8byte 복사 (ISR 과 동시 접근 방지)
		uint32_t irq_state = __get_PRIMASK();
		__disable_irq();
		BAT_SPP121_PARSING_DATA.BMS_Info5_Capacity_0x507 = BAT_SPP121_RCV_DATA.BMS_Info5_Capacity_0x507;
		BAT_SPP121_PARSING_DATA.ALIVE_BMS_Info5_Capacity_0x507 = BAT_SPP121_RCV_DATA.ALIVE_BMS_Info5_Capacity_0x507;
		__set_PRIMASK(irq_state);

		BAT_SPP121_PARSING_DATA.IS_RD_BMS_Info5_Capacity_0x507 = true;
		BAT_SPP121_PARSING_DATA.TIMER_BMS_Info5_Capacity_0x507 = HAL_GetTick();
	}
	else
	{
		uint32_t diff_time = CAL_DIFF_TIMER_TICK(BAT_SPP121_PARSING_DATA.TIMER_BMS_Info5_Capacity_0x507, HAL_GetTick());

		if(diff_time > BAT_SPP121_MSG_TIMEOUT_MS)
		{
			fast_memory_set_zero((uint8_t *)BAT_SPP121_RCV_DATA.BMS_Info5_Capacity_0x507.b8, sizeof(BAT_SPP121_RCV_DATA.BMS_Info5_Capacity_0x507.CMD));
			fast_memory_set_zero(BAT_SPP121_PARSING_DATA.BMS_Info5_Capacity_0x507.b8, sizeof(BAT_SPP121_PARSING_DATA.BMS_Info5_Capacity_0x507.CMD));
			BAT_SPP121_RCV_DATA.IS_RD_BMS_Info5_Capacity_0x507 = false;
			BAT_SPP121_PARSING_DATA.IS_RD_BMS_Info5_Capacity_0x507 = false;
		}
	}
}

//BMS_Info6_CellVolt01_04_0x511
void Receive_Data_Parsing_ALIVE_BMS_Info6_CellVolt01_04_0x511_BAT_SPP121(void)
{
	if(BAT_SPP121_PARSING_DATA.ALIVE_BMS_Info6_CellVolt01_04_0x511 != BAT_SPP121_RCV_DATA.ALIVE_BMS_Info6_CellVolt01_04_0x511)
	{
		// 8byte 복사 (ISR 과 동시 접근 방지)
		uint32_t irq_state = __get_PRIMASK();
		__disable_irq();
		BAT_SPP121_PARSING_DATA.BMS_Info6_CellVolt01_04_0x511 = BAT_SPP121_RCV_DATA.BMS_Info6_CellVolt01_04_0x511;
		BAT_SPP121_PARSING_DATA.ALIVE_BMS_Info6_CellVolt01_04_0x511 = BAT_SPP121_RCV_DATA.ALIVE_BMS_Info6_CellVolt01_04_0x511;
		__set_PRIMASK(irq_state);

		BAT_SPP121_PARSING_DATA.IS_RD_BMS_Info6_CellVolt01_04_0x511 = true;
		BAT_SPP121_PARSING_DATA.TIMER_BMS_Info6_CellVolt01_04_0x511 = HAL_GetTick();
	}
	else
	{
		uint32_t diff_time = CAL_DIFF_TIMER_TICK(BAT_SPP121_PARSING_DATA.TIMER_BMS_Info6_CellVolt01_04_0x511, HAL_GetTick());

		if(diff_time > BAT_SPP121_MSG_TIMEOUT_MS)
		{
			fast_memory_set_zero((uint8_t *)BAT_SPP121_RCV_DATA.BMS_Info6_CellVolt01_04_0x511.b8, sizeof(BAT_SPP121_RCV_DATA.BMS_Info6_CellVolt01_04_0x511.CMD));
			fast_memory_set_zero(BAT_SPP121_PARSING_DATA.BMS_Info6_CellVolt01_04_0x511.b8, sizeof(BAT_SPP121_PARSING_DATA.BMS_Info6_CellVolt01_04_0x511.CMD));
			BAT_SPP121_RCV_DATA.IS_RD_BMS_Info6_CellVolt01_04_0x511 = false;
			BAT_SPP121_PARSING_DATA.IS_RD_BMS_Info6_CellVolt01_04_0x511 = false;
		}
	}
}

//BMS_Info7_CellVolt05_08_0x512
void Receive_Data_Parsing_ALIVE_BMS_Info7_CellVolt05_08_0x512_BAT_SPP121(void)
{
	if(BAT_SPP121_PARSING_DATA.ALIVE_BMS_Info7_CellVolt05_08_0x512 != BAT_SPP121_RCV_DATA.ALIVE_BMS_Info7_CellVolt05_08_0x512)
	{
		// 8byte 복사 (ISR 과 동시 접근 방지)
		uint32_t irq_state = __get_PRIMASK();
		__disable_irq();
		BAT_SPP121_PARSING_DATA.BMS_Info7_CellVolt05_08_0x512 = BAT_SPP121_RCV_DATA.BMS_Info7_CellVolt05_08_0x512;
		BAT_SPP121_PARSING_DATA.ALIVE_BMS_Info7_CellVolt05_08_0x512 = BAT_SPP121_RCV_DATA.ALIVE_BMS_Info7_CellVolt05_08_0x512;
		__set_PRIMASK(irq_state);

		BAT_SPP121_PARSING_DATA.IS_RD_BMS_Info7_CellVolt05_08_0x512 = true;
		BAT_SPP121_PARSING_DATA.TIMER_BMS_Info7_CellVolt05_08_0x512 = HAL_GetTick();
	}
	else
	{
		uint32_t diff_time = CAL_DIFF_TIMER_TICK(BAT_SPP121_PARSING_DATA.TIMER_BMS_Info7_CellVolt05_08_0x512, HAL_GetTick());

		if(diff_time > BAT_SPP121_MSG_TIMEOUT_MS)
		{
			fast_memory_set_zero((uint8_t *)BAT_SPP121_RCV_DATA.BMS_Info7_CellVolt05_08_0x512.b8, sizeof(BAT_SPP121_RCV_DATA.BMS_Info7_CellVolt05_08_0x512.CMD));
			fast_memory_set_zero(BAT_SPP121_PARSING_DATA.BMS_Info7_CellVolt05_08_0x512.b8, sizeof(BAT_SPP121_PARSING_DATA.BMS_Info7_CellVolt05_08_0x512.CMD));
			BAT_SPP121_RCV_DATA.IS_RD_BMS_Info7_CellVolt05_08_0x512 = false;
			BAT_SPP121_PARSING_DATA.IS_RD_BMS_Info7_CellVolt05_08_0x512 = false;
		}
	}
}

//BMS_Info8_CellVolt09_12_0x513
void Receive_Data_Parsing_ALIVE_BMS_Info8_CellVolt09_12_0x513_BAT_SPP121(void)
{
	if(BAT_SPP121_PARSING_DATA.ALIVE_BMS_Info8_CellVolt09_12_0x513 != BAT_SPP121_RCV_DATA.ALIVE_BMS_Info8_CellVolt09_12_0x513)
	{
		// 8byte 복사 (ISR 과 동시 접근 방지)
		uint32_t irq_state = __get_PRIMASK();
		__disable_irq();
		BAT_SPP121_PARSING_DATA.BMS_Info8_CellVolt09_12_0x513 = BAT_SPP121_RCV_DATA.BMS_Info8_CellVolt09_12_0x513;
		BAT_SPP121_PARSING_DATA.ALIVE_BMS_Info8_CellVolt09_12_0x513 = BAT_SPP121_RCV_DATA.ALIVE_BMS_Info8_CellVolt09_12_0x513;
		__set_PRIMASK(irq_state);

		BAT_SPP121_PARSING_DATA.IS_RD_BMS_Info8_CellVolt09_12_0x513 = true;
		BAT_SPP121_PARSING_DATA.TIMER_BMS_Info8_CellVolt09_12_0x513 = HAL_GetTick();
	}
	else
	{
		uint32_t diff_time = CAL_DIFF_TIMER_TICK(BAT_SPP121_PARSING_DATA.TIMER_BMS_Info8_CellVolt09_12_0x513, HAL_GetTick());

		if(diff_time > BAT_SPP121_MSG_TIMEOUT_MS)
		{
			fast_memory_set_zero((uint8_t *)BAT_SPP121_RCV_DATA.BMS_Info8_CellVolt09_12_0x513.b8, sizeof(BAT_SPP121_RCV_DATA.BMS_Info8_CellVolt09_12_0x513.CMD));
			fast_memory_set_zero(BAT_SPP121_PARSING_DATA.BMS_Info8_CellVolt09_12_0x513.b8, sizeof(BAT_SPP121_PARSING_DATA.BMS_Info8_CellVolt09_12_0x513.CMD));
			BAT_SPP121_RCV_DATA.IS_RD_BMS_Info8_CellVolt09_12_0x513 = false;
			BAT_SPP121_PARSING_DATA.IS_RD_BMS_Info8_CellVolt09_12_0x513 = false;
		}
	}
}

//BMS_Info9_CellVolt13_14_0x514
void Receive_Data_Parsing_ALIVE_BMS_Info9_CellVolt13_14_0x514_BAT_SPP121(void)
{
	if(BAT_SPP121_PARSING_DATA.ALIVE_BMS_Info9_CellVolt13_14_0x514 != BAT_SPP121_RCV_DATA.ALIVE_BMS_Info9_CellVolt13_14_0x514)
	{
		// 8byte 복사 (ISR 과 동시 접근 방지)
		uint32_t irq_state = __get_PRIMASK();
		__disable_irq();
		BAT_SPP121_PARSING_DATA.BMS_Info9_CellVolt13_14_0x514 = BAT_SPP121_RCV_DATA.BMS_Info9_CellVolt13_14_0x514;
		BAT_SPP121_PARSING_DATA.ALIVE_BMS_Info9_CellVolt13_14_0x514 = BAT_SPP121_RCV_DATA.ALIVE_BMS_Info9_CellVolt13_14_0x514;
		__set_PRIMASK(irq_state);

		BAT_SPP121_PARSING_DATA.IS_RD_BMS_Info9_CellVolt13_14_0x514 = true;
		BAT_SPP121_PARSING_DATA.TIMER_BMS_Info9_CellVolt13_14_0x514 = HAL_GetTick();
	}
	else
	{
		uint32_t diff_time = CAL_DIFF_TIMER_TICK(BAT_SPP121_PARSING_DATA.TIMER_BMS_Info9_CellVolt13_14_0x514, HAL_GetTick());

		if(diff_time > BAT_SPP121_MSG_TIMEOUT_MS)
		{
			fast_memory_set_zero((uint8_t *)BAT_SPP121_RCV_DATA.BMS_Info9_CellVolt13_14_0x514.b8, sizeof(BAT_SPP121_RCV_DATA.BMS_Info9_CellVolt13_14_0x514.CMD));
			fast_memory_set_zero(BAT_SPP121_PARSING_DATA.BMS_Info9_CellVolt13_14_0x514.b8, sizeof(BAT_SPP121_PARSING_DATA.BMS_Info9_CellVolt13_14_0x514.CMD));
			BAT_SPP121_RCV_DATA.IS_RD_BMS_Info9_CellVolt13_14_0x514 = false;
			BAT_SPP121_PARSING_DATA.IS_RD_BMS_Info9_CellVolt13_14_0x514 = false;
		}
	}
}

//BMS_Info10_Temp1_3_0x517
void Receive_Data_Parsing_ALIVE_BMS_Info10_Temp1_3_0x517_BAT_SPP121(void)
{
	if(BAT_SPP121_PARSING_DATA.ALIVE_BMS_Info10_Temp1_3_0x517 != BAT_SPP121_RCV_DATA.ALIVE_BMS_Info10_Temp1_3_0x517)
	{
		// 8byte 복사 (ISR 과 동시 접근 방지)
		uint32_t irq_state = __get_PRIMASK();
		__disable_irq();
		BAT_SPP121_PARSING_DATA.BMS_Info10_Temp1_3_0x517 = BAT_SPP121_RCV_DATA.BMS_Info10_Temp1_3_0x517;
		BAT_SPP121_PARSING_DATA.ALIVE_BMS_Info10_Temp1_3_0x517 = BAT_SPP121_RCV_DATA.ALIVE_BMS_Info10_Temp1_3_0x517;
		__set_PRIMASK(irq_state);

		BAT_SPP121_PARSING_DATA.IS_RD_BMS_Info10_Temp1_3_0x517 = true;
		BAT_SPP121_PARSING_DATA.TIMER_BMS_Info10_Temp1_3_0x517 = HAL_GetTick();
	}
	else
	{
		uint32_t diff_time = CAL_DIFF_TIMER_TICK(BAT_SPP121_PARSING_DATA.TIMER_BMS_Info10_Temp1_3_0x517, HAL_GetTick());

		if(diff_time > BAT_SPP121_MSG_TIMEOUT_MS)
		{
			fast_memory_set_zero((uint8_t *)BAT_SPP121_RCV_DATA.BMS_Info10_Temp1_3_0x517.b8, sizeof(BAT_SPP121_RCV_DATA.BMS_Info10_Temp1_3_0x517.CMD));
			fast_memory_set_zero(BAT_SPP121_PARSING_DATA.BMS_Info10_Temp1_3_0x517.b8, sizeof(BAT_SPP121_PARSING_DATA.BMS_Info10_Temp1_3_0x517.CMD));
			BAT_SPP121_RCV_DATA.IS_RD_BMS_Info10_Temp1_3_0x517 = false;
			BAT_SPP121_PARSING_DATA.IS_RD_BMS_Info10_Temp1_3_0x517 = false;
		}
	}
}

//BMS_Info11_Temp4_6_0x518
void Receive_Data_Parsing_ALIVE_BMS_Info11_Temp4_6_0x518_BAT_SPP121(void)
{
	if(BAT_SPP121_PARSING_DATA.ALIVE_BMS_Info11_Temp4_6_0x518 != BAT_SPP121_RCV_DATA.ALIVE_BMS_Info11_Temp4_6_0x518)
	{
		// 8byte 복사 (ISR 과 동시 접근 방지)
		uint32_t irq_state = __get_PRIMASK();
		__disable_irq();
		BAT_SPP121_PARSING_DATA.BMS_Info11_Temp4_6_0x518 = BAT_SPP121_RCV_DATA.BMS_Info11_Temp4_6_0x518;
		BAT_SPP121_PARSING_DATA.ALIVE_BMS_Info11_Temp4_6_0x518 = BAT_SPP121_RCV_DATA.ALIVE_BMS_Info11_Temp4_6_0x518;
		__set_PRIMASK(irq_state);

		BAT_SPP121_PARSING_DATA.IS_RD_BMS_Info11_Temp4_6_0x518 = true;
		BAT_SPP121_PARSING_DATA.TIMER_BMS_Info11_Temp4_6_0x518 = HAL_GetTick();
	}
	else
	{
		uint32_t diff_time = CAL_DIFF_TIMER_TICK(BAT_SPP121_PARSING_DATA.TIMER_BMS_Info11_Temp4_6_0x518, HAL_GetTick());

		if(diff_time > BAT_SPP121_MSG_TIMEOUT_MS)
		{
			fast_memory_set_zero((uint8_t *)BAT_SPP121_RCV_DATA.BMS_Info11_Temp4_6_0x518.b8, sizeof(BAT_SPP121_RCV_DATA.BMS_Info11_Temp4_6_0x518.CMD));
			fast_memory_set_zero(BAT_SPP121_PARSING_DATA.BMS_Info11_Temp4_6_0x518.b8, sizeof(BAT_SPP121_PARSING_DATA.BMS_Info11_Temp4_6_0x518.CMD));
			BAT_SPP121_RCV_DATA.IS_RD_BMS_Info11_Temp4_6_0x518 = false;
			BAT_SPP121_PARSING_DATA.IS_RD_BMS_Info11_Temp4_6_0x518 = false;
		}
	}
}

//BMS_Info12_Temp7_8_0x519
void Receive_Data_Parsing_ALIVE_BMS_Info12_Temp7_8_0x519_BAT_SPP121(void)
{
	if(BAT_SPP121_PARSING_DATA.ALIVE_BMS_Info12_Temp7_8_0x519 != BAT_SPP121_RCV_DATA.ALIVE_BMS_Info12_Temp7_8_0x519)
	{
		// 8byte 복사 (ISR 과 동시 접근 방지)
		uint32_t irq_state = __get_PRIMASK();
		__disable_irq();
		BAT_SPP121_PARSING_DATA.BMS_Info12_Temp7_8_0x519 = BAT_SPP121_RCV_DATA.BMS_Info12_Temp7_8_0x519;
		BAT_SPP121_PARSING_DATA.ALIVE_BMS_Info12_Temp7_8_0x519 = BAT_SPP121_RCV_DATA.ALIVE_BMS_Info12_Temp7_8_0x519;
		__set_PRIMASK(irq_state);

		BAT_SPP121_PARSING_DATA.IS_RD_BMS_Info12_Temp7_8_0x519 = true;
		BAT_SPP121_PARSING_DATA.TIMER_BMS_Info12_Temp7_8_0x519 = HAL_GetTick();
	}
	else
	{
		uint32_t diff_time = CAL_DIFF_TIMER_TICK(BAT_SPP121_PARSING_DATA.TIMER_BMS_Info12_Temp7_8_0x519, HAL_GetTick());

		if(diff_time > BAT_SPP121_MSG_TIMEOUT_MS)
		{
			fast_memory_set_zero((uint8_t *)BAT_SPP121_RCV_DATA.BMS_Info12_Temp7_8_0x519.b8, sizeof(BAT_SPP121_RCV_DATA.BMS_Info12_Temp7_8_0x519.CMD));
			fast_memory_set_zero(BAT_SPP121_PARSING_DATA.BMS_Info12_Temp7_8_0x519.b8, sizeof(BAT_SPP121_PARSING_DATA.BMS_Info12_Temp7_8_0x519.CMD));
			BAT_SPP121_RCV_DATA.IS_RD_BMS_Info12_Temp7_8_0x519 = false;
			BAT_SPP121_PARSING_DATA.IS_RD_BMS_Info12_Temp7_8_0x519 = false;
		}
	}
}


uint8_t Receive_Data_Parsing_BAT_SPP121(void)
{
	//BMS_Info1_PackStatus_0x501
	if(BAT_SPP121_RCV_DATA.IS_RD_BMS_Info1_PackStatus_0x501 == true)
	{
		Receive_Data_Parsing_ALIVE_BMS_Info1_PackStatus_0x501_BAT_SPP121();
	}
	//BMS_Info2_PowerControl_0x502
	if(BAT_SPP121_RCV_DATA.IS_RD_BMS_Info2_PowerControl_0x502 == true)
	{
		Receive_Data_Parsing_ALIVE_BMS_Info2_PowerControl_0x502_BAT_SPP121();
	}
	//BMS_Info3_CellTempMinMax_0x503
	if(BAT_SPP121_RCV_DATA.IS_RD_BMS_Info3_CellTempMinMax_0x503 == true)
	{
		Receive_Data_Parsing_ALIVE_BMS_Info3_CellTempMinMax_0x503_BAT_SPP121();
	}
	//BMS_Info4_FlagStatus_0x504
	if(BAT_SPP121_RCV_DATA.IS_RD_BMS_Info4_FlagStatus_0x504 == true)
	{
		Receive_Data_Parsing_ALIVE_BMS_Info4_FlagStatus_0x504_BAT_SPP121();
	}
	//BMS_Info5_Capacity_0x507
	if(BAT_SPP121_RCV_DATA.IS_RD_BMS_Info5_Capacity_0x507 == true)
	{
		Receive_Data_Parsing_ALIVE_BMS_Info5_Capacity_0x507_BAT_SPP121();
	}
	//BMS_Info6_CellVolt01_04_0x511
	if(BAT_SPP121_RCV_DATA.IS_RD_BMS_Info6_CellVolt01_04_0x511 == true)
	{
		Receive_Data_Parsing_ALIVE_BMS_Info6_CellVolt01_04_0x511_BAT_SPP121();
	}
	//BMS_Info7_CellVolt05_08_0x512
	if(BAT_SPP121_RCV_DATA.IS_RD_BMS_Info7_CellVolt05_08_0x512 == true)
	{
		Receive_Data_Parsing_ALIVE_BMS_Info7_CellVolt05_08_0x512_BAT_SPP121();
	}
	//BMS_Info8_CellVolt09_12_0x513
	if(BAT_SPP121_RCV_DATA.IS_RD_BMS_Info8_CellVolt09_12_0x513 == true)
	{
		Receive_Data_Parsing_ALIVE_BMS_Info8_CellVolt09_12_0x513_BAT_SPP121();
	}
	//BMS_Info9_CellVolt13_14_0x514
	if(BAT_SPP121_RCV_DATA.IS_RD_BMS_Info9_CellVolt13_14_0x514 == true)
	{
		Receive_Data_Parsing_ALIVE_BMS_Info9_CellVolt13_14_0x514_BAT_SPP121();
	}
	//BMS_Info10_Temp1_3_0x517
	if(BAT_SPP121_RCV_DATA.IS_RD_BMS_Info10_Temp1_3_0x517 == true)
	{
		Receive_Data_Parsing_ALIVE_BMS_Info10_Temp1_3_0x517_BAT_SPP121();
	}
	//BMS_Info11_Temp4_6_0x518
	if(BAT_SPP121_RCV_DATA.IS_RD_BMS_Info11_Temp4_6_0x518 == true)
	{
		Receive_Data_Parsing_ALIVE_BMS_Info11_Temp4_6_0x518_BAT_SPP121();
	}
	//BMS_Info12_Temp7_8_0x519
	if(BAT_SPP121_RCV_DATA.IS_RD_BMS_Info12_Temp7_8_0x519 == true)
	{
		Receive_Data_Parsing_ALIVE_BMS_Info12_Temp7_8_0x519_BAT_SPP121();
	}

	//Type: CAN
	if(BAT_SPP121_PARSING_DATA.live_count != BAT_SPP121_RCV_DATA.live_count)
	{
		BAT_SPP121_PARSING_DATA.live_count = BAT_SPP121_RCV_DATA.live_count;
		return true;
	}
	return false;
}


uint8_t Data_Parsing_BAT_SPP121(void)
{
	uint8_t rcv_state = true;
	switch(_STEP_BAT_SPP121)
	{
		case STEP0:
			{
				// Data Parsing Timing
				// Fail if response is more than BAT_SPP121_PARSING_TIMEOUT_MS
				Set_Wait_Time_Parsing_BAT_SPP121(BAT_SPP121_PARSING_TIMEOUT_MS);
				_STEP_BAT_SPP121++;
			}
			break;
		case STEP1:
			{
				//Parsing check//
				if(Receive_Data_Parsing_BAT_SPP121())
				{
					_STEP_BAT_SPP121 = STEP0;
					break;
				}

				//Tiemer Waite//
				if(TIMER_END != Check_Wait_Time_Parsing_BAT_SPP121())	{	break;	}

				//Data Parsing Error// -> IS_READY = false, 수신 데이터 초기화
				Initialize_BAT_SPP121();

				rcv_state = false;
				_STEP_BAT_SPP121 = STEP0;
			}
			break;
	}
	Proc_Parsing_Data_BAT_SPP121(rcv_state);

	return rcv_state;
}
