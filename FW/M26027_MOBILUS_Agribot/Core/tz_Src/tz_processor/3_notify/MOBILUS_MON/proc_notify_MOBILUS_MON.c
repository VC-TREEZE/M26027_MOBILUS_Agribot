#include "proc_notify_MOBILUS_MON.h"

/*
 * MOBILUS_MON : VCU -> 모니터링 송신 (J1939, SA 0x80)
 *  - 메시지마다 Notify_VCU_XXX() 에서 송신 값을 채우고(proc_comm -> MOBILUS_MON_SEND) 바로 송신한다.
 *  - 신호 값은 확정된 신호부터 작성
 *  - 송신 순서 (100ms 1주기, DBC GenMsgCycleTime 기준)
 *      0ms  : SYS_ST / BULK_DRV_ST / BULK_STR_ST (20ms)
 *      2ms  : DRV_MOT_ST / DRV_MOT_ST2 (50ms)
 *      4ms  : DRV_MOT_ST3 / DRV_MOT_ST4 (50ms)
 *      6ms  : STEER_MOT_ST (50ms) / COMMUNICATION_ST (100ms)
 *      8ms  : STEER_MOT_ST2 / BAT_ST (100ms)
 *      20ms, 40ms : 20ms 메시지
 *      50ms : DRV_MOT_ST / DRV_MOT_ST2,  52ms : DRV_MOT_ST3 / DRV_MOT_ST4,  54ms : STEER_MOT_ST
 *      60ms, 80ms : 20ms 메시지
 */


st_timer _timer_notify_MOBILUS_MON;
void Set_Wait_Time_Notify_MOBILUS_MON(uint32_t delay)
{
	_timer_notify_MOBILUS_MON.delay_ms = delay;
	_timer_notify_MOBILUS_MON.start_tick = HAL_GetTick();
}
uint8_t Check_Wait_Time_Notify_MOBILUS_MON(void)
{
	uint32_t get_tick = HAL_GetTick();
	uint32_t diff_time = CAL_DIFF_TIMER_TICK(_timer_notify_MOBILUS_MON.start_tick, get_tick);

	if(diff_time < _timer_notify_MOBILUS_MON.delay_ms)
	{
		return TIMER_WAIT;
	}
	return TIMER_END;
}


uint8_t _STEP_NOTIFY_MOBILUS_MON = 0;

void Initialize_Notify_MOBILUS_MON(void)
{
	memset(&MOBILUS_MON_SEND, 0, sizeof(MOBILUS_MON_SEND));

	_STEP_NOTIFY_MOBILUS_MON = STEP0;
	_timer_notify_MOBILUS_MON.start_tick = 0;
	_timer_notify_MOBILUS_MON.delay_ms = 0;
}


// 물리값 -> J1939 원시값 (raw = (값 - Offset) / Factor, 0 ~ 65535 제한)
static uint16_t Raw_U16_MOBILUS_MON(float value, float factor, float offset)
{
	float raw = ((value - offset) / factor) + 0.5f;

	if(raw <= 0.0f)			{return 0U;}
	if(raw >= 65535.0f)		{return 65535U;}
	return (uint16_t)raw;
}


