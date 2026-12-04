#include "../CANOPEN_DRV_common.h"

/*
 * 채널 데이터 : proc_comm.drv_motor[ch] (st_proc_drv_motor) 를 포인터로 넘겨 처리한다.
 * 변수 이름 규칙 : XXX_cmd 송신 / XXX_st 수신 / XXX_prev 이전 값 / XXX_tick 1ms 시각
 */


// 수신 값(ready_st / speed_01hz_st 등)은 파싱(PAR_CANOPEN_DRV_PROC.c)에서 가공한 proc_comm.drv_motor[] 를 사용한다.
typedef struct
{
	uint8_t (*Velocity)(int16_t);
	uint8_t (*Torque)(int16_t);
	uint8_t (*Stop)(uint8_t);
	void (*Set_Limit)(float, float, float);
	uint8_t (*Position)(int32_t, uint16_t);
	const st_CANOPEN_DRV_PROC *proc;
}st_DRV_CH_CMD_FUNC;

static const st_DRV_CH_CMD_FUNC DRV_CH_CMD_FUNC[DRV_CH_CNT] =
{
	{Ctrl_Velocity_Mode_CANOPEN_DRV_FL, Ctrl_Torque_Mode_CANOPEN_DRV_FL, Ctrl_Stop_CANOPEN_DRV_FL, Ctrl_Set_Limit_CANOPEN_DRV_FL, Ctrl_Relative_Position_Mode_CANOPEN_DRV_FL, &CANOPEN_DRV_FL_PROC_DATA},
	{Ctrl_Velocity_Mode_CANOPEN_DRV_FR, Ctrl_Torque_Mode_CANOPEN_DRV_FR, Ctrl_Stop_CANOPEN_DRV_FR, Ctrl_Set_Limit_CANOPEN_DRV_FR, Ctrl_Relative_Position_Mode_CANOPEN_DRV_FR, &CANOPEN_DRV_FR_PROC_DATA},
	{Ctrl_Velocity_Mode_CANOPEN_DRV_RL, Ctrl_Torque_Mode_CANOPEN_DRV_RL, Ctrl_Stop_CANOPEN_DRV_RL, Ctrl_Set_Limit_CANOPEN_DRV_RL, Ctrl_Relative_Position_Mode_CANOPEN_DRV_RL, &CANOPEN_DRV_RL_PROC_DATA},
	{Ctrl_Velocity_Mode_CANOPEN_DRV_RR, Ctrl_Torque_Mode_CANOPEN_DRV_RR, Ctrl_Stop_CANOPEN_DRV_RR, Ctrl_Set_Limit_CANOPEN_DRV_RR, Ctrl_Relative_Position_Mode_CANOPEN_DRV_RR, &CANOPEN_DRV_RR_PROC_DATA},
};

static uint32_t _proc_tick_CANOPEN_DRV = 0;						// 처리 주기 시각
static uint8_t _lock_cmd_prev_CANOPEN_DRV[DRV_CH_CNT];			// 잠김(정상정지) 송신 완료


/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// 브레이크 : 현재 속도가 0이 될 때까지의 역토크 계산
//  입력 drv->gear_cmd         : DRV_CH_GEAR_R / N / D (현재 기어)
//       drv->brake_pct_cmd    : 브레이크 0 ~ 100 %
//       drv->emg_cmd          : 1 = 긴급 정지 (브레이크 100% + 역토크 상한 DRV_BRK_EMG_001A)
//       drv->speed_01hz_st    : 현재 속도 0.1Hz (모터에서 읽은 값, 차량 전진 = +)
//  출력 drv->brake_torque_001a_cmd : 송신할 역토크 0.01A (차량 전진 = +, 항상 속도 반대 방향)
//  반환 true = 모터 잠김 요청
//        - 정지 : |속도| <= DRV_BRK_STOP_SPD_MPS
//        - 역주행 방지 : 속도 부호가 제동 시작 방향(brake_dir_st_prev)과 반대 (역토크로 0을 지나침)
//
//  역토크 = 상한(DRV_BRK_MAX_001A 또는 DRV_BRK_EMG_001A) x 브레이크% x 감쇠
//   감쇠 : |속도| < DRV_BRK_FADE_SPD_MPS 구간에서 속도에 비례해 줄임 (최소 DRV_BRK_FADE_MIN)
//          -> 정지 직전 역토크가 반대 방향 구동으로 넘어가는 것 방지
//   밀림 : 기어 방향과 반대로 움직이면 (D에서 후진 / R에서 전진) 감쇠 없이 적용

