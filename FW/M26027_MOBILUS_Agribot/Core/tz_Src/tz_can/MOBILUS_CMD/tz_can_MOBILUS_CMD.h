#ifndef __TZ_CAN_MOBILUS_CMD_H_
#define __TZ_CAN_MOBILUS_CMD_H_

#include "common_ot_util.h"

/*
 * ============================================================================================
 *  MOBILUS_CMD : 명령제어(CMD_CTRL, SA 0x81) -> VCU 명령 수신  (J1939, CAN 2.0B 29-bit, 500 kbps)
 * ============================================================================================
 *  원본 DBC : M26027_Mon_CmdCtrl_J1939_V0.3_261202.dbc  (참고코드/MOBILUS_J1939_CMD_MON_RX_Generated)
 *  - 인텔(LSB first) @1, DLC 8, 비트필드 구조 (바이트 교환 없음)
 *  - DBC BO_ 번호 & 0x1FFFFFFF = 실제 29-bit ID
 *  - 구조체는 원시값(배율 적용 전). F(배율) / O(오프셋) / 단위 / Enum 은 필드 주석 참고
 *  - 체크섬 없음, 메시지 카운터 없음 (261210 삭제). VCU_SYS_CMD 첫 바이트에만 Alive_Counter (261210 추가, 검사 없음)
 *
 *  사용 위치 : tz_can.c RXCAN1 (수신) / 1_parsing/MOBILUS_CMD (파싱 + Proc_Parsing_Data_MOBILUS_CMD)
 *  수신 필터 : main.c FDCAN_Filter_EXT_FIFO0_Add (CAN1 확장 ID, PF 0xFF / SA 0x81 마스크)
 * ============================================================================================
 */


#define MOBILUS_CMD_ID_VCU_SYS_CMD       	(0x0CFF0081UL)	// PGN 0x0FF00 SA 0x81 20 ms
#define MOBILUS_CMD_ID_VCU_BULK_DRV_CMD  	(0x0CFF0581UL)	// PGN 0x0FF05 SA 0x81 20 ms
#define MOBILUS_CMD_ID_VCU_BULK_STR_CMD  	(0x0CFF0681UL)	// PGN 0x0FF06 SA 0x81 20 ms
#define MOBILUS_CMD_ID_VCU_DRV_MOT1_CMD  	(0x0CFF0A81UL)	// PGN 0x0FF0A SA 0x81 20 ms
#define MOBILUS_CMD_ID_VCU_DRV_MOT2_CMD  	(0x0CFF0B81UL)	// PGN 0x0FF0B SA 0x81 20 ms
#define MOBILUS_CMD_ID_VCU_STEER_FL_CMD  	(0x0CFF1081UL)	// PGN 0x0FF10 SA 0x81 20 ms
#define MOBILUS_CMD_ID_VCU_STEER_FR_CMD  	(0x0CFF1181UL)	// PGN 0x0FF11 SA 0x81 20 ms
#define MOBILUS_CMD_ID_VCU_STEER_RL_CMD  	(0x0CFF1281UL)	// PGN 0x0FF12 SA 0x81 20 ms
#define MOBILUS_CMD_ID_VCU_STEER_RR_CMD  	(0x0CFF1381UL)	// PGN 0x0FF13 SA 0x81 20 ms
#define MOBILUS_CMD_ID_VCU_BULK_PARAM_CMD	(0x18FF0781UL)	// PGN 0x0FF07 SA 0x81 100 ms


#pragma pack(push, 1)

// VCU_SYS_CMD | J1939 0x0CFF0081 | PGN 0x0FF00 | SA 0x81 | DLC 8
typedef struct tag_st_VCU_SYS_CMD_0x0CFF0081
{
	uint8_t Alive_Counter : 4;    // 0~15 순환 (261210 추가, MON VCU_SYS_ST 와 같은 자리)
	uint8_t Known1 : 4;
	uint8_t Request_Cmd_Ctrl_Md : 2;    // Enum(0=Release, 1=Request, 2=Error, 3=Not_Available)
	uint8_t Emergency : 2;    // Enum(0=Normal, 1=EMS, 2=Error, 3=Not_Available)
	uint8_t Control_Mode : 2;    // Enum(0=Bulk, 1=Individual, 2=Error, 3=Not_Available)
	uint8_t Buzzer : 2;    // Enum(0=Off, 1=On, 2=Error, 3=Not_Available) (261209 추가)
	uint32_t Known2 : 32;
	uint16_t Known3 : 16;
}st_VCU_SYS_CMD_0x0CFF0081, *pst_VCU_SYS_CMD_0x0CFF0081;

