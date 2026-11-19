#include "tz_io_output.h"

un_st_bitfield g_io_output_pin[_IO_OUTPUT_INDEX_USED_PIN_in_BYTE];

volatile unsigned char g_io_output_chattering_count[_IO_OUTPUT_INDEX_MAX_COUNT];
//volatile unsigned char g_io_output_pressed_info[_IO_OUTPUT_INDEX_MAX_COUNT];

//////////////
// USER_SET //
//////////////

st_io_output_port g_io_output[] =
{
		{	GPIO_PORT_IO_OUT_0,		PIN_IO_OUT_0,		PIN_DEFAULT_IO_OUT_0,		PIN_STATE_IO_OUT_0,  	PIN_STATE_IO_OUT_0,		{IO_OUTPUT_FLICKER_MODE_STEP_1, 0, 0, 0, 500000, 500000}		},
		{	GPIO_PORT_IO_OUT_1,		PIN_IO_OUT_1,		PIN_DEFAULT_IO_OUT_1,		PIN_STATE_IO_OUT_1,  	PIN_STATE_IO_OUT_1,		{IO_OUTPUT_FLICKER_MODE_STEP_1, 0, 0, 0, 500000, 500000}		},
		{	GPIO_PORT_IO_OUT_2,		PIN_IO_OUT_2,		PIN_DEFAULT_IO_OUT_2,		PIN_STATE_IO_OUT_2,  	PIN_STATE_IO_OUT_2,		{IO_OUTPUT_FLICKER_MODE_STEP_1, 0, 0, 0, 500000, 500000}		},
		{	GPIO_PORT_IO_OUT_3,		PIN_IO_OUT_3,		PIN_DEFAULT_IO_OUT_3,		PIN_STATE_IO_OUT_3,  	PIN_STATE_IO_OUT_3,		{IO_OUTPUT_FLICKER_MODE_STEP_1, 0, 0, 0, 500000, 500000}		},
		{	GPIO_PORT_IO_OUT_4,		PIN_IO_OUT_4,		PIN_DEFAULT_IO_OUT_4,		PIN_STATE_IO_OUT_4,  	PIN_STATE_IO_OUT_4,		{IO_OUTPUT_FLICKER_MODE_STEP_1, 0, 0, 0, 500000, 500000}		},
		{	GPIO_PORT_IO_OUT_5,		PIN_IO_OUT_5,		PIN_DEFAULT_IO_OUT_5,		PIN_STATE_IO_OUT_5,  	PIN_STATE_IO_OUT_5,		{IO_OUTPUT_FLICKER_MODE_STEP_1, 0, 0, 0, 500000, 500000}		},
		{	GPIO_PORT_IO_OUT_6,		PIN_IO_OUT_6,		PIN_DEFAULT_IO_OUT_6,		PIN_STATE_IO_OUT_6,  	PIN_STATE_IO_OUT_6,		{IO_OUTPUT_FLICKER_MODE_STEP_1, 0, 0, 0, 500000, 500000}		},
		{	GPIO_PORT_IO_OUT_7,		PIN_IO_OUT_7,		PIN_DEFAULT_IO_OUT_7,		PIN_STATE_IO_OUT_7,  	PIN_STATE_IO_OUT_7,		{IO_OUTPUT_FLICKER_MODE_STEP_1, 0, 0, 0, 500000, 500000}		},
		{	GPIO_PORT_IO_OUT_8,		PIN_IO_OUT_8,		PIN_DEFAULT_IO_OUT_8,		PIN_STATE_IO_OUT_8,  	PIN_STATE_IO_OUT_8,		{IO_OUTPUT_FLICKER_MODE_STEP_1, 0, 0, 0, 500000, 500000}		},
		{	GPIO_PORT_IO_OUT_9,		PIN_IO_OUT_9,		PIN_DEFAULT_IO_OUT_9,		PIN_STATE_IO_OUT_9,  	PIN_STATE_IO_OUT_9,		{IO_OUTPUT_FLICKER_MODE_STEP_1, 0, 0, 0, 500000, 500000}		},
		{	GPIO_PORT_IO_OUT_10,	PIN_IO_OUT_10,		PIN_DEFAULT_IO_OUT_10,		PIN_STATE_IO_OUT_10,	PIN_STATE_IO_OUT_10,	{IO_OUTPUT_FLICKER_MODE_STEP_1, 0, 0, 0, 500000, 500000}		},
		{	GPIO_PORT_IO_OUT_11,	PIN_IO_OUT_11,		PIN_DEFAULT_IO_OUT_11,		PIN_STATE_IO_OUT_11,	PIN_STATE_IO_OUT_11,	{IO_OUTPUT_FLICKER_MODE_STEP_1, 0, 0, 0, 500000, 500000}		},
		{	GPIO_PORT_IO_OUT_12,	PIN_IO_OUT_12,		PIN_DEFAULT_IO_OUT_12,		PIN_STATE_IO_OUT_12,	PIN_STATE_IO_OUT_12,	{IO_OUTPUT_FLICKER_MODE_STEP_1, 0, 0, 0, 500000, 500000}		},
		{	GPIO_PORT_IO_OUT_13,	PIN_IO_OUT_13,		PIN_DEFAULT_IO_OUT_13,		PIN_STATE_IO_OUT_13,	PIN_STATE_IO_OUT_13,	{IO_OUTPUT_FLICKER_MODE_STEP_1, 0, 0, 0, 500000, 500000}		},
		{	GPIO_PORT_IO_OUT_14,	PIN_IO_OUT_14,		PIN_DEFAULT_IO_OUT_14,		PIN_STATE_IO_OUT_14,	PIN_STATE_IO_OUT_14,	{IO_OUTPUT_FLICKER_MODE_STEP_1, 0, 0, 0, 500000, 500000}		},
		{	GPIO_PORT_IO_OUT_15,	PIN_IO_OUT_15,		PIN_DEFAULT_IO_OUT_15,		PIN_STATE_IO_OUT_15,	PIN_STATE_IO_OUT_15,	{IO_OUTPUT_FLICKER_MODE_STEP_1, 0, 0, 0, 500000, 500000}		},
		{	GPIO_PORT_IO_OUT_16,	PIN_IO_OUT_16,		PIN_DEFAULT_IO_OUT_16,		PIN_STATE_IO_OUT_16,	PIN_STATE_IO_OUT_16,	{IO_OUTPUT_FLICKER_MODE_STEP_1, 0, 0, 0, 500000, 500000}		},
		{	GPIO_PORT_IO_OUT_17,	PIN_IO_OUT_17,		PIN_DEFAULT_IO_OUT_17,		PIN_STATE_IO_OUT_17,	PIN_STATE_IO_OUT_17,	{IO_OUTPUT_FLICKER_MODE_STEP_1, 0, 0, 0, 500000, 500000}		},
		{	GPIO_PORT_IO_OUT_18,	PIN_IO_OUT_18,		PIN_DEFAULT_IO_OUT_18,		PIN_STATE_IO_OUT_18,	PIN_STATE_IO_OUT_18,	{IO_OUTPUT_FLICKER_MODE_STEP_1, 0, 0, 0, 500000, 500000}		},
		{	GPIO_PORT_IO_OUT_19,	PIN_IO_OUT_19,		PIN_DEFAULT_IO_OUT_19,		PIN_STATE_IO_OUT_19,	PIN_STATE_IO_OUT_19,	{IO_OUTPUT_FLICKER_MODE_STEP_1, 0, 0, 0, 500000, 500000}		},
		{	GPIO_PORT_IO_OUT_20,	PIN_IO_OUT_20,		PIN_DEFAULT_IO_OUT_20,		PIN_STATE_IO_OUT_20,	PIN_STATE_IO_OUT_20,	{IO_OUTPUT_FLICKER_MODE_STEP_1, 0, 0, 0, 500000, 500000}		},
		{	GPIO_PORT_IO_OUT_21,	PIN_IO_OUT_21,		PIN_DEFAULT_IO_OUT_21,		PIN_STATE_IO_OUT_21,	PIN_STATE_IO_OUT_21,	{IO_OUTPUT_FLICKER_MODE_STEP_1, 0, 0, 0, 500000, 500000}		},
		{	GPIO_PORT_IO_OUT_22,	PIN_IO_OUT_22,		PIN_DEFAULT_IO_OUT_22,		PIN_STATE_IO_OUT_22,	PIN_STATE_IO_OUT_22,	{IO_OUTPUT_FLICKER_MODE_STEP_1, 0, 0, 0, 500000, 500000}		},
		{	GPIO_PORT_IO_OUT_23,	PIN_IO_OUT_23,		PIN_DEFAULT_IO_OUT_23,		PIN_STATE_IO_OUT_23,	PIN_STATE_IO_OUT_23,	{IO_OUTPUT_FLICKER_MODE_STEP_1, 0, 0, 0, 500000, 500000}		},
		{	GPIO_PORT_IO_OUT_24,	PIN_IO_OUT_24,		PIN_DEFAULT_IO_OUT_24,		PIN_STATE_IO_OUT_24,	PIN_STATE_IO_OUT_24,	{IO_OUTPUT_FLICKER_MODE_STEP_1, 0, 0, 0, 500000, 500000}		},
		{	GPIO_PORT_IO_OUT_25,	PIN_IO_OUT_25,		PIN_DEFAULT_IO_OUT_25,		PIN_STATE_IO_OUT_25,	PIN_STATE_IO_OUT_25,	{IO_OUTPUT_FLICKER_MODE_STEP_1, 0, 0, 0, 500000, 500000}		},
		{	GPIO_PORT_IO_OUT_26,	PIN_IO_OUT_26,		PIN_DEFAULT_IO_OUT_26,		PIN_STATE_IO_OUT_26,	PIN_STATE_IO_OUT_26,	{IO_OUTPUT_FLICKER_MODE_STEP_1, 0, 0, 0, 500000, 500000}		},
		{	GPIO_PORT_IO_OUT_27,	PIN_IO_OUT_27,		PIN_DEFAULT_IO_OUT_27,		PIN_STATE_IO_OUT_27,	PIN_STATE_IO_OUT_27,	{IO_OUTPUT_FLICKER_MODE_STEP_1, 0, 0, 0, 500000, 500000}		},
		{	GPIO_PORT_IO_OUT_28,	PIN_IO_OUT_28,		PIN_DEFAULT_IO_OUT_28,		PIN_STATE_IO_OUT_28,	PIN_STATE_IO_OUT_28,	{IO_OUTPUT_FLICKER_MODE_STEP_1, 0, 0, 0, 500000, 500000}		},
		{	GPIO_PORT_IO_OUT_29,	PIN_IO_OUT_29,		PIN_DEFAULT_IO_OUT_29,		PIN_STATE_IO_OUT_29,	PIN_STATE_IO_OUT_29,	{IO_OUTPUT_FLICKER_MODE_STEP_1, 0, 0, 0, 500000, 500000}		},
		{	GPIO_PORT_IO_OUT_30,	PIN_IO_OUT_30,		PIN_DEFAULT_IO_OUT_30,		PIN_STATE_IO_OUT_30,	PIN_STATE_IO_OUT_30,	{IO_OUTPUT_FLICKER_MODE_STEP_1, 0, 0, 0, 500000, 500000}		},
		{	GPIO_PORT_IO_OUT_31,	PIN_IO_OUT_31,		PIN_DEFAULT_IO_OUT_31,		PIN_STATE_IO_OUT_31,	PIN_STATE_IO_OUT_31,	{IO_OUTPUT_FLICKER_MODE_STEP_1, 0, 0, 0, 500000, 500000}		},
		{	GPIO_PORT_IO_OUT_32,	PIN_IO_OUT_32,		PIN_DEFAULT_IO_OUT_32,		PIN_STATE_IO_OUT_32,	PIN_STATE_IO_OUT_32,	{IO_OUTPUT_FLICKER_MODE_STEP_1, 0, 0, 0, 500000, 500000}		},
		{	GPIO_PORT_IO_OUT_33,	PIN_IO_OUT_33,		PIN_DEFAULT_IO_OUT_33,		PIN_STATE_IO_OUT_33,	PIN_STATE_IO_OUT_33,	{IO_OUTPUT_FLICKER_MODE_STEP_1, 0, 0, 0, 500000, 500000}		},
		{	GPIO_PORT_IO_OUT_34,	PIN_IO_OUT_34,		PIN_DEFAULT_IO_OUT_34,		PIN_STATE_IO_OUT_34,	PIN_STATE_IO_OUT_34,	{IO_OUTPUT_FLICKER_MODE_STEP_1, 0, 0, 0, 500000, 500000}		},
		{	GPIO_PORT_IO_OUT_35,	PIN_IO_OUT_35,		PIN_DEFAULT_IO_OUT_35,		PIN_STATE_IO_OUT_35,	PIN_STATE_IO_OUT_35,	{IO_OUTPUT_FLICKER_MODE_STEP_1, 0, 0, 0, 500000, 500000}		},
		{	GPIO_PORT_IO_OUT_36,	PIN_IO_OUT_36,		PIN_DEFAULT_IO_OUT_36,		PIN_STATE_IO_OUT_36,	PIN_STATE_IO_OUT_36,	{IO_OUTPUT_FLICKER_MODE_STEP_1, 0, 0, 0, 500000, 500000}		},
		{	GPIO_PORT_IO_OUT_37,	PIN_IO_OUT_37,		PIN_DEFAULT_IO_OUT_37,		PIN_STATE_IO_OUT_37,	PIN_STATE_IO_OUT_37,	{IO_OUTPUT_FLICKER_MODE_STEP_1, 0, 0, 0, 500000, 500000}		},
		{	GPIO_PORT_IO_OUT_38,	PIN_IO_OUT_38,		PIN_DEFAULT_IO_OUT_38,		PIN_STATE_IO_OUT_38,	PIN_STATE_IO_OUT_38,	{IO_OUTPUT_FLICKER_MODE_STEP_1, 0, 0, 0, 500000, 500000}		},
		{	GPIO_PORT_IO_OUT_39,	PIN_IO_OUT_39,		PIN_DEFAULT_IO_OUT_39,		PIN_STATE_IO_OUT_39,	PIN_STATE_IO_OUT_39,	{IO_OUTPUT_FLICKER_MODE_STEP_1, 0, 0, 0, 500000, 500000}		},
		{	GPIO_PORT_IO_OUT_40,	PIN_IO_OUT_40,		PIN_DEFAULT_IO_OUT_40,		PIN_STATE_IO_OUT_40,	PIN_STATE_IO_OUT_40,	{IO_OUTPUT_FLICKER_MODE_STEP_1, 0, 0, 0, 500000, 500000}		}
};



