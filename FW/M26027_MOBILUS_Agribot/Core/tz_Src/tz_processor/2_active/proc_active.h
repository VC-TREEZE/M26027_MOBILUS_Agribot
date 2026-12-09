#ifndef __PROC_ACTIVE_H_
#define __PROC_ACTIVE_H_

#include "common_ot_util.h"


void Active_Data_Initialize(void);
void Active_Processor(void);


#include "sys_control/sys_control.h"

#include "ctrl_mode/ctrl_mode.h"

#include "err_code/err_code.h"

#include "CANOPEN_STR/CANOPEN_STR_common.h"
#include "CANOPEN_DRV/CANOPEN_DRV_common.h"

#include "STR_SYNC/STR_SYNC.h"					// 조향 동기화 · 아커만 (조향 API 사용)

#endif // __PROC_ACTIVE_H_
