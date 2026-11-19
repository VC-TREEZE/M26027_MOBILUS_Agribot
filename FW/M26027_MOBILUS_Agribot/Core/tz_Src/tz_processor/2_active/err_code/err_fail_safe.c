#include "common_ot_util.h"

//
//#define ERR_WARNING_BRAKE_SPEED_MPS       (proc_comm.vcu_ctrl_priority == 2 ? (CMD_CTRL_RCV_PARSING.VCU_CTRL_MD_CMD_0x100.CMD.DrvMot_Speed_Limit + 0.5) : proc_comm.remote_key_setting_speed_limit_kph)
//#define ERR_WARNING_BRAKE_CONFIRM_MS      (1000U)
//#define ERR_WARNING_BRAKE_STEP_MS         (100U)
//#define ERR_WARNING_BRAKE_STEP_PERCENT    (2U)
//
//// 0: idle, 1: confirming continuous overspeed, 2: ramping brake demand.
//static uint8_t _warning_brake_state = 0;
//static uint32_t _warning_overspeed_tick = 0;
//static uint32_t _warning_brake_step_tick = 0;
//static uint16_t _warning_cmd_brake = 0;
//static double _warning_remote_brake = 0.0;
//
//static void Reset_ERR_WARNING_BRAKE(void)
//{
//    _warning_brake_state = 0;
//    _warning_overspeed_tick = 0;
//    _warning_brake_step_tick = 0;
//    _warning_cmd_brake = 0;
//    _warning_remote_brake = 0.0;
//}
//
//static void Processor_ERR_WARNING_BRAKE(void)
//{
//    double mt_FL_spd = HL_MANDO_DRV_RPM_TO_VEHICLE_SPEED_MPS(HL_INVERTER_FL_PAR_DATA.L_HL_ST2_MC2VCU_0x612.CMD.L_HL_ST2_RPM,
//                                                         HL_INVERTER_FL_PAR_DATA.L_HL_ST1_MC2VCU_0x611.CMD.L_HL_ST1_GEAR);
//    double mt_FR_spd = HL_MANDO_DRV_RPM_TO_VEHICLE_SPEED_MPS(HL_INVERTER_FR_PAR_DATA.R_HL_ST2_MC2VCU_0x662.CMD.R_HL_ST2_RPM,
//                                                         HL_INVERTER_FR_PAR_DATA.R_HL_ST1_MC2VCU_0x661.CMD.R_HL_ST1_GEAR);
//    double mt_RL_spd = HL_MANDO_DRV_RPM_TO_VEHICLE_SPEED_MPS(HL_INVERTER_RL_PAR_DATA.L_HL_ST2_MC2VCU_0x612.CMD.L_HL_ST2_RPM,
//                                                         HL_INVERTER_RL_PAR_DATA.L_HL_ST1_MC2VCU_0x611.CMD.L_HL_ST1_GEAR);
//    double mt_RR_spd = HL_MANDO_DRV_RPM_TO_VEHICLE_SPEED_MPS(HL_INVERTER_RR_PAR_DATA.R_HL_ST2_MC2VCU_0x662.CMD.R_HL_ST2_RPM,
//                                                         HL_INVERTER_RR_PAR_DATA.R_HL_ST1_MC2VCU_0x661.CMD.R_HL_ST1_GEAR);
//
//
//    if(!(fabs(mt_FL_spd) >= ERR_WARNING_BRAKE_SPEED_MPS || fabs(mt_FR_spd) >= ERR_WARNING_BRAKE_SPEED_MPS
//        || fabs(mt_RL_spd) >= ERR_WARNING_BRAKE_SPEED_MPS || fabs(mt_RR_spd) >= ERR_WARNING_BRAKE_SPEED_MPS))
//    {
//        Reset_ERR_WARNING_BRAKE();
//        return;
//    }
//
//    // Retain acceleration inhibition while overspeed is being confirmed.
//    CMD_CTRL_RCV_PARSING.VCU_CTRL_MD_CMD_0x100.CMD.DrvMot_Throttle = 0;
//    CMD_CTRL_RCV_PARSING.VCU_CTRL_MD_CMD_0x100.CMD.DrvMot_Speed = 0;
//    proc_comm.remote_key_thr_acc = 0;
//
//    uint32_t now = HAL_GetTick();
//    if(_warning_brake_state == 0)
//    {
//        _warning_brake_state = 1;
//        _warning_overspeed_tick = now;
//    }
//    if(_warning_brake_state == 1)
//    {
//        if((uint32_t)(now - _warning_overspeed_tick) < ERR_WARNING_BRAKE_CONFIRM_MS) { return; }
//        _warning_brake_state = 2;
//        // Apply the first 2% step as soon as the one-second confirmation finishes.
//        _warning_brake_step_tick = now - ERR_WARNING_BRAKE_STEP_MS;
//    }
//
//    if((uint32_t)(now - _warning_brake_step_tick) >= ERR_WARNING_BRAKE_STEP_MS)
//    {
//        // Ramp from the greater of the retained demand and the current operator input.
//        uint16_t cmd_brake = CMD_CTRL_RCV_PARSING.VCU_CTRL_MD_CMD_0x100.CMD.Brake_Pressure;
//        double remote_brake = proc_comm.remote_key_thr_brk;

