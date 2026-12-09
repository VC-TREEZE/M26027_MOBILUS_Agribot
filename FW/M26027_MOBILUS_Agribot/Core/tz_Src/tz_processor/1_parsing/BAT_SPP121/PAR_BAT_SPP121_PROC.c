#include "PAR_BAT_SPP121.h"

/*
 * BAT_SPP121 : 배터리 BMS 수신 값 처리
 *  수신 원시값 -> 물리값 -> proc_comm.bat (이 파일에서만 갱신)
 *  메시지별 미수신(BAT_SPP121_MSG_TIMEOUT_MS) 은 원시값 0 -> 물리값 0
 *  전체 미수신(rcv_state = false : BAT_SPP121_PARSING_TIMEOUT_MS) 시 값 모두 0
 */


uint8_t Proc_Parsing_Data_BAT_SPP121(uint8_t rcv_state)
{
	pst_proc_bat bat = &proc_comm.bat;
	st_BAT_SPP121_RCV *par = &BAT_SPP121_PARSING_DATA;

	// 무수신 : 0x501 (팩 전압 · 전류) 기준
	if((rcv_state != true) || (par->IS_RD_BMS_Info1_PackStatus_0x501 != true))
	{
		memset(bat, 0, sizeof(st_proc_bat));
		return false;
	}

	bat->ready_st = true;
	bat->alive_st = par->live_count;

	// 0x501 팩 전압 · 전류
	bat->voltage_v_st = (float)par->BMS_Info1_PackStatus_0x501.CMD.BMS_TotalVoltage * 0.01f;
	bat->current_a_st = (float)par->BMS_Info1_PackStatus_0x501.CMD.BMS_Current * 0.001f;

	// 0x503 셀 전압 · 온도 최저/최고
	bat->cell_v_min_st = (float)par->BMS_Info3_CellTempMinMax_0x503.CMD.BMS_CellVoltageMin * 0.0001f;
	bat->cell_v_max_st = (float)par->BMS_Info3_CellTempMinMax_0x503.CMD.BMS_CellVoltageMax * 0.0001f;
	bat->temp_min_c_st = (float)par->BMS_Info3_CellTempMinMax_0x503.CMD.BMS_TempMin * 0.01f;
	bat->temp_max_c_st = (float)par->BMS_Info3_CellTempMinMax_0x503.CMD.BMS_TempMax * 0.01f;

	// 0x504 상태 · 경고 비트
	bat->relay_on_st = par->BMS_Info4_FlagStatus_0x504.CMD.BMS_RelayOn;
	bat->charging_st = par->BMS_Info4_FlagStatus_0x504.CMD.BMS_Charging;
	bat->discharging_st = par->BMS_Info4_FlagStatus_0x504.CMD.BMS_Discharging;
	bat->charger_in_st = par->BMS_Info4_FlagStatus_0x504.CMD.BMS_ChargeIn;
	bat->alarm_bits_st = (uint32_t)par->BMS_Info4_FlagStatus_0x504.b8[2]
						| ((uint32_t)par->BMS_Info4_FlagStatus_0x504.b8[3] << 8)
						| ((uint32_t)par->BMS_Info4_FlagStatus_0x504.b8[4] << 16)
						| ((uint32_t)par->BMS_Info4_FlagStatus_0x504.b8[5] << 24);

	// 0x507 용량 · SOC
	bat->remain_ah_st = (float)par->BMS_Info5_Capacity_0x507.CMD.BMS_SOH * 0.1f;
	bat->soc_pct_st = (float)par->BMS_Info5_Capacity_0x507.CMD.BMS_UserSOC;
	bat->real_soc_pct_st = (float)par->BMS_Info5_Capacity_0x507.CMD.BMS_RealSOC;

	// 0x511 ~ 0x514 셀 전압 01 ~ 14
	bat->cell_v_st[0] = (float)par->BMS_Info6_CellVolt01_04_0x511.CMD.BMS_CellVoltage01 * 0.0001f;
	bat->cell_v_st[1] = (float)par->BMS_Info6_CellVolt01_04_0x511.CMD.BMS_CellVoltage02 * 0.0001f;
	bat->cell_v_st[2] = (float)par->BMS_Info6_CellVolt01_04_0x511.CMD.BMS_CellVoltage03 * 0.0001f;
	bat->cell_v_st[3] = (float)par->BMS_Info6_CellVolt01_04_0x511.CMD.BMS_CellVoltage04 * 0.0001f;
	bat->cell_v_st[4] = (float)par->BMS_Info7_CellVolt05_08_0x512.CMD.BMS_CellVoltage05 * 0.0001f;
	bat->cell_v_st[5] = (float)par->BMS_Info7_CellVolt05_08_0x512.CMD.BMS_CellVoltage06 * 0.0001f;
	bat->cell_v_st[6] = (float)par->BMS_Info7_CellVolt05_08_0x512.CMD.BMS_CellVoltage07 * 0.0001f;
	bat->cell_v_st[7] = (float)par->BMS_Info7_CellVolt05_08_0x512.CMD.BMS_CellVoltage08 * 0.0001f;
	bat->cell_v_st[8] = (float)par->BMS_Info8_CellVolt09_12_0x513.CMD.BMS_CellVoltage09 * 0.0001f;
	bat->cell_v_st[9] = (float)par->BMS_Info8_CellVolt09_12_0x513.CMD.BMS_CellVoltage10 * 0.0001f;
	bat->cell_v_st[10] = (float)par->BMS_Info8_CellVolt09_12_0x513.CMD.BMS_CellVoltage11 * 0.0001f;
	bat->cell_v_st[11] = (float)par->BMS_Info8_CellVolt09_12_0x513.CMD.BMS_CellVoltage12 * 0.0001f;
	bat->cell_v_st[12] = (float)par->BMS_Info9_CellVolt13_14_0x514.CMD.BMS_CellVoltage13 * 0.0001f;
	bat->cell_v_st[13] = (float)par->BMS_Info9_CellVolt13_14_0x514.CMD.BMS_CellVoltage14 * 0.0001f;

	// 0x517 ~ 0x519 온도 1 ~ 8
	bat->temp_c_st[0] = (float)par->BMS_Info10_Temp1_3_0x517.CMD.BMS_Temp1 * 0.01f;
	bat->temp_c_st[1] = (float)par->BMS_Info10_Temp1_3_0x517.CMD.BMS_Temp2 * 0.01f;
	bat->temp_c_st[2] = (float)par->BMS_Info10_Temp1_3_0x517.CMD.BMS_Temp3 * 0.01f;
	bat->temp_c_st[3] = (float)par->BMS_Info11_Temp4_6_0x518.CMD.BMS_Temp4 * 0.01f;
	bat->temp_c_st[4] = (float)par->BMS_Info11_Temp4_6_0x518.CMD.BMS_Temp5 * 0.01f;
	bat->temp_c_st[5] = (float)par->BMS_Info11_Temp4_6_0x518.CMD.BMS_Temp6 * 0.01f;
	bat->temp_c_st[6] = (float)par->BMS_Info12_Temp7_8_0x519.CMD.BMS_Temp7 * 0.01f;
	bat->temp_c_st[7] = (float)par->BMS_Info12_Temp7_8_0x519.CMD.BMS_Temp8 * 0.01f;

	return true;
}
