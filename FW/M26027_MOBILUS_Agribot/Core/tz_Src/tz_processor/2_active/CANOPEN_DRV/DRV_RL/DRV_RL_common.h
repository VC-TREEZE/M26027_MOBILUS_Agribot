#ifndef __PROC_DRV_RL_COMMON_H_
#define __PROC_DRV_RL_COMMON_H_

#include "common_ot_util.h"



extern st_CANOPEN_DRV_PROC CANOPEN_DRV_RL_PROC_DATA;


void Set_Wait_Time_Active_CANOPEN_DRV_RL(uint32_t delay);
uint8_t Check_Wait_Time_Active_CANOPEN_DRV_RL(void);

void Reset_Active_CANOPEN_DRV_RL(void);
void Processor_Active_CANOPEN_DRV_RL(void);

uint8_t RPDO1_Send_CANOPEN_DRV_RL(const un_DRV_RPDO1 *pdo, uint8_t force);
void RPDO1_Make_CANOPEN_DRV_RL(un_DRV_RPDO1 *pdo, uint8_t hw_mode, int16_t value);
uint8_t IS_Drv_Mode_CANOPEN_DRV_RL(uint8_t hw_mode);


// 명령 입력 API (반환: true = 접수, false = 거부) - 부호 : 차량 전진 = + (위치 고정 위치만 드라이버 원시값)
uint8_t IS_Ready_CANOPEN_DRV_RL(void);
uint8_t IS_Busy_CANOPEN_DRV_RL(void);
uint8_t IS_Fault_CANOPEN_DRV_RL(void);
uint8_t Ctrl_Velocity_Mode_CANOPEN_DRV_RL(int16_t velocity_01hz);
uint8_t Ctrl_Torque_Mode_CANOPEN_DRV_RL(int16_t current_001A);
uint8_t Ctrl_Position_Lock_CANOPEN_DRV_RL(int32_t lock_position, uint16_t speed_01hz);
uint8_t Ctrl_Stop_CANOPEN_DRV_RL(uint8_t stop_mode);
uint8_t Ctrl_Emg_Stop_CANOPEN_DRV_RL(void);
void Ctrl_Set_Limit_CANOPEN_DRV_RL(float max_speed_mps, float acc_mps2, float dec_mps2);
void Ctrl_Set_Current_Limit_CANOPEN_DRV_RL(uint16_t current_limit_001A, uint16_t current_rate_001A_s);

// 피드백 (부호 : 차량 전진 = +)
int32_t Get_Speed_01Hz_CANOPEN_DRV_RL(void);
int32_t Get_Position_CANOPEN_DRV_RL(void);
uint16_t Get_Phase_Current_CANOPEN_DRV_RL(void);
uint16_t Get_Bus_Current_CANOPEN_DRV_RL(void);


#include "DRV_RL_md_initialize.h"
#include "DRV_RL_md_velocity.h"
#include "DRV_RL_md_torque.h"
#include "DRV_RL_md_position.h"
#include "DRV_RL_md_stop.h"
#include "DRV_RL_md_emg_stop.h"

#endif // __PROC_DRV_RL_COMMON_H_
