#include "common_ot_util.h"



void SW_RESET(void)
{
	SCB->AIRCR = 0x05FA0000 | 0x04;
}



