/*
 * ============================================================================================
 *  CANOPEN_STR : 조향 모터 CANopen 제어 (CAN2 전륜 / CAN3 후륜, AKELC AQMD6008NS-TBE)
 * ============================================================================================
 *  - 채널     : XX = FL / FR / RL / RR  (Node ID 1 / 2 / 3 / 4)
 *  - 아래 함수/변수 이름의 XX를 채널명으로 바꿔서 사용한다.
 *      예) Ctrl_Position_Mode_CANOPEN_STR_XX -> Ctrl_Position_Mode_CANOPEN_STR_FR
 *  - 선언 위치 : str_cmd/str_ch_api.h (명령 API), STR_XX/STR_XX_common.h (채널 API),
 *               tz_can/CANOPEN_STR/tz_can_CANOPEN_STR.h (피드백 구조체)
 *
 *  ※ 사용 방식
 *     (A) 명령 API (기본) : Ctrl_Steer / Home / Stroke / Set_Limit _STR_CH 만 호출 -> str_cmd/str_ch_cmd.c 가 채널 API 호출
 *     (B) 채널 API 직접 (아래 1~3) : 벤치 시험용. CANOPEN_STR_CH_CMD_ENABLE = 0 으로 채널 명령을 끄고 사용
 *
 * --------------------------------------------------------------------------------------------
 *  0. 명령 API (str_cmd/str_ch_api.h) - ch = PROC_CH_FL / FR / RL / RR / STR_CH_ALL, 반환 true = 접수
 * --------------------------------------------------------------------------------------------
 *  Ctrl_Steer_STR_CH(ch, angle_deg, speed_dps)   각 조절 : 각도 (직진 = 0, ±스트로크/2 제한) + 각속도 (0 = 기본값), 매 주기 호출 가능
 *                                                 원점 전/중 입력은 원점 완료 후 적용
 *  Ctrl_Home_STR_CH(ch)                           원점 이동 (채널별 SQ2 / SQ1), 진행 중 각도 지령 중단
 *  Ctrl_Stroke_STR_CH(ch)                         스트로크 계산 (리미트 SQ1/SQ2 왕복) -> 원점
 *  Ctrl_Set_Limit_STR_CH(ch, acc, dec)            각가감속도 deg/s^2 (0 = 기본값)
 *  반환 : STR_CMD_OK (0) / STR_CMD_REJ_CH
 *  ※ 조향은 위치 제어만 한다. 정지 / 긴급정지 명령은 없다 (차량 긴급정지 중에도 마지막 목표 각도 유지).
 *  상태 : IS_Ready_STR_CH / IS_Homed_STR_CH / IS_Angle_Valid_STR_CH / IS_Angle_Reached_STR_CH(ch, tol_deg)
 *         Get_Act_STR_CH (STR_ACT_NONE / WAIT / ANGLE / HOME) / Get_Err_STR_CH / Get_Angle_Deg_STR_CH
 *  사용 예 : str_cmd/str_ch_cmd.c Example_Angle_CANOPEN_STR()
 *
 * --------------------------------------------------------------------------------------------
 *  1. 상태 확인
 * --------------------------------------------------------------------------------------------
 *  uint8_t IS_Ready_CANOPEN_STR_XX(void)
 *      true  : 통신 정상 + Init 완료 -> 명령 접수 가능 (false면 모든 명령 거부)
 *  uint8_t IS_Busy_CANOPEN_STR_XX(void)
 *      true  : 명령 처리 중 (mot_state = START / OPERATION)
 *
 *  CANOPEN_STR_XX_PROC_DATA (st_CANOPEN_STR_PROC)
 *      .IS_SET_MOT_INIT  uint8_t   Init 완료
 *      .IS_HOMED         uint8_t   원점(SQ2) 완료 (통신 재초기화 시 false -> 원점 재실행 필요)
 *      .IS_HOME_ACTIVE   uint8_t   원점 동작 중
 *      .mot_mode_comm    uint8_t   요청 모드  STR_MOT_MODE_NONE / POSITION / VELOCITY / TORQUE / HOME / STROKE / STOP
 *      .mot_state        uint8_t   STR_MOT_STATE_IDLE / START / OPERATION / ERROR
 *      .err_code         uint8_t   STR_MOT_ERR_* (마지막 에러)
 *      .sdo_err_index    uint16_t  마지막 SDO 실패 객체
 *      .sdo_err_sub      uint8_t
 *      .sdo_err_abort    uint32_t  Abort 중단코드 (0x06040041 : PDO 매핑 불가)
 *      .stroke           uint32_t  전체 스트로크 count (Init / 스트로크 측정에서 읽음, 0 = 미확인)
 *
 * --------------------------------------------------------------------------------------------
 *  2. 모드 변경 + 지령값 (반환 uint8_t : true = 접수, false = 거부)
 *     - 모드 함수를 호출하면 RPDO1 한 프레임으로 모드와 지령값이 함께 전송된다. (별도 모드 전환 불필요)
 *     - 주기 호출 가능 : 값이 바뀌면 송신(최소 10ms), 같은 값은 100ms 이후 호출 시 재송신
 *     - 원점 / 스트로크 측정 중에는 Stop / Home / Stroke 만 접수
 *     - ※ 서로 다른 모드 명령을 동시에(같은 루프/번갈아) 넣지 말 것 : 마지막 명령만 적용되며
 *          번갈아 들어오면 모드 전환이 반복된다.
 * --------------------------------------------------------------------------------------------
 *  Ctrl_Position_Mode_CANOPEN_STR_XX(int32_t pos, uint16_t speed_rpm)
 *      위치 제어 (모드 0x03)
 *      pos       : 목표 위치 count (절대, 0 = SQ2 원점, 중앙 = stroke / 2)
 *      speed_rpm : 이동 속도 RPM
 *      - 원점 완료 전 거부 (CANOPEN_STR_POS_REQUIRE_HOME)
 *      - 소프트 리밋 [CANOPEN_STR_POS_MARGIN, stroke - CANOPEN_STR_POS_MARGIN] 자동 적용
 *
 *  Ctrl_Velocity_Mode_CANOPEN_STR_XX(int16_t velocity_rpm)
 *      속도 제어 (모드 0x01, 엔코더 폐루프)
 *      velocity_rpm : 목표 속도 RPM (부호 = 방향)  ※ 단위(RPM / 0.1Hz) 실차 확인 필요
 *
 *  Ctrl_Torque_Mode_CANOPEN_STR_XX(int16_t current_001A)
 *      토크 제어 (모드 0x02, 전류 제어)
 *      current_001A : 목표 전류 0.01A (200 = 2.00A, 부호 = 방향)
 *      - 변화율 제한(CurrentRate) 설정 시 모드 진입은 0A부터 램프
 *
 *  Ctrl_Stop_CANOPEN_STR_XX(uint8_t stop_mode)
 *      정지 (항상 접수, 원점 동작 중이면 원점 취소)
 *      stop_mode : STR_DRV_MODE_STOP      (0x10 정상 정지)
 *                  STR_DRV_MODE_EMG_STOP  (0x11 비상 정지)
 *                  STR_DRV_MODE_FREE_STOP (0x12 자유 정지, 유지력 없음)
 *
 *  Ctrl_Home_CANOPEN_STR_XX(void)
 *      원점 (채널별 CANOPEN_STR_HOME_SQ_XX : SQ2 끝 = 위치 0 / SQ1 끝 = 위치 스트로크) -> 완료 시 IS_HOMED = true
 *      완료 : 0x40CF = 0 + 속도 0 + 원점 쪽 리미트 눌림
 *      실패 : err_code = STR_MOT_ERR_HOME_REJECT (명령 거부, CANOPEN_STR_HOME_RETRY 회 재시도 후)
 *             / STR_MOT_ERR_HOME_SQ1 (이동 중 SQ1 눌림) / HOME_TIMEOUT / HOME_SDO
 *
 *  Ctrl_Stroke_CANOPEN_STR_XX(void)
 *      스트로크 측정 (모드 STR_MOT_MODE_STROKE, 좌/우 리미트 왕복)
 *      정지 -> 0x40CF = 4 (드라이버 측정) -> 0x40CF = 0 + 속도 0 대기 -> 0x40C2 읽기 -> .stroke 갱신
 *      -> 원점 모드로 자동 전환 -> 완료 시 IS_HOMED = true
 *      - 측정값은 드라이버 0x40C2 에 저장되어 다음 부팅 Init 에서도 읽힌다.
 *      - 실패 : err_code = STR_MOT_ERR_STROKE_SDO / STROKE_TIMEOUT(CANOPEN_STR_STROKE_TIMEOUT_MS) / STROKE_INVALID
 *      - 정지 명령 시 측정 취소 (0x40CF = 1)
 *
 * --------------------------------------------------------------------------------------------
 *  3. 제한값 (반환 없음, Init 전 설정 가능 / 통신 재초기화 시에도 유지)
 * --------------------------------------------------------------------------------------------
 *  Ctrl_Set_Limit_CANOPEN_STR_XX(float max_speed_dps, float acc_dps2, float dec_dps2)
 *      최대 각속도 deg/s / 각가속도 deg/s^2 / 각감속도 deg/s^2 -> 모터 RPM 변환 후 RPDO2 (값 변경 시에만 송신)
 *      Default : CANOPEN_STR_DEF_MAX_SPEED_DPS 37 / CANOPEN_STR_DEF_ACC_DPS2 120 / CANOPEN_STR_DEF_DEC_DPS2 120
 *      ※ 명령 API(Ctrl_Set_Limit_STR_CH) 사용 중에는 채널 명령이 주기마다 그 값으로 덮어쓴다.
 *
 *  Ctrl_Set_Current_Limit_CANOPEN_STR_XX(uint16_t current_limit_001A, uint16_t current_rate_001A_s)
 *      current_limit_001A  : 최대(작업) 전류 0.01A -> SDO 0x4087 (0 = 송신 안 함, PC 설정값 유지)
 *      current_rate_001A_s : 토크(전류) 변화율 0.01A/s -> SW 램프 (0 = 제한 없음)
 *      Default : 0 / 0
 *
 * --------------------------------------------------------------------------------------------
 *  4. 피드백 값 : CANOPEN_STR_XX_PARSING_DATA (st_CANOPEN_STR_RCV)
 * --------------------------------------------------------------------------------------------
 *  .IS_READY                 uint8_t   Boot-up / Heartbeat 수신
 *  .nmt_state                uint8_t   0x00 Boot-up / 0x04 Stopped / 0x05 Operational / 0x7F Pre-Op
 *
 *  TPDO1 (0x180+N, 20ms)
 *  .tpdo1.CMD.position       int32_t   위치 count (0x2105)
 *  .tpdo1.CMD.speed_rpm      int32_t   모터 회전속도 RPM (0x210A, 부호 있음 : 역회전 음수)
 *
 *  TPDO2 (0x280+N, 50ms)
 *  .tpdo2.CMD.current        uint16_t  모터 상전류 0.01A (0x2100)
 *  .tpdo2.CMD.pos_done       uint8_t   위치 완료 (0x2106, 0/1 의미 실차 확인 필요)
 *  .tpdo2.CMD.stall          uint8_t   스톨 0:없음 1:정회전 2:역회전 (0x2111)
 *  .tpdo2.CMD.fault          uint8_t   고장 0:정상 2:스톨정지 4:속도미도달 6:과전류 7:과열 8:과전압
 *                                           9:저전압 10:단락/제동전류 (0x2112)
 *  .tpdo2.CMD.limit          uint8_t   bit0:SQ1 bit1:SQ2 레벨 (Low 극성 -> 0 = 눌림) (0x2114)
 *  .tpdo2.CMD.mode           uint8_t   현재 제어 모드 STR_DRV_MODE_* (0x2000)
 *  .tpdo2.CMD.err_register   uint8_t   오류 레지스터 (0x1001)
 *
 *  각도 환산 (docx 1.3) : K = stroke / 180 [count/deg], 중앙 = stroke / 2
 *      목표 count = 중앙 + DIR * 각도 * K,  각도 = (위치 - 중앙) * DIR / K
 *
 * --------------------------------------------------------------------------------------------
 *  5. 사용 예
 * --------------------------------------------------------------------------------------------
 *  (A) 명령 API
 *  Ctrl_Set_Limit_STR_CH(STR_CH_ALL, 100.0f, 100.0f);             // 4륜 각가감속 100 deg/s^2
 *  Ctrl_Steer_STR_CH(STR_CH_ALL, 10.0f, 15.0f);                    // 4륜 10도, 15 deg/s
 *  Ctrl_Steer_STR_CH(PROC_CH_FL, -5.0f, 0.0f);                     // FL 만 -5도 (기본 각속도)
 *  if(IS_Angle_Reached_STR_CH(PROC_CH_FL, 0.5f)) { ... }          // 도착 확인 (±0.5도)
 *  Ctrl_Home_STR_CH(PROC_CH_FL);                                  // 원점 다시 잡기
 *  Ctrl_Stroke_STR_CH(STR_CH_ALL);                                 // 스트로크 계산 -> 원점
 *
 *  (B) 채널 API 직접 (CANOPEN_STR_CH_CMD_ENABLE = 0)
 *  if(IS_Ready_CANOPEN_STR_XX())
 *  {
 *      Ctrl_Set_Limit_CANOPEN_STR_XX(28.0f, 150.0f, 150.0f);       // 최대 28 deg/s, 가감속 150 deg/s^2
 *      Ctrl_Set_Current_Limit_CANOPEN_STR_XX(500, 1000);          // 상한 5.00A, 변화율 10.00A/s
 *
 *      if(CANOPEN_STR_XX_PROC_DATA.IS_HOMED != true)
 *      {
 *          if(IS_Busy_CANOPEN_STR_XX() != true)  Ctrl_Home_CANOPEN_STR_XX();
 *      }
 *      else
 *      {
 *          Ctrl_Position_Mode_CANOPEN_STR_XX((int32_t)(CANOPEN_STR_XX_PROC_DATA.stroke / 2), 1000);
 *      }
 *  }
 *  Ctrl_Stop_CANOPEN_STR_XX(STR_DRV_MODE_EMG_STOP);                // 비상 정지
 * ============================================================================================
 */

 
 