void isr_io_output_initialize(void)
{
	uint8_t index=0;

	for(index=0; index<_IO_OUTPUT_INDEX_MAX_COUNT; index++)
	{
		HAL_GPIO_WritePin(g_io_output[index].GPIO, g_io_output[index].Pin, g_io_output[index].pin_default);

		g_io_output[index].pin_state =
				(g_io_output[index].pin_default == GPIO_PIN_RESET? IO_OUTPUT_LOW : IO_OUTPUT_HIGH);

		g_io_output[index].mode = g_io_output[index].pin_state;
		g_io_output[index].flicker.step = IO_OUTPUT_FLICKER_MODE_STEP_1;
		g_io_output[index].flicker.max_count = 0;
		g_io_output[index].flicker.set_count = 0;
	}
}



void isr_io_output_key(void)
{
unsigned char index;
GPIO_PinState b_button = GPIO_PIN_RESET;

	for (index = 0; index < _IO_OUTPUT_INDEX_MAX_COUNT; index++)
	{
		b_button = HAL_GPIO_ReadPin(g_io_output[index].GPIO, g_io_output[index].Pin);

		if (b_button == GPIO_PIN_SET ) //button_delay
		{

			if (g_io_output_chattering_count[index] > (IO_OUTPUT_MAX_CHATTERING))
			{
				g_io_output[index].pin_state = GPIO_PIN_SET;
				g_io_output_chattering_count[index] = 0;
			}
			else
			{
				g_io_output_chattering_count[index]++;
			}
		}
		else
		{
			g_io_output_chattering_count[index] = 0;
			g_io_output[index].pin_state = GPIO_PIN_RESET;
		}
	}

	return;
}