typedef union tag_un_VCU_SYS_CMD_0x0CFF0081
{
	st_VCU_SYS_CMD_0x0CFF0081 CMD;
	uint8_t b8[8];
}un_VCU_SYS_CMD_0x0CFF0081, *pun_VCU_SYS_CMD_0x0CFF0081;

// VCU_BULK_DRV_CMD | J1939 0x0CFF0581 | PGN 0x0FF05 | SA 0x81 | DLC 8
typedef struct tag_st_VCU_BULK_DRV_CMD_0x0CFF0581
{
	uint8_t DrvMot_Mode : 2;    // Enum(0=Speed, 1=Torque, 2=Error, 3=Not_Available) = proc_comm.vcu_drive_mode
	uint8_t DrvMot_Gear : 2;    // Enum(0=P, 1=R, 2=N, 3=D)
	uint8_t Known1 : 4;
	uint16_t DrvMot_Throttle : 16;    // F(0.1), Unit(%)
	uint16_t DrvMot_Brake : 16;    // F(0.1), Unit(%)
	uint16_t DrvMot_Speed : 16;    // F(0.001), Unit(m/s)
	uint8_t Known2 : 8;
}st_VCU_BULK_DRV_CMD_0x0CFF0581, *pst_VCU_BULK_DRV_CMD_0x0CFF0581;

typedef union tag_un_VCU_BULK_DRV_CMD_0x0CFF0581
{
	st_VCU_BULK_DRV_CMD_0x0CFF0581 CMD;
	uint8_t b8[8];
}un_VCU_BULK_DRV_CMD_0x0CFF0581, *pun_VCU_BULK_DRV_CMD_0x0CFF0581;

// VCU_BULK_STR_CMD | J1939 0x0CFF0681 | PGN 0x0FF06 | SA 0x81 | DLC 8
typedef struct tag_st_VCU_BULK_STR_CMD_0x0CFF0681
{
	uint8_t StrCtrl_Mode : 4;    // Enum(0=Front, 1=Rear, 2=Crab, 3=4Wheel_Counter, 4=ZeroTurn_O, 5=SelfParking_X, 14=Error, 15=Not_Available)
	uint8_t Str_AngVel_En : 2;    // Enum(0=Default_Limit, 1=Release_Limit, 2=Error, 3=Not_Available)
	uint8_t Known1 : 2;
	uint16_t Steering_Cmd : 16;    // F(0.01), O(-320), Unit(%)
	uint32_t Known2 : 32;
	uint8_t Known3 : 8;
}st_VCU_BULK_STR_CMD_0x0CFF0681, *pst_VCU_BULK_STR_CMD_0x0CFF0681;

typedef union tag_un_VCU_BULK_STR_CMD_0x0CFF0681
{
	st_VCU_BULK_STR_CMD_0x0CFF0681 CMD;
	uint8_t b8[8];
}un_VCU_BULK_STR_CMD_0x0CFF0681, *pun_VCU_BULK_STR_CMD_0x0CFF0681;

// VCU_DRV_MOT1_CMD | J1939 0x0CFF0A81 | PGN 0x0FF0A | SA 0x81 | DLC 8
typedef struct tag_st_VCU_DRV_MOT1_CMD_0x0CFF0A81
{
	// 모터 1 (bit 0 ~ 31)
	uint8_t DrvMot1_Mode : 2;    // Enum(0=Speed, 1=Torque, 2=Error, 3=Not_Available) = proc_comm.vcu_drive_mode
	uint8_t DrvMot1_Gear : 2;    // Enum(0=P, 1=R, 2=N, 3=D)
	uint16_t DrvMot1_Speed_Cmd : 10;    // F(0.02), Unit(m/s), 0 ~ 20.46 (VCU 상한 10 m/s)
	uint16_t DrvMot1_Torque_Cmd : 10;    // F(0.1), Unit(%), 0 ~ 100.0 (100 % = VCU 구동 최대 토크 DRV_TORQUE_100PCT_001A, 방향 = 기어)
	uint8_t DrvMot1_BrkTorq_Cmd : 8;    // F(0.4), Unit(%), 0 ~ 100.0 (raw 0 ~ 250, 역토크 브레이크, 100 % = DRV_TORQUE_100PCT_001A)
	// 모터 2 (bit 32 ~ 63)
	uint8_t DrvMot2_Mode : 2;    // Enum(0=Speed, 1=Torque, 2=Error, 3=Not_Available) = proc_comm.vcu_drive_mode
	uint8_t DrvMot2_Gear : 2;    // Enum(0=P, 1=R, 2=N, 3=D)
	uint16_t DrvMot2_Speed_Cmd : 10;    // F(0.02), Unit(m/s), 0 ~ 20.46 (VCU 상한 10 m/s)
	uint16_t DrvMot2_Torque_Cmd : 10;    // F(0.1), Unit(%), 0 ~ 100.0 (100 % = VCU 구동 최대 토크 DRV_TORQUE_100PCT_001A, 방향 = 기어)
	uint8_t DrvMot2_BrkTorq_Cmd : 8;    // F(0.4), Unit(%), 0 ~ 100.0 (raw 0 ~ 250, 역토크 브레이크, 100 % = DRV_TORQUE_100PCT_001A)
}st_VCU_DRV_MOT1_CMD_0x0CFF0A81, *pst_VCU_DRV_MOT1_CMD_0x0CFF0A81;

