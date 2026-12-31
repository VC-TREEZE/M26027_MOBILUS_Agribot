#ifndef __PROC_PARSING_RMT_CRSF_H_
#define __PROC_PARSING_RMT_CRSF_H_

#include "common_ot_util.h"

/*
 * ============================================================================================
 *  RMT_CRSF : 리모컨 수신 파싱  (RadioMaster TX16S MK3 -> ER8GV 수신기, ExpressLRS, CRSF 420000bps)
 * ============================================================================================
 *  수신 : tz_serial_CRSF.c (UART 인터럽트) -> CRSF_RCV_DATA (volatile)
 *  파싱 : PAR_RMT_CRSF.c      -> SYS_ALIVE_CNT 변화 시 CRSF_PAR_DATA 복사
 *                                RMT_CRSF_PARSING_TIMEOUT_MS 무수신 시 Initialize_RMT_CRSF (IS_READY = false)
 *  처리 : PAR_RMT_CRSF_PROC.c -> proc_comm.rmt (스틱 % / 스위치 위치 / 다이얼 %)
 *
 *  채널 배정 = 송신기 모델 Mixes 기본 순서 (EdgeTX 기본 목록, 스틱 Mode 1 : 스로틀 = 우 스틱 상하), 번호는 0부터 = CH1 - 1
 *   CH1  우 스틱 좌우 (Ail)           CH7  SB  (3단)        CH13 SG  (3단)
 *   CH2  좌 스틱 상하 (Ele, 복귀)     CH8  SC  (3단)        CH14 SH  (2단 복귀형)
 *   CH3  우 스틱 상하 (Thr, 위치유지) CH9  SD  (3단)        CH15 TltX (기울기, 사용 안 함)
 *   CH4  좌 스틱 좌우 (Rud)           CH10 SE  (3단)        CH16 TltY (기울기, 사용 안 함)
 *   CH5  SF  (2단)  : ELRS AUX1      CH11 S1 다이얼
 *   CH6  SA  (3단)                   CH12 S2 다이얼
 *   - LS · RS 슬라이더는 Mixes CH17 · CH18 이라 CRSF(16 채널)로 전달 안 됨 -> 사용 안 함
 *   - ELRS AUX1(CH5) 은 2단(1bit)만 전달 -> 2단 스위치 SF 배정
 *   - ELRS Switch Mode 는 16ch Rate/2 (Packet Rate 100Hz Full) : 8ch 이면 CH9 이후 전달 안 됨
 *   - 스틱 방향이 반대면 RMT_CRSF_DIR_xx 를 -1 로 바꾼다
 *   - 스틱 복귀 : 좌 스틱 상하 · 좌우, 우 스틱 좌우 = 중립 복귀 / 우 스틱 상하 = 위치 유지 (261216 부터 쓰지 않음)
 *   - 최대 속도 : 다이얼 S1 (CH11, CH_RAW[10]) 261216
 *   - 스틱 부호 (EdgeTX 기본, 출력 반전 없음) : 위 = + (원시값 1811), 오른쪽 = + (원시값 1811)
 *     조향 : 리모컨은 오른쪽 = + (r_stick_x_pct_st), VCU 조향(steer_pct_cmd)은 왼쪽 = + (ISO 8855, 261231)
 *            -> steer_pct_cmd = 우 스틱 횡 x RMT_CRSF_STEER_DIR(-1), 제로턴 방향은 스틱 그대로 (오른쪽 = ZERO_TURN_DIR_RIGHT)
 *
 *  무수신 : ELRS 수신기는 링크가 끊기면 RC 프레임 출력을 멈춘다 (Failsafe "No Pulses")
 *           -> RMT_CRSF_PARSING_TIMEOUT_MS 동안 RC 프레임이 없으면 IS_READY = false
 * ============================================================================================
 */

#define RMT_CRSF_PARSING_TIMEOUT_MS		(500U)		// 이 시간 동안 RC 프레임 미수신 시 수신 끊김

// 채널 번호 (CRSF_PAR_DATA.CH_RAW[] 인덱스 = CHn - 1)
#define RMT_CRSF_CH_R_STICK_X			0			// CH1  Aileron
#define RMT_CRSF_CH_L_STICK_Y			1			// CH2  Ele : 좌 스틱 상하 (가속 · 브레이크, 중립 복귀)
#define RMT_CRSF_CH_R_STICK_Y			2			// CH3  Thr : 우 스틱 상하 (위치 유지, 261216 최대 속도는 S1 으로 옮김)
#define RMT_CRSF_CH_L_STICK_X			3			// CH4  Rudder
#define RMT_CRSF_CH_SW_F				4			// CH5  SF (ELRS AUX1, 2단)
#define RMT_CRSF_CH_SW_A				5			// CH6
#define RMT_CRSF_CH_SW_B				6			// CH7
#define RMT_CRSF_CH_SW_C				7			// CH8
#define RMT_CRSF_CH_SW_D				8			// CH9
#define RMT_CRSF_CH_SW_E				9			// CH10
#define RMT_CRSF_CH_POT_S1				10			// CH11 : 다이얼 S1 (최대 속도)
#define RMT_CRSF_CH_POT_S2				11			// CH12
#define RMT_CRSF_CH_SW_G				12			// CH13
#define RMT_CRSF_CH_SW_H				13			// CH14

