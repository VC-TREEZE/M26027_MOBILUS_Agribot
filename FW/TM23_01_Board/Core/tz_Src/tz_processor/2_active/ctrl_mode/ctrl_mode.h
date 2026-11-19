#ifndef __PROC_ACTIVE_CONTROL_MODE_H_
#define __PROC_ACTIVE_CONTROL_MODE_H_

#include "common_ot_util.h"

#ifndef PI
#define PI 		(3.14159265358979323846f)
#endif

#define Vehicle_WheelBase_L_mm		2064
#define Vehicle_TrackWidth_T_mm		957.3     // 940
#define Vehicle_Wheel_Arm_R_mm		354.35

#define STEER_ANGLE_MAX_DEG			30.0		//degree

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
void Calc_Wheel_Speed_Limits(uint8_t steer_mode, double center_speed_mps, double steer_angle_deg, double* spd_fl, double* spd_fr, double* spd_rl, double* spd_rr);

void Processor_Ctrl_Mode(void);





#endif // __PROC_ACTIVE_CONTROL_MODE_H_
