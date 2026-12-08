#include "../CANOPEN_DRV_common.h"

/*
 * 구동 모터 명령 API : proc_comm.drv_motor[ch] 입력(XXX_cmd)을 명령 조건에 맞춰 쓴다. (drv_ch_api.h 명령 조건)
 * 변수 이름 규칙 : XXX_cmd 송신 / XXX_st 수신 / XXX_prev 이전 값 / XXX_tick 1ms 시각
 */


// ch 범위 : DRV_CH_ALL = 0 ~ DRV_CH_CNT-1, 그 외 한 채널 (잘못된 값 = false)
static uint8_t Ch_Range_DRV_CH(uint8_t ch, uint8_t *first, uint8_t *last)
{
	if(ch == DRV_CH_ALL)
	{
		*first = 0;
		*last = DRV_CH_CNT - 1;
		return true;
	}
	if(ch >= DRV_CH_CNT)	{return false;}
	*first = ch;
	*last = ch;
	return true;
}

// 차량 전진 = + 속도 0.1Hz (수신 값은 기어 진행 방향 = +)
static int32_t Vehicle_Speed_DRV_CH(pst_proc_drv_motor drv)
{
	return (drv->gear_cmd == DRV_CH_GEAR_R) ? -drv->speed_01hz_st : drv->speed_01hz_st;
}

static void Accel_Zero_DRV_CH(pst_proc_drv_motor drv)
{
	drv->speed_mps_cmd = 0.0f;
	drv->torque_001a_cmd = 0;
}


/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// 기어 / 가속 / 제동 / 정지 (채널 하나 처리 -> ch 범위 반복)

// 기어 : P 정지 상태만 / N 항상 / D, R 반대 방향 주행 중 거부. 바뀌면 가속 0
static uint8_t Gear_Ch_DRV_CH(pst_proc_drv_motor drv, uint8_t gear)
{
	int32_t v = Vehicle_Speed_DRV_CH(drv);
	int32_t stop_01hz = Drv_Mps_To_01Hz(DRV_GEAR_STOP_SPD_MPS);
	uint8_t accept;

	if(gear > DRV_CH_GEAR_D)		{return false;}
	if(gear == drv->gear_cmd)		{return true;}

	if(drv->ready_st != true)
	{
		accept = true;						// 미준비 : 모터 지령 없음
	}
	else
	{
		switch(gear)
		{
			case DRV_CH_GEAR_P:	accept = ((v <= stop_01hz) && (v >= -stop_01hz)) ? true : false;	break;
			case DRV_CH_GEAR_D:	accept = (v >= -stop_01hz) ? true : false;							break;
			case DRV_CH_GEAR_R:	accept = (v <= stop_01hz) ? true : false;							break;
			default:			accept = true;														break;		// N
		}
	}
	if(accept != true)	{return false;}

	drv->gear_cmd = gear;
	Accel_Zero_DRV_CH(drv);
	return true;
}

// 가속 공통 조건 : 준비 + 긴급정지 아님 + 기어 R / D
static uint8_t Accel_Accept_DRV_CH(pst_proc_drv_motor drv)
{
	if(drv->ready_st != true)	{return false;}
	if(drv->emg_cmd != 0)		{return false;}
	if((drv->gear_cmd != DRV_CH_GEAR_R) && (drv->gear_cmd != DRV_CH_GEAR_D))	{return false;}
	return true;
}

static uint8_t Speed_Ch_DRV_CH(pst_proc_drv_motor drv, float speed_mps)
{
	if(speed_mps < 0.0f)						{return false;}
	if(Accel_Accept_DRV_CH(drv) != true)		{return false;}

	drv->mode_cmd = DRV_CH_MODE_SPEED;
	drv->speed_mps_cmd = speed_mps;
	drv->torque_001a_cmd = 0;
	drv->brake_pct_cmd = 0.0f;
	drv->stop_cmd = 0;
	return true;
}

static uint8_t Torque_Ch_DRV_CH(pst_proc_drv_motor drv, uint16_t torque_001a)
{
	if(Accel_Accept_DRV_CH(drv) != true)		{return false;}

	drv->mode_cmd = DRV_CH_MODE_TORQUE;
	drv->torque_001a_cmd = torque_001a;
	drv->speed_mps_cmd = 0.0f;
	drv->brake_pct_cmd = 0.0f;
	drv->stop_cmd = 0;
	return true;
}

