#include "common_ot_util.h"


un_ERR_CODE g_ERR_CODE_Alarm[256];
un_ERR_CODE _err_code[8];
uint8_t _err_code_count = 0;

uint16_t g_ERR_CODE_Alarm_Cnt = 0;
uint8_t g_Err_Level = 0;

//void ErrorCheck_VCU_System(void)
//{
//    //CAN1 ERROR
//    if(DAS_REMOTE_RCV_DATA.IS_READY == false && CMD_CTRL_RCV_RECEIVE.IS_READY == false)
//    {
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Level = 4;
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Code = 1;
//        g_ERR_CODE_Alarm_Cnt++;
//    }
//    //CAN2 ERROR
//    if(HL_INVERTER_FL_RCV_DATA.IS_READY == false && HL_INVERTER_FR_RCV_DATA.IS_READY == false
//        && W7_DBS_FRONT_RCV_DATA.IS_READY == false && W7_EPB_FRONT_RCV_DATA.IS_READY == false
//        && ECU_ECM_RCV_FRONT_DATA.IS_READY == false)
//    {
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Level = 3;
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Code = 2;
//        g_ERR_CODE_Alarm_Cnt++;
//    }
//    //CAN3 ERROR
//    if(HL_INVERTER_RL_RCV_DATA.IS_READY == false && HL_INVERTER_RR_RCV_DATA.IS_READY == false
//        && W7_DBS_REAR_RCV_DATA.IS_READY == false && W7_EPB_REAR_RCV_DATA.IS_READY == false
//        && ECU_ECM_RCV_REAR_DATA.IS_READY == false)
//    {
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Level = 2;
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Code = 3;
//        g_ERR_CODE_Alarm_Cnt++;
//    }
//    //RS232_1 ERROR
//    //if(g_uart1_get_data.count == 0)
//    if(IMU_WT61C_RCV_DATA.IS_READY == false)
//    {
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Level = 0;
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Code = 4;
//        g_ERR_CODE_Alarm_Cnt++;
//    }
//
//    //CAN2,3 ERROR
//    if(HL_INVERTER_FL_RCV_DATA.IS_READY == false && HL_INVERTER_FR_RCV_DATA.IS_READY == false
//        && W7_DBS_FRONT_RCV_DATA.IS_READY == false && W7_EPB_FRONT_RCV_DATA.IS_READY == false
//        && ECU_ECM_RCV_FRONT_DATA.IS_READY == false
//        && HL_INVERTER_RL_RCV_DATA.IS_READY == false && HL_INVERTER_RR_RCV_DATA.IS_READY == false
//        && W7_DBS_REAR_RCV_DATA.IS_READY == false && W7_EPB_REAR_RCV_DATA.IS_READY == false
//        && ECU_ECM_RCV_REAR_DATA.IS_READY == false)
//    {
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Level = 4;
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Code = 10;
//        g_ERR_CODE_Alarm_Cnt++;
//    }
//}
//
//void ErrorCheck_ECU_System(void)
//{
//    //ECU1 ERROR - ECM_STR_FRONT_CTRL
//    if(ECU_ECM_RCV_FRONT_DATA.IS_READY == false)
//    {
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Level = 3;
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Code = 101;
//        g_ERR_CODE_Alarm_Cnt++;
//    }
//    //ECU2 ERROR - ECM_STR_REAR_CTRL
//    if(ECU_ECM_RCV_REAR_DATA.IS_READY == false)
//    {
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Level = 2;
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Code = 102;
//        g_ERR_CODE_Alarm_Cnt++;
//    }
//    //ECU3 ERROR (0103) - BATTERY_CTRL: N/A, not monitored.
//
//    //ECU4 ERROR - USER INTERFACE (DAS_REMOTE signal per error-code specification)
//    if(DAS_REMOTE_RCV_DATA.IS_READY == false)
//    {
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Level = 0;
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Code = 104;
//        g_ERR_CODE_Alarm_Cnt++;
//    }
//    //ECU5 ERROR - ECM_EMB_FRONT_CTRL: both status messages unavailable.
//    if(W7_DBS_FRONT_RCV_DATA.IS_READY == false && W7_EPB_FRONT_RCV_DATA.IS_READY == false)
//    {
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Level = 1;
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Code = 105;
//        g_ERR_CODE_Alarm_Cnt++;
//    }
//    //ECU6 ERROR - ECM_EMB_REAR_CTRL: both status messages unavailable.
//    if(W7_DBS_REAR_RCV_DATA.IS_READY == false && W7_EPB_REAR_RCV_DATA.IS_READY == false)
//    {
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Level = 1;
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Code = 106;
//        g_ERR_CODE_Alarm_Cnt++;
//    }
//
//    //ECU1,2 ERROR - both steering boards unavailable.
//    if(ECU_ECM_RCV_FRONT_DATA.IS_READY == false && ECU_ECM_RCV_REAR_DATA.IS_READY == false)
//    {
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Level = 4;
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Code = 110;
//        g_ERR_CODE_Alarm_Cnt++;
//    }
//    //ECU5,6 ERROR - both EMB boards unavailable.
//    if(W7_DBS_FRONT_RCV_DATA.IS_READY == false && W7_EPB_FRONT_RCV_DATA.IS_READY == false
//        && W7_DBS_REAR_RCV_DATA.IS_READY == false && W7_EPB_REAR_RCV_DATA.IS_READY == false)
//    {
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Level = 4;
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Code = 112;
//        g_ERR_CODE_Alarm_Cnt++;
//    }
//
//    //REMOTE ERROR
//    if(DAS_REMOTE_RCV_DATA.IS_READY == false)
//    {
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Level = 0;
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Code = 200;
//        g_ERR_CODE_Alarm_Cnt++;
//    }
//    //IMU ERROR
//    if(IMU_WT61C_RCV_DATA.IS_READY == false)
//    {
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Level = 0;
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Code = 210;
//        g_ERR_CODE_Alarm_Cnt++;
//    }
//}
//
//void ErrorCheck_Chassis_DrvMot(void)
//{
//    //DRV MOT FL ERROR
//    if(HL_INVERTER_FL_RCV_DATA.IS_READY == false)
//    {
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Level = 1;
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Code = 1000;
//        g_ERR_CODE_Alarm_Cnt++;
//    }
//    if(HL_INVERTER_FL_PAR_DATA.L_HL_ST1_MC2VCU_0x611.CMD.L_HL_ST1_UNDERVOLTAGE_FAULT != false)
//    {
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Level = 1;
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Code = 1001;
//        g_ERR_CODE_Alarm_Cnt++;
//    }
//    if(HL_INVERTER_FL_PAR_DATA.L_HL_ST1_MC2VCU_0x611.CMD.L_HL_ST1_OVERVOLTAGE_FAULT != false)
//    {
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Level = 1;
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Code = 1002;
//        g_ERR_CODE_Alarm_Cnt++;
//    }
//    if(HL_INVERTER_FL_PAR_DATA.L_HL_ST1_MC2VCU_0x611.CMD.L_HL_ST1_MOTOR_STALL != false)
//    {
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Level = 1;
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Code = 1003;
//        g_ERR_CODE_Alarm_Cnt++;
//    }
//    if(HL_INVERTER_FL_PAR_DATA.L_HL_ST1_MC2VCU_0x611.CMD.L_HL_ST1_MOT_HALL_FAULT != false)
//    {
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Level = 1;
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Code = 1004;
//        g_ERR_CODE_Alarm_Cnt++;
//    }
//    if(HL_INVERTER_FL_PAR_DATA.L_HL_ST1_MC2VCU_0x611.CMD.L_HL_ST1_PH_CURRENT_OC_FAULT != false)
//    {
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Level = 1;
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Code = 1005;
//        g_ERR_CODE_Alarm_Cnt++;
//    }
//    if(HL_INVERTER_FL_PAR_DATA.L_HL_ST1_MC2VCU_0x611.CMD.L_HL_ST1_MOTOR_OVERHEAT_FAULT != false)
//    {
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Level = 1;
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Code = 1006;
//        g_ERR_CODE_Alarm_Cnt++;
//    }
//    if(HL_INVERTER_FL_PAR_DATA.L_HL_ST1_MC2VCU_0x611.CMD.L_HL_ST1_CTRL_OVERHEAT_FAULT != false)
//    {
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Level = 1;
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Code = 1007;
//        g_ERR_CODE_Alarm_Cnt++;
//    }
//
//    //DRV MOT FR ERROR
//    if(HL_INVERTER_FR_RCV_DATA.IS_READY == false)
//    {
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Level = 1;
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Code = 1100;
//        g_ERR_CODE_Alarm_Cnt++;
//    }
//    if(HL_INVERTER_FR_PAR_DATA.R_HL_ST1_MC2VCU_0x661.CMD.R_HL_ST1_UNDERVOLTAGE_FAULT != false)
//    {
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Level = 1;
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Code = 1101;
//        g_ERR_CODE_Alarm_Cnt++;
//    }
//    if(HL_INVERTER_FR_PAR_DATA.R_HL_ST1_MC2VCU_0x661.CMD.R_HL_ST1_OVERVOLTAGE_FAULT != false)
//    {
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Level = 1;
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Code = 1102;
//        g_ERR_CODE_Alarm_Cnt++;
//    }
//    if(HL_INVERTER_FR_PAR_DATA.R_HL_ST1_MC2VCU_0x661.CMD.R_HL_ST1_MOTOR_STALL != false)
//    {
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Level = 1;
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Code = 1103;
//        g_ERR_CODE_Alarm_Cnt++;
//    }
//    if(HL_INVERTER_FR_PAR_DATA.R_HL_ST1_MC2VCU_0x661.CMD.R_HL_ST1_MOT_HALL_FAULT != false)
//    {
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Level = 1;
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Code = 1104;
//        g_ERR_CODE_Alarm_Cnt++;
//    }
//    if(HL_INVERTER_FR_PAR_DATA.R_HL_ST1_MC2VCU_0x661.CMD.R_HL_ST1_PH_CURRENT_OC_FAULT != false)
//    {
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Level = 1;
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Code = 1105;
//        g_ERR_CODE_Alarm_Cnt++;
//    }
//    if(HL_INVERTER_FR_PAR_DATA.R_HL_ST1_MC2VCU_0x661.CMD.R_HL_ST1_MOTOR_OVERHEAT_FAULT != false)
//    {
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Level = 1;
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Code = 1106;
//        g_ERR_CODE_Alarm_Cnt++;
//    }
//    if(HL_INVERTER_FR_PAR_DATA.R_HL_ST1_MC2VCU_0x661.CMD.R_HL_ST1_CTRL_OVERHEAT_FAULT != false)
//    {
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Level = 1;
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Code = 1107;
//        g_ERR_CODE_Alarm_Cnt++;
//    }
//
//    //DRV MOT RL ERROR
//    if(HL_INVERTER_RL_RCV_DATA.IS_READY == false)
//    {
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Level = 1;
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Code = 1200;
//        g_ERR_CODE_Alarm_Cnt++;
//    }
//    if(HL_INVERTER_RL_PAR_DATA.L_HL_ST1_MC2VCU_0x611.CMD.L_HL_ST1_UNDERVOLTAGE_FAULT != false)
//    {
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Level = 1;
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Code = 1201;
//        g_ERR_CODE_Alarm_Cnt++;
//    }
//    if(HL_INVERTER_RL_PAR_DATA.L_HL_ST1_MC2VCU_0x611.CMD.L_HL_ST1_OVERVOLTAGE_FAULT != false)
//    {
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Level = 1;
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Code = 1202;
//        g_ERR_CODE_Alarm_Cnt++;
//    }
//    if(HL_INVERTER_RL_PAR_DATA.L_HL_ST1_MC2VCU_0x611.CMD.L_HL_ST1_MOTOR_STALL != false)
//    {
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Level = 1;
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Code = 1203;
//        g_ERR_CODE_Alarm_Cnt++;
//    }
//    if(HL_INVERTER_RL_PAR_DATA.L_HL_ST1_MC2VCU_0x611.CMD.L_HL_ST1_MOT_HALL_FAULT != false)
//    {
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Level = 1;
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Code = 1204;
//        g_ERR_CODE_Alarm_Cnt++;
//    }
//    if(HL_INVERTER_RL_PAR_DATA.L_HL_ST1_MC2VCU_0x611.CMD.L_HL_ST1_PH_CURRENT_OC_FAULT != false)
//    {
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Level = 1;
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Code = 1205;
//        g_ERR_CODE_Alarm_Cnt++;
//    }
//    if(HL_INVERTER_RL_PAR_DATA.L_HL_ST1_MC2VCU_0x611.CMD.L_HL_ST1_MOTOR_OVERHEAT_FAULT != false)
//    {
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Level = 1;
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Code = 1206;
//        g_ERR_CODE_Alarm_Cnt++;
//    }
//    if(HL_INVERTER_RL_PAR_DATA.L_HL_ST1_MC2VCU_0x611.CMD.L_HL_ST1_CTRL_OVERHEAT_FAULT != false)
//    {
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Level = 1;
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Code = 1207;
//        g_ERR_CODE_Alarm_Cnt++;
//    }
//
//    //DRV MOT RR ERROR
//    if(HL_INVERTER_RR_RCV_DATA.IS_READY == false)
//    {
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Level = 1;
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Code = 1300;
//        g_ERR_CODE_Alarm_Cnt++;
//    }
//    if(HL_INVERTER_RR_PAR_DATA.R_HL_ST1_MC2VCU_0x661.CMD.R_HL_ST1_UNDERVOLTAGE_FAULT != false)
//    {
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Level = 1;
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Code = 1301;
//        g_ERR_CODE_Alarm_Cnt++;
//    }
//    if(HL_INVERTER_RR_PAR_DATA.R_HL_ST1_MC2VCU_0x661.CMD.R_HL_ST1_OVERVOLTAGE_FAULT != false)
//    {
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Level = 1;
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Code = 1302;
//        g_ERR_CODE_Alarm_Cnt++;
//    }
//    if(HL_INVERTER_RR_PAR_DATA.R_HL_ST1_MC2VCU_0x661.CMD.R_HL_ST1_MOTOR_STALL != false)
//    {
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Level = 1;
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Code = 1303;
//        g_ERR_CODE_Alarm_Cnt++;
//    }
//    if(HL_INVERTER_RR_PAR_DATA.R_HL_ST1_MC2VCU_0x661.CMD.R_HL_ST1_MOT_HALL_FAULT != false)
//    {
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Level = 1;
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Code = 1304;
//        g_ERR_CODE_Alarm_Cnt++;
//    }
//    if(HL_INVERTER_RR_PAR_DATA.R_HL_ST1_MC2VCU_0x661.CMD.R_HL_ST1_PH_CURRENT_OC_FAULT != false)
//    {
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Level = 1;
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Code = 1305;
//        g_ERR_CODE_Alarm_Cnt++;
//    }
//    if(HL_INVERTER_RR_PAR_DATA.R_HL_ST1_MC2VCU_0x661.CMD.R_HL_ST1_MOTOR_OVERHEAT_FAULT != false)
//    {
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Level = 1;
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Code = 1306;
//        g_ERR_CODE_Alarm_Cnt++;
//    }
//    if(HL_INVERTER_RR_PAR_DATA.R_HL_ST1_MC2VCU_0x661.CMD.R_HL_ST1_CTRL_OVERHEAT_FAULT != false)
//    {
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Level = 1;
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Code = 1307;
//        g_ERR_CODE_Alarm_Cnt++;
//    }
//}
//void ErrorCheck_Chassis_Steer(void)
//{
//    uint8_t steer_fl_error = ECU_ECM_PARSING_FRONT_DATA.ECM_ECU_MAIN_DEV_ST_0x510.CMD.ECM_L_Sync == false;
//    uint8_t steer_fr_error = ECU_ECM_PARSING_FRONT_DATA.ECM_ECU_MAIN_DEV_ST_0x510.CMD.ECM_R_Sync == false;
//    uint8_t steer_rl_error = ECU_ECM_PARSING_REAR_DATA.ECM_ECU_MAIN_DEV_ST_0x510.CMD.ECM_L_Sync == false;
//    uint8_t steer_rr_error = ECU_ECM_PARSING_REAR_DATA.ECM_ECU_MAIN_DEV_ST_0x510.CMD.ECM_R_Sync == false;
//    //A failed channel on each axle prevents both steering fallback modes.
//    if((steer_fl_error || steer_fr_error) && (steer_rl_error || steer_rr_error))
//    {
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Level = 4;
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Code = 1900;
//        g_ERR_CODE_Alarm_Cnt++;
//        return;
//    }
//
//    //ECM STR FL ERROR
//    if(steer_fl_error)
//    {
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Level = 3;
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Code = 1500;
//        g_ERR_CODE_Alarm_Cnt++;
//    }
//    //ECM STR FR ERROR
//    if(steer_fr_error)
//    {
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Level = 3;
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Code = 1600;
//        g_ERR_CODE_Alarm_Cnt++;
//    }
//    //ECM STR RL ERROR
//    if(steer_rl_error)
//    {
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Level = 2;
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Code = 1700;
//        g_ERR_CODE_Alarm_Cnt++;
//    }
//    //ECM STR RR ERROR
//    if(steer_rr_error)
//    {
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Level = 2;
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Code = 1800;
//        g_ERR_CODE_Alarm_Cnt++;
//    }
//}
//void ErrorCheck_Chassis_Brake(void)
//{
//    uint8_t brake_fl_error = W7_DBS_FRONT_PAR_DATA.DBS_STATUS_0x142.CMD.L_SystemStatus == false;
//    uint8_t brake_fr_error = W7_DBS_FRONT_PAR_DATA.DBS_STATUS_0x142.CMD.R_SystemStatus == false;
//    uint8_t brake_rl_error = W7_DBS_REAR_PAR_DATA.DBS_STATUS_0x142.CMD.L_SystemStatus == false;
//    uint8_t brake_rr_error = W7_DBS_REAR_PAR_DATA.DBS_STATUS_0x142.CMD.R_SystemStatus == false;
//    uint8_t brake_error_count = brake_fl_error + brake_fr_error + brake_rl_error + brake_rr_error;
//
//    //Three or more failures use the combined level instead of single-channel levels.
//    if(brake_error_count >= 3)
//    {
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Level = 4;
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Code = 2400;
//        g_ERR_CODE_Alarm_Cnt++;
//        return;
//    }
//
//    //ECM EMB FL ERROR
//    if(brake_fl_error)
//    {
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Level = 1;
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Code = 2000;
//        g_ERR_CODE_Alarm_Cnt++;
//    }
//    //ECM EMB FR ERROR
//    if(brake_fr_error)
//    {
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Level = 1;
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Code = 2100;
//        g_ERR_CODE_Alarm_Cnt++;
//    }
//    //ECM EMB RL ERROR
//    if(brake_rl_error)
//    {
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Level = 1;
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Code = 2200;
//        g_ERR_CODE_Alarm_Cnt++;
//    }
//    //ECM EMB RR ERROR
//    if(brake_rr_error)
//    {
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Level = 1;
//        g_ERR_CODE_Alarm[g_ERR_CODE_Alarm_Cnt].CMD.Err_Code = 2300;
//        g_ERR_CODE_Alarm_Cnt++;
//    }
//}





