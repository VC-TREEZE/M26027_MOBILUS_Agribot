#include "common_ot_util.h"

st_proc_common_set proc_comm;


void Common_Data_Initialize(void)
{
    Proc_Common_Flash_Var_Set();
}

void Processor_Data_Initialize(void)
{
    Common_Data_Initialize();
    Porsing_Data_Initialize();
    Active_Data_Initialize();
    Notify_Data_Initialize();	
}


void Proc_Common_Flash_Var_Set(void)
{	
//	proc_comm.remote_key_setting_Select_item = 0;
//	Flash_Variable_read(&PAGE_0_STR_CREEK_FL, (uint8_t *)(&proc_comm.remote_key_setting_str_ck_fl));
//	Flash_Variable_read(&PAGE_0_STR_CREEK_FR, (uint8_t *)(&proc_comm.remote_key_setting_str_ck_fr));
//	Flash_Variable_read(&PAGE_0_STR_CREEK_RL, (uint8_t *)(&proc_comm.remote_key_setting_str_ck_rl));
//	Flash_Variable_read(&PAGE_0_STR_CREEK_RR, (uint8_t *)(&proc_comm.remote_key_setting_str_ck_rr));
//	if(proc_comm.remote_key_setting_str_ck_fl == (int16_t)0xFFFF)
//	{
//		proc_comm.remote_key_setting_str_ck_fl = 0;
//	}
//	if(proc_comm.remote_key_setting_str_ck_fr == (int16_t)0xFFFF)
//	{
//		proc_comm.remote_key_setting_str_ck_fr = 0;
//	}
//	if(proc_comm.remote_key_setting_str_ck_rl == (int16_t)0xFFFF)
//	{
//		proc_comm.remote_key_setting_str_ck_rl = 0;
//	}
//	if(proc_comm.remote_key_setting_str_ck_rr == (int16_t)0xFFFF)
//	{
//		proc_comm.remote_key_setting_str_ck_rr = 0;
//	}
//
//	Flash_Variable_read(&PAGE_0_IMU_CAL_ACC_X, (uint8_t *)(&proc_comm.remote_key_setting_imu_cal_acc_x));
//	Flash_Variable_read(&PAGE_0_IMU_CAL_ACC_Y, (uint8_t *)(&proc_comm.remote_key_setting_imu_cal_acc_y));
//	Flash_Variable_read(&PAGE_0_IMU_CAL_ACC_Z, (uint8_t *)(&proc_comm.remote_key_setting_imu_cal_acc_z));
//	Flash_Variable_read(&PAGE_0_IMU_CAL_ANG_RATE_X, (uint8_t *)(&proc_comm.remote_key_setting_imu_cal_ang_rate_x));
//	Flash_Variable_read(&PAGE_0_IMU_CAL_ANG_RATE_Y, (uint8_t *)(&proc_comm.remote_key_setting_imu_cal_ang_rate_y));
//	Flash_Variable_read(&PAGE_0_IMU_CAL_ANG_RATE_Z, (uint8_t *)(&proc_comm.remote_key_setting_imu_cal_ang_rate_z));
//	Flash_Variable_read(&PAGE_0_IMU_CAL_ANGLE_X, (uint8_t *)(&proc_comm.remote_key_setting_imu_cal_angle_x));
//	Flash_Variable_read(&PAGE_0_IMU_CAL_ANGLE_Y, (uint8_t *)(&proc_comm.remote_key_setting_imu_cal_angle_y));
//	Flash_Variable_read(&PAGE_0_IMU_CAL_ANGLE_Z, (uint8_t *)(&proc_comm.remote_key_setting_imu_cal_angle_z));
//	if(proc_comm.remote_key_setting_imu_cal_acc_x == (int16_t)0xFFFF)
//	{
//		proc_comm.remote_key_setting_imu_cal_acc_x = 0;
//	}
//	if(proc_comm.remote_key_setting_imu_cal_acc_y == (int16_t)0xFFFF)
//	{
//		proc_comm.remote_key_setting_imu_cal_acc_y = 0;
//	}
//	if(proc_comm.remote_key_setting_imu_cal_acc_z == (int16_t)0xFFFF)
//	{
//		proc_comm.remote_key_setting_imu_cal_acc_z = 0;
//	}
//	if(proc_comm.remote_key_setting_imu_cal_ang_rate_x == (int16_t)0xFFFF)
//	{
//		proc_comm.remote_key_setting_imu_cal_ang_rate_x = 0;
//	}
//	if(proc_comm.remote_key_setting_imu_cal_ang_rate_y == (int16_t)0xFFFF)
//	{
//		proc_comm.remote_key_setting_imu_cal_ang_rate_y = 0;
//	}
//	if(proc_comm.remote_key_setting_imu_cal_ang_rate_z == (int16_t)0xFFFF)
//	{
//		proc_comm.remote_key_setting_imu_cal_ang_rate_z = 0;
//	}
//	if(proc_comm.remote_key_setting_imu_cal_angle_x == (int16_t)0xFFFF)
//	{
//		proc_comm.remote_key_setting_imu_cal_angle_x = 0;
//	}
//	if(proc_comm.remote_key_setting_imu_cal_angle_y == (int16_t)0xFFFF)
//	{
//		proc_comm.remote_key_setting_imu_cal_angle_y = 0;
//	}
//	if(proc_comm.remote_key_setting_imu_cal_angle_z == (int16_t)0xFFFF)
//	{
//		proc_comm.remote_key_setting_imu_cal_angle_z = 0;
//	}
//
//	Flash_Variable_read(&PAGE_0_RMT_THR_MODE, (uint8_t *)(&proc_comm.remote_key_setting_throttle_acc_mode));
//	Flash_Variable_read(&PAGE_0_MAX_SPD_KpH, (uint8_t *)(&proc_comm.remote_key_setting_speed_limit_kph));
//	if(proc_comm.remote_key_setting_throttle_acc_mode == (int16_t)0xFFFF)
//	{
//		proc_comm.remote_key_setting_throttle_acc_mode = 0;
//	}
//	if(proc_comm.remote_key_setting_speed_limit_kph == (int16_t)0xFFFF)
//	{
//		proc_comm.remote_key_setting_speed_limit_kph = 50;		//HL_MANDO_DRV_CTRL_VELOCITY_KPH_MAXIMUM_DATA;
//	}
}