void IO_output_bulk_read(uint8_t *signal)
{
	uint8_t byte_num = _IO_OUTPUT_INDEX_MAX_COUNT / 8;
	uint8_t bit_num = _IO_OUTPUT_INDEX_MAX_COUNT % 8;
	uint8_t byte_count = 0, bit_count = 0;

	uint8_t index = 0;

	for (byte_count = 0; byte_count < byte_num; byte_count++)
	{
		for (index = 0; index < 8; index++)
		{
			if((g_io_output[bit_count].mode == IO_OUTPUT_FLICKER) || (g_io_output[bit_count].mode == IO_OUTPUT_FLICKER2) )
			{
				//
			}
			else
			{
				signal[byte_count] |= (g_io_output[bit_count].pin_state << (index));
			}
			//signal[byte_count] |= (g_io_output[bit_count].pin_state << (index));
			bit_count++;
		}
	}
	for (index = 0; index < bit_num; index++)
	{
		signal[byte_count] |= (g_io_output[bit_count].pin_state << (index));
		bit_count++;
	}
}
uint8_t IO_output_unit_read(uint8_t pin)
{
	return g_io_output[pin].pin_state;
}



void IO_output_write(uint8_t pin, uint8_t gpio_set)
{
	if(pin >= _IO_OUTPUT_INDEX_MAX_COUNT)	{return;}
	if(!((gpio_set== IO_OUTPUT_LOW) || (gpio_set== IO_OUTPUT_HIGH) || (gpio_set== IO_OUTPUT_FLICKER) || (gpio_set== IO_OUTPUT_FLICKER2)))	{return;}

	uint32_t gettick_us = JJ_GetTick_us();
	g_io_output[pin].mode = gpio_set;
	if((gpio_set == IO_OUTPUT_FLICKER) || (gpio_set == IO_OUTPUT_FLICKER2) )
	{
		g_io_output[pin].flicker.step = IO_OUTPUT_FLICKER_MODE_STEP_1;
		g_io_output[pin].flicker.str_tick_us = gettick_us;
		g_io_output[pin].flicker.max_count = 0xFFFFFFFF;
		g_io_output[pin].flicker.set_count = 0;
		g_io_output[pin].flicker.step1_del_us = 500000;
		g_io_output[pin].flicker.step2_del_us = 500000;
	}
}
void IO_output_flicker_write(uint8_t pin, uint8_t gpio_set, uint32_t maxcount, uint32_t delay1, uint32_t delay2)
{
	if(pin >= _IO_OUTPUT_INDEX_MAX_COUNT)	{return;}
	if(!((gpio_set== IO_OUTPUT_LOW) || (gpio_set== IO_OUTPUT_HIGH) || (gpio_set== IO_OUTPUT_FLICKER) || (gpio_set== IO_OUTPUT_FLICKER2)))	{return;}

	uint32_t gettick_us = JJ_GetTick_us();
	g_io_output[pin].mode = gpio_set;
	if((gpio_set == IO_OUTPUT_FLICKER) || (gpio_set == IO_OUTPUT_FLICKER2) )
	{
		g_io_output[pin].flicker.step = IO_OUTPUT_FLICKER_MODE_STEP_1;
		g_io_output[pin].flicker.str_tick_us = gettick_us;
		g_io_output[pin].flicker.max_count = maxcount;
		g_io_output[pin].flicker.set_count = 0;
		g_io_output[pin].flicker.step1_del_us = delay1;
		g_io_output[pin].flicker.step2_del_us = delay2;
	}
}

