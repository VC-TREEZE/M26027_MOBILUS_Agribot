#include "PAR_RMT_CRSF.h"

/*
 * RMT_CRSF : 리모컨 수신 값 정리
 *  CRSF_PAR_DATA 채널 원시값을 proc_comm.rmt 에 넣는다. (스틱 % / 스위치 위치 / 다이얼 %)
 *  리모컨 키 -> 차량 명령 값(proc_comm.rmt.*_cmd) 매칭 (Proc_Remote_Key_RMT_CRSF)
 *   좌 스틱 종 : 위 = 가속 0 ~ 100.0 %, 아래 = 브레이크 0 ~ 100.0 % (중앙 ±RMT_CRSF_ACC_DEADBAND_RAW 불감대)
 *   다이얼 S1 : 최대 속도 (끝 RMT_CRSF_MAX_SPD_MIN_MPS 1 / 중앙 _MID_MPS 3 / 끝 _MAX_MPS 5 m/s) 261216
 *   우 스틱 횡 : 조향 -100.0 ~ +100.0 % (리모컨 오른쪽 + -> VCU 조향 % 는 왼쪽 +, RMT_CRSF_STEER_DIR 261231)
 *               중앙 ±RMT_CRSF_STEER_DEADBAND_RAW 불감대, ±RMT_CRSF_STEER_HYST_RAW 이하 떨림 무시
 *               제로턴 방향 +1 오른쪽 / -1 왼쪽 / 0 (±RMT_CRSF_ZERO_TURN_DEADBAND_PCT 안), 회전 속도는 가속 값
 *   스위치 (1) 바깥으로 민 위치 / (2) 가운데 / (3) 당긴 위치
 *    SF (2단) : (1) EMS OFF, (2) EMS ON
 *    SE : (1) 제어권 OFF, (2) 제어권 ON 속도 제어, (3) 제어권 ON 토크 제어
 *    SA : (1) D, (2) N, (3) R
 *    SB : (1) P (위치 고정), (2) P 해제 · 셀프 파킹 해제 (기본 제어), (3) 정지 + 셀프 파킹
 *         -> (1) · (3) 기어 = P (SA 무시). 주행 중이면 ctrl_mode 가 브레이크 감속 -> 위치 고정 (-> 셀프 파킹)
 *    SC : 2륜 조향 (1) 전륜, (2) 후륜, (3) 2륜 해제 -> SD
 *    SD : 4륜 조향 (1) 크랩(동위상), (2) 4WS(역위상), (3) 제로턴
 *    SH (2단 복귀형) : 누름 = 부저 (rmt.buzzer_cmd, 출력은 sys_control Check_Buzzer : EMS 부저가 우선)
 *    SG : 미정
 *   조향 모드 우선 : 셀프 파킹(SB (3)) > SC (1)/(2) > SD
 *  키 값의 적용 조건(정지 중 기어 · 조향 모드 변경, 제어권 획득 시 가속 0 확인 등)은 Active 단계(ctrl_mode)에서 한다.
 *  무수신 (rcv_state = false : RMT_CRSF_PARSING_TIMEOUT_MS 미수신, 또는 IS_READY = false : 시작 후 RC 프레임 미수신)
 *   : 스틱 · 다이얼 = 0, 스위치 = PROC_RMT_SW_UNKNOWN
 *   : 키 값 = 제어권 OFF, 가속 · 브레이크 · 조향 0, P, 셀프 파킹 해제 (M26016 VCU 리모컨 동기 끊김과 같음)
 */


// 스위치 번호(PROC_RMT_SW_*) -> 채널 번호
static const uint8_t _sw_ch_RMT_CRSF[PROC_RMT_SW_CNT] =
{
	[PROC_RMT_SW_A] = RMT_CRSF_CH_SW_A,
	[PROC_RMT_SW_B] = RMT_CRSF_CH_SW_B,
	[PROC_RMT_SW_C] = RMT_CRSF_CH_SW_C,
	[PROC_RMT_SW_D] = RMT_CRSF_CH_SW_D,
	[PROC_RMT_SW_E] = RMT_CRSF_CH_SW_E,
	[PROC_RMT_SW_F] = RMT_CRSF_CH_SW_F,
	[PROC_RMT_SW_G] = RMT_CRSF_CH_SW_G,
	[PROC_RMT_SW_H] = RMT_CRSF_CH_SW_H,
};

