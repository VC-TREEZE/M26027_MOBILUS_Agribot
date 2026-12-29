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
double ign_str_time_tick = 0;
void Check_Ignition(void)               //Switch Type : Tact
{
    proc_comm.ignition_cmd = 1;
    proc_comm.bat_ign_cmd = 1;

    // uint8_t main_ign = GPIO_ReadPin(IGNITION_SWITCH);
    // double diff_tm = 0;
    // if(main_ign == GPIO_PIN_SET)
    // {
    //     if(proc_comm.ignition_cmd != 1)
    //     {
    //         GPIO_WritePin(IGNITION_OUTPUT, IO_OUTPUT_HIGH);
    //         proc_comm.ignition_cmd = 1;
    //         proc_comm.bat_ign_cmd = 0;
    //         Enter_StopMode_tick = 0;
    //         ign_str_time_tick = HAL_GetTick();
    //     }

    //     if(proc_comm.bat_ign_cmd == 0)
    //     {
    //         diff_tm = CAL_DIFF_TIMER_TICK(ign_str_time_tick, HAL_GetTick());
    //         if(diff_tm > 500)
    //         {
    //             ign_str_time_tick = HAL_GetTick();
    //             proc_comm.bat_ign_cmd = 1;
    //         }
    //     }
    //     else
    //     {
    //         diff_tm = CAL_DIFF_TIMER_TICK(ign_str_time_tick, HAL_GetTick());
    //         if(diff_tm > 15000)
    //         {
    //             GPIO_WritePin(DRV_MOT_IGN_OUTPUT, IO_OUTPUT_HIGH);
    //         }
    //     }

    // }
    // else
    // {
    //     // uint8_t epb_fl_st = W7_EPB_FRONT_PARSING_DATA.EPB_STATUS_0x376.CMD.EPB_FINAL_STATES_L;
    //     // uint8_t epb_fr_st = W7_EPB_FRONT_PARSING_DATA.EPB_STATUS_0x376.CMD.EPB_FINAL_STATES_R;
    //     uint8_t epb_rl_st = W7_EPB_REAR_PARSING_DATA.EPB_STATUS_0x376.CMD.EPB_FINAL_STATES_L;
    //     uint8_t epb_rr_st = W7_EPB_REAR_PARSING_DATA.EPB_STATUS_0x376.CMD.EPB_FINAL_STATES_R;

    //     proc_comm.vcu_ctrl_priority = 0;
    //     proc_comm.vcu_ctrl_mode = 0;
    //     proc_comm.bat_ign_cmd = 0;

    // 	if(W7_EPB_REAR_RCV_DATA.IS_RD_EPB_STATUS_0x376 != true)
    // 	{
    // 		epb_rl_st = 1;
    // 		epb_rr_st = 1;
    // 	}

    //     if(proc_comm.is_drv_mt_fl_busy_state == true
    //         || proc_comm.is_drv_mt_fr_busy_state == true
    //         || proc_comm.is_drv_mt_rl_busy_state == true
    //         || proc_comm.is_drv_mt_rr_busy_state == true)
    //     {
    //         proc_comm.vcu_brake_press_target = proc_comm.vcu_brake_press_target > 10 ? proc_comm.vcu_brake_press_target : 10;  // 10%
    //     }
    //     else if(epb_rl_st != 1 || epb_rr_st != 1)
    //     {
    //         proc_comm.vcu_gear_mode = 0;
    //     }
    //     else if(proc_comm.ignition_cmd != 0)
    //     {
    //         proc_comm.ignition_cmd = 0;

    //         // proc_comm.steer_locking_fl_cmd = 1;
    //         // proc_comm.steer_locking_fr_cmd = 1;
    //         // proc_comm.steer_locking_rl_cmd = 1;
    //         // proc_comm.steer_locking_rr_cmd = 1;
    //     }
    //     else
    //     {
    //         //절전 모드 진입
	// 		Enter_StopMode();
    //     }
    // }
}
//
// EMS : 눌린 곳별 비트 (VCU 와 같은 배치) -> proc_comm.emergency_stop_cmd != 0 이면 EMS
//  bit0 : 차량 EMS 버튼 (DIO_SP_6, 눌러야 1)
//  bit1 : 리모컨 EMS (SF, proc_comm.rmt.ems_cmd)
//  bit2 : 명령 제어 EMS (proc_comm.cmd.ems_cmd, J1939 VCU_SYS_CMD Emergency : 0 Normal 외 값)
void Check_Emergency_Stop(void)               //Switch Type : Tact
{
    uint8_t btn = GPIO_ReadPin(EMERGENCY_SWITCH);
    uint8_t remote_ems = (proc_comm.rmt.ems_cmd != 0U) ? 1U : 0U;
    uint8_t cmd_ctrl_ems = (proc_comm.cmd.ems_cmd != 0U) ? 1U : 0U;

    proc_comm.emergency_stop_cmd = (cmd_ctrl_ems << 2);
    proc_comm.emergency_stop_cmd |= (remote_ems << 1);
#if (EMERGENCY_SWITCH_ENABLE == 1)
    proc_comm.emergency_stop_cmd |= (btn == GPIO_PIN_SET ? 1 : 0);		// VCU 는 눌러야 0 (B 접점), M26027 은 눌러야 1
#else
    (void)btn;		// 차량 EMS 버튼 미사용 : 입력이 떠 있어 눌림(1)으로 읽힘 -> bit0 항상 0
#endif
}