void IO_output_bulk_write(uint8_t *selet_pin, uint8_t gpio_set)
{
	if(!((gpio_set== IO_OUTPUT_LOW) || (gpio_set== IO_OUTPUT_HIGH) || (gpio_set== IO_OUTPUT_FLICKER) || (gpio_set== IO_OUTPUT_FLICKER2)))	{return;}

	uint8_t byte_num = _IO_OUTPUT_INDEX_MAX_COUNT / 8;
	uint8_t bit_num = _IO_OUTPUT_INDEX_MAX_COUNT % 8;
	uint8_t byte_count = 0, bit_count = 0;
	uint32_t gettick_us = JJ_GetTick_us();

	fast_memory_copy(selet_pin, &(g_io_output_pin[0].data), _IO_OUTPUT_INDEX_USED_PIN_in_BYTE);

	for (byte_count = 0; byte_count < byte_num; byte_count++)
	{
		if(g_io_output_pin[byte_count].p.p0 == 1)
		{
			g_io_output[bit_count].mode = gpio_set;
			if((gpio_set == IO_OUTPUT_FLICKER) || (gpio_set == IO_OUTPUT_FLICKER2) )
			{
				g_io_output[bit_count].flicker.step = IO_OUTPUT_FLICKER_MODE_STEP_1;
				g_io_output[bit_count].flicker.str_tick_us = gettick_us;
				g_io_output[bit_count].flicker.max_count = 0xFFFFFFFF;
				g_io_output[bit_count].flicker.set_count = 0;
				g_io_output[bit_count].flicker.step1_del_us = 500000;
				g_io_output[bit_count].flicker.step2_del_us = 500000;
			}
		}
		bit_count++;
		if(g_io_output_pin[byte_count].p.p1 == 1)
		{
			g_io_output[bit_count].mode = gpio_set;
			if((gpio_set == IO_OUTPUT_FLICKER) || (gpio_set == IO_OUTPUT_FLICKER2) )
			{
				g_io_output[bit_count].flicker.step = IO_OUTPUT_FLICKER_MODE_STEP_1;
				g_io_output[bit_count].flicker.str_tick_us = gettick_us;
				g_io_output[bit_count].flicker.max_count = 0xFFFFFFFF;
				g_io_output[bit_count].flicker.set_count = 0;
				g_io_output[bit_count].flicker.step1_del_us = 500000;
				g_io_output[bit_count].flicker.step2_del_us = 500000;
			}
		}
		bit_count++;
		if(g_io_output_pin[byte_count].p.p2 == 1)
		{
			g_io_output[bit_count].mode = gpio_set;
			if((gpio_set == IO_OUTPUT_FLICKER) || (gpio_set == IO_OUTPUT_FLICKER2) )
			{
				g_io_output[bit_count].flicker.step = IO_OUTPUT_FLICKER_MODE_STEP_1;
				g_io_output[bit_count].flicker.str_tick_us = gettick_us;
				g_io_output[bit_count].flicker.max_count = 0xFFFFFFFF;
				g_io_output[bit_count].flicker.set_count = 0;
				g_io_output[bit_count].flicker.step1_del_us = 500000;
				g_io_output[bit_count].flicker.step2_del_us = 500000;
			}
		}
		bit_count++;
		if(g_io_output_pin[byte_count].p.p3 == 1)
		{
			g_io_output[bit_count].mode = gpio_set;
			if((gpio_set == IO_OUTPUT_FLICKER) || (gpio_set == IO_OUTPUT_FLICKER2) )
			{
				g_io_output[bit_count].flicker.step = IO_OUTPUT_FLICKER_MODE_STEP_1;
				g_io_output[bit_count].flicker.str_tick_us = gettick_us;
				g_io_output[bit_count].flicker.max_count = 0xFFFFFFFF;
				g_io_output[bit_count].flicker.set_count = 0;
				g_io_output[bit_count].flicker.step1_del_us = 500000;
				g_io_output[bit_count].flicker.step2_del_us = 500000;
			}
		}
		bit_count++;
		if(g_io_output_pin[byte_count].p.p4 == 1)
		{
			g_io_output[bit_count].mode = gpio_set;
			if((gpio_set == IO_OUTPUT_FLICKER) || (gpio_set == IO_OUTPUT_FLICKER2) )
			{
				g_io_output[bit_count].flicker.step = IO_OUTPUT_FLICKER_MODE_STEP_1;
				g_io_output[bit_count].flicker.str_tick_us = gettick_us;
				g_io_output[bit_count].flicker.max_count = 0xFFFFFFFF;
				g_io_output[bit_count].flicker.set_count = 0;
				g_io_output[bit_count].flicker.step1_del_us = 500000;
				g_io_output[bit_count].flicker.step2_del_us = 500000;
			}
		}
		bit_count++;
		if(g_io_output_pin[byte_count].p.p5 == 1)
		{
			g_io_output[bit_count].mode = gpio_set;
			if((gpio_set == IO_OUTPUT_FLICKER) || (gpio_set == IO_OUTPUT_FLICKER2) )
			{
				g_io_output[bit_count].flicker.step = IO_OUTPUT_FLICKER_MODE_STEP_1;
				g_io_output[bit_count].flicker.str_tick_us = gettick_us;
				g_io_output[bit_count].flicker.max_count = 0xFFFFFFFF;
				g_io_output[bit_count].flicker.set_count = 0;
				g_io_output[bit_count].flicker.step1_del_us = 500000;
				g_io_output[bit_count].flicker.step2_del_us = 500000;
			}
		}
		bit_count++;
		if(g_io_output_pin[byte_count].p.p6 == 1)
		{
			g_io_output[bit_count].mode = gpio_set;
			if((gpio_set == IO_OUTPUT_FLICKER) || (gpio_set == IO_OUTPUT_FLICKER2) )
			{
				g_io_output[bit_count].flicker.step = IO_OUTPUT_FLICKER_MODE_STEP_1;
				g_io_output[bit_count].flicker.str_tick_us = gettick_us;
				g_io_output[bit_count].flicker.max_count = 0xFFFFFFFF;
				g_io_output[bit_count].flicker.set_count = 0;
				g_io_output[bit_count].flicker.step1_del_us = 500000;
				g_io_output[bit_count].flicker.step2_del_us = 500000;
			}
		}
		bit_count++;
		if(g_io_output_pin[byte_count].p.p7 == 1)
		{
			g_io_output[bit_count].mode = gpio_set;
			if((gpio_set == IO_OUTPUT_FLICKER) || (gpio_set == IO_OUTPUT_FLICKER2) )
			{
				g_io_output[bit_count].flicker.step = IO_OUTPUT_FLICKER_MODE_STEP_1;
				g_io_output[bit_count].flicker.str_tick_us = gettick_us;
				g_io_output[bit_count].flicker.max_count = 0xFFFFFFFF;
				g_io_output[bit_count].flicker.set_count = 0;
				g_io_output[bit_count].flicker.step1_del_us = 500000;
				g_io_output[bit_count].flicker.step2_del_us = 500000;
			}
		}
		bit_count++;
	}
	if(bit_num > 0)
	{
		if(g_io_output_pin[byte_count].p.p0 == 1)
		{
			g_io_output[bit_count].mode = gpio_set;
			if((gpio_set == IO_OUTPUT_FLICKER) || (gpio_set == IO_OUTPUT_FLICKER2) )
			{
				g_io_output[bit_count].flicker.step = IO_OUTPUT_FLICKER_MODE_STEP_1;
				g_io_output[bit_count].flicker.str_tick_us = gettick_us;
				g_io_output[bit_count].flicker.max_count = 0xFFFFFFFF;
				g_io_output[bit_count].flicker.set_count = 0;
				g_io_output[bit_count].flicker.step1_del_us = 500000;
				g_io_output[bit_count].flicker.step2_del_us = 500000;
			}
		}
	}
	bit_count++;
	if(bit_num > 1)
	{
		if(g_io_output_pin[byte_count].p.p1 == 1)
		{
			g_io_output[bit_count].mode = gpio_set;
			if((gpio_set == IO_OUTPUT_FLICKER) || (gpio_set == IO_OUTPUT_FLICKER2) )
			{
				g_io_output[bit_count].flicker.step = IO_OUTPUT_FLICKER_MODE_STEP_1;
				g_io_output[bit_count].flicker.str_tick_us = gettick_us;
				g_io_output[bit_count].flicker.max_count = 0xFFFFFFFF;
				g_io_output[bit_count].flicker.set_count = 0;
				g_io_output[bit_count].flicker.step1_del_us = 500000;
				g_io_output[bit_count].flicker.step2_del_us = 500000;
			}
		}
	}
	bit_count++;
	if(bit_num > 2)
	{
		if(g_io_output_pin[byte_count].p.p2 == 1)
		{
			g_io_output[bit_count].mode = gpio_set;
			if((gpio_set == IO_OUTPUT_FLICKER) || (gpio_set == IO_OUTPUT_FLICKER2) )
			{
				g_io_output[bit_count].flicker.step = IO_OUTPUT_FLICKER_MODE_STEP_1;
				g_io_output[bit_count].flicker.str_tick_us = gettick_us;
				g_io_output[bit_count].flicker.max_count = 0xFFFFFFFF;
				g_io_output[bit_count].flicker.set_count = 0;
				g_io_output[bit_count].flicker.step1_del_us = 500000;
				g_io_output[bit_count].flicker.step2_del_us = 500000;
			}
		}
	}
	bit_count++;
	if(bit_num > 3)
	{
		if(g_io_output_pin[byte_count].p.p3 == 1)
		{
			g_io_output[bit_count].mode = gpio_set;
			if((gpio_set == IO_OUTPUT_FLICKER) || (gpio_set == IO_OUTPUT_FLICKER2) )
			{
				g_io_output[bit_count].flicker.step = IO_OUTPUT_FLICKER_MODE_STEP_1;
				g_io_output[bit_count].flicker.str_tick_us = gettick_us;
				g_io_output[bit_count].flicker.max_count = 0xFFFFFFFF;
				g_io_output[bit_count].flicker.set_count = 0;
				g_io_output[bit_count].flicker.step1_del_us = 500000;
				g_io_output[bit_count].flicker.step2_del_us = 500000;
			}
		}
	}
	bit_count++;
	if(bit_num > 4)
	{
		if(g_io_output_pin[byte_count].p.p4 == 1)
		{
			g_io_output[bit_count].mode = gpio_set;
			if((gpio_set == IO_OUTPUT_FLICKER) || (gpio_set == IO_OUTPUT_FLICKER2) )
			{
				g_io_output[bit_count].flicker.step = IO_OUTPUT_FLICKER_MODE_STEP_1;
				g_io_output[bit_count].flicker.str_tick_us = gettick_us;
				g_io_output[bit_count].flicker.max_count = 0xFFFFFFFF;
				g_io_output[bit_count].flicker.set_count = 0;
				g_io_output[bit_count].flicker.step1_del_us = 500000;
				g_io_output[bit_count].flicker.step2_del_us = 500000;
			}
		}
	}
	bit_count++;
	if(bit_num > 5)
	{
		if(g_io_output_pin[byte_count].p.p5 == 1)
		{
			g_io_output[bit_count].mode = gpio_set;
			if((gpio_set == IO_OUTPUT_FLICKER) || (gpio_set == IO_OUTPUT_FLICKER2) )
			{
				g_io_output[bit_count].flicker.step = IO_OUTPUT_FLICKER_MODE_STEP_1;
				g_io_output[bit_count].flicker.str_tick_us = gettick_us;
				g_io_output[bit_count].flicker.max_count = 0xFFFFFFFF;
				g_io_output[bit_count].flicker.set_count = 0;
				g_io_output[bit_count].flicker.step1_del_us = 500000;
				g_io_output[bit_count].flicker.step2_del_us = 500000;
			}
		}
	}
	bit_count++;
	if(bit_num > 6)
	{
		if(g_io_output_pin[byte_count].p.p6 == 1)
		{
			g_io_output[bit_count].mode = gpio_set;
			if((gpio_set == IO_OUTPUT_FLICKER) || (gpio_set == IO_OUTPUT_FLICKER2) )
			{
				g_io_output[bit_count].flicker.step = IO_OUTPUT_FLICKER_MODE_STEP_1;
				g_io_output[bit_count].flicker.str_tick_us = gettick_us;
				g_io_output[bit_count].flicker.max_count = 0xFFFFFFFF;
				g_io_output[bit_count].flicker.set_count = 0;
				g_io_output[bit_count].flicker.step1_del_us = 500000;
				g_io_output[bit_count].flicker.step2_del_us = 500000;
			}
		}
	}
}


