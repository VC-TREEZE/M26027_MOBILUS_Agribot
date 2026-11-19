#ifndef __PROC_COMMON_H_
#define __PROC_COMMON_H_

#include "common_ot_util.h"
#include "2_active/err_code/err_code.h"


#define PROC_MODE_RUN		0
#define PROC_MODE_DEBUG		1
#define PROJECT_PROC_MODE	PROC_MODE_RUN

void Processor_Data_Initialize(void);

#define TIMER_WAIT		0
#define TIMER_END		1

#pragma pack(1)
typedef struct tag_st_timer
{
	uint32_t start_tick;
	uint32_t delay_ms;
}st_timer, *pst_timer;


typedef struct tag_st_proc_common_set
{
	// User Variable

	uint8_t soft_stop_cmd;					// 0 or 1
	uint8_t stop_cmd;						// 0 or 1
	uint8_t emergency_stop_cmd;				// 0 or 1
	uint8_t ignition_cmd;					// 0 or 1
	uint8_t bat_ign_cmd;					// 0 or 1
	uint16_t sys_err_code;					// 0 or 1

	uint8_t vcu_ctrl_priority;				// 0:None, 1:Remote, 2:CmdCtrl
	uint8_t vcu_ctrl_mode;					// 0:bulk, 1:individual
	uint8_t vcu_drive_mode;					// 0:Throttle, 1:Torque, 2:RPM
	uint8_t vcu_gear_mode;					// 0:P, 1:R, 2:N, 3:D
	uint8_t vcu_steer_mode;					// 0:Front(''), 1:Rear(..), 2:Crab(//), 3:Opposite(>>), 4:ZeroTurn(O), 5:Parking(X)
	double vcu_brake_press_target;			// Bulk/Remote brake request, 0~100.0%
	double vcu_brake_press_set;			// Bulk/Remote ramped brake request, 0~100.0%

	uint8_t is_gear_changing;
	uint32_t gear_change_timer_tick;

	un_ERR_CODE err_code;
	uint8_t total_Err_Level;

	// EPB 부팅 상태 확인.
	uint8_t is_emb_epb_boot;
	uint32_t emb_epb_active_timer_tick;

	/* Battery voltage/SoC rolling estimate from currently valid drive inverters. */
	float bat_est_voltage_v;
	float bat_est_current;				/* Current source uses existing inverter code units. */
	float bat_est_soc_pct;
	uint8_t bat_est_valid;				/* Selected voltage/SoC pair has been calculated. */
	uint8_t bat_est_fault;				/* 1 when no valid inverter voltage is available. */


	//Remote Key Var
	double remote_key_thr_steer;
	double remote_key_thr_acc;
	double remote_key_thr_brk;
	uint8_t remote_key_ems_cmd;
	uint8_t remote_key_parking_cmd;
	uint8_t remote_key_ctrl_mode_cmd;
	uint8_t remote_key_gear_cmd;
	uint8_t remote_key_gear_prev;
	uint8_t remote_key_steer_md_cmd;		//0:front, 1:rear, 2:crab, 3:opp, 4:tankturn, 5:selfparking
	uint8_t remote_key_steer_md_prev;


}st_proc_common_set, *pst_proc_common_set;
extern st_proc_common_set proc_comm;
#pragma pack(8)


#define STEP0		0
#define STEP1		1
#define STEP2		2
#define STEP3		3
#define STEP4		4
#define STEP5		5
#define STEP6		6
#define STEP7		7
#define STEP8		8
#define STEP9		9
#define STEP10		10
#define STEP11		11
#define STEP12		12
#define STEP13		13
#define STEP14		14
#define STEP15		15
#define STEP16		16
#define STEP17		17
#define STEP18		18
#define STEP19		19
#define STEP20		20
#define STEP21		21
#define STEP22		22
#define STEP23		23
#define STEP24		24
#define STEP25		25
#define STEP26		26
#define STEP27		27
#define STEP28		28
#define STEP29		29
#define STEP30		30
#define STEP31		31
#define STEP32		32


#include "1_parsing/proc_parsing.h"
#include "2_active/proc_active.h"
#include "3_notify/proc_notify.h"


void Proc_Common_Flash_Var_Set(void);


#endif // __PROC_COMMON_H_
