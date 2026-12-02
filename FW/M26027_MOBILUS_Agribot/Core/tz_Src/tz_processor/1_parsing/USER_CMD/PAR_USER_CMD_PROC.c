#include "PAR_USER_CMD.h"

/*
 * USER_CMD : 데모(시험용) 명령 처리 ※ 검증 후 삭제 예정
 *  수신한 명령을 제어 함수 / 제어 입력에 넣는다.
 *   - 원점(0x01) : Ctrl_Home_CANOPEN_STR_FL() 을 명령이 원점으로 바뀔 때 1회 호출
 *   - 스트로크(0x03) : Ctrl_Stroke_CANOPEN_STR_FL() 을 명령이 스트로크로 바뀔 때 1회 호출 (측정 -> 원점)
 *   - 조향(0x02) : -100.0 ~ 100.0 % -> 각도 (100 % = 스트로크 절반 = CANOPEN_STR_STROKE_DEG / 2)
 *                  proc_comm.str_motor[FL].angle_deg_cmd 에 입력 -> 조향 채널 명령(str_ch_cmd)이 위치 지령
 *                  (원점 완료 후 적용, 채널 소프트 리밋 적용)
 *  수신 끊김(rcv_state = false) : 마지막 지령 유지
 */

static uint8_t _cmd_st_prev_USER_CMD = USER_CMD_CMD_NONE;		// 이전 수신 명령 (원점 1회 호출 판단)


uint8_t Proc_Parsing_Data_USER_CMD(uint8_t rcv_state)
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
