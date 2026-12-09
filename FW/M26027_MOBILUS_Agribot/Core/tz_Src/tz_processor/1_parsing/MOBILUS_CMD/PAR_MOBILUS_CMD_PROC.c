#include "PAR_MOBILUS_CMD.h"

/*
 * MOBILUS_CMD : 명령제어 명령 처리
 *  수신한 명령을 제어 입력 proc_comm.cmd 에 넣는다. (리모컨 PAR_RMT_CRSF_PROC.c -> proc_comm.rmt 와 같은 역할)
 *   VCU_SYS_CMD   : 제어권 요청 · EMS · 제어 모드 (Bulk / Individual) · 부저 -> sys_control
 *   BULK_DRV_CMD  : 구동 모드 · 기어 · 가속 · 브레이크 · 목표 속도      -> ctrl_mode Bulk
 *   BULK_STR_CMD  : 조향 모드 · 조향 % · 각속도 제한                   -> ctrl_mode Bulk
 *   BULK_PARAM    : 최대 속도                                          -> ctrl_mode Bulk
 *   개별 명령(DRV_MOT1/2, STEER_FL~RR)은 아직 처리하지 않음 (Bulk 만)
 *  값 기준 : Doc/CAN DBC/M26027_Mon_CmdCtrl_J1939_V0.3_261202.dbc
 *  메시지 끊김 (IS_RD_XXX = false, tz_can 에서 그 메시지 0) : proc_common.h st_proc_cmd 주석의 안전 값
 *  전체 끊김 (rcv_state = false) : 모든 값 안전 값 (제어권 요청 0 -> sys_control 이 정지 시퀀스)
 */


// 16bit 원시값 x 배율 (Error / N/A = 0), 0 ~ max 로 자름
static float Raw_To_Val_MOBILUS_CMD(uint16_t raw, float factor, float max)
{
	float val;

	if(raw >= MOBILUS_CMD_RAW_INVALID)	{return 0.0f;}

	val = (float)raw * factor;
	if(val > max)	{val = max;}
	return val;
}

// VCU_SYS_CMD : 제어권 요청 · EMS · 제어 모드 · 부저
static void Proc_Sys_Cmd_MOBILUS_CMD(pst_proc_cmd cmd)
{
	const st_VCU_SYS_CMD_0x0CFF0081 *sys = &MOBILUS_CMD_PARSING_DATA.VCU_SYS_CMD_0x0CFF0081.CMD;

	if(MOBILUS_CMD_PARSING_DATA.IS_RD_VCU_SYS_CMD_0x0CFF0081 != true)
	{
		cmd->ctrl_req_cmd = 0;
		cmd->ems_cmd = 0;
		cmd->ctrl_md_cmd = 0;
		cmd->buzzer_cmd = 0;
		return;
	}

	cmd->ctrl_req_cmd = (sys->Request_Cmd_Ctrl_Md == 1U) ? 1 : 0;		// 1 Request (0 Release, 2 Error, 3 N/A = 요청 없음)
	cmd->ems_cmd = (sys->Emergency != 0U) ? 1 : 0;						// 1 EMS, 2 Error, 3 N/A = EMS (안전 쪽)
	cmd->ctrl_md_cmd = (sys->Control_Mode == 1U) ? 1 : 0;				// 1 Individual (2 Error, 3 N/A = Bulk)
	cmd->buzzer_cmd = (sys->Buzzer == 1U) ? 1 : 0;						// 1 On (미사용 비트 = 1 이므로 3 N/A = Off)
}

// VCU_BULK_DRV_CMD : 구동 모드 · 기어 · 가속 · 브레이크 · 목표 속도 (최대 속도 먼저 정한 뒤 호출)
static void Proc_Bulk_Drv_Cmd_MOBILUS_CMD(pst_proc_cmd cmd)
{
	const st_VCU_BULK_DRV_CMD_0x0CFF0581 *drv = &MOBILUS_CMD_PARSING_DATA.VCU_BULK_DRV_CMD_0x0CFF0581.CMD;

	if(MOBILUS_CMD_PARSING_DATA.IS_RD_VCU_BULK_DRV_CMD_0x0CFF0581 != true)
	{
		cmd->drv_md_cmd = 0;
		cmd->gear_cmd = DRV_CH_GEAR_P;
		cmd->acc_pct_cmd = 0.0f;
		cmd->brk_pct_cmd = 0.0f;
		cmd->spd_mps_cmd = 0.0f;
		return;
	}

	cmd->gear_cmd = drv->DrvMot_Gear;
	cmd->acc_pct_cmd = Raw_To_Val_MOBILUS_CMD(drv->DrvMot_Throttle, 0.1f, 100.0f);
	cmd->brk_pct_cmd = Raw_To_Val_MOBILUS_CMD(drv->DrvMot_Brake, 0.1f, 100.0f);
	cmd->spd_mps_cmd = Raw_To_Val_MOBILUS_CMD(drv->DrvMot_Speed, 0.001f, cmd->max_spd_mps_cmd);

	if(drv->DrvMot_Mode <= 1U)
	{
		cmd->drv_md_cmd = drv->DrvMot_Mode;
	}
	else
	{
		// 2 Error, 3 N/A : 속도 모드 + 가속 0
		cmd->drv_md_cmd = 0;
		cmd->acc_pct_cmd = 0.0f;
		cmd->spd_mps_cmd = 0.0f;
	}
}

