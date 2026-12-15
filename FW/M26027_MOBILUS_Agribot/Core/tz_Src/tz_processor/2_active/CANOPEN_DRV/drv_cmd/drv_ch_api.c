#include "../CANOPEN_DRV_common.h"

/*
 * 구동 모터 명령 API : proc_comm.drv_motor[ch] 입력(XXX_cmd)을 명령 조건에 맞춰 쓴다. (drv_ch_api.h 명령 조건)
 * 변수 이름 규칙 : XXX_cmd 송신 / XXX_st 수신 / XXX_prev 이전 값 / XXX_tick 1ms 시각
 */


// 명령 인자 (채널 반복 처리용)
typedef struct
{
	uint8_t gear;
	uint8_t mode;					// DRV_CH_MODE_SPEED / TORQUE
	float speed_mps;
	uint16_t torque_001a;
	float pct;						// 브레이크 %
	float max_speed_mps;
	float acc_mps2;
	float dec_mps2;
}st_DRV_CH_ARG;

typedef uint8_t (*DRV_CH_FUNC)(pst_proc_drv_motor, const st_DRV_CH_ARG *);


// ch 범위 반복 : DRV_CH_ALL = 4륜. 반환 = 첫 거부 이유 (나머지 채널도 처리)
static uint8_t Ch_Loop_DRV_CH(uint8_t ch, DRV_CH_FUNC func, const st_DRV_CH_ARG *arg)
{
	uint8_t w, first, last, res, ret = DRV_CMD_OK;

	if(ch == DRV_CH_ALL)			{first = 0;		last = DRV_CH_CNT - 1;}
	else if(ch < DRV_CH_CNT)		{first = ch;	last = ch;}
	else							{return DRV_CMD_REJ_CH;}

	for(w = first; w <= last; w++)
	{
		res = func(&proc_comm.drv_motor[w], arg);
		if((res != DRV_CMD_OK) && (ret == DRV_CMD_OK))	{ret = res;}
	}
	return ret;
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

// 기어 : P 정지 상태만 / N 항상 / D, R 반대 방향 주행 중 거부
static uint8_t Gear_Accept_DRV_CH(pst_proc_drv_motor drv, uint8_t gear)
{
	int32_t v = Vehicle_Speed_DRV_CH(drv);
	int32_t stop_01hz = Drv_Mps_To_01Hz(DRV_GEAR_STOP_SPD_MPS);

	if(gear > DRV_CH_GEAR_D)		{return false;}
	if(gear == drv->gear_cmd)		{return true;}

	switch(gear)
	{
		case DRV_CH_GEAR_P:	return ((v <= stop_01hz) && (v >= -stop_01hz)) ? true : false;
		case DRV_CH_GEAR_D:	return (v >= -stop_01hz) ? true : false;
		case DRV_CH_GEAR_R:	return (v <= stop_01hz) ? true : false;
		default:			return true;		// N
	}
}


/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// 채널 하나 처리

// 주행 : 기어 -> (긴급정지 해제 대기) -> 모드 / 가속 (정상정지 / 긴급정지는 Ctrl_Release_DRV_CH 로만 해제)
static uint8_t Drive_Ch_DRV_CH(pst_proc_drv_motor drv, const st_DRV_CH_ARG *arg)
{
	uint8_t accel_on = (arg->mode == DRV_CH_MODE_TORQUE) ? (arg->torque_001a > 0U) : (arg->speed_mps > 0.0f);

	drv->cmd_tick = HAL_GetTick();
	if(drv->ready_st != true)	{return DRV_CMD_REJ_NOT_READY;}
	if(drv->emg_cmd != 0)		{return DRV_CMD_REJ_EMG;}

	// 기어 거부 : 기존 기어 유지 + 가속 0 (관성)
	if(Gear_Accept_DRV_CH(drv, arg->gear) != true)
	{
		Accel_Zero_DRV_CH(drv);
		return DRV_CMD_REJ_GEAR;
	}
	drv->gear_cmd = arg->gear;

	// 긴급정지 해제 후 : 가속 0 을 한 번 받기 전에는 가속 무시 (해제 즉시 출발 방지)
	if(drv->emg_release_wait_cmd == true)
	{
		if(accel_on == true)
		{
			Accel_Zero_DRV_CH(drv);
			return DRV_CMD_REJ_WAIT;
		}
		drv->emg_release_wait_cmd = false;
	}

	drv->mode_cmd = arg->mode;
	drv->speed_mps_cmd = arg->speed_mps;
	drv->torque_001a_cmd = arg->torque_001a;
	return DRV_CMD_OK;
}

// 브레이크 : 값만 저장 (> 0 이면 채널 명령이 가속 무시)
static uint8_t Brake_Ch_DRV_CH(pst_proc_drv_motor drv, const st_DRV_CH_ARG *arg)
{
	float pct = arg->pct;

	if(pct < 0.0f)		{pct = 0.0f;}
	if(pct > 100.0f)	{pct = 100.0f;}

	drv->cmd_tick = HAL_GetTick();
	drv->brake_pct_cmd = pct;
	return DRV_CMD_OK;
}

static uint8_t Stop_Ch_DRV_CH(pst_proc_drv_motor drv, const st_DRV_CH_ARG *arg)
{
	(void)arg;
	drv->cmd_tick = HAL_GetTick();
	Accel_Zero_DRV_CH(drv);
	drv->stop_cmd = 1;
	return DRV_CMD_OK;
}

static uint8_t Emg_Stop_Ch_DRV_CH(pst_proc_drv_motor drv, const st_DRV_CH_ARG *arg)
{
	(void)arg;
	drv->cmd_tick = HAL_GetTick();
	Accel_Zero_DRV_CH(drv);
	drv->stop_cmd = 0;
	drv->emg_cmd = 1;
	return DRV_CMD_OK;
}

// 해제 : 긴급정지였으면 가속 0 확인 대기 (0x11 유지 -> 가속 0 -> 가속 > 0 에서 모드 전환 확인 후 주행)
static uint8_t Release_Ch_DRV_CH(pst_proc_drv_motor drv, const st_DRV_CH_ARG *arg)
{
	(void)arg;
	drv->cmd_tick = HAL_GetTick();
	if(drv->emg_cmd != 0)
	{
		Accel_Zero_DRV_CH(drv);
		drv->emg_release_wait_cmd = true;
	}
	drv->stop_cmd = 0;
	drv->emg_cmd = 0;
	return DRV_CMD_OK;
}

static uint8_t Limit_Ch_DRV_CH(pst_proc_drv_motor drv, const st_DRV_CH_ARG *arg)
{
	drv->max_speed_mps_cmd = (arg->max_speed_mps > 0.0f) ? arg->max_speed_mps : 0.0f;
	// 상한 : 무부하 실측 최고 속도 (PWM 100 %) - 리모컨 / VCU / USER_CMD 모두 여기서 막음
	if(drv->max_speed_mps_cmd > CANOPEN_DRV_DEF_MAX_SPEED_MPS)	{drv->max_speed_mps_cmd = CANOPEN_DRV_DEF_MAX_SPEED_MPS;}
	drv->acc_mps2_cmd = (arg->acc_mps2 > 0.0f) ? arg->acc_mps2 : 0.0f;
	drv->dec_mps2_cmd = (arg->dec_mps2 > 0.0f) ? arg->dec_mps2 : 0.0f;
	return DRV_CMD_OK;
}


/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// 주행 / 제동

// speed_mps : 목표 속도 m/s (크기, 방향 = 기어, 음수 = 0). 최대 속도 초과는 드라이버 최대 속도(Ctrl_Set_Limit)로 제한
uint8_t Ctrl_Drive_Speed_DRV_CH(uint8_t ch, uint8_t gear, float speed_mps)
{
	st_DRV_CH_ARG arg = {0};

	arg.gear = gear;
	arg.mode = DRV_CH_MODE_SPEED;
	arg.speed_mps = (speed_mps > 0.0f) ? speed_mps : 0.0f;
	return Ch_Loop_DRV_CH(ch, Drive_Ch_DRV_CH, &arg);
}

// accel_pct : 가속 0 ~ 100 % -> 토크 0 ~ DRV_TORQUE_100PCT_001A (방향 = 기어), 채널 명령이 램프로 순차 변화
uint8_t Ctrl_Drive_Torque_DRV_CH(uint8_t ch, uint8_t gear, float accel_pct)
{
	st_DRV_CH_ARG arg = {0};

	if(accel_pct < 0.0f)	{accel_pct = 0.0f;}
	if(accel_pct > 100.0f)	{accel_pct = 100.0f;}

	arg.gear = gear;
	arg.mode = DRV_CH_MODE_TORQUE;
	arg.torque_001a = (uint16_t)(accel_pct * 0.01f * (float)DRV_TORQUE_100PCT_001A + 0.5f);
	return Ch_Loop_DRV_CH(ch, Drive_Ch_DRV_CH, &arg);
}

// brake_pct : 0 ~ 100 % (> 0 이면 가속 무시 -> 역토크 제동 -> 정지 근사 후 위치 고정)
uint8_t Ctrl_Brake_DRV_CH(uint8_t ch, float brake_pct)
{
	st_DRV_CH_ARG arg = {0};

	arg.pct = brake_pct;
	return Ch_Loop_DRV_CH(ch, Brake_Ch_DRV_CH, &arg);
}


/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// 정지 / 해제

uint8_t Ctrl_Stop_DRV_CH(uint8_t ch)
{
	return Ch_Loop_DRV_CH(ch, Stop_Ch_DRV_CH, NULL);
}

uint8_t Ctrl_Emg_Stop_DRV_CH(uint8_t ch)
{
	return Ch_Loop_DRV_CH(ch, Emg_Stop_Ch_DRV_CH, NULL);
}

uint8_t Ctrl_Release_DRV_CH(uint8_t ch)
{
	return Ch_Loop_DRV_CH(ch, Release_Ch_DRV_CH, NULL);
}


/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// 설정 (0 = 기본값, 채널 명령이 주기마다 채널에 적용 : 값이 같으면 송신 생략)
//  max_speed_mps : 최대 속도 m/s   (0 = CANOPEN_DRV_DEF_MAX_SPEED_MPS)
//  acc / dec     : 가속도 / 감속도 m/s^2 (0 = CANOPEN_DRV_DEF_ACC_MPS2 / DEC_MPS2)

uint8_t Ctrl_Set_Limit_DRV_CH(uint8_t ch, float max_speed_mps, float acc_mps2, float dec_mps2)
{
	st_DRV_CH_ARG arg = {0};

	arg.max_speed_mps = max_speed_mps;
	arg.acc_mps2 = acc_mps2;
	arg.dec_mps2 = dec_mps2;
	return Ch_Loop_DRV_CH(ch, Limit_Ch_DRV_CH, &arg);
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

// 정지 판정 : |속도| <= DRV_GEAR_STOP_SPD_MPS (기어 P / 방향 변경 가능)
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

// 명령 끊김 (DRV_CMD_TIMEOUT_MS 동안 명령 API 호출 없음 -> 제동 -> 위치 고정)
uint8_t IS_Cmd_Lost_DRV_CH(uint8_t ch)
{
	if(ch >= DRV_CH_CNT)	{return false;}
	return proc_comm.drv_motor[ch].cmd_lost_st;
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
