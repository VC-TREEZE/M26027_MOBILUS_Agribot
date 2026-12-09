#ifndef __PROC_ACTIVE_CONTROL_MODE_H_
#define __PROC_ACTIVE_CONTROL_MODE_H_

#include "common_ot_util.h"

#ifndef PI
#define PI 		(3.14159265358979323846f)
#endif

// Vehicle size : HL vehicle values (change to Agribot values)
#define Vehicle_WheelBase_L_mm		2064
#define Vehicle_TrackWidth_T_mm		957.3     // 940
#define Vehicle_Wheel_Arm_R_mm		354.35

// Steer angle (deg, straight = 0, right = +)
//  M26027 : no speed-dependent max angle (VCU DAS_RMT_STR_MD_4W_* not used)
#define STEER_ANGLE_MAX_DEG			(90.0f)		// mechanical max / min steer angle +-90 deg (cmd clamp)
#define STEER_ACKERMANN_MAX_DEG		(30.0f)		// front / rear / opposite(4WS) : max wheel(inner) angle 30 deg
#define STEER_CRAB_MAX_DEG			STEER_ANGLE_MAX_DEG		// crab : no Ackermann, mechanical max
#define STEER_ZERO_TURN_DEG			(45.0f)		// zero turn wheel angle (temporary) : FL +, FR -, RL -, RR +
#define STEER_SELF_PARKING_DEG		(45.0f)		// self parking X wheel angle (temporary) : FL -, FR +, RL +, RR - (no drive)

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
void Calc_Steer_Cmd_Ackermann_2WS(pst_proc_steer steer);
void Calc_Steer_Cmd_Ackermann_4WS(pst_proc_steer steer);
void Calc_Steer_Cmd(uint8_t steer_mode, pst_proc_steer steer);
void Calc_Zero_Turn_Gear(int8_t dir, uint8_t gear[PROC_CH_CNT]);
void Calc_Wheel_Speed_Limits(uint8_t steer_mode, double center_speed_mps, double steer_angle_deg, double* spd_fl, double* spd_fr, double* spd_rl, double* spd_rr);

void Processor_Ctrl_Mode(void);





#endif // __PROC_ACTIVE_CONTROL_MODE_H_