typedef union tag_un_VCU_DRV_MOT1_CMD_0x0CFF0A81
{
	st_VCU_DRV_MOT1_CMD_0x0CFF0A81 CMD;
	uint8_t b8[8];
}un_VCU_DRV_MOT1_CMD_0x0CFF0A81, *pun_VCU_DRV_MOT1_CMD_0x0CFF0A81;

// VCU_DRV_MOT2_CMD | J1939 0x0CFF0B81 | PGN 0x0FF0B | SA 0x81 | DLC 8
typedef struct tag_st_VCU_DRV_MOT2_CMD_0x0CFF0B81
{
	// 모터 3 (bit 0 ~ 31)
	uint8_t DrvMot3_Mode : 2;    // Enum(0=Speed, 1=Torque, 2=Error, 3=Not_Available) = proc_comm.vcu_drive_mode
	uint8_t DrvMot3_Gear : 2;    // Enum(0=P, 1=R, 2=N, 3=D)
	uint16_t DrvMot3_Speed_Cmd : 10;    // F(0.02), Unit(m/s), 0 ~ 20.46 (VCU 상한 10 m/s)
	uint16_t DrvMot3_Torque_Cmd : 10;    // F(0.1), Unit(%), 0 ~ 100.0 (100 % = VCU 구동 최대 토크 DRV_TORQUE_100PCT_001A, 방향 = 기어)
	uint8_t DrvMot3_BrkTorq_Cmd : 8;    // F(0.4), Unit(%), 0 ~ 100.0 (raw 0 ~ 250, 역토크 브레이크, 100 % = DRV_TORQUE_100PCT_001A)
	// 모터 4 (bit 32 ~ 63)
	uint8_t DrvMot4_Mode : 2;    // Enum(0=Speed, 1=Torque, 2=Error, 3=Not_Available) = proc_comm.vcu_drive_mode
	uint8_t DrvMot4_Gear : 2;    // Enum(0=P, 1=R, 2=N, 3=D)
	uint16_t DrvMot4_Speed_Cmd : 10;    // F(0.02), Unit(m/s), 0 ~ 20.46 (VCU 상한 10 m/s)
	uint16_t DrvMot4_Torque_Cmd : 10;    // F(0.1), Unit(%), 0 ~ 100.0 (100 % = VCU 구동 최대 토크 DRV_TORQUE_100PCT_001A, 방향 = 기어)
	uint8_t DrvMot4_BrkTorq_Cmd : 8;    // F(0.4), Unit(%), 0 ~ 100.0 (raw 0 ~ 250, 역토크 브레이크, 100 % = DRV_TORQUE_100PCT_001A)
}st_VCU_DRV_MOT2_CMD_0x0CFF0B81, *pst_VCU_DRV_MOT2_CMD_0x0CFF0B81;

typedef union tag_un_VCU_DRV_MOT2_CMD_0x0CFF0B81
{
	st_VCU_DRV_MOT2_CMD_0x0CFF0B81 CMD;
	uint8_t b8[8];
}un_VCU_DRV_MOT2_CMD_0x0CFF0B81, *pun_VCU_DRV_MOT2_CMD_0x0CFF0B81;