// 0x0CFF3080 (20ms)
void Notify_VCU_SYS_ST_0x0CFF3080(void)
{
	TXCAN_MOBILUS_MON(MOBILUS_MON_ID_VCU_SYS_ST, FDCAN_DLC_BYTES_8, MOBILUS_MON_SEND.VCU_SYS_ST_0x0CFF3080.b8);
}
// 0x0CFF3580 (20ms)
void Notify_VCU_BULK_DRV_ST_0x0CFF3580(void)
{
	// 구동 모드 : 0=Speed, 1=Torque (proc_comm.vcu_drive_mode 와 같은 번호)
	MOBILUS_MON_SEND.VCU_BULK_DRV_ST_0x0CFF3580.CMD.DrvMot_Mode = (proc_comm.vcu_drive_mode == 1U) ? 1U : 0U;

	TXCAN_MOBILUS_MON(MOBILUS_MON_ID_VCU_BULK_DRV_ST, FDCAN_DLC_BYTES_8, MOBILUS_MON_SEND.VCU_BULK_DRV_ST_0x0CFF3580.b8);
}
// 0x0CFF3680 (20ms)
void Notify_VCU_BULK_STR_ST_0x0CFF3680(void)
{
	pst_VCU_BULK_STR_ST_0x0CFF3680 str_st = &MOBILUS_MON_SEND.VCU_BULK_STR_ST_0x0CFF3680.CMD;
	uint8_t is_bulk = ((proc_comm.vcu_ctrl_priority == 2U) && (proc_comm.vcu_ctrl_mode == 0U)) ? 1U : 0U;

	// 조향 부호 : 오른쪽 + (차량 조향각, MOBILUS_CMD Steering_Cmd 와 같음)
	str_st->StrCtrl_Mode = proc_comm.vcu_steer_mode;
	str_st->Str_AngVel_En = ((is_bulk == 1U) && (proc_comm.cmd.str_angvel_en_cmd == 1U)) ? 1U : 0U;		// 제한 해제는 명령 제어 Bulk 에서만
	str_st->Steering_Applied = Raw_U16_MOBILUS_MON(proc_comm.steer.pct_target, 0.01f, -320.0f);
	str_st->Steer_Deg = Raw_U16_MOBILUS_MON(proc_comm.steer.deg_cmd, 0.01f, -320.0f);

	TXCAN_MOBILUS_MON(MOBILUS_MON_ID_VCU_BULK_STR_ST, FDCAN_DLC_BYTES_8, MOBILUS_MON_SEND.VCU_BULK_STR_ST_0x0CFF3680.b8);
}
// 0x18FF3180 (100ms)
void Notify_VCU_COMMUNICATION_ST_0x18FF3180(void)
{
	// IMU 사용 안함 : IMU_Comm_St 주석 처리 (Known_IMU 자리 유지), IMU_ST1~3 송신 안함
	// MOBILUS_MON_SEND.VCU_COMMUNICATION_ST_0x18FF3180.CMD.IMU_Comm_St = ...;

	// 배터리 통신 : 0=OFF(무수신), 1=ON
	MOBILUS_MON_SEND.VCU_COMMUNICATION_ST_0x18FF3180.CMD.Battery_Comm_St = (proc_comm.bat.ready_st == true) ? 1U : 0U;

	TXCAN_MOBILUS_MON(MOBILUS_MON_ID_VCU_COMMUNICATION_ST, FDCAN_DLC_BYTES_8, MOBILUS_MON_SEND.VCU_COMMUNICATION_ST_0x18FF3180.b8);
}
// 0x18FF3A80 (50ms)
void Notify_VCU_DRV_MOT_ST_0x18FF3A80(void)
{
	pst_VCU_DRV_MOT_ST_0x18FF3A80 mot_st = &MOBILUS_MON_SEND.VCU_DRV_MOT_ST_0x18FF3A80.CMD;

	// 구동 토크 : 드라이버 토크 모드 = 전류 제어 (토크 객체 없음) -> 사용자 토크 지령 0.01A (크기, 방향 = 기어)
	mot_st->DrvMot1_Torque_Cmd = Raw_U16_MOBILUS_MON((float)proc_comm.drv_motor[PROC_CH_FL].torque_001a_cmd * 0.01f, 0.01f, -320.0f);
	mot_st->DrvMot2_Torque_Cmd = Raw_U16_MOBILUS_MON((float)proc_comm.drv_motor[PROC_CH_FR].torque_001a_cmd * 0.01f, 0.01f, -320.0f);
	mot_st->DrvMot3_Torque_Cmd = Raw_U16_MOBILUS_MON((float)proc_comm.drv_motor[PROC_CH_RL].torque_001a_cmd * 0.01f, 0.01f, -320.0f);
	mot_st->DrvMot4_Torque_Cmd = Raw_U16_MOBILUS_MON((float)proc_comm.drv_motor[PROC_CH_RR].torque_001a_cmd * 0.01f, 0.01f, -320.0f);

	TXCAN_MOBILUS_MON(MOBILUS_MON_ID_VCU_DRV_MOT_ST, FDCAN_DLC_BYTES_8, MOBILUS_MON_SEND.VCU_DRV_MOT_ST_0x18FF3A80.b8);
}
// 0x18FF3B80 (50ms)
void Notify_VCU_DRV_MOT_ST2_0x18FF3B80(void)
{
	TXCAN_MOBILUS_MON(MOBILUS_MON_ID_VCU_DRV_MOT_ST2, FDCAN_DLC_BYTES_8, MOBILUS_MON_SEND.VCU_DRV_MOT_ST2_0x18FF3B80.b8);
}
// 0x18FF3C80 (50ms)
void Notify_VCU_DRV_MOT_ST3_0x18FF3C80(void)
{
	TXCAN_MOBILUS_MON(MOBILUS_MON_ID_VCU_DRV_MOT_ST3, FDCAN_DLC_BYTES_8, MOBILUS_MON_SEND.VCU_DRV_MOT_ST3_0x18FF3C80.b8);
}
// 0x18FF3D80 (50ms)
void Notify_VCU_DRV_MOT_ST4_0x18FF3D80(void)
{
	pst_VCU_DRV_MOT_ST4_0x18FF3D80 mot_st4 = &MOBILUS_MON_SEND.VCU_DRV_MOT_ST4_0x18FF3D80.CMD;

	// 구동 전류 : 상전류 0x2100 피드백 (부호 없음) = 실제 토크 크기
	mot_st4->DrvMot1_Curr = Raw_U16_MOBILUS_MON(proc_comm.drv_motor[PROC_CH_FL].phase_curr_a_st, 0.01f, -320.0f);
	mot_st4->DrvMot2_Curr = Raw_U16_MOBILUS_MON(proc_comm.drv_motor[PROC_CH_FR].phase_curr_a_st, 0.01f, -320.0f);
	mot_st4->DrvMot3_Curr = Raw_U16_MOBILUS_MON(proc_comm.drv_motor[PROC_CH_RL].phase_curr_a_st, 0.01f, -320.0f);
	mot_st4->DrvMot4_Curr = Raw_U16_MOBILUS_MON(proc_comm.drv_motor[PROC_CH_RR].phase_curr_a_st, 0.01f, -320.0f);

	TXCAN_MOBILUS_MON(MOBILUS_MON_ID_VCU_DRV_MOT_ST4, FDCAN_DLC_BYTES_8, MOBILUS_MON_SEND.VCU_DRV_MOT_ST4_0x18FF3D80.b8);
}
// 0x18FF4080 (50ms)
void Notify_VCU_STEER_MOT_ST_0x18FF4080(void)
{
	pst_VCU_STEER_MOT_ST_0x18FF4080 mot_st = &MOBILUS_MON_SEND.VCU_STEER_MOT_ST_0x18FF4080.CMD;

	// 바퀴 각 피드백 deg (오른쪽 +)
	mot_st->StrMot1_Deg = Raw_U16_MOBILUS_MON(proc_comm.str_motor[PROC_CH_FL].angle_deg_st, 0.01f, -320.0f);
	mot_st->StrMot2_Deg = Raw_U16_MOBILUS_MON(proc_comm.str_motor[PROC_CH_FR].angle_deg_st, 0.01f, -320.0f);
	mot_st->StrMot3_Deg = Raw_U16_MOBILUS_MON(proc_comm.str_motor[PROC_CH_RL].angle_deg_st, 0.01f, -320.0f);
	mot_st->StrMot4_Deg = Raw_U16_MOBILUS_MON(proc_comm.str_motor[PROC_CH_RR].angle_deg_st, 0.01f, -320.0f);

	TXCAN_MOBILUS_MON(MOBILUS_MON_ID_VCU_STEER_MOT_ST, FDCAN_DLC_BYTES_8, MOBILUS_MON_SEND.VCU_STEER_MOT_ST_0x18FF4080.b8);
}
// 0x18FF4180 (100ms)
void Notify_VCU_STEER_MOT_ST2_0x18FF4180(void)
{
	TXCAN_MOBILUS_MON(MOBILUS_MON_ID_VCU_STEER_MOT_ST2, FDCAN_DLC_BYTES_8, MOBILUS_MON_SEND.VCU_STEER_MOT_ST2_0x18FF4180.b8);
}
// 0x18FF4580 (100ms)
void Notify_VCU_BAT_ST_0x18FF4580(void)
{
	pst_VCU_BAT_ST_0x18FF4580 bat_st = &MOBILUS_MON_SEND.VCU_BAT_ST_0x18FF4580.CMD;

	// 배터리 BMS SPP121 (proc_comm.bat, 무수신 시 0) : 리모컨 텔레메트리도 이 값을 복사
	bat_st->HV_BAT_SOC = Raw_U16_MOBILUS_MON(proc_comm.bat.soc_pct_st, 0.1f, 0.0f);
	bat_st->HV_BAT_VOL = Raw_U16_MOBILUS_MON(proc_comm.bat.voltage_v_st, 0.01f, 0.0f);
	bat_st->HV_BAT_CURR = Raw_U16_MOBILUS_MON(proc_comm.bat.current_a_st, 0.1f, -3200.0f);
	// LV_BAT_VOL : 저전압 배터리 측정 없음 (0)

	TXCAN_MOBILUS_MON(MOBILUS_MON_ID_VCU_BAT_ST, FDCAN_DLC_BYTES_8, MOBILUS_MON_SEND.VCU_BAT_ST_0x18FF4580.b8);
}