// 브레이크 > 0 : 가속 0
static uint8_t Brake_Ch_DRV_CH(pst_proc_drv_motor drv, float brake_pct)
{
	if(brake_pct < 0.0f)	{brake_pct = 0.0f;}
	if(brake_pct > 100.0f)	{brake_pct = 100.0f;}

	if(brake_pct > 0.0f)	{Accel_Zero_DRV_CH(drv);}
	drv->brake_pct_cmd = brake_pct;
	drv->stop_cmd = 0;
	return true;
}

static uint8_t Coast_Ch_DRV_CH(pst_proc_drv_motor drv)
{
	Accel_Zero_DRV_CH(drv);
	drv->brake_pct_cmd = 0.0f;
	drv->stop_cmd = 0;
	return true;
}

static uint8_t Stop_Ch_DRV_CH(pst_proc_drv_motor drv)
{
	Accel_Zero_DRV_CH(drv);
	drv->brake_pct_cmd = 0.0f;
	drv->stop_cmd = 1;
	return true;
}

static uint8_t Emg_Stop_Ch_DRV_CH(pst_proc_drv_motor drv)
{
	Accel_Zero_DRV_CH(drv);
	drv->brake_pct_cmd = 0.0f;
	drv->stop_cmd = 0;
	drv->emg_cmd = 1;
	return true;
}

// 해제 시 가속 0 : 해제 즉시 재출발 방지 (0x11 유지 -> 다음 가속 지령에서 모드 전환 확인 후 주행)
static uint8_t Emg_Release_Ch_DRV_CH(pst_proc_drv_motor drv)
{
	Accel_Zero_DRV_CH(drv);
	drv->brake_pct_cmd = 0.0f;
	drv->stop_cmd = 0;
	drv->emg_cmd = 0;
	return true;
}


uint8_t Ctrl_Gear_DRV_CH(uint8_t ch, uint8_t gear)
{
	uint8_t w, first, last, ret = true;

	if(Ch_Range_DRV_CH(ch, &first, &last) != true)	{return false;}
	for(w = first; w <= last; w++)
	{
		if(Gear_Ch_DRV_CH(&proc_comm.drv_motor[w], gear) != true)	{ret = false;}
	}
	return ret;
}

uint8_t Ctrl_Speed_DRV_CH(uint8_t ch, float speed_mps)
{
	uint8_t w, first, last, ret = true;

	if(Ch_Range_DRV_CH(ch, &first, &last) != true)	{return false;}
	for(w = first; w <= last; w++)
	{
		if(Speed_Ch_DRV_CH(&proc_comm.drv_motor[w], speed_mps) != true)	{ret = false;}
	}
	return ret;
}

uint8_t Ctrl_Torque_DRV_CH(uint8_t ch, uint16_t torque_001a)
{
	uint8_t w, first, last, ret = true;

	if(Ch_Range_DRV_CH(ch, &first, &last) != true)	{return false;}
	for(w = first; w <= last; w++)
	{
		if(Torque_Ch_DRV_CH(&proc_comm.drv_motor[w], torque_001a) != true)	{ret = false;}
	}
	return ret;
}

uint8_t Ctrl_Brake_DRV_CH(uint8_t ch, float brake_pct)
{
	uint8_t w, first, last;

	if(Ch_Range_DRV_CH(ch, &first, &last) != true)	{return false;}
	for(w = first; w <= last; w++)	{Brake_Ch_DRV_CH(&proc_comm.drv_motor[w], brake_pct);}
	return true;
}

uint8_t Ctrl_Coast_DRV_CH(uint8_t ch)
{
	uint8_t w, first, last;

	if(Ch_Range_DRV_CH(ch, &first, &last) != true)	{return false;}
	for(w = first; w <= last; w++)	{Coast_Ch_DRV_CH(&proc_comm.drv_motor[w]);}
	return true;
}

uint8_t Ctrl_Stop_DRV_CH(uint8_t ch)
{
	uint8_t w, first, last;

	if(Ch_Range_DRV_CH(ch, &first, &last) != true)	{return false;}
	for(w = first; w <= last; w++)	{Stop_Ch_DRV_CH(&proc_comm.drv_motor[w]);}
	return true;
}

uint8_t Ctrl_Emg_Stop_DRV_CH(uint8_t ch)
{
	uint8_t w, first, last;

	if(Ch_Range_DRV_CH(ch, &first, &last) != true)	{return false;}
	for(w = first; w <= last; w++)	{Emg_Stop_Ch_DRV_CH(&proc_comm.drv_motor[w]);}
	return true;
}

uint8_t Ctrl_Emg_Release_DRV_CH(uint8_t ch)
{
	uint8_t w, first, last;

	if(Ch_Range_DRV_CH(ch, &first, &last) != true)	{return false;}
	for(w = first; w <= last; w++)	{Emg_Release_Ch_DRV_CH(&proc_comm.drv_motor[w]);}
	return true;
}


