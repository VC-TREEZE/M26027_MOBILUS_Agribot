#ifndef __PROC_NOTIFY_H_
#define __PROC_NOTIFY_H_

#include "common_ot_util.h"


void Notify_Data_Initialize(void);
void Notify_Communication_Data(void);


#include "w7_epb/proc_notify_w7_epb.h"
#include "MOBILUS_MON/proc_notify_MOBILUS_MON.h"
#include "RMT_CRSF/proc_notify_RMT_CRSF.h"

#endif // __PROC_NOTIFY_H_