// 다이얼 번호(PROC_RMT_POT_*) -> 채널 번호
static const uint8_t _pot_ch_RMT_CRSF[PROC_RMT_POT_CNT] =
{
	[PROC_RMT_POT_S1] = RMT_CRSF_CH_POT_S1,
	[PROC_RMT_POT_S2] = RMT_CRSF_CH_POT_S2,
};


// 중앙 ~ 끝 원시값 폭 (diff = 원시값 - 중앙, 부호로 위 / 아래 선택, 끝 여유 뺌)
static float Raw_Span_RMT_CRSF(float diff)
{
	return ((diff >= 0.0f) ? (RMT_CRSF_RAW_MAX - RMT_CRSF_RAW_CENTER) : (RMT_CRSF_RAW_CENTER - RMT_CRSF_RAW_MIN)) - RMT_CRSF_RAW_END_MARGIN;
}

// 11bit 원시값 -> -100 ~ +100 %
static float Raw_To_Pct_RMT_CRSF(uint16_t raw)
{
	float diff = (float)raw - RMT_CRSF_RAW_CENTER;
	float pct = diff * 100.0f / Raw_Span_RMT_CRSF(diff);

	if(pct > 100.0f)		{pct = 100.0f;}
	else if(pct < -100.0f)	{pct = -100.0f;}

	return pct;
}

// 스틱 % : 방향 적용 (불감대 없음, 중앙 ~ 끝 = 0 ~ ±100 %)
static float Stick_Pct_RMT_CRSF(uint8_t ch, float dir)
{
	return Raw_To_Pct_RMT_CRSF(CRSF_PAR_DATA.CH_RAW[ch]) * dir;
}

// 가속 · 브레이크 스틱 % : 중앙 ±RMT_CRSF_ACC_DEADBAND_RAW = 0, 불감대 밖 ~ 끝을 0 ~ 100 % 로
static float Acc_Stick_Pct_RMT_CRSF(uint8_t ch, float dir)
{
	float raw_diff = (float)CRSF_PAR_DATA.CH_RAW[ch] - RMT_CRSF_RAW_CENTER;
	float diff = raw_diff * dir;
	float mag = (diff < 0.0f) ? -diff : diff;

	if(mag <= RMT_CRSF_ACC_DEADBAND_RAW)	{return 0.0f;}

	mag = (mag - RMT_CRSF_ACC_DEADBAND_RAW) * 100.0f / (Raw_Span_RMT_CRSF(raw_diff) - RMT_CRSF_ACC_DEADBAND_RAW);
	if(mag > 100.0f)	{mag = 100.0f;}

	return (diff < 0.0f) ? -mag : mag;
}

// 조향 스틱 % : 중앙 ±RMT_CRSF_STEER_DEADBAND_RAW = 0, 마지막 적용 원시값에서 ±RMT_CRSF_STEER_HYST_RAW 이하 변화는 무시
//  스틱을 한 위치에 두어도 원시값이 1 ~ 2 씩 떨려 조향 목표가 바뀌고 조향 모터가 계속 미세 위치를 잡는 문제 (261215)
static float _steer_raw_RMT_CRSF = RMT_CRSF_RAW_CENTER;		// 마지막 적용 원시값
static float Steer_Stick_Pct_RMT_CRSF(uint8_t ch, float dir)
{
	float raw = (float)CRSF_PAR_DATA.CH_RAW[ch];
	float diff = raw - _steer_raw_RMT_CRSF;
	float pct;

	if((diff > RMT_CRSF_STEER_HYST_RAW) || (diff < -RMT_CRSF_STEER_HYST_RAW))	{_steer_raw_RMT_CRSF = raw;}

	diff = _steer_raw_RMT_CRSF - RMT_CRSF_RAW_CENTER;
	if((diff <= RMT_CRSF_STEER_DEADBAND_RAW) && (diff >= -RMT_CRSF_STEER_DEADBAND_RAW))	{return 0.0f;}

	pct = diff * 100.0f / Raw_Span_RMT_CRSF(diff);
	if(pct > 100.0f)		{pct = 100.0f;}
	else if(pct < -100.0f)	{pct = -100.0f;}
	return pct * dir;
}