//        if(cmd_brake > _warning_cmd_brake) { _warning_cmd_brake = cmd_brake; }
//        if(remote_brake > _warning_remote_brake) { _warning_remote_brake = remote_brake; }

//        _warning_cmd_brake = _warning_cmd_brake < 1000U - ERR_WARNING_BRAKE_STEP_PERCENT * 10U
//            ? _warning_cmd_brake + ERR_WARNING_BRAKE_STEP_PERCENT * 10U : 1000U;
//        _warning_remote_brake = _warning_remote_brake < 100.0 - ERR_WARNING_BRAKE_STEP_PERCENT
//            ? _warning_remote_brake + ERR_WARNING_BRAKE_STEP_PERCENT : 100.0;
//        // Do not combine missed intervals into a sudden brake jump after a long loop gap.
//        _warning_brake_step_tick = now;
//    }
//
//    // Reapply between steps: newly parsed commands must not erase the retained ramp.
//    if(CMD_CTRL_RCV_PARSING.VCU_CTRL_MD_CMD_0x100.CMD.Brake_Pressure < _warning_cmd_brake)
//    {
//        CMD_CTRL_RCV_PARSING.VCU_CTRL_MD_CMD_0x100.CMD.Brake_Pressure = _warning_cmd_brake;
//    }
//    if(proc_comm.remote_key_thr_brk < _warning_remote_brake)
//    {
//        proc_comm.remote_key_thr_brk = _warning_remote_brake;
//    }
//}

