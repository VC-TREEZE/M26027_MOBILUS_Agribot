#ifndef __PROC_ACTIVE_CONTROL_MODE_H_
#define __PROC_ACTIVE_CONTROL_MODE_H_

#include "common_ot_util.h"

#ifndef PI
#define PI 		(3.14159265358979323846f)
#endif

// Vehicle size : Agribot concept values (set in 2_active/STR_SYNC/STR_SYNC.h, one place)
#define Vehicle_WheelBase_L_mm		STR_SYNC_WHEEL_BASE_MM		// 1000 mm (front-rear)
#define Vehicle_TrackWidth_T_mm		STR_SYNC_TRACK_WIDTH_MM		// 1200 mm (left-right)
#define Vehicle_Wheel_Arm_R_mm		STR_SYNC_WHEEL_ARM_MM		// 0 mm (no wheel arm)

// Steer angle (deg, straight = 0, left = + : ISO 8855, 261231)
//  M26027 : no speed-dependent max angle (VCU DAS_RMT_STR_MD_4W_* not used)
#define STEER_ANGLE_MAX_DEG			(90.0f)		// mechanical max / min steer angle +-90 deg (cmd clamp)
#define STEER_ACKERMANN_MAX_DEG		(30.0f)		// front / rear / opposite(4WS) : representative angle input limit +-30 deg (wheels = Ackermann of it, wheel limit +-90)
#define STEER_CRAB_MAX_DEG			STEER_ANGLE_MAX_DEG		// crab : input limit +-90 deg (all wheels same angle, mechanical max)
// zero turn wheel angle = atan(L / T) (Get_Zero_Turn_Deg_STR_SYNC, 39.8 deg at L 1000 / T 1200) : FL -, FR +, RL +, RR - (left = +)
// self parking X wheel angle = atan(T / L) (Get_Self_Parking_Deg_STR_SYNC, 50.2 deg at L 1000 / T 1200) : FL +, FR -, RL -, RR + (no drive)

// Power-on steer homing order (Proc_Home_Order_Ctrl_Mode -> proc_comm.str_motor[ch].home_permit_cmd), 261231
//  channel ready = steer Init done (str ready_st) + drive Init done + drive position lock (drv ready_st, lock_st)
//  group A = FL, FR (ch 1, 2) / group B = RL, RR (ch 3, 4)
//  1. wait STR_HOME_BOOT_WAIT_MS after power-on
//     a group is ready when both channels are ready. A channel whose drive Init failed makes its group "not ready",
//     but its steer is still homed (usable devices are used; drive runs at limited speed by Fail Safe)
//  2. both groups ready  : group ready first starts, the other STR_HOME_GROUP_GAP_MS after
//     one group ready    : that group starts, steer-usable channels of the other group STR_HOME_GROUP_GAP_MS after
//     no group ready     : all steer-usable channels start together
//  3. later (late Init / steer reconnect / drive never locked) : steer-usable channels start, at least STR_HOME_GROUP_GAP_MS after the last start
//  every channel whose steer is OK is homed whatever the drive state is; the drive state only changes the timing
//  drive stays position locked (gear P / command lost) before and after homing; remote / command control releases it
#define STR_HOME_BOOT_WAIT_MS		(5000U)		// wait after power-on before the first homing start
#define STR_HOME_GROUP_GAP_MS		(3000U)		// gap between group starts
#define STR_HOME_LOCK_WAIT_MS		(3000U)		// drive Init done but not position locked : wait this long after steer Init, then home anyway
#define STR_HOME_NEED_DRV_LOCK		(1)			// 1 = drive of the same wheel : Init done -> wait position lock / Init failed -> channel not ready (steer still homed), 0 = steer Init only
#define CTRL_HOME_STEP_BOOT			STEP0		// power-on wait, record group ready time
#define CTRL_HOME_STEP_NEXT			STEP1		// wait gap -> second group / single channel
#define CTRL_HOME_STEP_RUN			STEP2		// later channels (late Init / reconnect)

#define STEER_ALIGN_TOL_DEG			(3.0f)		// steer aligned : |angle_st - target| <= 3 deg (4 wheels) before drive

// Debug mode : bench test with only some motors connected (vehicle = 0)
//  1 = steer align (IS_Steer_Aligned) checks only channels in CTRL_DEBUG_CH_MASK (others not connected)
//  0 = all 4 wheels must be aligned before drive
#define CTRL_DEBUG_MODE				(1)
#define CTRL_DEBUG_CH_MASK			(0x01U)		// connected channel bit : bit0 FL, bit1 FR, bit2 RL, bit3 RR (261215 bench : STR node 1 + DRV node 5 = FL)