// 스위치 위치 : -100 % = 위, 0 % = 가운데, +100 % = 아래
static uint8_t Sw_Pos_RMT_CRSF(uint8_t ch)
{
	float pct = Raw_To_Pct_RMT_CRSF(CRSF_PAR_DATA.CH_RAW[ch]);

	if(pct < RMT_CRSF_SW_LOW_PCT)	{return PROC_RMT_SW_UP;}
	if(pct > RMT_CRSF_SW_HIGH_PCT)	{return PROC_RMT_SW_DOWN;}
	return PROC_RMT_SW_MID;
}


// 리모컨 키 초기값 (무수신) : 제어권 OFF, 입력 0, P
static void Reset_Remote_Key_RMT_CRSF(pst_proc_rmt rmt)
{
	rmt->acc_pct_cmd = 0.0f;
	rmt->brk_pct_cmd = 0.0f;
	rmt->steer_pct_cmd = 0.0f;
	rmt->zero_turn_dir_cmd = 0;
	rmt->buzzer_cmd = 0;
	rmt->max_spd_pct_cmd = 0.0f;
	rmt->max_spd_mps_cmd = RMT_CRSF_MAX_SPD_MIN_MPS;
	rmt->ems_cmd = 0;
	rmt->ctrl_cmd = 0;
	rmt->drv_md_cmd = 0;
	rmt->gear_cmd = 0;
	rmt->parking_cmd = 1;
	rmt->stop_cmd = 0;
	rmt->self_parking_cmd = 0;
	rmt->steer_md_cmd = 0;

	proc_comm.remote_key_ctrl_mode_cmd = 0;
}

