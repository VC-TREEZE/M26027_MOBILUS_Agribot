#ifndef __PROC_CTRL_DRV_MOTOR_COMMAND_H_
#define __PROC_CTRL_DRV_MOTOR_COMMAND_H_

#include "common_ot_util.h"


// 주행 명령 (상위 : 리모컨 / 명령 제어에서 DRVC_CMD_TIMEOUT_MS 이내 주기로 호출)
typedef struct tag_st_DRV_CTRL_CMD
{
	uint8_t enable;					// 1: 주행 제어기 사용 / 0: 채널 API 직접 사용
	uint8_t gear;					// DRVC_GEAR_P / R / N / D
	uint8_t drive_mode;				// DRVC_MODE_SPEED / DRVC_MODE_TORQUE
	float throttle_pct;				// 0 ~ 100
	float brake_pct;				// 0 ~ 100
	uint8_t stop_req;				// 정지 요청 (해제 전까지 유지)
	uint8_t emg_req;				// 비상 정지 (해제 전까지 유지)
	float slope_deg;				// 차량 피치 (+ = 전진 방향 오르막)
	uint8_t slope_valid;
	uint32_t cmd_tick;				// 마지막 Ctrl_Drive_Command 호출 시각
	uint8_t IS_CMD_TIMEOUT;			// 명령 미갱신 -> 정지 요청 중
}st_DRV_CTRL_CMD, *pst_DRV_CTRL_CMD;

extern st_DRV_CTRL_CMD DRV_CTRL_CMD;


void Initialize_Ctrl_CANOPEN_DRV(void);
void Proc_Ctrl_CANOPEN_DRV(void);

void Ctrl_Drive_Enable(uint8_t enable);
void Ctrl_Drive_Command(uint8_t gear, uint8_t drive_mode, float throttle_pct, float brake_pct);
void Ctrl_Drive_Stop(uint8_t emg);
void Ctrl_Drive_Stop_Release(void);
void Ctrl_Drive_Set_Slope(float pitch_deg, uint8_t valid);


#endif // __PROC_CTRL_DRV_MOTOR_COMMAND_H_
