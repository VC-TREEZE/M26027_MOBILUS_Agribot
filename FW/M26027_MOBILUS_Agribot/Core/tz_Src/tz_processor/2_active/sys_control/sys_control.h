#ifndef __PROC_ACTIVE_IO_SIG_H_
#define __PROC_ACTIVE_IO_SIG_H_

#include "common_ot_util.h"

#define EMERGENCY_SWITCH	    DIO_SP_6	// VCU EMS button (PC5) : pressed = 1 (GPIO_PIN_SET)
#define EMERGENCY_SWITCH_ENABLE	(0)			// VCU EMS button use : 0 = off (input floating, reads as pressed), 1 = on
#define CHARGE_DRIVE_BLOCK_ENABLE	(0)		// 충전 중 구동 차단 : 0 = 사용 안 함, 1 = BMS 충전 중(proc_comm.bat.charging_st)이면 제어권 None + 정지 · 위치 고정 유지 (판단 규칙 확정 후 1)
#define BUZZER_OUTPUT		    DO_RO_1		// buzzer (PD8) : EMS ON or remote SH pressed or J1939 Buzzer = 1
#define IGNITION_SWITCH		    DI01

#define STEER_LOCKING_FL	    DO00
#define STEER_LOCKING_FR	    DO01
#define STEER_LOCKING_RL	    DO02
#define STEER_LOCKING_RR	    DO03
#define IGNITION_OUTPUT	        DO04
#define DRV_MOT_IGN_OUTPUT	    DO05

void Processor_Sys_Control(void);

#endif // __PROC_ACTIVE_IO_SIG_H_