// VCU_STEER_FL_CMD | J1939 0x0CFF1081 | PGN 0x0FF10 | SA 0x81 | DLC 8
typedef struct tag_st_VCU_STEER_FL_CMD_0x0CFF1081
{
	uint16_t StrMot1_Target_Deg : 16;    // F(0.01), O(-320), Unit(deg)
	uint16_t StrMot1_AngVel : 16;    // F(0.1), Unit(deg/s)
	uint16_t StrMot1_AngAcc : 16;    // F(0.1), Unit(deg/s^2)
	uint8_t StrMot1_AngVel_En : 2;    // Enum(0=Default_Limit, 1=Custom_Enable, 2=Error, 3=Not_Available)
	uint8_t StrMot1_Home_Req : 2;    // Enum(0=Normal, 1=Home_Req, 2=Error, 3=Not_Available)
	uint8_t StrMot1_Fault_Reset : 2;    // Enum(0=Normal, 1=Fault_Reset, 2=Error, 3=Not_Available)
	uint8_t Known1 : 2;
	uint8_t Known2 : 8;
}st_VCU_STEER_FL_CMD_0x0CFF1081, *pst_VCU_STEER_FL_CMD_0x0CFF1081;

typedef union tag_un_VCU_STEER_FL_CMD_0x0CFF1081
{
	st_VCU_STEER_FL_CMD_0x0CFF1081 CMD;
	uint8_t b8[8];
}un_VCU_STEER_FL_CMD_0x0CFF1081, *pun_VCU_STEER_FL_CMD_0x0CFF1081;

// VCU_STEER_FR_CMD | J1939 0x0CFF1181 | PGN 0x0FF11 | SA 0x81 | DLC 8
typedef struct tag_st_VCU_STEER_FR_CMD_0x0CFF1181
{
	uint16_t StrMot2_Target_Deg : 16;    // F(0.01), O(-320), Unit(deg)
	uint16_t StrMot2_AngVel : 16;    // F(0.1), Unit(deg/s)
	uint16_t StrMot2_AngAcc : 16;    // F(0.1), Unit(deg/s^2)
	uint8_t StrMot2_AngVel_En : 2;    // Enum(0=Default_Limit, 1=Custom_Enable, 2=Error, 3=Not_Available)
	uint8_t StrMot2_Home_Req : 2;    // Enum(0=Normal, 1=Home_Req, 2=Error, 3=Not_Available)
	uint8_t StrMot2_Fault_Reset : 2;    // Enum(0=Normal, 1=Fault_Reset, 2=Error, 3=Not_Available)
	uint8_t Known1 : 2;
	uint8_t Known2 : 8;
}st_VCU_STEER_FR_CMD_0x0CFF1181, *pst_VCU_STEER_FR_CMD_0x0CFF1181;

typedef union tag_un_VCU_STEER_FR_CMD_0x0CFF1181
{
	st_VCU_STEER_FR_CMD_0x0CFF1181 CMD;
	uint8_t b8[8];
}un_VCU_STEER_FR_CMD_0x0CFF1181, *pun_VCU_STEER_FR_CMD_0x0CFF1181;

// VCU_STEER_RL_CMD | J1939 0x0CFF1281 | PGN 0x0FF12 | SA 0x81 | DLC 8
typedef struct tag_st_VCU_STEER_RL_CMD_0x0CFF1281
{
	uint16_t StrMot3_Target_Deg : 16;    // F(0.01), O(-320), Unit(deg)
	uint16_t StrMot3_AngVel : 16;    // F(0.1), Unit(deg/s)
	uint16_t StrMot3_AngAcc : 16;    // F(0.1), Unit(deg/s^2)
	uint8_t StrMot3_AngVel_En : 2;    // Enum(0=Default_Limit, 1=Custom_Enable, 2=Error, 3=Not_Available)
	uint8_t StrMot3_Home_Req : 2;    // Enum(0=Normal, 1=Home_Req, 2=Error, 3=Not_Available)
	uint8_t StrMot3_Fault_Reset : 2;    // Enum(0=Normal, 1=Fault_Reset, 2=Error, 3=Not_Available)
	uint8_t Known1 : 2;
	uint8_t Known2 : 8;
}st_VCU_STEER_RL_CMD_0x0CFF1281, *pst_VCU_STEER_RL_CMD_0x0CFF1281;

typedef union tag_un_VCU_STEER_RL_CMD_0x0CFF1281
{
	st_VCU_STEER_RL_CMD_0x0CFF1281 CMD;
	uint8_t b8[8];
}un_VCU_STEER_RL_CMD_0x0CFF1281, *pun_VCU_STEER_RL_CMD_0x0CFF1281;

