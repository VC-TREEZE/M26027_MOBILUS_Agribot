#include "PAR_USER_CMD.h"

/*
 * USER_CMD : 데모(시험용) 명령 처리 ※ 검증 후 삭제 예정
 *  수신한 명령을 명령 API(조향 str_ch_api.h / 구동 drv_ch_api.h)로 넣는다. 모터 송신은 2_active 채널 명령이 한다.
 */


/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// [0x010] 조향
//  - 원점(0x01) : Ctrl_Home_STR_CH(FL, STR_HOME_SQ2) 을 명령이 원점으로 바뀔 때 1회 호출
//  - 스트로크(0x03) : Ctrl_Home_STR_CH(FL, STR_HOME_STROKE) 을 명령이 스트로크로 바뀔 때 1회 호출 (측정 -> 원점)
//  - 조향(0x02) : -100.0 ~ 100.0 % -> 각도 (100 % = 스트로크 절반 = CANOPEN_STR_STROKE_DEG / 2)
//                 Ctrl_Steer_STR_CH(FL, 각도, 기본 각속도) -> 조향 채널 명령(str_ch_cmd)이 위치 지령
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
					if(Ctrl_Home_STR_CH(PROC_CH_FL, STR_HOME_SQ2) != STR_CMD_OK)	{return false;}
				}
			}
			break;
		case USER_CMD_CMD_STROKE:
			{
				// 명령이 스트로크로 바뀔 때 1회 (접수 실패 시 다음 수신에서 재시도)
				if(_cmd_st_prev_USER_CMD != USER_CMD_CMD_STROKE)
				{
					if(Ctrl_Home_STR_CH(PROC_CH_FL, STR_HOME_STROKE) != STR_CMD_OK)	{return false;}
				}
			}
			break;
		case USER_CMD_CMD_STEER:
			{
				steer_pct = (float)pkt->steer_01pct * 0.1f;
				if(steer_pct > 100.0f)		{steer_pct = 100.0f;}
				if(steer_pct < -100.0f)		{steer_pct = -100.0f;}

				Ctrl_Steer_STR_CH(PROC_CH_FL, steer_pct * 0.01f * (CANOPEN_STR_STROKE_DEG * 0.5f), 0.0f);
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
//  대상 비트(B1)의 채널마다 받은 명령을 기억하고, 수신 중에는 매 루프 명령 API(drv_ch_api.h)로 넣는다.
//  - 최대 속도(0x01) : Ctrl_Set_Limit_DRV_CH 최대 속도 (0 = 기본 CANOPEN_DRV_DEF_MAX_SPEED_MPS) / 주행 명령은 그대로
//  - 속도 제어(0x02) : Ctrl_Set_Limit_DRV_CH 가감속 (0 = 기본값) + Ctrl_Drive_Speed_DRV_CH(ch, 기어, 속도)
//  - 토크 제어(0x03) : Ctrl_Drive_Torque_DRV_CH(ch, 기어, 스로틀 %)  (100 % = DRV_TORQUE_100PCT_001A, 램프로 순차 변화)
//  - 기어 / 가속 조건은 명령 API 가 처리 (P 정지 상태만, 반대 방향 주행 중 기어 거부 -> 관성 등)
//  수신 끊김(rcv_state = false) : 명령 API 를 부르지 않음 -> DRV_CMD_TIMEOUT_MS 후 채널 명령이 제동 -> 위치 고정

typedef struct
{
	uint8_t valid;						// 주행 명령 수신
	uint8_t gear;
	uint8_t torque_md;					// 1: 토크 제어 (0x03), 0: 속도 제어 (0x02)
	float value;						// 속도 m/s 또는 스로틀 %
	float max_speed_mps;
	float acc_mps2;
	float dec_mps2;
}st_USER_CMD_DRV_CH;

static st_USER_CMD_DRV_CH _drv_ch_USER_CMD[PROC_CH_CNT];		// 채널별 마지막 명령


uint8_t Proc_Parsing_Data_USER_CMD_DRV(uint8_t rcv_state)
{
	const st_USER_CMD_0x011 *pkt = &USER_CMD_PARSING_DATA.cmd_0x011.CMD;
	st_USER_CMD_DRV_CH *c;
	float throttle_pct;
	uint8_t ch;

	if(rcv_state != true)
	{
		for(ch = 0; ch < PROC_CH_CNT; ch++)	{_drv_ch_USER_CMD[ch].valid = false;}		// 재수신 시 이전 주행 명령 사용 안 함
		return false;
	}

	if((pkt->target & USER_CMD_DRV_TARGET_ALL) == 0U)	{return false;}
	if(pkt->gear > USER_CMD_DRV_GEAR_D)					{return false;}

	for(ch = 0; ch < PROC_CH_CNT; ch++)
	{
		c = &_drv_ch_USER_CMD[ch];

		if((pkt->target & (1U << ch)) != 0U)
		{
			switch(pkt->cmd)
			{
				case USER_CMD_DRV_CMD_MAX_SPEED:
					{
						c->max_speed_mps = (float)pkt->max_speed_001mps * 0.01f;
					}
					break;
				case USER_CMD_DRV_CMD_SPEED:
					{
						c->valid = true;
						c->gear = pkt->gear;
						c->torque_md = false;
						c->value = (float)pkt->speed_001mps * 0.01f;
						c->acc_mps2 = (float)pkt->acc_01mps2 * 0.1f;
						c->dec_mps2 = (float)pkt->dec_01mps2 * 0.1f;
					}
					break;
				case USER_CMD_DRV_CMD_TORQUE:
					{
						throttle_pct = (float)pkt->throttle_01pct * 0.1f;
						if(throttle_pct > 100.0f)	{throttle_pct = 100.0f;}

						c->valid = true;
						c->gear = pkt->gear;
						c->torque_md = true;
						c->value = throttle_pct;
					}
					break;
				default:
					break;
			}
		}

		// 매 루프 명령 API 호출 (끊김 판단 DRV_CMD_TIMEOUT_MS 갱신)
		Ctrl_Set_Limit_DRV_CH(ch, c->max_speed_mps, c->acc_mps2, c->dec_mps2);
		if(c->valid != true)	{continue;}
		if(c->torque_md == true)	{Ctrl_Drive_Torque_DRV_CH(ch, c->gear, c->value);}
		else						{Ctrl_Drive_Speed_DRV_CH(ch, c->gear, c->value);}
		Ctrl_Brake_DRV_CH(ch, 0.0f);
	}

	return true;
}
