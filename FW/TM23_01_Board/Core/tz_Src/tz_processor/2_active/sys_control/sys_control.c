#include "sys_control.h"

//SLEEP MODE
void SystemClock_Config(void);

//double Enter_StopMode_tick = 0;
//void Enter_StopMode(void)
//{
//    double diff_tm = 0;
//    if(Enter_StopMode_tick == 0)
//    {
//        Enter_StopMode_tick = HAL_GetTick();
//
//        /* IGN OFF */
//        GPIO_WritePin(DRV_MOT_IGN_OUTPUT, IO_OUTPUT_LOW);
//        GPIO_WritePin(IGNITION_OUTPUT, IO_OUTPUT_LOW);
//    }
//    else
//    {
//        diff_tm = CAL_DIFF_TIMER_TICK(Enter_StopMode_tick, HAL_GetTick());
//        if(diff_tm < 1000)
//        {
//            return;
//        }
//        else
//        {
//#if (PROJECT_PROC_MODE == PROC_MODE_RUN)
//            HAL_SuspendTick();
//
//            HAL_PWR_EnterSTOPMode(PWR_LOWPOWERREGULATOR_ON, PWR_STOPENTRY_WFI);
//
//            /* Wake-up 이후 */
//            SystemClock_Config();
//            HAL_ResumeTick();
//
//            HAL_Delay(200);
//
//            SW_RESET();
//#elif (PROJECT_PROC_MODE == PROC_MODE_DEBUG)
//#endif
//        }
//    }
//}
//
//double ign_str_time_tick = 0;
//void Check_Ignition(void)               //Switch Type : Tact
//{
//    proc_comm.ignition_cmd = 1;
//    proc_comm.bat_ign_cmd = 1;
//
//    // uint8_t main_ign = GPIO_ReadPin(IGNITION_SWITCH);
//    // double diff_tm = 0;
//    // if(main_ign == GPIO_PIN_SET)
//    // {
//    //     if(proc_comm.ignition_cmd != 1)
//    //     {
//    //         GPIO_WritePin(IGNITION_OUTPUT, IO_OUTPUT_HIGH);
//    //         proc_comm.ignition_cmd = 1;
//    //         proc_comm.bat_ign_cmd = 0;
//    //         Enter_StopMode_tick = 0;
//    //         ign_str_time_tick = HAL_GetTick();
//    //     }
//
//    //     if(proc_comm.bat_ign_cmd == 0)
//    //     {
//    //         diff_tm = CAL_DIFF_TIMER_TICK(ign_str_time_tick, HAL_GetTick());
//    //         if(diff_tm > 500)
//    //         {
//    //             ign_str_time_tick = HAL_GetTick();
//    //             proc_comm.bat_ign_cmd = 1;
//    //         }
//    //     }
//    //     else
//    //     {
//    //         diff_tm = CAL_DIFF_TIMER_TICK(ign_str_time_tick, HAL_GetTick());
//    //         if(diff_tm > 15000)
//    //         {
//    //             GPIO_WritePin(DRV_MOT_IGN_OUTPUT, IO_OUTPUT_HIGH);
//    //         }
//    //     }
//
//    // }
//    // else
//    // {
//    //     // uint8_t epb_fl_st = W7_EPB_FRONT_PARSING_DATA.EPB_STATUS_0x376.CMD.EPB_FINAL_STATES_L;
//    //     // uint8_t epb_fr_st = W7_EPB_FRONT_PARSING_DATA.EPB_STATUS_0x376.CMD.EPB_FINAL_STATES_R;
//    //     uint8_t epb_rl_st = W7_EPB_REAR_PARSING_DATA.EPB_STATUS_0x376.CMD.EPB_FINAL_STATES_L;
//    //     uint8_t epb_rr_st = W7_EPB_REAR_PARSING_DATA.EPB_STATUS_0x376.CMD.EPB_FINAL_STATES_R;
//
//    //     proc_comm.vcu_ctrl_priority = 0;
//    //     proc_comm.vcu_ctrl_mode = 0;
//    //     proc_comm.bat_ign_cmd = 0;
//
//    // 	if(W7_EPB_REAR_RCV_DATA.IS_RD_EPB_STATUS_0x376 != true)
//    // 	{
//    // 		epb_rl_st = 1;
//    // 		epb_rr_st = 1;
//    // 	}
//
//    //     if(proc_comm.is_drv_mt_fl_busy_state == true
//    //         || proc_comm.is_drv_mt_fr_busy_state == true
//    //         || proc_comm.is_drv_mt_rl_busy_state == true
//    //         || proc_comm.is_drv_mt_rr_busy_state == true)
//    //     {
//    //         proc_comm.vcu_brake_press_target = proc_comm.vcu_brake_press_target > 10 ? proc_comm.vcu_brake_press_target : 10;  // 10%
//    //     }
//    //     else if(epb_rl_st != 1 || epb_rr_st != 1)
//    //     {
//    //         proc_comm.vcu_gear_mode = 0;
//    //     }
//    //     else if(proc_comm.ignition_cmd != 0)
//    //     {
//    //         proc_comm.ignition_cmd = 0;
//
//    //         // proc_comm.steer_locking_fl_cmd = 1;
//    //         // proc_comm.steer_locking_fr_cmd = 1;
//    //         // proc_comm.steer_locking_rl_cmd = 1;
//    //         // proc_comm.steer_locking_rr_cmd = 1;
//    //     }
//    //     else
//    //     {
//    //         //절전 모드 진입
//	// 		Enter_StopMode();
//    //     }
//    // }
//}
//
//void Check_Emergency_Stop(void)               //Switch Type : Tact
//{
//    //uint8_t btn = GPIO_ReadPin(EMERGENCY_SWITCH);
//    uint8_t remote_ems = proc_comm.remote_key_ems_cmd;
//    uint8_t cmd_ctrl_ems = CMD_CTRL_RCV_PARSING.VCU_CTRL_MD_CMD_0x100.CMD.Emergency;
//
//    proc_comm.emergency_stop_cmd = (cmd_ctrl_ems << 2);
//    proc_comm.emergency_stop_cmd |= (remote_ems << 1);
//    //proc_comm.emergency_stop_cmd |= (btn == GPIO_PIN_SET ? 0 : 1);
//}



void Check_Prioritize_Control_Mode(void)
{
    if(proc_comm.remote_key_ctrl_mode_cmd == 1)
    {
        if(proc_comm.vcu_ctrl_priority != 1)
        {
            proc_comm.vcu_ctrl_priority = 1;      //Remote
            proc_comm.stop_cmd = 0;
        }
    }
    else
    {
        if(proc_comm.vcu_ctrl_priority != 0)
        {
            proc_comm.vcu_ctrl_priority = 0;      //None
            proc_comm.stop_cmd = 1;
        }
    }

    switch(proc_comm.vcu_ctrl_priority)
    {
        case 0:     //None
			{
	            proc_comm.vcu_ctrl_mode = 0;
			}
            break;
        case 1:     //Remote
			{
	            proc_comm.vcu_ctrl_mode = 0;

			}
            break;
        case 2:     //CmdCtrl
			{

			}
            break;
        default:
            proc_comm.vcu_ctrl_mode = 0;
            break;
    }
}



void Processor_Sys_Control(void)
{
    //Check_Ignition();
    //Check_Emergency_Stop();
    Check_Prioritize_Control_Mode();


}