// VCU_STEER_RR_CMD | J1939 0x0CFF1381 | PGN 0x0FF13 | SA 0x81 | DLC 8
typedef struct tag_st_VCU_STEER_RR_CMD_0x0CFF1381
{
	uint16_t StrMot4_Target_Deg : 16;    // F(0.01), O(-320), Unit(deg)
	uint16_t StrMot4_AngVel : 16;    // F(0.1), Unit(deg/s)
	uint16_t StrMot4_AngAcc : 16;    // F(0.1), Unit(deg/s^2)
	uint8_t StrMot4_AngVel_En : 2;    // Enum(0=Default_Limit, 1=Custom_Enable, 2=Error, 3=Not_Available)
	uint8_t StrMot4_Home_Req : 2;    // Enum(0=Normal, 1=Home_Req, 2=Error, 3=Not_Available)
	uint8_t StrMot4_Fault_Reset : 2;    // Enum(0=Normal, 1=Fault_Reset, 2=Error, 3=Not_Available)
	uint8_t Known1 : 2;
	uint8_t Known2 : 8;
}st_VCU_STEER_RR_CMD_0x0CFF1381, *pst_VCU_STEER_RR_CMD_0x0CFF1381;

typedef union tag_un_VCU_STEER_RR_CMD_0x0CFF1381
{
	st_VCU_STEER_RR_CMD_0x0CFF1381 CMD;
	uint8_t b8[8];
}un_VCU_STEER_RR_CMD_0x0CFF1381, *pun_VCU_STEER_RR_CMD_0x0CFF1381;

// VCU_BULK_PARAM_CMD | J1939 0x18FF0781 | PGN 0x0FF07 | SA 0x81 | DLC 8
typedef struct tag_st_VCU_BULK_PARAM_CMD_0x18FF0781
{
	uint16_t DrvMot_Speed_Limit : 16;    // F(0.001), Unit(m/s)
	uint32_t Known1 : 32;
	uint8_t Known2 : 8;
	uint8_t Known3 : 8;
}st_VCU_BULK_PARAM_CMD_0x18FF0781, *pst_VCU_BULK_PARAM_CMD_0x18FF0781;

typedef union tag_un_VCU_BULK_PARAM_CMD_0x18FF0781
{
	st_VCU_BULK_PARAM_CMD_0x18FF0781 CMD;
	uint8_t b8[8];
}un_VCU_BULK_PARAM_CMD_0x18FF0781, *pun_VCU_BULK_PARAM_CMD_0x18FF0781;

