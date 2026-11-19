#ifndef __PROC_PARSING_W7_EPB_H_
#define __PROC_PARSING_W7_EPB_H_

#include "common_ot_util.h"


void Initialize_W7_EPB_FRONT(void);
uint8_t Data_Parsing_W7_EPB_FRONT(void);
uint8_t Proc_Parsing_Data_W7_EPB_FRONT(uint8_t rcv_state);

void Initialize_W7_EPB_REAR(void);
uint8_t Data_Parsing_W7_EPB_REAR(void);
uint8_t Proc_Parsing_Data_W7_EPB_REAR(uint8_t rcv_state);

#endif // __PROC_PARSING_W7_EPB_H_