// 부저 (DO_RO_1) : EMS(차량 · 리모컨 · 명령 제어 중 하나라도) 이면 ON, 아니면 리모컨 SH 누름 · 명령 제어 Buzzer = 1 동안 ON
//  EMS 로 울리는 동안은 리모컨 SH · 명령 제어 Buzzer 로 끄지 못함 (EMS 가 우선)
void Check_Buzzer(void)
{
    if(proc_comm.emergency_stop_cmd != 0U)
    {
        GPIO_WritePin(BUZZER_OUTPUT, IO_OUTPUT_HIGH);
    }
    else if((proc_comm.rmt.buzzer_cmd != 0U) || (proc_comm.cmd.buzzer_cmd != 0U))
    {
        GPIO_WritePin(BUZZER_OUTPUT, IO_OUTPUT_HIGH);
    }
    else
    {
        GPIO_WritePin(BUZZER_OUTPUT, IO_OUTPUT_LOW);
    }
}



// 충전 중 구동 차단 판단 : CHARGE_DRIVE_BLOCK_ENABLE = 1 이고 BMS 수신 중 충전 중 비트 = 1
//  판단 규칙(충전기 연결 비트 포함 여부, 해제 조건 등)이 정해지면 이 함수만 고친다
static uint8_t Check_Charge_Drive_Block(void)
{
#if (CHARGE_DRIVE_BLOCK_ENABLE == 1)
    return ((proc_comm.bat.ready_st == true) && (proc_comm.bat.charging_st != 0U)) ? true : false;
#else
    return false;
#endif
}

// 제어 권한 (VCU 와 같은 순서) : 충전 중 구동 차단 > 리모컨 SE 요청 > 명령 제어 J1939 요청 (proc_comm.cmd.ctrl_req_cmd) > 없음
//  권한이 바뀌어 None 이 되면 stop_cmd = 1 (정지 시퀀스), 권한을 얻으면 stop_cmd = 0
//  충전 중 구동 차단 : 리모컨 · 명령 제어 요청을 무시하고 None, 차단 시작 때 stop_cmd = 1 (이미 None 이어도 위치 고정까지)
//  M26016 VCU 의 조향 잠금(steer_locking_*_cmd, DO00~03)은 M26027 에 없음 (J1939 설계 : Locking 삭제)
void Check_Prioritize_Control_Mode(void)
{
    pst_proc_cmd cmd = &proc_comm.cmd;
    uint8_t charge_block = Check_Charge_Drive_Block();

    if((charge_block == true) && (proc_comm.charge_block_st != true))
    {
        proc_comm.stop_cmd = 1;
    }
    proc_comm.charge_block_st = charge_block;

    if(charge_block == true)
    {
        if(proc_comm.vcu_ctrl_priority != 0)
        {
            proc_comm.vcu_ctrl_priority = 0;      //None (충전 중)
            proc_comm.stop_cmd = 1;
        }
    }
    else if(proc_comm.remote_key_ctrl_mode_cmd == 1)
    {
        if(proc_comm.vcu_ctrl_priority != 1)
        {
            proc_comm.vcu_ctrl_priority = 1;      //Remote
            proc_comm.stop_cmd = 0;
        }
    }
    else if(cmd->ctrl_req_cmd == 1)
    {
        if(proc_comm.vcu_ctrl_priority != 2)
        {
            proc_comm.vcu_ctrl_priority = 2;      //CmdCtrl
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
	            // 0:Bulk, 1:Individual (2 Error / 3 Not_Available 은 Bulk, 파싱에서 정리)
	            proc_comm.vcu_ctrl_mode = cmd->ctrl_md_cmd;
			}
            break;
        default:
            proc_comm.vcu_ctrl_mode = 0;
            break;
    }
}



void Processor_Sys_Control(void)
{
    Check_Ignition();
    Check_Emergency_Stop();
    Check_Buzzer();
    Check_Prioritize_Control_Mode();
}
