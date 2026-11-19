#include "tz_io_input.h"

un_st_bitfield g_io_input_pin[_IO_INPUT_INDEX_USED_PIN_in_BYTE];



volatile unsigned char g_io_input_chattering_count[_IO_INPUT_INDEX_MAX_COUNT] = { 0, };
volatile unsigned char g_io_input_pressed_info[_IO_INPUT_INDEX_MAX_COUNT] = { KEY_RELEASED, };
volatile unsigned char g_io_input_event_initialize = FALSE;
//volatile unsigned char g_io_input_reset_mode_method = ENABLE;


//////////////
tag_st_io_input_port g_io_input[] =
{
		{	GPIO_PORT_IO_IN_0,			PIN_IO_IN_0,		PIN_DEFAULT_IO_IN_0,	TRUE	},
		{	GPIO_PORT_IO_IN_1,			PIN_IO_IN_1,		PIN_DEFAULT_IO_IN_1,	TRUE	},
		{	GPIO_PORT_IO_IN_2,			PIN_IO_IN_2,		PIN_DEFAULT_IO_IN_2,	TRUE	},
		{	GPIO_PORT_IO_IN_3,			PIN_IO_IN_3,		PIN_DEFAULT_IO_IN_3,	TRUE	},
		{	GPIO_PORT_IO_IN_4,			PIN_IO_IN_4,		PIN_DEFAULT_IO_IN_4,	TRUE	},
		{	GPIO_PORT_IO_IN_5,			PIN_IO_IN_5,		PIN_DEFAULT_IO_IN_5,	TRUE	},
		{	GPIO_PORT_IO_IN_6,			PIN_IO_IN_6,		PIN_DEFAULT_IO_IN_6,	TRUE	},
		{	GPIO_PORT_IO_IN_7,			PIN_IO_IN_7,		PIN_DEFAULT_IO_IN_7,	TRUE	},
		{	GPIO_PORT_IO_IN_8,			PIN_IO_IN_8,		PIN_DEFAULT_IO_IN_8,	TRUE	},
		{	GPIO_PORT_IO_IN_9,			PIN_IO_IN_9,		PIN_DEFAULT_IO_IN_9,	TRUE	},
		{	GPIO_PORT_IO_IN_10,			PIN_IO_IN_10,		PIN_DEFAULT_IO_IN_10,	TRUE	},
		{	GPIO_PORT_IO_IN_11,			PIN_IO_IN_11,		PIN_DEFAULT_IO_IN_11,	TRUE	},
		{	GPIO_PORT_IO_IN_12,			PIN_IO_IN_12,		PIN_DEFAULT_IO_IN_12,	TRUE	},
		{	GPIO_PORT_IO_IN_13,			PIN_IO_IN_13,		PIN_DEFAULT_IO_IN_13,	TRUE	},
		{	GPIO_PORT_IO_IN_14,			PIN_IO_IN_14,		PIN_DEFAULT_IO_IN_14,	TRUE	},
		{	GPIO_PORT_IO_IN_15,			PIN_IO_IN_15,		PIN_DEFAULT_IO_IN_15,	TRUE	},
		{	GPIO_PORT_IO_IN_16,			PIN_IO_IN_16,		PIN_DEFAULT_IO_IN_16,	TRUE	},
		{	GPIO_PORT_IO_IN_17,			PIN_IO_IN_17,		PIN_DEFAULT_IO_IN_17,	TRUE	},
		{	GPIO_PORT_IO_IN_18,			PIN_IO_IN_18,		PIN_DEFAULT_IO_IN_18,	TRUE	},
		{	GPIO_PORT_IO_IN_19,			PIN_IO_IN_19,		PIN_DEFAULT_IO_IN_19,	TRUE	},
		{	GPIO_PORT_IO_IN_20,			PIN_IO_IN_20,		PIN_DEFAULT_IO_IN_20,	TRUE	},
		{	GPIO_PORT_IO_IN_21,			PIN_IO_IN_21,		PIN_DEFAULT_IO_IN_21,	TRUE	},
		{	GPIO_PORT_IO_IN_22,			PIN_IO_IN_22,		PIN_DEFAULT_IO_IN_22,	TRUE	},
		{	GPIO_PORT_IO_IN_23,			PIN_IO_IN_23,		PIN_DEFAULT_IO_IN_23,	TRUE	},
		{	GPIO_PORT_IO_IN_24,			PIN_IO_IN_24,		PIN_DEFAULT_IO_IN_24,	TRUE	},
		{	GPIO_PORT_IO_IN_25,			PIN_IO_IN_25,		PIN_DEFAULT_IO_IN_25,	TRUE	},
		{	GPIO_PORT_IO_IN_26,			PIN_IO_IN_26,		PIN_DEFAULT_IO_IN_26,	TRUE	},
		{	GPIO_PORT_IO_IN_27,			PIN_IO_IN_27,		PIN_DEFAULT_IO_IN_27,	TRUE	},
		{	GPIO_PORT_IO_IN_28,			PIN_IO_IN_28,		PIN_DEFAULT_IO_IN_28,	TRUE	},
		{	GPIO_PORT_IO_IN_29,			PIN_IO_IN_29,		PIN_DEFAULT_IO_IN_29,	TRUE	},
};