uint8_t Drv_Brake_Calc(pst_proc_drv_motor drv)
{
	int32_t speed_st = drv->speed_01hz_st;
	int32_t abs_speed_st = (speed_st < 0) ? -speed_st : speed_st;
	int8_t dir_st = (speed_st > 0) ? 1 : ((speed_st < 0) ? -1 : 0);
	float brake_pct = (drv->emg_cmd != 0) ? 100.0f : drv->brake_pct_cmd;
	float torque_max = (drv->emg_cmd != 0) ? (float)DRV_BRK_EMG_001A : (float)DRV_BRK_MAX_001A;
	int32_t stop_01hz = Drv_Mps_To_01Hz(DRV_BRK_STOP_SPD_MPS);		// 사용자 입력 m/s -> 0.1Hz
	int32_t fade_01hz = Drv_Mps_To_01Hz(DRV_BRK_FADE_SPD_MPS);
	float fade;
	float torque;

	drv->brake_torque_001a_cmd = 0;

	if(brake_pct <= 0.0f)
	{
		drv->brake_dir_st_prev = 0;
		return false;
	}
	if(brake_pct > 100.0f)	{brake_pct = 100.0f;}

	// 정지 -> 잠김
	if(abs_speed_st <= stop_01hz)	{return true;}

	// 제동 시작 방향 기록, 방향이 바뀌면 (0 통과) 즉시 잠김 -> 역토크에 의한 역주행 방지
	if(drv->brake_dir_st_prev == 0)				{drv->brake_dir_st_prev = dir_st;}
	else if(dir_st != drv->brake_dir_st_prev)	{return true;}

	fade = (fade_01hz > 0) ? ((float)abs_speed_st / (float)fade_01hz) : 1.0f;
	if(fade > 1.0f)					{fade = 1.0f;}
	if(fade < DRV_BRK_FADE_MIN)		{fade = DRV_BRK_FADE_MIN;}

	if(((drv->gear_cmd == DRV_CH_GEAR_D) && (speed_st < 0)) || ((drv->gear_cmd == DRV_CH_GEAR_R) && (speed_st > 0)))
	{
		fade = 1.0f;
	}

	torque = torque_max * (brake_pct / 100.0f) * fade;
	drv->brake_torque_001a_cmd = (speed_st > 0) ? (int16_t)(-torque) : (int16_t)torque;
	return false;
}


/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// 채널 명령 처리

void Initialize_Ch_Cmd_CANOPEN_DRV(void)
{
	uint8_t w;

	for(w = 0; w < DRV_CH_CNT; w++)
	{
		memset(&proc_comm.drv_motor[w], 0, sizeof(st_proc_drv_motor));
		proc_comm.drv_motor[w].gear_cmd = DRV_CH_GEAR_P;
		proc_comm.drv_motor[w].mode_cmd = DRV_CH_MODE_SPEED;
		proc_comm.drv_motor[w].act_cmd = DRV_ACT_NONE;
		_lock_cmd_prev_CANOPEN_DRV[w] = false;
	}
	_proc_tick_CANOPEN_DRV = HAL_GetTick();
}