// Ctrl mode period (EMS / stop sequence / control owner) : same as drive / steer command period
#define CTRL_MODE_PERIOD_MS			(10U)

// EMS sequence step (Proc_Emergency_Ctrl_Mode)
#define CTRL_EMS_STEP_IDLE			STEP0		// no EMS
#define CTRL_EMS_STEP_STOP_WAIT		STEP1		// drive emergency stop (reverse torque -> position lock, DRV_EMG_HW_STOP) -> wait 4 wheels stopped
#define CTRL_EMS_STEP_PARKING		STEP2		// self parking (X) + emergency stop hold

// Stop sequence (brake = reverse torque decel) : brake += STEP every PERIOD, use max(sequence, remote brake)
#define CTRL_STOP_BRK_STEP_PCT		(1.0f)		// stop sequence brake step % (VCU stop_cmd 1 %)
#define CTRL_STOP_BRK_PERIOD_MS		(20U)		// stop sequence brake step period ms

// Zero turn drive : vehicle gear D only, speed = accel % x ZERO_TURN_MAX_SPD_MPS (remote max speed setting not used)
//  stick center = coast (N), stop = brake, direction change = 4 wheels stopped + gear change done
#define ZERO_TURN_MAX_SPD_MPS		(1.0f)		// zero turn wheel speed at accel 100 % m/s (261214 4 -> 1 : 1 turn about 4.9 s at L 1000 / T 1200)

// Zero turn direction (rmt.zero_turn_dir_cmd) : +1 right (CW), -1 left (CCW), 0 none
#define ZERO_TURN_DIR_RIGHT			(1)
#define ZERO_TURN_DIR_LEFT			(-1)

// Steer mode (proc_comm.vcu_steer_mode, rmt.steer_md_cmd)
#define STEER_MD_FRONT				0
#define STEER_MD_REAR				1
#define STEER_MD_CRAB				2
#define STEER_MD_OPPOSITE			3
#define STEER_MD_ZERO_TURN			4
#define STEER_MD_SELF_PARKING		5

#define VCU_BULK_BRAKE_MAX_PERCENT (100.0)

static inline double Clamp_Bulk_Brake_Percent(double percent)
{
    if(!(percent > 0.0)) { return 0.0; }
    return percent > VCU_BULK_BRAKE_MAX_PERCENT ? VCU_BULK_BRAKE_MAX_PERCENT : percent;
}


void Calc_2wheel_Steer_Ackermann_Deg(double _deg, float* inner, float *outer);
void Calc_2wheel_Steer_Ackermann_Deg_2(double _deg, float* inner, float *outer);
void Calc_4wheel_Steer_Ackermann_Deg(float _deg, float* inner, float *outer);
void Calc_4wheel_Steer_Ackermann_Deg_2(float _deg, float* inner, float *outer);
void Calc_Steer_Target_Deg(uint8_t steer_mode, uint8_t gear, float steer_pct, pst_proc_steer steer);
void Calc_Zero_Turn_Gear(int8_t dir, uint8_t gear[PROC_CH_CNT]);
uint8_t IS_Steer_Aligned(pst_proc_steer steer);
uint8_t IS_Drv_All_Stopped_Ctrl_Mode(void);
uint8_t IS_Drv_All_Lock_Ctrl_Mode(void);
void Calc_Wheel_Speed_Limits(uint8_t steer_mode, double center_speed_mps, double steer_angle_deg, double* spd_fl, double* spd_fr, double* spd_rl, double* spd_rr);

void Processor_Ctrl_Mode(void);

#include "ctrl_remote/ctrl_remote.h"			// 리모컨 제어 (vcu_ctrl_priority = 1)
#include "ctrl_cmd_ctrl_bulk/ctrl_cmd_ctrl_bulk.h"	// 명령 제어 Bulk (vcu_ctrl_priority = 2, vcu_ctrl_mode = 0)
#include "ctrl_cmd_ctrl_individual/ctrl_cmd_ctrl_individual.h"	// 명령 제어 Individual (vcu_ctrl_priority = 2, vcu_ctrl_mode = 1)





#endif // __PROC_ACTIVE_CONTROL_MODE_H_