void Sort_ERR_CODE(void)
{
    uint16_t output_capacity = sizeof(_err_code) / sizeof(_err_code[0]);
    uint16_t input_capacity = sizeof(g_ERR_CODE_Alarm) / sizeof(g_ERR_CODE_Alarm[0]);
    uint8_t level_mask = 0;
    uint8_t max_level = 0;

    _err_code_count = 0;
    proc_comm.total_Err_Level = 0;
    for(uint16_t i = 0; i < output_capacity; i++)
    {
        _err_code[i].b16 = 0;
    }

    for(uint16_t i = 0; i < g_ERR_CODE_Alarm_Cnt && i < input_capacity; i++)
    {
        uint8_t level = g_ERR_CODE_Alarm[i].CMD.Err_Level;
        level_mask |= (uint8_t)(1U << level);
        if(level > max_level)
        {
            max_level = level;
        }
    }

    uint8_t has_level_4 = (level_mask & (1U << 4)) != 0;
    uint8_t has_mixed_warning = (level_mask & (1U << 2)) != 0 && (level_mask & (1U << 3)) != 0;
    uint8_t has_warning = (level_mask & ((1U << 3) | (1U << 2) | (1U << 1))) != 0;
    for(uint16_t i = 0; i < g_ERR_CODE_Alarm_Cnt && i < input_capacity; i++)
    {
        uint8_t level = g_ERR_CODE_Alarm[i].CMD.Err_Level;
        if(has_level_4)
        {
            if(level != 4) { continue; }
        }
        else if(has_mixed_warning)
        {
            if(level != 2 && level != 3) { continue; }
        }
        else if(has_warning)
        {
            if(level < 1 || level > 3) { continue; }
        }
        else if(level != 0)
        {
            continue;
        }

        //Order by descending level, then descending error number within each level.
        uint16_t position = 0;
        while(position < _err_code_count
            && (_err_code[position].CMD.Err_Level > level
                || (_err_code[position].CMD.Err_Level == level
                    && _err_code[position].CMD.Err_Code >= g_ERR_CODE_Alarm[i].CMD.Err_Code)))
        {
            position++;
        }
        if(position >= output_capacity)
        {
            continue;
        }
        if(_err_code_count < output_capacity)
        {
            _err_code_count++;
        }
        for(uint16_t j = _err_code_count - 1; j > position; j--)
        {
            _err_code[j].b16 = _err_code[j - 1].b16;
        }
        _err_code[position].b16 = g_ERR_CODE_Alarm[i].b16;
    }

    //When levels 2 and 3 combine into level 4, display a cause from each level.
    //An actual level-4 error still excludes all lower-level entries.
    if(!has_level_4 && has_mixed_warning)
    {
        uint8_t warning_count[4] = {0};
        for(uint16_t i = 0; i < _err_code_count; i++)
        {
            uint8_t level = _err_code[i].CMD.Err_Level;
            if(level == 2 || level == 3) { warning_count[level]++; }
        }

        for(uint8_t required_level = 2; required_level <= 3; required_level++)
        {
            if(warning_count[required_level] != 0) { continue; }

            uint16_t best_index = input_capacity;
            for(uint16_t i = 0; i < g_ERR_CODE_Alarm_Cnt && i < input_capacity; i++)
            {
                if(g_ERR_CODE_Alarm[i].CMD.Err_Level == required_level
                    && (best_index == input_capacity
                        || g_ERR_CODE_Alarm[i].CMD.Err_Code > g_ERR_CODE_Alarm[best_index].CMD.Err_Code))
                {
                    best_index = i;
                }
            }
            if(best_index == input_capacity) { continue; }

            //Replace the lowest-priority entry, preserving the other level's last entry.
            for(uint16_t i = _err_code_count; i > 0; i--)
            {
                uint8_t level = _err_code[i - 1].CMD.Err_Level;
                if((level == 2 || level == 3) && warning_count[level] == 1) { continue; }

                if(level == 2 || level == 3) { warning_count[level]--; }
                _err_code[i - 1].b16 = g_ERR_CODE_Alarm[best_index].b16;
                warning_count[required_level]++;
                break;
            }
        }

        //Restore descending level/code order after inserting the required causes.
        for(uint16_t i = 1; i < _err_code_count; i++)
        {
            un_ERR_CODE selected;
            selected.b16 = _err_code[i].b16;
            uint16_t position = i;
            while(position > 0
                && (_err_code[position - 1].CMD.Err_Level < selected.CMD.Err_Level
                    || (_err_code[position - 1].CMD.Err_Level == selected.CMD.Err_Level
                        && _err_code[position - 1].CMD.Err_Code < selected.CMD.Err_Code)))
            {
                _err_code[position].b16 = _err_code[position - 1].b16;
                position--;
            }
            _err_code[position].b16 = selected.b16;
        }
    }

    //Resolve the final level using every collected error, including omitted codes.
    if((level_mask & (1U << 4)) != 0)
    {
        proc_comm.total_Err_Level = 4;
    }
    else if((level_mask & (1U << 2)) != 0 && (level_mask & (1U << 3)) != 0)
    {
        proc_comm.total_Err_Level = 4;
    }
    else
    {
        proc_comm.total_Err_Level = max_level;
    }
    g_Err_Level = proc_comm.total_Err_Level;
}