static int16_t Cmd_Clamp_CANOPEN_DRV(int32_t value)
{
	if(value > INT16_MAX)	{return INT16_MAX;}
	if(value < 0)			{return 0;}
	return (int16_t)value;
}

// drv : 채널 데이터 (proc_comm.drv_motor[w]), ch : 채널 API, lock_cmd_prev : 잠김 송신 완료 플래그
static void Proc_Ch_CANOPEN_DRV(pst_proc_drv_motor drv, const st_DRV_CH_CMD_FUNC *ch, uint8_t *lock_cmd_prev)
{
	uint8_t act_cmd_prev = drv->act_cmd;
	uint8_t act_cmd;
	int16_t dir_cmd = 0;
	int16_t drive_cmd;							// 속도 0.1Hz 또는 토크 0.01A (크기)

	if(drv->ready_st != true)
	{
		drv->act_cmd = DRV_ACT_NONE;
		drv->brake_torque_001a_cmd = 0;
		drv->position_request_st = drv->position_request_cmd;
		*lock_cmd_prev = false;
		return;
	}

	// 최대 속도 / 가감속 (m/s, m/s^2 -> 채널에서 0.1Hz 변환, 값이 같으면 송신 생략)
	ch->Set_Limit((drv->max_speed_mps_cmd > 0.0f) ? drv->max_speed_mps_cmd : CANOPEN_DRV_DEF_MAX_SPEED_MPS,
				  (drv->acc_mps2_cmd > 0.0f) ? drv->acc_mps2_cmd : CANOPEN_DRV_DEF_ACC_MPS2,
				  (drv->dec_mps2_cmd > 0.0f) ? drv->dec_mps2_cmd : CANOPEN_DRV_DEF_DEC_MPS2);

	// 상대 위치는 요청 번호당 1회. 속도/토크의 주기 명령이 목표를 덮어쓰지 않도록 별도로 처리한다.
	if((drv->mode_cmd == DRV_CH_MODE_POSITION) && (drv->emg_cmd == 0) && (drv->brake_pct_cmd <= 0.0f))
	{
		uint8_t position_running = ((ch->proc->mot_mode_comm == DRV_MOT_MODE_POSITION) &&
			(ch->proc->IS_SET_COMM == true)) ? true : false;
		int32_t stop_speed = Drv_Mps_To_01Hz(CANOPEN_DRV_POSITION_STOP_MPS);
		drv->brake_torque_001a_cmd = 0;
		drv->brake_dir_st_prev = 0;

		if(drv->position_request_cmd != drv->position_request_st)
		{
			if((drv->speed_01hz_st <= stop_speed) && (drv->speed_01hz_st >= -stop_speed))
			{
				uint16_t speed = (drv->position_speed_01hz_cmd != 0) ? drv->position_speed_01hz_cmd : CANOPEN_DRV_POSITION_SPEED_01HZ;
				if(ch->Position(drv->relative_position_cmd, speed) == true)
				{
					drv->position_request_st = drv->position_request_cmd;
					position_running = true;
					*lock_cmd_prev = false;
				}
			}
		}

		if(position_running == true)
		{
			drv->act_cmd = DRV_ACT_POSITION;
		}
		else
		{
			// 위치 요청 전 주행 중이면 먼저 정상 정지. 잘못된/미접수 요청도 기존 주행을 유지하지 않는다.
			if(*lock_cmd_prev != true)
			{
				if(ch->Stop(DRV_HW_MODE_STOP) == true) {*lock_cmd_prev = true;}
			}
			drv->act_cmd = DRV_ACT_LOCK;
		}
		return;
	}
	// 위치 모드 밖의 요청은 저장해 두었다가 나중에 실행하지 않는다.
	drv->position_request_st = drv->position_request_cmd;

	if(drv->gear_cmd == DRV_CH_GEAR_D)		{dir_cmd = 1;}
	else if(drv->gear_cmd == DRV_CH_GEAR_R)	{dir_cmd = -1;}

	// 지령 크기 (속도 m/s -> 0.1Hz)
	drive_cmd = (drv->mode_cmd == DRV_CH_MODE_TORQUE) ? Cmd_Clamp_CANOPEN_DRV(drv->torque_001a_cmd)
													  : Cmd_Clamp_CANOPEN_DRV(Drv_Mps_To_01Hz(drv->speed_mps_cmd));

	drv->brake_torque_001a_cmd = 0;

	// 1. 지령 종류 판단
	//  제동(긴급/브레이크)으로 잠긴 뒤에는 제동 입력이 있는 동안 잠김 유지 (잠김 <-> 역토크 반복 방지)
	if(drv->emg_cmd != 0)
	{
		act_cmd = ((act_cmd_prev == DRV_ACT_LOCK) || (Drv_Brake_Calc(drv) == true)) ? DRV_ACT_LOCK : DRV_ACT_BRAKE;
	}
	else if((drv->gear_cmd != DRV_CH_GEAR_R) && (drv->gear_cmd != DRV_CH_GEAR_N) && (drv->gear_cmd != DRV_CH_GEAR_D))
	{
		act_cmd = DRV_ACT_LOCK;										// P (또는 잘못된 값)
	}
	else if(drv->brake_pct_cmd > 0.0f)
	{
		act_cmd = ((act_cmd_prev == DRV_ACT_LOCK) || (Drv_Brake_Calc(drv) == true)) ? DRV_ACT_LOCK : DRV_ACT_BRAKE;
	}
	else if((dir_cmd != 0) && (drive_cmd > 0))
	{
		act_cmd = DRV_ACT_DRIVE;									// 잠김 해제
	}
	else
	{
		act_cmd = (act_cmd_prev == DRV_ACT_LOCK) ? DRV_ACT_LOCK : DRV_ACT_IDLE;
	}

	// 2. 채널 송신
	if(act_cmd != DRV_ACT_LOCK)		{*lock_cmd_prev = false;}
	if(act_cmd != DRV_ACT_BRAKE)	{drv->brake_dir_st_prev = 0;}		// 다음 제동은 새로 방향 기록

	switch(act_cmd)
	{
		case DRV_ACT_LOCK:
			{
				// 정상정지는 진입 시 1회 (채널에서 모드 에코 확인)
				if(*lock_cmd_prev != true)
				{
					if(ch->Stop(DRV_HW_MODE_STOP) == true)	{*lock_cmd_prev = true;}
				}
			}
			break;
		case DRV_ACT_BRAKE:
			{
				ch->Torque(drv->brake_torque_001a_cmd);
			}
			break;
		case DRV_ACT_DRIVE:
			{
				if(drv->mode_cmd == DRV_CH_MODE_TORQUE)	{ch->Torque(dir_cmd * drive_cmd);}
				else									{ch->Velocity(dir_cmd * drive_cmd);}
			}
			break;
		default:	// IDLE
			{
				if((drv->gear_cmd == DRV_CH_GEAR_N) || (drv->mode_cmd == DRV_CH_MODE_TORQUE))	{ch->Torque(0);}
				else																			{ch->Velocity(0);}
			}
			break;
	}

	drv->act_cmd = act_cmd;
}

void Proc_Ch_Cmd_CANOPEN_DRV(void)
{
	uint8_t w;
	uint32_t get_tick = HAL_GetTick();

	if(CAL_DIFF_TIMER_TICK(_proc_tick_CANOPEN_DRV, get_tick) < DRV_CH_CMD_PERIOD_MS)	{return;}
	_proc_tick_CANOPEN_DRV = get_tick;

	for(w = 0; w < DRV_CH_CNT; w++)
	{
		Proc_Ch_CANOPEN_DRV(&proc_comm.drv_motor[w], &DRV_CH_CMD_FUNC[w], &_lock_cmd_prev_CANOPEN_DRV[w]);
	}
}