// 스틱 방향 (+1 : 종 = 위 +, 횡 = 오른쪽 +, 반대면 -1)
#define RMT_CRSF_DIR_R_STICK_X			(1.0f)
#define RMT_CRSF_DIR_R_STICK_Y			(1.0f)
#define RMT_CRSF_DIR_L_STICK_Y			(1.0f)
#define RMT_CRSF_DIR_L_STICK_X			(1.0f)
// 리모컨 조향 (오른쪽 +) -> VCU 조향 % (왼쪽 +, ISO 8855) 부호 (261231)
#define RMT_CRSF_STEER_DIR				(-1.0f)

// 원시값 -> % : 중앙 ~ 끝을 0 ~ 100 % (위 · 아래 폭을 따로 계산, 끝 RMT_CRSF_RAW_END_MARGIN 안은 100 %)
//  261216 실측 (ST-LINK CRSF_PAR_DATA.CH_RAW) : 최소 172 / 최대 1810 / 중앙 992 (스틱 중립 988 ~ 994) -> 위 818, 아래 820
//  (이전 : 양쪽 820 으로 계산해 위 끝 1810 이 99.8 % - 가속 99, 조향 · 최대 속도 한쪽 100 안 됨)
#define RMT_CRSF_RAW_CENTER				(992.0f)
#define RMT_CRSF_RAW_MIN				(172.0f)	// 아래 끝 (-100 %)
#define RMT_CRSF_RAW_MAX				(1810.0f)	// 위 끝 (+100 %)
#define RMT_CRSF_RAW_END_MARGIN			(3.0f)		// 끝에서 이 원시값 안쪽이면 100 % (리모컨마다 끝 값 1 ~ 2 차이)
// 좌 스틱 종(가속 · 브레이크)만 불감대 : 중앙 ±20 은 0, 밖 ~ 끝을 0 ~ 100 %
#define RMT_CRSF_ACC_DEADBAND_RAW		(20.0f)		// 가속 · 브레이크 중립 불감대 (원시값)
// 우 스틱 횡(조향) : 중앙 불감대 + 원시값 떨림 무시 (261215 정지 유지 중 조향 잔진동 : 1 원시값 = 대표각 약 0.03 ~ 0.11 도)
#define RMT_CRSF_STEER_DEADBAND_RAW		(8.0f)		// 중앙 ±8 = 0 % (밖은 중앙 ~ 끝 폭 그대로)
#define RMT_CRSF_STEER_HYST_RAW			(3.0f)		// 마지막 적용 원시값에서 이 값 이하로 바뀌면 무시
#define RMT_CRSF_SW_LOW_PCT				(-50.0f)	// 이 값 미만 = PROC_RMT_SW_UP
#define RMT_CRSF_SW_HIGH_PCT			(50.0f)		// 이 값 초과 = PROC_RMT_SW_DOWN, 그 사이 = PROC_RMT_SW_MID

// 스위치 위치 번호 : 바깥으로 민 위치 = (1) 기본, 가운데 = (2), 올린(당긴) 위치 = (3)
//  2단 스위치(SF, SH) 는 (1) / (2) 두 위치 : (2) = 당긴 위치
#define RMT_CRSF_SW_POS1				PROC_RMT_SW_UP		// (1) 바깥으로 민 위치 (채널 -100 %)
#define RMT_CRSF_SW_POS2				PROC_RMT_SW_MID		// (2) 가운데 (3단만)
#define RMT_CRSF_SW_POS3				PROC_RMT_SW_DOWN	// (3) 당긴 위치 (채널 +100 %)
#define RMT_CRSF_SW2_POS2				PROC_RMT_SW_DOWN	// 2단 스위치 (2) 당긴 위치

// 제로턴 방향 (우 스틱 횡 : 방향만, |조향 %| 이 이 값 이하 = 방향 없음)
#define RMT_CRSF_ZERO_TURN_DEADBAND_PCT	(10.0f)

// 최대 속도 (다이얼 S1, 261216) : 아래 끝 = MIN, 중앙 = MID, 위 끝 = MAX (중앙 기준 양쪽 직선)
#define RMT_CRSF_CH_MAX_SPD				RMT_CRSF_CH_POT_S1
#define RMT_CRSF_DIR_MAX_SPD			(1.0f)		// 원시값이 클수록 빠름 (반대면 -1)
#define RMT_CRSF_MAX_SPD_MIN_MPS		(1.0f)		// 최대 속도 설정 최소 m/s
#define RMT_CRSF_MAX_SPD_MID_MPS		(3.0f)		// 다이얼 중앙 최대 속도 m/s
#define RMT_CRSF_MAX_SPD_MAX_MPS		(5.0f)		// 최대 속도 설정 최대 m/s (구동 상한 CANOPEN_DRV_DEF_MAX_SPEED_MPS 와 같게)


void Initialize_RMT_CRSF(void);
uint8_t Data_Parsing_RMT_CRSF(void);
uint8_t Proc_Parsing_Data_RMT_CRSF(uint8_t rcv_state);


#endif // __PROC_PARSING_RMT_CRSF_H_
