#include "PAR_USER_CMD.h"

/*
 * USER_CMD : 데모(시험용) 명령 처리 ※ 검증 후 삭제 예정
 *  수신한 명령을 제어 함수 / 제어 입력(proc_comm)에 넣는다. 모터 송신은 2_active 채널 명령이 한다.
 */


/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// [0x010] 조향
//  - 원점(0x01) : Ctrl_Home_CANOPEN_STR_FL() 을 명령이 원점으로 바뀔 때 1회 호출
//  - 스트로크(0x03) : Ctrl_Stroke_CANOPEN_STR_FL() 을 명령이 스트로크로 바뀔 때 1회 호출 (측정 -> 원점)
//  - 조향(0x02) : -100.0 ~ 100.0 % -> 각도 (100 % = 스트로크 절반 = CANOPEN_STR_STROKE_DEG / 2)
//                 proc_comm.str_motor[FL].angle_deg_cmd 에 입력 -> 조향 채널 명령(str_ch_cmd)이 위치 지령
//                 (원점 완료 후 적용, 채널 소프트 리밋 적용)
//  수신 끊김(rcv_state = false) : 마지막 지령 유지

static uint8_t _cmd_st_prev_USER_CMD = USER_CMD_CMD_NONE;		// 이전 수신 명령 (원점 1회 호출 판단)


uint8_t Proc_Parsing_Data_USER_CMD_STR(uint8_t rcv_state)
{
	const st_USER_CMD_0x010 *pkt = &USER_CMD_PARSING_DATA.cmd_0x010.CMD;
	float steer_pct;

	if(rcv_state != true)
	{
		_cmd_st_prev_USER_CMD = USER_CMD_CMD_NONE;
		return false;
	}

	if(pkt->target != USER_CMD_TARGET_STR_FL)	{return false;}

	switch(pkt->cmd)
	{
		case USER_CMD_CMD_HOME:
			{
				// 명령이 원점으로 바뀔 때 1회 (접수 실패 시 다음 수신에서 재시도)
				if(_cmd_st_prev_USER_CMD != USER_CMD_CMD_HOME)
				{
					if(Ctrl_Home_CANOPEN_STR_FL() != true)	{return false;}
				}
			}
			break;
		case USER_CMD_CMD_STROKE:
			{
				// 명령이 스트로크로 바뀔 때 1회 (접수 실패 시 다음 수신에서 재시도)
				if(_cmd_st_prev_USER_CMD != USER_CMD_CMD_STROKE)
				{
					if(Ctrl_Stroke_CANOPEN_STR_FL() != true)	{return false;}
				}
			}
			break;
		case USER_CMD_CMD_STEER:
			{
				steer_pct = (float)pkt->steer_01pct * 0.1f;
				if(steer_pct > 100.0f)		{steer_pct = 100.0f;}
				if(steer_pct < -100.0f)		{steer_pct = -100.0f;}

				proc_comm.str_motor[PROC_CH_FL].angle_deg_cmd = steer_pct * 0.01f * (CANOPEN_STR_STROKE_DEG * 0.5f);
			}
			break;
		default:
			break;
	}

	_cmd_st_prev_USER_CMD = pkt->cmd;
	return true;
}


/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// [0x011] 구동
//  대상 비트(B1)의 채널마다 proc_comm.drv_motor[ch] 입력 값만 넣는다 -> 구동 채널 명령(drv_ch_cmd)이 모터 지령
//  - 최대 속도(0x01) : max_speed_mps_cmd (0 = 기본 CANOPEN_DRV_DEF_MAX_SPEED_MPS) / 기어·모드는 그대로
//  - 속도 제어(0x02) : gear_cmd, mode_cmd = 속도, speed_mps_cmd, acc_mps2_cmd, dec_mps2_cmd (0 = 기본값)
//  - 토크 제어(0x03) : gear_cmd, mode_cmd = 토크, torque_001a_cmd = 스로틀 % x USER_CMD_DRV_TORQUE_MAX_001A
//  - 기어 P = 잠김, N = 토크 0, R/D = 방향 (drv_ch_cmd.h 판단 순서)
//  수신 끊김(rcv_state = false) : 끊긴 순간 1회 모든 채널 speed_mps_cmd / torque_001a_cmd = 0 (기어 유지 -> 감속 / 대기)

static uint8_t _rcv_st_prev_USER_CMD_DRV = false;				// 이전 수신 상태 (끊김 1회 처리 판단)


static void Drv_Cmd_Zero_USER_CMD(void)
{
	uint8_t ch;

	for(ch = 0; ch < PROC_CH_CNT; ch++)
	{
		proc_comm.drv_motor[ch].speed_mps_cmd = 0.0f;
		proc_comm.drv_motor[ch].torque_001a_cmd = 0;
	}
}

uint8_t Proc_Parsing_Data_USER_CMD_DRV(uint8_t rcv_state)
{
	const st_USER_CMD_0x011 *pkt = &USER_CMD_PARSING_DATA.cmd_0x011.CMD;
	pst_proc_drv_motor drv;
	float throttle_pct;
	uint8_t ch;

	if(rcv_state != true)
	{
		if(_rcv_st_prev_USER_CMD_DRV == true)	{Drv_Cmd_Zero_USER_CMD();}
		_rcv_st_prev_USER_CMD_DRV = false;
		return false;
	}
	_rcv_st_prev_USER_CMD_DRV = true;

	if((pkt->target & USER_CMD_DRV_TARGET_ALL) == 0U)	{return false;}
	if(pkt->gear > USER_CMD_DRV_GEAR_D)					{return false;}

	for(ch = 0; ch < PROC_CH_CNT; ch++)
	{
		if((pkt->target & (1U << ch)) == 0U)	{continue;}
		drv = &proc_comm.drv_motor[ch];

		switch(pkt->cmd)
		{
			case USER_CMD_DRV_CMD_MAX_SPEED:
				{
					drv->max_speed_mps_cmd = (float)pkt->max_speed_001mps * 0.01f;
				}
				break;
			case USER_CMD_DRV_CMD_SPEED:
				{
					drv->gear_cmd = pkt->gear;
					drv->mode_cmd = DRV_CH_MODE_SPEED;
					drv->speed_mps_cmd = (float)pkt->speed_001mps * 0.01f;
					drv->acc_mps2_cmd = (float)pkt->acc_01mps2 * 0.1f;
					drv->dec_mps2_cmd = (float)pkt->dec_01mps2 * 0.1f;
				}
				break;
			case USER_CMD_DRV_CMD_TORQUE:
				{
					throttle_pct = (float)pkt->throttle_01pct * 0.1f;
					if(throttle_pct > 100.0f)	{throttle_pct = 100.0f;}

					drv->gear_cmd = pkt->gear;
					drv->mode_cmd = DRV_CH_MODE_TORQUE;
					drv->torque_001a_cmd = (uint16_t)(throttle_pct * 0.01f * (float)USER_CMD_DRV_TORQUE_MAX_001A + 0.5f);
				}
				break;
			default:
				break;
		}
	}

	return true;
}
