#ifndef __PROC_ACTIVE_IO_SIG_H_
#define __PROC_ACTIVE_IO_SIG_H_

#include "common_ot_util.h"

#define EMERGENCY_SWITCH	    DI00
#define IGNITION_SWITCH		    DI01

#define STEER_LOCKING_FL	    DO00
#define STEER_LOCKING_FR	    DO01
#define STEER_LOCKING_RL	    DO02
#define STEER_LOCKING_RR	    DO03
#define IGNITION_OUTPUT	        DO04
#define DRV_MOT_IGN_OUTPUT	    DO05

void Processor_Sys_Control(void);

#endif // __PROC_ACTIVE_IO_SIG_H_