/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// 제한값 (0 = 기본값, 채널 명령이 주기마다 채널에 적용 : 값이 같으면 송신 생략)

// max_speed_mps : 최대 속도 m/s (0 = CANOPEN_DRV_DEF_MAX_SPEED_MPS)
uint8_t Ctrl_Set_Max_Speed_DRV_CH(uint8_t ch, float max_speed_mps)
{
	uint8_t w, first, last;

	if(Ch_Range_DRV_CH(ch, &first, &last) != true)	{return false;}
	if(max_speed_mps < 0.0f)	{max_speed_mps = 0.0f;}
	for(w = first; w <= last; w++)	{proc_comm.drv_motor[w].max_speed_mps_cmd = max_speed_mps;}
	return true;
}

// acc_mps2 / dec_mps2 : 가속도 / 감속도 m/s^2 (0 = CANOPEN_DRV_DEF_ACC_MPS2 / DEC_MPS2)
uint8_t Ctrl_Set_Acc_Dec_DRV_CH(uint8_t ch, float acc_mps2, float dec_mps2)
{
	uint8_t w, first, last;

	if(Ch_Range_DRV_CH(ch, &first, &last) != true)	{return false;}
	if(acc_mps2 < 0.0f)	{acc_mps2 = 0.0f;}
	if(dec_mps2 < 0.0f)	{dec_mps2 = 0.0f;}
	for(w = first; w <= last; w++)
	{
		proc_comm.drv_motor[w].acc_mps2_cmd = acc_mps2;
		proc_comm.drv_motor[w].dec_mps2_cmd = dec_mps2;
	}
	return true;
}

// speed_01hz : 위치 고정 복귀 속도 0.1Hz (0 = CANOPEN_DRV_POSITION_SPEED_01HZ)
uint8_t Ctrl_Set_Lock_Speed_DRV_CH(uint8_t ch, uint16_t speed_01hz)
{
	uint8_t w, first, last;

	if(Ch_Range_DRV_CH(ch, &first, &last) != true)	{return false;}
	for(w = first; w <= last; w++)	{proc_comm.drv_motor[w].position_speed_01hz_cmd = speed_01hz;}
	return true;
}


/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// 상태 (ch 한 채널, 잘못된 ch = 0)

uint8_t IS_Ready_DRV_CH(uint8_t ch)
{
	if(ch >= DRV_CH_CNT)	{return false;}
	return proc_comm.drv_motor[ch].ready_st;
}

// 위치 고정 성립 (모드 에코 0x03 확인)
uint8_t IS_Lock_DRV_CH(uint8_t ch)
{
	if(ch >= DRV_CH_CNT)	{return false;}
	return proc_comm.drv_motor[ch].lock_st;
}

// 정지 판정 : |속도| <= DRV_GEAR_STOP_SPD_MPS (기어 P 변경 가능)
uint8_t IS_Stopped_DRV_CH(uint8_t ch)
{
	int32_t stop_01hz = Drv_Mps_To_01Hz(DRV_GEAR_STOP_SPD_MPS);
	int32_t v;

	if(ch >= DRV_CH_CNT)	{return false;}
	v = proc_comm.drv_motor[ch].speed_01hz_st;
	return ((v <= stop_01hz) && (v >= -stop_01hz)) ? true : false;
}

uint8_t IS_Fb_Lost_DRV_CH(uint8_t ch)
{
	if(ch >= DRV_CH_CNT)	{return false;}
	return proc_comm.drv_motor[ch].fb_lost_st;
}

// 지령 종류 DRV_ACT_* (drv_ch_cmd.h)
uint8_t Get_Act_DRV_CH(uint8_t ch)
{
	if(ch >= DRV_CH_CNT)	{return DRV_ACT_NONE;}
	return proc_comm.drv_motor[ch].act_cmd;
}

uint8_t Get_Gear_DRV_CH(uint8_t ch)
{
	if(ch >= DRV_CH_CNT)	{return DRV_CH_GEAR_P;}
	return proc_comm.drv_motor[ch].gear_cmd;
}

// 드라이버 고장 DRV_HW_FAULT_* (0 = 정상)
uint8_t Get_Fault_DRV_CH(uint8_t ch)
{
	if(ch >= DRV_CH_CNT)	{return 0;}
	return proc_comm.drv_motor[ch].fault_st;
}

// 현재 속도 m/s (기어 진행 방향 = +)
float Get_Speed_Mps_DRV_CH(uint8_t ch)
{
	if(ch >= DRV_CH_CNT)	{return 0.0f;}
	return proc_comm.drv_motor[ch].speed_mps_st;
}