// VCU_BULK_STR_CMD : 조향 모드 · 조향 % · 각속도 제한 · 제로턴 방향
static void Proc_Bulk_Str_Cmd_MOBILUS_CMD(pst_proc_cmd cmd)
{
	const st_VCU_BULK_STR_CMD_0x0CFF0681 *str = &MOBILUS_CMD_PARSING_DATA.VCU_BULK_STR_CMD_0x0CFF0681.CMD;
	float pct = 0.0f;

	if(MOBILUS_CMD_PARSING_DATA.IS_RD_VCU_BULK_STR_CMD_0x0CFF0681 == true)
	{
		if(str->StrCtrl_Mode <= 5U)	{cmd->steer_md_cmd = str->StrCtrl_Mode;}		// 14 Error, 15 N/A = 이전 값 유지
		cmd->str_angvel_en_cmd = (str->Str_AngVel_En == 1U) ? 1 : 0;

		if(str->Steering_Cmd < MOBILUS_CMD_RAW_INVALID)
		{
			pct = (((float)str->Steering_Cmd * 0.01f) - 320.0f) * MOBILUS_CMD_STEER_DIR;
			if(pct > 100.0f)		{pct = 100.0f;}
			else if(pct < -100.0f)	{pct = -100.0f;}
		}
	}
	else
	{
		cmd->str_angvel_en_cmd = 0;
	}
	cmd->steer_pct_cmd = pct;

	// 제로턴 방향 : 조향 % 부호만 (불감대 ±MOBILUS_CMD_ZERO_TURN_DEADBAND_PCT)
	if(pct > MOBILUS_CMD_ZERO_TURN_DEADBAND_PCT)		{cmd->zero_turn_dir_cmd = 1;}
	else if(pct < -MOBILUS_CMD_ZERO_TURN_DEADBAND_PCT)	{cmd->zero_turn_dir_cmd = -1;}
	else												{cmd->zero_turn_dir_cmd = 0;}
}

// VCU_BULK_PARAM_CMD : 최대 속도
static void Proc_Bulk_Param_Cmd_MOBILUS_CMD(pst_proc_cmd cmd)
{
	uint16_t raw = MOBILUS_CMD_PARSING_DATA.VCU_BULK_PARAM_CMD_0x18FF0781.CMD.DrvMot_Speed_Limit;

	if((MOBILUS_CMD_PARSING_DATA.IS_RD_VCU_BULK_PARAM_CMD_0x18FF0781 != true) || (raw >= MOBILUS_CMD_RAW_INVALID))
	{
		cmd->max_spd_mps_cmd = MOBILUS_CMD_MAX_SPD_MPS;
		return;
	}
	cmd->max_spd_mps_cmd = Raw_To_Val_MOBILUS_CMD(raw, 0.001f, MOBILUS_CMD_MAX_SPD_MPS);
}

// 기어 · 조향 모드 -> P · 정지 · 셀프 파킹 (리모컨 SB 와 같은 처리)
static void Proc_Parking_MOBILUS_CMD(pst_proc_cmd cmd)
{
	cmd->self_parking_cmd = (cmd->steer_md_cmd == 5U) ? 1 : 0;		// STEER_MD_SELF_PARKING
	cmd->stop_cmd = cmd->self_parking_cmd;
	if(cmd->self_parking_cmd == 1U)	{cmd->gear_cmd = DRV_CH_GEAR_P;}
	cmd->parking_cmd = (cmd->gear_cmd == DRV_CH_GEAR_P) ? 1 : 0;
}

// 전체 끊김 : 안전 값
static void Reset_Cmd_MOBILUS_CMD(pst_proc_cmd cmd)
{
	cmd->ready_st = false;
	cmd->ctrl_req_cmd = 0;
	cmd->ems_cmd = 0;
	cmd->ctrl_md_cmd = 0;
	cmd->buzzer_cmd = 0;
	cmd->drv_md_cmd = 0;
	cmd->gear_cmd = DRV_CH_GEAR_P;
	cmd->acc_pct_cmd = 0.0f;
	cmd->brk_pct_cmd = 0.0f;
	cmd->spd_mps_cmd = 0.0f;
	cmd->str_angvel_en_cmd = 0;
	cmd->steer_pct_cmd = 0.0f;
	cmd->zero_turn_dir_cmd = 0;
	cmd->max_spd_mps_cmd = MOBILUS_CMD_MAX_SPD_MPS;
	cmd->parking_cmd = 1;
	cmd->stop_cmd = 0;
	cmd->self_parking_cmd = 0;
}


uint8_t Proc_Parsing_Data_MOBILUS_CMD(uint8_t rcv_state)
{
	pst_proc_cmd cmd = &proc_comm.cmd;

	if((rcv_state != true) || (MOBILUS_CMD_PARSING_DATA.IS_READY != true))
	{
		Reset_Cmd_MOBILUS_CMD(cmd);
		return false;
	}

	cmd->ready_st = true;
	Proc_Sys_Cmd_MOBILUS_CMD(cmd);
	Proc_Bulk_Param_Cmd_MOBILUS_CMD(cmd);
	Proc_Bulk_Drv_Cmd_MOBILUS_CMD(cmd);
	Proc_Bulk_Str_Cmd_MOBILUS_CMD(cmd);
	Proc_Parking_MOBILUS_CMD(cmd);

	return true;
}