#include "CANOPEN_STR_common.h"


void Initialize_Active_CANOPEN_STR(void)
{
	Reset_Active_CANOPEN_STR_FL();
	Reset_Active_CANOPEN_STR_FR();
	Reset_Active_CANOPEN_STR_RL();
	Reset_Active_CANOPEN_STR_RR();

	Initialize_Ch_Cmd_CANOPEN_STR();
}


/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// 각도 <-> 위치 변환 (문서 10.1)
//  K = 스트로크 / CANOPEN_STR_STROKE_DEG (count/deg), 중앙 = 스트로크/2 + center_ofs, 직진 = 0 deg

int32_t Str_Angle_To_Position(uint32_t stroke, int32_t center_ofs, int8_t dir, float angle_deg)
{
	float k = (float)stroke / CANOPEN_STR_STROKE_DEG;
	float pos = (float)((int32_t)(stroke / 2U) + center_ofs) + (angle_deg * (float)dir * k);

	return (pos >= 0.0f) ? (int32_t)(pos + 0.5f) : (int32_t)(pos - 0.5f);
}

// 모터 1회전 각도 deg (스트로크 미확인 시 기준 count 사용)
static float Str_Deg_Per_Rev(uint32_t stroke)
{
	if(stroke == 0U)	{stroke = CANOPEN_STR_STROKE_NOMINAL_CNT;}
	return CANOPEN_STR_STROKE_DEG * (CANOPEN_STR_ENC_PPR * CANOPEN_STR_ENC_MULT) / (float)stroke;
}

