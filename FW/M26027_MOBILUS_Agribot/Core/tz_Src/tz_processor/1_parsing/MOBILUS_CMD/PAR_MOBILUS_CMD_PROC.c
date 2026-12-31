#include "PAR_MOBILUS_CMD.h"

/*
 * MOBILUS_CMD : 명령제어 명령 처리
 *  수신한 명령을 제어 입력 proc_comm.cmd 에 넣는다. (리모컨 PAR_RMT_CRSF_PROC.c -> proc_comm.rmt 와 같은 역할)
 *   VCU_SYS_CMD   : 제어권 요청 · EMS · 제어 모드 (Bulk / Individual) · 부저 -> sys_control
 *   BULK_DRV_CMD  : 구동 모드 · 기어 · 가속 · 브레이크 · 목표 속도      -> ctrl_mode Bulk
 *   BULK_STR_CMD  : 조향 모드 · 조향 % · 각속도 제한                   -> ctrl_mode Bulk
 *   BULK_PARAM    : 최대 속도                                          -> ctrl_mode Bulk
 *   DRV_MOT1/2    : 바퀴별 구동 모드 · 기어 · 목표 속도 · 토크 · 브레이크 토크  -> ctrl_mode Individual
 *   STEER_FL~RR   : 바퀴별 목표 각 · 각속도 · 각가속도 · 원점 요청             -> ctrl_mode Individual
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

	// 제로턴 방향 : 조향 % 부호만 (불감대 ±MOBILUS_CMD_ZERO_TURN_DEADBAND_PCT), + = 왼쪽 회전 (261231)
	if(pct > MOBILUS_CMD_ZERO_TURN_DEADBAND_PCT)		{cmd->zero_turn_dir_cmd = -1;}	// 왼쪽 (ZERO_TURN_DIR_LEFT)
	else if(pct < -MOBILUS_CMD_ZERO_TURN_DEADBAND_PCT)	{cmd->zero_turn_dir_cmd = 1;}	// 오른쪽 (ZERO_TURN_DIR_RIGHT)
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

// 개별 구동 바퀴 하나 (VCU_DRV_MOT1/2_CMD, 최대 속도 먼저 정한 뒤 호출). 끊김 = 속도 모드 · P · 0
static void Set_Ind_Drv_MOBILUS_CMD(pst_proc_cmd cmd, uint8_t ch, uint8_t is_rd, uint8_t md, uint8_t gear, uint16_t spd_raw, uint16_t tq_raw, uint8_t brk_raw)
{
	float spd;

	if(is_rd != true)
	{
		cmd->ind_drv_md_cmd[ch] = 0;
		cmd->ind_gear_cmd[ch] = DRV_CH_GEAR_P;
		cmd->ind_spd_mps_cmd[ch] = 0.0f;
		cmd->ind_acc_pct_cmd[ch] = 0.0f;
		cmd->ind_brk_pct_cmd[ch] = 0.0f;
		return;
	}

	spd = (float)spd_raw * 0.02f;
	if(spd > cmd->max_spd_mps_cmd)	{spd = cmd->max_spd_mps_cmd;}

	cmd->ind_gear_cmd[ch] = gear;
	cmd->ind_spd_mps_cmd[ch] = spd;
	cmd->ind_acc_pct_cmd[ch] = (tq_raw <= MOBILUS_CMD_IND_TORQUE_RAW_MAX) ? ((float)tq_raw * 0.1f) : 0.0f;
	cmd->ind_brk_pct_cmd[ch] = (brk_raw <= MOBILUS_CMD_IND_BRK_RAW_MAX) ? ((float)brk_raw * 0.4f) : 0.0f;

	if(md <= 1U)
	{
		cmd->ind_drv_md_cmd[ch] = md;
	}
	else
	{
		// 2 Error, 3 N/A : 속도 모드 + 가속 0
		cmd->ind_drv_md_cmd[ch] = 0;
		cmd->ind_acc_pct_cmd[ch] = 0.0f;
		cmd->ind_spd_mps_cmd[ch] = 0.0f;
	}
}

// VCU_DRV_MOT1_CMD (FL · FR) / VCU_DRV_MOT2_CMD (RL · RR)
static void Proc_Ind_Drv_Cmd_MOBILUS_CMD(pst_proc_cmd cmd)
{
	const st_VCU_DRV_MOT1_CMD_0x0CFF0A81 *m1 = &MOBILUS_CMD_PARSING_DATA.VCU_DRV_MOT1_CMD_0x0CFF0A81.CMD;
	const st_VCU_DRV_MOT2_CMD_0x0CFF0B81 *m2 = &MOBILUS_CMD_PARSING_DATA.VCU_DRV_MOT2_CMD_0x0CFF0B81.CMD;
	uint8_t rd1 = MOBILUS_CMD_PARSING_DATA.IS_RD_VCU_DRV_MOT1_CMD_0x0CFF0A81;
	uint8_t rd2 = MOBILUS_CMD_PARSING_DATA.IS_RD_VCU_DRV_MOT2_CMD_0x0CFF0B81;

	Set_Ind_Drv_MOBILUS_CMD(cmd, PROC_CH_FL, rd1, m1->DrvMot1_Mode, m1->DrvMot1_Gear, m1->DrvMot1_Speed_Cmd, m1->DrvMot1_Torque_Cmd, m1->DrvMot1_BrkTorq_Cmd);
	Set_Ind_Drv_MOBILUS_CMD(cmd, PROC_CH_FR, rd1, m1->DrvMot2_Mode, m1->DrvMot2_Gear, m1->DrvMot2_Speed_Cmd, m1->DrvMot2_Torque_Cmd, m1->DrvMot2_BrkTorq_Cmd);
	Set_Ind_Drv_MOBILUS_CMD(cmd, PROC_CH_RL, rd2, m2->DrvMot3_Mode, m2->DrvMot3_Gear, m2->DrvMot3_Speed_Cmd, m2->DrvMot3_Torque_Cmd, m2->DrvMot3_BrkTorq_Cmd);
	Set_Ind_Drv_MOBILUS_CMD(cmd, PROC_CH_RR, rd2, m2->DrvMot4_Mode, m2->DrvMot4_Gear, m2->DrvMot4_Speed_Cmd, m2->DrvMot4_Torque_Cmd, m2->DrvMot4_BrkTorq_Cmd);
}

// 개별 조향 바퀴 하나 (VCU_STEER_XX_CMD). 끊김 · 목표 각 Error / N/A = 마지막 각 유지
static void Set_Ind_Str_MOBILUS_CMD(pst_proc_cmd cmd, uint8_t ch, uint8_t is_rd, uint16_t deg_raw, uint16_t vel_raw, uint16_t acc_raw, uint8_t vel_en, uint8_t home_req)
{
	if(is_rd != true)
	{
		cmd->ind_str_valid_st[ch] = false;
		cmd->ind_str_angvel_en_cmd[ch] = 0;
		cmd->ind_str_dps_cmd[ch] = 0.0f;
		cmd->ind_str_acc_dps2_cmd[ch] = 0.0f;
		cmd->ind_str_home_req_cmd[ch] = 0;
		return;
	}

	if(deg_raw < MOBILUS_CMD_RAW_INVALID)
	{
		cmd->ind_str_valid_st[ch] = true;
		cmd->ind_str_deg_cmd[ch] = (((float)deg_raw * 0.01f) - 320.0f) * MOBILUS_CMD_STEER_DIR;
	}
	else
	{
		cmd->ind_str_valid_st[ch] = false;
	}
	cmd->ind_str_angvel_en_cmd[ch] = (vel_en == 1U) ? 1 : 0;							// 1 Custom (0 Default, 2 Error, 3 N/A = 기본값)
	cmd->ind_str_dps_cmd[ch] = Raw_To_Val_MOBILUS_CMD(vel_raw, 0.1f, MOBILUS_CMD_IND_STR_DPS_MAX);
	cmd->ind_str_acc_dps2_cmd[ch] = Raw_To_Val_MOBILUS_CMD(acc_raw, 0.1f, MOBILUS_CMD_IND_STR_DPS_MAX);
	cmd->ind_str_home_req_cmd[ch] = (home_req == 1U) ? 1 : 0;							// 1 Home_Req (2 Error, 3 N/A = 없음)
}

// VCU_STEER_FL / FR / RL / RR_CMD
static void Proc_Ind_Str_Cmd_MOBILUS_CMD(pst_proc_cmd cmd)
{
	const st_VCU_STEER_FL_CMD_0x0CFF1081 *fl = &MOBILUS_CMD_PARSING_DATA.VCU_STEER_FL_CMD_0x0CFF1081.CMD;
	const st_VCU_STEER_FR_CMD_0x0CFF1181 *fr = &MOBILUS_CMD_PARSING_DATA.VCU_STEER_FR_CMD_0x0CFF1181.CMD;
	const st_VCU_STEER_RL_CMD_0x0CFF1281 *rl = &MOBILUS_CMD_PARSING_DATA.VCU_STEER_RL_CMD_0x0CFF1281.CMD;
	const st_VCU_STEER_RR_CMD_0x0CFF1381 *rr = &MOBILUS_CMD_PARSING_DATA.VCU_STEER_RR_CMD_0x0CFF1381.CMD;

	Set_Ind_Str_MOBILUS_CMD(cmd, PROC_CH_FL, MOBILUS_CMD_PARSING_DATA.IS_RD_VCU_STEER_FL_CMD_0x0CFF1081, fl->StrMot1_Target_Deg, fl->StrMot1_AngVel, fl->StrMot1_AngAcc, fl->StrMot1_AngVel_En, fl->StrMot1_Home_Req);
	Set_Ind_Str_MOBILUS_CMD(cmd, PROC_CH_FR, MOBILUS_CMD_PARSING_DATA.IS_RD_VCU_STEER_FR_CMD_0x0CFF1181, fr->StrMot2_Target_Deg, fr->StrMot2_AngVel, fr->StrMot2_AngAcc, fr->StrMot2_AngVel_En, fr->StrMot2_Home_Req);
	Set_Ind_Str_MOBILUS_CMD(cmd, PROC_CH_RL, MOBILUS_CMD_PARSING_DATA.IS_RD_VCU_STEER_RL_CMD_0x0CFF1281, rl->StrMot3_Target_Deg, rl->StrMot3_AngVel, rl->StrMot3_AngAcc, rl->StrMot3_AngVel_En, rl->StrMot3_Home_Req);
	Set_Ind_Str_MOBILUS_CMD(cmd, PROC_CH_RR, MOBILUS_CMD_PARSING_DATA.IS_RD_VCU_STEER_RR_CMD_0x0CFF1381, rr->StrMot4_Target_Deg, rr->StrMot4_AngVel, rr->StrMot4_AngAcc, rr->StrMot4_AngVel_En, rr->StrMot4_Home_Req);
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
	uint8_t ch;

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
	for(ch = 0; ch < PROC_CH_CNT; ch++)
	{
		cmd->ind_drv_md_cmd[ch] = 0;
		cmd->ind_gear_cmd[ch] = DRV_CH_GEAR_P;
		cmd->ind_spd_mps_cmd[ch] = 0.0f;
		cmd->ind_acc_pct_cmd[ch] = 0.0f;
		cmd->ind_brk_pct_cmd[ch] = 0.0f;
		cmd->ind_str_valid_st[ch] = false;
		cmd->ind_str_angvel_en_cmd[ch] = 0;
		cmd->ind_str_dps_cmd[ch] = 0.0f;
		cmd->ind_str_acc_dps2_cmd[ch] = 0.0f;
		cmd->ind_str_home_req_cmd[ch] = 0;
	}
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
	Proc_Ind_Drv_Cmd_MOBILUS_CMD(cmd);
	Proc_Ind_Str_Cmd_MOBILUS_CMD(cmd);

	return true;
}
