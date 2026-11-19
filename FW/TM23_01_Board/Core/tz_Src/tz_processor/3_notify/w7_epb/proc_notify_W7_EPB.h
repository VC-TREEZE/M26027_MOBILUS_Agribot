#ifndef __PROC_NOTIFY_W7_EPB_H_
#define __PROC_NOTIFY_W7_EPB_H_

#include "common_ot_util.h"

#define TXCAN_W7_EPB_FRONT(ID, LEN, DT)      TXCAN2(ID, LEN, DT)
#define TXCAN_W7_EPB_REAR(ID, LEN, DT)       TXCAN3(ID, LEN, DT)

uint8_t Notify_Data_W7_EPB_FRONT(void);
uint8_t Notify_Data_W7_EPB_REAR(void);


#endif // __PROC_NOTIFY_W7_EPB_H_