// 각속도 deg/s -> 모터 RPM
float Str_Dps_To_Rpm(uint32_t stroke, float speed_dps)
{
	return speed_dps * 60.0f / Str_Deg_Per_Rev(stroke);
}

// 모터 RPM -> 각속도 deg/s
float Str_Rpm_To_Dps(uint32_t stroke, float speed_rpm)
{
	return speed_rpm * Str_Deg_Per_Rev(stroke) / 60.0f;
}

// 각가감속도 deg/s^2 -> 모터 RPM/s
float Str_Dps2_To_Rpm_S(uint32_t stroke, float acc_dps2)
{
	return Str_Dps_To_Rpm(stroke, acc_dps2);
}

// 모터 RPM/s -> 각가감속도 deg/s^2
float Str_Rpm_S_To_Dps2(uint32_t stroke, float acc_rpm_s)
{
	return Str_Rpm_To_Dps(stroke, acc_rpm_s);
}

// RPM -> 드라이버 지령/레지스터 범위 (1 ~ 32767, 반올림)
uint16_t Str_Rpm_To_U16(float rpm)
{
	if(rpm < 0.0f)		{rpm = -rpm;}
	rpm += 0.5f;
	if(rpm < 1.0f)		{return 1;}
	if(rpm > 32767.0f)	{return 32767;}
	return (uint16_t)rpm;
}