uint8_t Notify_Data_MOBILUS_MON(void)
{
	uint8_t comm_result = true;

	switch(_STEP_NOTIFY_MOBILUS_MON)
	{
		case STEP0:		// 0ms
			{
				if(TIMER_END != Check_Wait_Time_Notify_MOBILUS_MON())	{	break;	}

				Notify_VCU_SYS_ST_0x0CFF3080();
				Notify_VCU_BULK_DRV_ST_0x0CFF3580();
				Notify_VCU_BULK_STR_ST_0x0CFF3680();

				Set_Wait_Time_Notify_MOBILUS_MON(2);
				_STEP_NOTIFY_MOBILUS_MON++;
			}
			break;
		case STEP1:		// 2ms
			{
				if(TIMER_END != Check_Wait_Time_Notify_MOBILUS_MON())	{	break;	}

				Notify_VCU_DRV_MOT_ST_0x18FF3A80();
				Notify_VCU_DRV_MOT_ST2_0x18FF3B80();

				Set_Wait_Time_Notify_MOBILUS_MON(2);
				_STEP_NOTIFY_MOBILUS_MON++;
			}
			break;
		case STEP2:		// 4ms
			{
				if(TIMER_END != Check_Wait_Time_Notify_MOBILUS_MON())	{	break;	}

				Notify_VCU_DRV_MOT_ST3_0x18FF3C80();
				Notify_VCU_DRV_MOT_ST4_0x18FF3D80();

				Set_Wait_Time_Notify_MOBILUS_MON(2);
				_STEP_NOTIFY_MOBILUS_MON++;
			}
			break;
		case STEP3:		// 6ms
			{
				if(TIMER_END != Check_Wait_Time_Notify_MOBILUS_MON())	{	break;	}

				Notify_VCU_STEER_MOT_ST_0x18FF4080();
				Notify_VCU_COMMUNICATION_ST_0x18FF3180();

				Set_Wait_Time_Notify_MOBILUS_MON(2);
				_STEP_NOTIFY_MOBILUS_MON++;
			}
			break;
		case STEP4:		// 8ms
			{
				if(TIMER_END != Check_Wait_Time_Notify_MOBILUS_MON())	{	break;	}

				Notify_VCU_STEER_MOT_ST2_0x18FF4180();
				Notify_VCU_BAT_ST_0x18FF4580();

				Set_Wait_Time_Notify_MOBILUS_MON(12);
				_STEP_NOTIFY_MOBILUS_MON++;
			}
			break;
		case STEP5:		// 20ms
			{
				if(TIMER_END != Check_Wait_Time_Notify_MOBILUS_MON())	{	break;	}

				Notify_VCU_SYS_ST_0x0CFF3080();
				Notify_VCU_BULK_DRV_ST_0x0CFF3580();
				Notify_VCU_BULK_STR_ST_0x0CFF3680();

				Set_Wait_Time_Notify_MOBILUS_MON(20);
				_STEP_NOTIFY_MOBILUS_MON++;
			}
			break;
		case STEP6:		// 40ms
			{
				if(TIMER_END != Check_Wait_Time_Notify_MOBILUS_MON())	{	break;	}

				Notify_VCU_SYS_ST_0x0CFF3080();
				Notify_VCU_BULK_DRV_ST_0x0CFF3580();
				Notify_VCU_BULK_STR_ST_0x0CFF3680();

				Set_Wait_Time_Notify_MOBILUS_MON(10);
				_STEP_NOTIFY_MOBILUS_MON++;
			}
			break;
		case STEP7:		// 50ms
			{
				if(TIMER_END != Check_Wait_Time_Notify_MOBILUS_MON())	{	break;	}

				Notify_VCU_DRV_MOT_ST_0x18FF3A80();
				Notify_VCU_DRV_MOT_ST2_0x18FF3B80();

				Set_Wait_Time_Notify_MOBILUS_MON(2);
				_STEP_NOTIFY_MOBILUS_MON++;
			}
			break;
		case STEP8:		// 52ms
			{
				if(TIMER_END != Check_Wait_Time_Notify_MOBILUS_MON())	{	break;	}

				Notify_VCU_DRV_MOT_ST3_0x18FF3C80();
				Notify_VCU_DRV_MOT_ST4_0x18FF3D80();

				Set_Wait_Time_Notify_MOBILUS_MON(2);
				_STEP_NOTIFY_MOBILUS_MON++;
			}
			break;
		case STEP9:		// 54ms
			{
				if(TIMER_END != Check_Wait_Time_Notify_MOBILUS_MON())	{	break;	}

				Notify_VCU_STEER_MOT_ST_0x18FF4080();

				Set_Wait_Time_Notify_MOBILUS_MON(6);
				_STEP_NOTIFY_MOBILUS_MON++;
			}
			break;
		case STEP10:	// 60ms
			{
				if(TIMER_END != Check_Wait_Time_Notify_MOBILUS_MON())	{	break;	}

				Notify_VCU_SYS_ST_0x0CFF3080();
				Notify_VCU_BULK_DRV_ST_0x0CFF3580();
				Notify_VCU_BULK_STR_ST_0x0CFF3680();

				Set_Wait_Time_Notify_MOBILUS_MON(20);
				_STEP_NOTIFY_MOBILUS_MON++;
			}
			break;
		case STEP11:	// 80ms
			{
				//Tiemer Waite//
				if(TIMER_END != Check_Wait_Time_Notify_MOBILUS_MON())	{	break;	}

				Notify_VCU_SYS_ST_0x0CFF3080();
				Notify_VCU_BULK_DRV_ST_0x0CFF3580();
				Notify_VCU_BULK_STR_ST_0x0CFF3680();

				Set_Wait_Time_Notify_MOBILUS_MON(20);
				_STEP_NOTIFY_MOBILUS_MON = STEP0;		// 100ms 에서 다시 시작
			}
			break;
	}
	return comm_result;
}