typedef struct tag_st_MOBILUS_CMD_RCV
{
	uint8_t IS_READY;
	uint32_t live_count;

	un_VCU_SYS_CMD_0x0CFF0081 VCU_SYS_CMD_0x0CFF0081;
	uint8_t IS_RD_VCU_SYS_CMD_0x0CFF0081;
	uint8_t ALIVE_VCU_SYS_CMD_0x0CFF0081;
	uint32_t TIMER_VCU_SYS_CMD_0x0CFF0081;

	un_VCU_BULK_DRV_CMD_0x0CFF0581 VCU_BULK_DRV_CMD_0x0CFF0581;
	uint8_t IS_RD_VCU_BULK_DRV_CMD_0x0CFF0581;
	uint8_t ALIVE_VCU_BULK_DRV_CMD_0x0CFF0581;
	uint32_t TIMER_VCU_BULK_DRV_CMD_0x0CFF0581;

	un_VCU_BULK_STR_CMD_0x0CFF0681 VCU_BULK_STR_CMD_0x0CFF0681;
	uint8_t IS_RD_VCU_BULK_STR_CMD_0x0CFF0681;
	uint8_t ALIVE_VCU_BULK_STR_CMD_0x0CFF0681;
	uint32_t TIMER_VCU_BULK_STR_CMD_0x0CFF0681;

	un_VCU_DRV_MOT1_CMD_0x0CFF0A81 VCU_DRV_MOT1_CMD_0x0CFF0A81;
	uint8_t IS_RD_VCU_DRV_MOT1_CMD_0x0CFF0A81;
	uint8_t ALIVE_VCU_DRV_MOT1_CMD_0x0CFF0A81;
	uint32_t TIMER_VCU_DRV_MOT1_CMD_0x0CFF0A81;

	un_VCU_DRV_MOT2_CMD_0x0CFF0B81 VCU_DRV_MOT2_CMD_0x0CFF0B81;
	uint8_t IS_RD_VCU_DRV_MOT2_CMD_0x0CFF0B81;
	uint8_t ALIVE_VCU_DRV_MOT2_CMD_0x0CFF0B81;
	uint32_t TIMER_VCU_DRV_MOT2_CMD_0x0CFF0B81;

	un_VCU_STEER_FL_CMD_0x0CFF1081 VCU_STEER_FL_CMD_0x0CFF1081;
	uint8_t IS_RD_VCU_STEER_FL_CMD_0x0CFF1081;
	uint8_t ALIVE_VCU_STEER_FL_CMD_0x0CFF1081;
	uint32_t TIMER_VCU_STEER_FL_CMD_0x0CFF1081;

	un_VCU_STEER_FR_CMD_0x0CFF1181 VCU_STEER_FR_CMD_0x0CFF1181;
	uint8_t IS_RD_VCU_STEER_FR_CMD_0x0CFF1181;
	uint8_t ALIVE_VCU_STEER_FR_CMD_0x0CFF1181;
	uint32_t TIMER_VCU_STEER_FR_CMD_0x0CFF1181;

	un_VCU_STEER_RL_CMD_0x0CFF1281 VCU_STEER_RL_CMD_0x0CFF1281;
	uint8_t IS_RD_VCU_STEER_RL_CMD_0x0CFF1281;
	uint8_t ALIVE_VCU_STEER_RL_CMD_0x0CFF1281;
	uint32_t TIMER_VCU_STEER_RL_CMD_0x0CFF1281;

	un_VCU_STEER_RR_CMD_0x0CFF1381 VCU_STEER_RR_CMD_0x0CFF1381;
	uint8_t IS_RD_VCU_STEER_RR_CMD_0x0CFF1381;
	uint8_t ALIVE_VCU_STEER_RR_CMD_0x0CFF1381;
	uint32_t TIMER_VCU_STEER_RR_CMD_0x0CFF1381;

	un_VCU_BULK_PARAM_CMD_0x18FF0781 VCU_BULK_PARAM_CMD_0x18FF0781;
	uint8_t IS_RD_VCU_BULK_PARAM_CMD_0x18FF0781;
	uint8_t ALIVE_VCU_BULK_PARAM_CMD_0x18FF0781;
	uint32_t TIMER_VCU_BULK_PARAM_CMD_0x18FF0781;
}st_MOBILUS_CMD_RCV, *pst_MOBILUS_CMD_RCV;

#pragma pack(pop)

_Static_assert(sizeof(st_VCU_SYS_CMD_0x0CFF0081) == 8U, "VCU_SYS_CMD size");
_Static_assert(sizeof(st_VCU_BULK_DRV_CMD_0x0CFF0581) == 8U, "VCU_BULK_DRV_CMD size");
_Static_assert(sizeof(st_VCU_BULK_STR_CMD_0x0CFF0681) == 8U, "VCU_BULK_STR_CMD size");
_Static_assert(sizeof(st_VCU_DRV_MOT1_CMD_0x0CFF0A81) == 8U, "VCU_DRV_MOT1_CMD size");
_Static_assert(sizeof(st_VCU_DRV_MOT2_CMD_0x0CFF0B81) == 8U, "VCU_DRV_MOT2_CMD size");
_Static_assert(sizeof(st_VCU_STEER_FL_CMD_0x0CFF1081) == 8U, "VCU_STEER_FL_CMD size");
_Static_assert(sizeof(st_VCU_STEER_FR_CMD_0x0CFF1181) == 8U, "VCU_STEER_FR_CMD size");
_Static_assert(sizeof(st_VCU_STEER_RL_CMD_0x0CFF1281) == 8U, "VCU_STEER_RL_CMD size");
_Static_assert(sizeof(st_VCU_STEER_RR_CMD_0x0CFF1381) == 8U, "VCU_STEER_RR_CMD size");
_Static_assert(sizeof(st_VCU_BULK_PARAM_CMD_0x18FF0781) == 8U, "VCU_BULK_PARAM_CMD size");


extern volatile st_MOBILUS_CMD_RCV MOBILUS_CMD_RCV_DATA;
extern st_MOBILUS_CMD_RCV MOBILUS_CMD_PARSING_DATA;

void RXCAN_MOBILUS_CMD(FDCAN_RxHeaderTypeDef *head, uint8_t *receive);


#endif // __TZ_CAN_MOBILUS_CMD_H_
