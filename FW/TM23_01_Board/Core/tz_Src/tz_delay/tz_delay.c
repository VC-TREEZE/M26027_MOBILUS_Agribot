
#include "tz_delay.h"

extern void _jj_delay_tick(unsigned long ulCount) asm ("_jj_delay_tick");

void __attribute__((optimize("-O1"))) _jj_delay_tick(unsigned long ulCount)
{

    __asm("    subs    r0, #1\n"
          "    bne.n   _ot_delay_tick\n"
          "    bx      lr");

}

void __attribute__((optimize("-O1"))) jj_delay_us(unsigned long us)
{
   _jj_delay_tick(us * (HAL_RCC_GetHCLKFreq() / 3 / 1000000));
}

void __attribute__((optimize("-O1"))) jj_delay_ms(unsigned long ms)
{
   jj_delay_us(ms * 1000);
}