#define ERR_CODE_CYCLE_INTERVAL_MS (2000U)
static uint32_t _err_code_cycle_tick = 0;
static uint8_t _err_code_cycle_ready = 0;

void Cycle_ERR_CODE(void)
{
    uint32_t now = HAL_GetTick();
    uint8_t capacity = sizeof(_err_code) / sizeof(_err_code[0]);
    uint8_t count = _err_code_count < capacity ? _err_code_count : capacity;

    if(count == 0)
    {
        proc_comm.err_code.b16 = 0;
        _err_code_cycle_ready = 0;
        _err_code_cycle_tick = now;
        return;
    }
    if(_err_code_cycle_ready == 0)
    {
        proc_comm.err_code.b16 = _err_code[0].b16;
        _err_code_cycle_ready = 1;
        _err_code_cycle_tick = now;
        return;
    }

    //Find the displayed value again, since sorting can change its array position.
    uint8_t current = 0;
    while(current < count
        && (_err_code[current].CMD.Err_Code != proc_comm.err_code.CMD.Err_Code
            || _err_code[current].CMD.Err_Level != proc_comm.err_code.CMD.Err_Level))
    {
        current++;
    }
    if(current == count)
    {
        proc_comm.err_code.b16 = _err_code[0].b16;
        _err_code_cycle_tick = now;
        return;
    }

    if(count == 1)
    {
        proc_comm.err_code.b16 = _err_code[0].b16;
        _err_code_cycle_tick = now;
        return;
    }
    if((uint32_t)(now - _err_code_cycle_tick) < ERR_CODE_CYCLE_INTERVAL_MS)
    {
        return;
    }

    //Skip equal entries so each interval selects a different active error.
    for(uint8_t offset = 1; offset < count; offset++)
    {
        uint8_t next = (current + offset) % count;
        if(_err_code[next].CMD.Err_Code != proc_comm.err_code.CMD.Err_Code
            || _err_code[next].CMD.Err_Level != proc_comm.err_code.CMD.Err_Level)
        {
            proc_comm.err_code.b16 = _err_code[next].b16;
            break;
        }
    }
    _err_code_cycle_tick = now;
}

void Processor_ERR_CODE(void)
{
    uint16_t err_cnt = 0;
    for(err_cnt = 0; err_cnt < 256; err_cnt++)
    {
        g_ERR_CODE_Alarm[err_cnt].b16 = 0;
    }
    g_ERR_CODE_Alarm_Cnt = 0;
    g_Err_Level = 0;

//	ErrorCheck_VCU_System();
//    ErrorCheck_ECU_System();
//	ErrorCheck_Chassis_DrvMot();
//	ErrorCheck_Chassis_Steer();
//	ErrorCheck_Chassis_Brake();

    Sort_ERR_CODE();
    Cycle_ERR_CODE();
}



