#ifndef __PROC_PARSING_H_
#define __PROC_PARSING_H_

#include "common_ot_util.h"


void Porsing_Data_Initialize(void);
void Parsing_Communication_Data(void);


#include "w7_epb/proc_w7_epb.h"
#include "CANOPEN_STR/PAR_CANOPEN_STR.h"
#include "CANOPEN_DRV/PAR_CANOPEN_DRV.h"
#include "UART_CMD/PAR_UART_CMD.h"			// [UART_CMD 데모] 검증 후 삭제


#endif // __PROC_PARSING_H_