// 리모컨 키 -> 차량 명령 값 (proc_comm.rmt.*_cmd)
static void Proc_Remote_Key_RMT_CRSF(pst_proc_rmt rmt)
{
	float spd_pct;								// 최대 속도 다이얼 -100 ~ +100 %

	// 좌 스틱 종방향 : 위 = 가속, 아래 = 브레이크 (0 ~ 100.0 %)
	rmt->acc_pct_cmd = (rmt->l_stick_y_pct_st > 0.0f) ? rmt->l_stick_y_pct_st : 0.0f;
	rmt->brk_pct_cmd = (rmt->l_stick_y_pct_st < 0.0f) ? -rmt->l_stick_y_pct_st : 0.0f;

	// 다이얼 S1 : 최대 속도 (261216) 아래 끝 MIN 1 / 중앙 MID 3 / 위 끝 MAX 5 m/s, 중앙 기준 양쪽 직선 (불감대 없음)
	//  max_spd_pct_cmd : 표시용 0 (아래 끝) ~ 50 (중앙) ~ 100 % (위 끝)
	spd_pct = Raw_To_Pct_RMT_CRSF(CRSF_PAR_DATA.CH_RAW[RMT_CRSF_CH_MAX_SPD]) * RMT_CRSF_DIR_MAX_SPD;
	rmt->max_spd_pct_cmd = (spd_pct + 100.0f) * 0.5f;
	if(spd_pct >= 0.0f)	{rmt->max_spd_mps_cmd = RMT_CRSF_MAX_SPD_MID_MPS + (spd_pct * (RMT_CRSF_MAX_SPD_MAX_MPS - RMT_CRSF_MAX_SPD_MID_MPS) / 100.0f);}
	else				{rmt->max_spd_mps_cmd = RMT_CRSF_MAX_SPD_MID_MPS + (spd_pct * (RMT_CRSF_MAX_SPD_MID_MPS - RMT_CRSF_MAX_SPD_MIN_MPS) / 100.0f);}

	// 우 스틱 횡방향 : 조향 -100.0 ~ +100.0 % (리모컨 오른쪽 + -> VCU 왼쪽 +, 261231)
	rmt->steer_pct_cmd = rmt->r_stick_x_pct_st * RMT_CRSF_STEER_DIR;

	// 제로턴 방향 : 우 스틱 횡 방향만 (불감대 ±10 %), 스틱 오른쪽 = 오른쪽 회전
	if(rmt->r_stick_x_pct_st > RMT_CRSF_ZERO_TURN_DEADBAND_PCT)			{rmt->zero_turn_dir_cmd = 1;}	// 오른쪽 (ZERO_TURN_DIR_RIGHT)
	else if(rmt->r_stick_x_pct_st < -RMT_CRSF_ZERO_TURN_DEADBAND_PCT)	{rmt->zero_turn_dir_cmd = -1;}	// 왼쪽 (ZERO_TURN_DIR_LEFT)
	else															{rmt->zero_turn_dir_cmd = 0;}

	// SF (2단) : (1) EMS OFF, (2) EMS ON
	rmt->ems_cmd = (rmt->sw_st[PROC_RMT_SW_F] == RMT_CRSF_SW2_POS2) ? 1 : 0;

	// SE : (1) 제어권 OFF, (2) 제어권 ON 속도 제어, (3) 제어권 ON 토크 제어
	switch(rmt->sw_st[PROC_RMT_SW_E])
	{
		case RMT_CRSF_SW_POS2:	{rmt->ctrl_cmd = 1;	rmt->drv_md_cmd = 0;}	break;
		case RMT_CRSF_SW_POS3:	{rmt->ctrl_cmd = 1;	rmt->drv_md_cmd = 1;}	break;
		default:				{rmt->ctrl_cmd = 0;}	break;
	}
	proc_comm.remote_key_ctrl_mode_cmd = rmt->ctrl_cmd;		// sys_control.c 제어권 판단

	// SB : (1) P, (2) P 해제 · 셀프 파킹 해제 (기본 제어), (3) 정상정지 + 셀프 파킹
	rmt->parking_cmd = (rmt->sw_st[PROC_RMT_SW_B] == RMT_CRSF_SW_POS1) ? 1 : 0;
	rmt->self_parking_cmd = (rmt->sw_st[PROC_RMT_SW_B] == RMT_CRSF_SW_POS3) ? 1 : 0;
	rmt->stop_cmd = rmt->self_parking_cmd;		// 정지 시퀀스 (브레이크 역토크 감속 -> 위치 고정 -> 셀프 파킹)

	// SA : (1) D, (2) N, (3) R  (P · 셀프 파킹이면 기어 = P)
	if((rmt->parking_cmd == 1) || (rmt->self_parking_cmd == 1))
	{
		rmt->gear_cmd = 0;		// P
	}
	else
	{
		switch(rmt->sw_st[PROC_RMT_SW_A])
		{
			case RMT_CRSF_SW_POS1:	{rmt->gear_cmd = 3;}	break;	// D
			case RMT_CRSF_SW_POS3:	{rmt->gear_cmd = 1;}	break;	// R
			default:				{rmt->gear_cmd = 2;}	break;	// N
		}
	}

	// 조향 모드 : 셀프 파킹 > SC (1) 전륜 / (2) 후륜 > SC (3) 2륜 해제 -> SD (1) 크랩 / (2) 4WS / (3) 제로턴
	if(rmt->self_parking_cmd == 1)
	{
		rmt->steer_md_cmd = 5;		// Parking(X)
	}
	else if(rmt->sw_st[PROC_RMT_SW_C] == RMT_CRSF_SW_POS1)
	{
		rmt->steer_md_cmd = 0;		// Front
	}
	else if(rmt->sw_st[PROC_RMT_SW_C] == RMT_CRSF_SW_POS2)
	{
		rmt->steer_md_cmd = 1;		// Rear
	}
	else
	{
		switch(rmt->sw_st[PROC_RMT_SW_D])
		{
			case RMT_CRSF_SW_POS1:	{rmt->steer_md_cmd = 2;}	break;	// Crab (동위상)
			case RMT_CRSF_SW_POS2:	{rmt->steer_md_cmd = 3;}	break;	// Opposite (4WS 역위상)
			default:				{rmt->steer_md_cmd = 4;}	break;	// ZeroTurn
		}
	}

	// SH (2단 복귀형) : (2) 누름 = 부저
	rmt->buzzer_cmd = (rmt->sw_st[PROC_RMT_SW_H] == RMT_CRSF_SW2_POS2) ? 1 : 0;

	// SG : 미정
}


