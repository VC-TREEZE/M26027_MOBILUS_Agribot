#ifndef __PROC_STR_FR_COMMON_H_
#define __PROC_STR_FR_COMMON_H_

#include "common_ot_util.h"



extern st_CANOPEN_STR_PROC CANOPEN_STR_FR_PROC_DATA;


void Set_Wait_Time_Active_CANOPEN_STR_FR(uint32_t delay);
uint8_t Check_Wait_Time_Active_CANOPEN_STR_FR(void);

void Reset_Active_CANOPEN_STR_FR(void);
void Processor_Active_CANOPEN_STR_FR(void);

uint8_t RPDO1_Send_CANOPEN_STR_FR(const un_STR_RPDO1 *pdo, uint8_t force);
void RPDO1_Make_CANOPEN_STR_FR(un_STR_RPDO1 *pdo, uint8_t drv_mode, int16_t value);
uint8_t IS_Drv_Mode_CANOPEN_STR_FR(uint8_t drv_mode);


// 명령 입력 API (반환: true = 접수, false = 거부)
uint8_t IS_Ready_CANOPEN_STR_FR(void);
uint8_t IS_Busy_CANOPEN_STR_FR(void);
uint8_t Ctrl_Position_Mode_CANOPEN_STR_FR(int32_t pos, uint16_t speed_rpm);
uint8_t Ctrl_Velocity_Mode_CANOPEN_STR_FR(int16_t velocity_rpm);
uint8_t Ctrl_Torque_Mode_CANOPEN_STR_FR(int16_t current_001A);
uint8_t Ctrl_Stop_CANOPEN_STR_FR(uint8_t stop_mode);
uint8_t Ctrl_Home_CANOPEN_STR_FR(void);
uint8_t Ctrl_Stroke_CANOPEN_STR_FR(void);
void Ctrl_Set_Limit_CANOPEN_STR_FR(float max_speed_dps, float acc_dps2, float dec_dps2);
void Ctrl_Set_Current_Limit_CANOPEN_STR_FR(uint16_t current_limit_001A, uint16_t current_rate_001A_s);


#include "STR_FR_md_initialize.h"
#include "STR_FR_md_position.h"
#include "STR_FR_md_velocity.h"
#include "STR_FR_md_torque.h"
#include "STR_FR_md_home.h"
#include "STR_FR_md_stroke.h"
#include "STR_FR_md_stop.h"

#endif // __PROC_STR_FR_COMMON_H_