void initialize_switch_key(void)
{
	int index;
	GPIO_PinState b_button = GPIO_PIN_RESET;

	for (index = 0; index < _IO_INPUT_INDEX_MAX_COUNT; index++)
	{
		g_io_input_chattering_count[index] = 0;
		g_io_input_pressed_info[index] = KEY_RELEASED;
	}


	for (index = 0; index < _IO_INPUT_INDEX_MAX_COUNT; index++)
	{
		if(g_io_input[index].GPIO == 0x00)
		{
			continue;
		}

		b_button = HAL_GPIO_ReadPin(g_io_input[index].GPIO, g_io_input[index].Pin);

		if (b_button == GPIO_PIN_RESET) //button_delay
		{
			g_io_input_pressed_info[index] = KEY_PRESSED;
		}
	}
	g_io_input_event_initialize = TRUE;
}

void isr_io_input_key(void)
{
unsigned char index;
GPIO_PinState b_button = GPIO_PIN_RESET;

	if(g_io_input_event_initialize == FALSE)
	{
		return;
	}

	for (index = 0; index < _IO_INPUT_INDEX_MAX_COUNT; index++)
	{
		if(g_io_input[index].GPIO == 0x00)
		{
			continue;
		}
		if(g_io_input[index].is_done == FALSE)
		{
			continue;
		}

		b_button = HAL_GPIO_ReadPin(g_io_input[index].GPIO, g_io_input[index].Pin);

		if (b_button != g_io_input[index].pin_default) //button_delay
		{
			if (g_io_input_chattering_count[index] > (IO_INPUT_MAX_CHATTERING))
			{
				g_io_input_pressed_info[index] = KEY_PRESSED;
				g_io_input_chattering_count[index] = 0;
			}
			else
			{
				g_io_input_chattering_count[index]++;
			}
		}
		else
		{
			g_io_input_chattering_count[index] = 0;
			g_io_input_pressed_info[index] = KEY_RELEASED;
		}
	}

//
//	if(KEY_RESET_ON())
//	{
//		Force_test_complete();
//	}
//	if(SW0_ON() && SW1_ON() && SW2_ON() )
//	{
//		SW_RESET();
//	}

	return;
}


void IO_input_signal_bulk(uint8_t *signal)
{
	uint8_t byte_num = _IO_INPUT_INDEX_MAX_COUNT / 8;
	uint8_t bit_num = _IO_INPUT_INDEX_MAX_COUNT % 8;
	uint8_t byte_count = 0, bit_count = 0;

	uint8_t index = 0;

	for (byte_count = 0; byte_count < byte_num; byte_count++)
	{
		for (index = 0; index < 8; index++)
		{
			signal[byte_count] |= (g_io_input_pressed_info[bit_count] << (index));
			bit_count++;
		}
	}
	for (index = 0; index < bit_num; index++)
	{
		signal[byte_count] |= (g_io_input_pressed_info[bit_count] << (index));
		bit_count++;
	}

}


void IO_input_signal_unit(uint8_t pin, uint8_t *signal)
{
	signal[0] = g_io_input_pressed_info[pin];
}



void IO_input_signal_enable(uint8_t pin, uint8_t is_done)
{
	g_io_input[pin].is_done = is_done;
}