void Processor_ERR_FAIL_SAFE(void)
{
//    //리모컨 설정 모드 &  차량제어권
//    if(proc_comm.remote_key_setting_mode && proc_comm.vcu_ctrl_priority == 1)
//    {
//        Reset_ERR_WARNING_BRAKE();
//        return;
//    }

//	//알림 상태 또는 주행 금지 상태
//    if(proc_comm.total_Err_Level < 1 || proc_comm.total_Err_Level > 3)
//    {
//        //Reset_ERR_WARNING_BRAKE();	// 위험 정지 시퀀스 초기화
//    }

	//// 리모컨 설정 값
//    //Flash_Variable_read(&PAGE_0_MAX_SPD_KpH, (uint8_t *)(&proc_comm.remote_key_setting_speed_limit_kph));
//    if(proc_comm.remote_key_setting_speed_limit_kph == (int16_t)0xFFFF)
//    {
//        proc_comm.remote_key_setting_speed_limit_kph = HL_MANDO_DRV_CTRL_VELOCITY_KPH_MAXIMUM_DATA;
//    }

	// 오류 레벨 처리
//    switch(proc_comm.total_Err_Level)
//    {
//        case 4: // Handle emergency fail-safe actions
//            {
//                CMD_CTRL_RCV_PARSING.VCU_CTRL_MD_CMD_0x100.CMD.DrvMot_Throttle = 0;
//                CMD_CTRL_RCV_PARSING.VCU_CTRL_MD_CMD_0x100.CMD.DrvMot_Speed = 0;
//                proc_comm.remote_key_thr_acc = 0;
//
//                CMD_CTRL_RCV_PARSING.VCU_CTRL_MD_CMD_0x100.CMD.DrvMot_Gear =
//                    CMD_CTRL_RCV_PARSING.VCU_CTRL_MD_CMD_0x100.CMD.DrvMot_Gear == 0 ? 0 : 2;    // 0:P, 2:N
//                proc_comm.remote_key_gear_cmd = 2;
//
//                CMD_CTRL_RCV_PARSING.VCU_CTRL_MD_CMD_0x100.CMD.DrvMot_Speed_Limit = 0;
//                proc_comm.remote_key_setting_speed_limit_kph = 0;
//
//                double mt_FL_spd = HL_MANDO_DRV_RPM_TO_VEHICLE_SPEED_MPS(HL_INVERTER_FL_PAR_DATA.L_HL_ST2_MC2VCU_0x612.CMD.L_HL_ST2_RPM,
//													                    HL_INVERTER_FL_PAR_DATA.L_HL_ST1_MC2VCU_0x611.CMD.L_HL_ST1_GEAR);
//                double mt_FR_spd = HL_MANDO_DRV_RPM_TO_VEHICLE_SPEED_MPS(HL_INVERTER_FR_PAR_DATA.R_HL_ST2_MC2VCU_0x662.CMD.R_HL_ST2_RPM,
//                                                                        HL_INVERTER_FR_PAR_DATA.R_HL_ST1_MC2VCU_0x661.CMD.R_HL_ST1_GEAR);
//                double mt_RL_spd = HL_MANDO_DRV_RPM_TO_VEHICLE_SPEED_MPS(HL_INVERTER_RL_PAR_DATA.L_HL_ST2_MC2VCU_0x612.CMD.L_HL_ST2_RPM,
//                                                                        HL_INVERTER_RL_PAR_DATA.L_HL_ST1_MC2VCU_0x611.CMD.L_HL_ST1_GEAR);
//                double mt_RR_spd = HL_MANDO_DRV_RPM_TO_VEHICLE_SPEED_MPS(HL_INVERTER_RR_PAR_DATA.R_HL_ST2_MC2VCU_0x662.CMD.R_HL_ST2_RPM,
//                                                                        HL_INVERTER_RR_PAR_DATA.R_HL_ST1_MC2VCU_0x661.CMD.R_HL_ST1_GEAR);
//
//                if(fabs(mt_FL_spd) > 1 || fabs(mt_FR_spd) > 1
//                    || fabs(mt_RL_spd) > 1 || fabs(mt_RR_spd) > 1)		// 1m/s -> 3.6km/h 이상이면 브레이크
//                {
//                    CMD_CTRL_RCV_PARSING.VCU_CTRL_MD_CMD_0x100.CMD.Brake_Pressure = 1000;   // F(0.1)    0~100.0
//                    proc_comm.remote_key_thr_brk = 100.0; // 0~100.0
//                }
//            }
//            break;
//        case 3: // Handle warning level 3 fail-safe actions
//            {
//                // TODO: 주행 중 조향각이 10도를 넘으면 기존 모드가 유지됨. Rear Only 안전 전환 절차 보완은 보류.
//                CMD_CTRL_RCV_PARSING.VCU_CTRL_MD_CMD_0x100.CMD.StrCtrl_Mode = 1;  //Steer Mode : 1(Rear)
//                proc_comm.remote_key_steer_md_cmd = 1;  //Steer Mode : 1(Rear)
//
//                CMD_CTRL_RCV_PARSING.VCU_CTRL_MD_CMD_0x100.CMD.DrvMot_Speed_Limit = CMD_CTRL_RCV_PARSING.VCU_CTRL_MD_CMD_0x100.CMD.DrvMot_Speed_Limit < 10 ?
//                    CMD_CTRL_RCV_PARSING.VCU_CTRL_MD_CMD_0x100.CMD.DrvMot_Speed_Limit : 10 ;     // F(0.1)   0~1000 -> 0~100.0
//                proc_comm.remote_key_setting_speed_limit_kph = proc_comm.remote_key_setting_speed_limit_kph < 3 ?
//                    proc_comm.remote_key_setting_speed_limit_kph : 3;
//
//                Processor_ERR_WARNING_BRAKE();
//            }
//            break;
//        case 2: // Handle warning level 2 fail-safe actions
//            {
//                // TODO: 주행 중 조향각이 10도를 넘으면 기존 모드가 유지됨. Front Only 안전 전환 절차 보완은 보류.
//                CMD_CTRL_RCV_PARSING.VCU_CTRL_MD_CMD_0x100.CMD.StrCtrl_Mode = 0;  //Steer Mode : 0(Front)
//                proc_comm.remote_key_steer_md_cmd = 0;  //Steer Mode : 0(Front)
//
//                CMD_CTRL_RCV_PARSING.VCU_CTRL_MD_CMD_0x100.CMD.DrvMot_Speed_Limit = CMD_CTRL_RCV_PARSING.VCU_CTRL_MD_CMD_0x100.CMD.DrvMot_Speed_Limit < 10 ?
//                    CMD_CTRL_RCV_PARSING.VCU_CTRL_MD_CMD_0x100.CMD.DrvMot_Speed_Limit : 10 ;     // F(0.1)   0~1000 -> 0~100.0
//                proc_comm.remote_key_setting_speed_limit_kph = proc_comm.remote_key_setting_speed_limit_kph < 3 ?
//                    proc_comm.remote_key_setting_speed_limit_kph : 3;
//
//                Processor_ERR_WARNING_BRAKE();
//            }
//            break;
//        case 1: // Handle warning level 1 fail-safe actions
//            {
//                CMD_CTRL_RCV_PARSING.VCU_CTRL_MD_CMD_0x100.CMD.DrvMot_Speed_Limit = CMD_CTRL_RCV_PARSING.VCU_CTRL_MD_CMD_0x100.CMD.DrvMot_Speed_Limit < 10 ?
//                    CMD_CTRL_RCV_PARSING.VCU_CTRL_MD_CMD_0x100.CMD.DrvMot_Speed_Limit : 10 ;     // F(0.1)   0~1000 -> 0~100.0
//                proc_comm.remote_key_setting_speed_limit_kph = proc_comm.remote_key_setting_speed_limit_kph < 3 ?
//                    proc_comm.remote_key_setting_speed_limit_kph : 10;
//
//                Processor_ERR_WARNING_BRAKE();
//            }
//            break;
//        case 0: // Handle no warning or informational level actions
//            {
//
//            }
//            break;
//    }
}