void IO_output_control_process(void)
{
	int index = 0;
	uint8_t output_mode;
	uint32_t timetick_us = 0;
	uint32_t diff_time_us;

	timetick_us = JJ_GetTick_us();
	for(index=0; index<_IO_OUTPUT_INDEX_MAX_COUNT; index++)
	{
		output_mode = g_io_output[index].mode;

		switch(output_mode)
		{
			case IO_OUTPUT_LOW:
			{
				if(g_io_output[index].pin_state != IO_OUTPUT_LOW)
				{
					//HAL_GPIO_WritePin(g_io_output[index].GPIO, g_io_output[index].Pin, IO_OUTPUT_LOW);

					g_io_output[index].GPIO->BSRR = g_io_output[index].Pin << 16;
					g_io_output[index].pin_state = IO_OUTPUT_LOW;
				}
			}
			break;
			case IO_OUTPUT_HIGH:
			{
				if(g_io_output[index].pin_state != IO_OUTPUT_HIGH)
				{
					//HAL_GPIO_WritePin(g_io_output[index].GPIO, g_io_output[index].Pin, IO_OUTPUT_HIGH);

					g_io_output[index].GPIO->BSRR = g_io_output[index].Pin;
					g_io_output[index].pin_state = IO_OUTPUT_HIGH;
				}
			}
			break;
			case IO_OUTPUT_FLICKER:
			{
				diff_time_us = CAL_INTERVAL_32TIME(g_io_output[index].flicker.str_tick_us, timetick_us);

				if(g_io_output[index].flicker.step == IO_OUTPUT_FLICKER_MODE_STEP_1)
				{
					if(diff_time_us < g_io_output[index].flicker.step1_del_us)
					{
						if(g_io_output[index].pin_state != IO_OUTPUT_HIGH)
						{
							//HAL_GPIO_WritePin(g_io_output[index].GPIO, g_io_output[index].Pin, IO_OUTPUT_HIGH);

							g_io_output[index].GPIO->BSRR = g_io_output[index].Pin;
							g_io_output[index].pin_state = IO_OUTPUT_HIGH;
						}
					}
					else
					{
						g_io_output[index].flicker.step = IO_OUTPUT_FLICKER_MODE_STEP_2;
						g_io_output[index].flicker.str_tick_us = timetick_us;
					}
				}
				else if(g_io_output[index].flicker.step == IO_OUTPUT_FLICKER_MODE_STEP_2)
				{
					if(diff_time_us < g_io_output[index].flicker.step2_del_us)
					{
						if(g_io_output[index].pin_state != IO_OUTPUT_LOW)
						{
							//HAL_GPIO_WritePin(g_io_output[index].GPIO, g_io_output[index].Pin, IO_OUTPUT_LOW);

							g_io_output[index].GPIO->BSRR = g_io_output[index].Pin << 16;
							g_io_output[index].pin_state = IO_OUTPUT_LOW;
						}
					}
					else
					{
						g_io_output[index].flicker.step = IO_OUTPUT_FLICKER_MODE_STEP_1;
						g_io_output[index].flicker.str_tick_us = timetick_us;
						if(g_io_output[index].flicker.max_count != 0xFFFFFFFF)
						{
							g_io_output[index].flicker.set_count++;
						}
						if(g_io_output[index].flicker.set_count >= g_io_output[index].flicker.max_count)
						{
							g_io_output[index].mode = g_io_output[index].pin_default;
						}
					}
				}
			}
			break;
			case IO_OUTPUT_FLICKER2:
			{
				diff_time_us = CAL_INTERVAL_32TIME(g_io_output[index].flicker.str_tick_us, timetick_us);

				if(g_io_output[index].flicker.step == IO_OUTPUT_FLICKER_MODE_STEP_1)
				{
					if(diff_time_us < (g_io_output[index].flicker.step1_del_us-1))
					{
						if(g_io_output[index].pin_state != IO_OUTPUT_LOW)
						{
							//HAL_GPIO_WritePin(g_io_output[index].GPIO, g_io_output[index].Pin, IO_OUTPUT_LOW);

							g_io_output[index].GPIO->BSRR = g_io_output[index].Pin << 16;
							g_io_output[index].pin_state = IO_OUTPUT_LOW;
						}
					}
					else
					{
						g_io_output[index].flicker.step = IO_OUTPUT_FLICKER_MODE_STEP_2;
						g_io_output[index].flicker.str_tick_us = timetick_us;
					}
				}
				else if(g_io_output[index].flicker.step == IO_OUTPUT_FLICKER_MODE_STEP_2)
				{
					if(diff_time_us < (g_io_output[index].flicker.step2_del_us-1))
					{
						if(g_io_output[index].pin_state != IO_OUTPUT_HIGH)
						{
							//HAL_GPIO_WritePin(g_io_output[index].GPIO, g_io_output[index].Pin, IO_OUTPUT_HIGH);

							g_io_output[index].GPIO->BSRR = g_io_output[index].Pin;
							g_io_output[index].pin_state = IO_OUTPUT_HIGH;
						}
					}
					else
					{
						g_io_output[index].flicker.step = IO_OUTPUT_FLICKER_MODE_STEP_1;
						g_io_output[index].flicker.str_tick_us = timetick_us;
						if(g_io_output[index].flicker.max_count != 0xFFFFFFFF)
						{
							g_io_output[index].flicker.set_count++;
						}
						if(g_io_output[index].flicker.set_count >= g_io_output[index].flicker.max_count)
						{
							g_io_output[index].mode = g_io_output[index].pin_default;
						}
					}
				}
			}
			break;
		}
	}
}