float Str_Position_To_Angle(uint32_t stroke, int32_t center_ofs, int8_t dir, int32_t position)
{
	float k = (float)stroke / CANOPEN_STR_STROKE_DEG;
	int32_t center = (int32_t)(stroke / 2U) + center_ofs;

	if(stroke == 0U)	{return 0.0f;}
	return (float)(position - center) * (float)dir / k;
}


// 축별 버스(CAN2/CAN3) Tx FIFO(3개)를 같은 축의 조향 2채널 + 구동 2채널이 공유하므로 매 루프 시작 채널을 바꿔 특정 채널의 송신 지연을 막는다.
static uint8_t _start_ch_CANOPEN_STR = 0;
void Processor_Active_CANOPEN_STR(void)
{
	uint8_t i;

	// 채널 명령 : proc_comm.str_motor[].angle_deg_cmd -> 위치 지령
	Proc_Ch_Cmd_CANOPEN_STR();

	for(i = 0; i < 4; i++)
	{
		switch((_start_ch_CANOPEN_STR + i) % 4)
		{
			case 0:	Processor_Active_CANOPEN_STR_FL();	break;
			case 1:	Processor_Active_CANOPEN_STR_FR();	break;
			case 2:	Processor_Active_CANOPEN_STR_RL();	break;
			case 3:	Processor_Active_CANOPEN_STR_RR();	break;
		}
	}
	_start_ch_CANOPEN_STR = (_start_ch_CANOPEN_STR + 1) % 4;
}


#if (CANOPEN_STR_BRAKE_USE == CANOPEN_STR_BRAKE_ENABLE)
// 전원 OFF 시 조향 유지 브레이크 제어
// 현재 모터/드라이버는 브레이크 타입이 아니므로 사용하지 않는다. (CANOPEN_STR_BRAKE_DISABLE)
// 브레이크 타입 적용 시 드라이버 브레이크 출력 객체/레지스터 확인 후 구현.
//
// void Ctrl_CANOPEN_STR_Brake(uint8_t node, uint8_t brake_on)
// {
// }
#endif
