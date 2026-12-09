#include "PAR_RMT_CRSF.h"

/*
 * RMT_CRSF : 리모컨 수신 값 정리
 *  CRSF_PAR_DATA 채널 원시값을 proc_comm.rmt 에 넣는다. (스틱 % / 스위치 위치 / 다이얼 %)
 *  채널 -> 차량 명령(제어권 · EMS · 기어 · 엑셀 · 조향) 연결은 Active 단계에서 한다.
 *  무수신 (rcv_state = false : RMT_CRSF_PARSING_TIMEOUT_MS 미수신, 또는 IS_READY = false : 시작 후 RC 프레임 미수신)
 *   : 스틱 · 다이얼 = 0, 스위치 = PROC_RMT_SW_UNKNOWN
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
	[PROC_RMT_POT_LS] = RMT_CRSF_CH_POT_LS,
	[PROC_RMT_POT_RS] = RMT_CRSF_CH_POT_RS,
};


// 11bit 원시값 -> -100 ~ +100 %
static float Raw_To_Pct_RMT_CRSF(uint16_t raw)
{
	float pct = ((float)raw - RMT_CRSF_RAW_CENTER) * 100.0f / RMT_CRSF_RAW_SPAN;

	if(pct > 100.0f)		{pct = 100.0f;}
	else if(pct < -100.0f)	{pct = -100.0f;}

	return pct;
}

// 스틱 % : 방향 적용 + 중립 불감대 (불감대 밖은 0 ~ 100 % 로 다시 펼쳐 끊김 없이 이어짐)
static float Stick_Pct_RMT_CRSF(uint8_t ch, float dir)
{
	float pct = Raw_To_Pct_RMT_CRSF(CRSF_PAR_DATA.CH_RAW[ch]) * dir;
	float mag = (pct < 0.0f) ? -pct : pct;

	if(mag <= RMT_CRSF_STICK_DEADBAND_PCT)	{return 0.0f;}

	mag = (mag - RMT_CRSF_STICK_DEADBAND_PCT) * 100.0f / (100.0f - RMT_CRSF_STICK_DEADBAND_PCT);
	return (pct < 0.0f) ? -mag : mag;
}

// 스위치 위치 : -100 % = 위, 0 % = 가운데, +100 % = 아래
static uint8_t Sw_Pos_RMT_CRSF(uint8_t ch)
{
	float pct = Raw_To_Pct_RMT_CRSF(CRSF_PAR_DATA.CH_RAW[ch]);

	if(pct < RMT_CRSF_SW_LOW_PCT)	{return PROC_RMT_SW_UP;}
	if(pct > RMT_CRSF_SW_HIGH_PCT)	{return PROC_RMT_SW_DOWN;}
	return PROC_RMT_SW_MID;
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
		for(i = 0; i < PROC_RMT_SW_CNT; i++)	{rmt->sw_st[i] = PROC_RMT_SW_UNKNOWN;}
		for(i = 0; i < PROC_RMT_POT_CNT; i++)	{rmt->pot_pct_st[i] = 0.0f;}
		return false;
	}

	rmt->ready_st = true;
	rmt->link_lq_st = (CRSF_PAR_DATA.LINK_LQ_READY == true) ? CRSF_PAR_DATA.LINK_UPLINK_LQ : 0;
	rmt->alive_st = CRSF_PAR_DATA.SYS_ALIVE_CNT;
	rmt->rcv_tick = CRSF_PAR_DATA.RC_LAST_TICK;

	// 스틱
	rmt->l_stick_x_pct_st = Stick_Pct_RMT_CRSF(RMT_CRSF_CH_L_STICK_X, RMT_CRSF_DIR_L_STICK_X);
	rmt->l_stick_y_pct_st = Stick_Pct_RMT_CRSF(RMT_CRSF_CH_L_STICK_Y, RMT_CRSF_DIR_L_STICK_Y);
	rmt->r_stick_x_pct_st = Stick_Pct_RMT_CRSF(RMT_CRSF_CH_R_STICK_X, RMT_CRSF_DIR_R_STICK_X);
	rmt->r_stick_y_pct_st = Stick_Pct_RMT_CRSF(RMT_CRSF_CH_R_STICK_Y, RMT_CRSF_DIR_R_STICK_Y);

	// 스위치 · 다이얼
	for(i = 0; i < PROC_RMT_SW_CNT; i++)	{rmt->sw_st[i] = Sw_Pos_RMT_CRSF(_sw_ch_RMT_CRSF[i]);}
	for(i = 0; i < PROC_RMT_POT_CNT; i++)	{rmt->pot_pct_st[i] = Raw_To_Pct_RMT_CRSF(CRSF_PAR_DATA.CH_RAW[_pot_ch_RMT_CRSF[i]]);}

	return true;
}