uint8_t Proc_Parsing_Data_RMT_CRSF(uint8_t rcv_state)
{
	pst_proc_rmt rmt = &proc_comm.rmt;
	uint8_t i;

	if((rcv_state != true) || (CRSF_PAR_DATA.IS_READY != true))
	{
		rmt->ready_st = false;
		rmt->link_lq_st = 0;
		rmt->l_stick_x_pct_st = 0.0f;
		rmt->l_stick_y_pct_st = 0.0f;
		rmt->r_stick_x_pct_st = 0.0f;
		rmt->r_stick_y_pct_st = 0.0f;
		_steer_raw_RMT_CRSF = RMT_CRSF_RAW_CENTER;
		for(i = 0; i < PROC_RMT_SW_CNT; i++)	{rmt->sw_st[i] = PROC_RMT_SW_UNKNOWN;}
		for(i = 0; i < PROC_RMT_POT_CNT; i++)	{rmt->pot_pct_st[i] = 0.0f;}
		Reset_Remote_Key_RMT_CRSF(rmt);
		return false;
	}

	rmt->ready_st = true;
	rmt->link_lq_st = (CRSF_PAR_DATA.LINK_LQ_READY == true) ? CRSF_PAR_DATA.LINK_UPLINK_LQ : 0;
	rmt->alive_st = CRSF_PAR_DATA.SYS_ALIVE_CNT;
	rmt->rcv_tick = CRSF_PAR_DATA.RC_LAST_TICK;

	// 스틱
	rmt->l_stick_x_pct_st = Stick_Pct_RMT_CRSF(RMT_CRSF_CH_L_STICK_X, RMT_CRSF_DIR_L_STICK_X);
	rmt->l_stick_y_pct_st = Acc_Stick_Pct_RMT_CRSF(RMT_CRSF_CH_L_STICK_Y, RMT_CRSF_DIR_L_STICK_Y);
	rmt->r_stick_x_pct_st = Steer_Stick_Pct_RMT_CRSF(RMT_CRSF_CH_R_STICK_X, RMT_CRSF_DIR_R_STICK_X);
	rmt->r_stick_y_pct_st = Stick_Pct_RMT_CRSF(RMT_CRSF_CH_R_STICK_Y, RMT_CRSF_DIR_R_STICK_Y);

	// 스위치 · 다이얼
	for(i = 0; i < PROC_RMT_SW_CNT; i++)	{rmt->sw_st[i] = Sw_Pos_RMT_CRSF(_sw_ch_RMT_CRSF[i]);}
	for(i = 0; i < PROC_RMT_POT_CNT; i++)	{rmt->pot_pct_st[i] = Raw_To_Pct_RMT_CRSF(CRSF_PAR_DATA.CH_RAW[_pot_ch_RMT_CRSF[i]]);}

	// 리모컨 키 -> 차량 명령 값
	Proc_Remote_Key_RMT_CRSF(rmt);

	return true;
}
