#ifndef __TZ_CAN_MOBILUS_MON_H_
#define __TZ_CAN_MOBILUS_MON_H_

#include "common_ot_util.h"

/*
 * ============================================================================================
 *  MOBILUS_MON : VCU(SA 0x80) -> 모니터링 송신  (J1939, CAN 2.0B 29-bit, 500 kbps)
 * ============================================================================================
 *  원본 DBC : M26027_Mon_CmdCtrl_J1939_V0.3_261202.dbc  (참고코드/MOBILUS_J1939_CMD_MON_RX_Generated)
 *  - 인텔(LSB first) @1, DLC 8, 비트필드 구조 (바이트 교환 없음)
 *  - 구조체는 원시값(배율 적용 전). F(배율) / O(오프셋) / 단위 / Enum 은 필드 주석 참고
 *  - 생성 코드는 수신 전용이었으나 VCU 는 송신 측이므로 송신 버퍼(MOBILUS_MON_SEND)로 선언
 *
 *  사용 위치 : 3_notify/MOBILUS_MON (값 채움 + 주기 송신)
 *  송신 함수 : TXCAN1_EXT (CAN1 확장 ID 29-bit)
 * ============================================================================================
 */


#define MOBILUS_MON_ID_VCU_SYS_ST          	(0x0CFF3080UL)	// PGN 0x0FF30 SA 0x80 20 ms
#define MOBILUS_MON_ID_VCU_BULK_DRV_ST     	(0x0CFF3580UL)	// PGN 0x0FF35 SA 0x80 20 ms
#define MOBILUS_MON_ID_VCU_BULK_STR_ST     	(0x0CFF3680UL)	// PGN 0x0FF36 SA 0x80 20 ms
#define MOBILUS_MON_ID_VCU_COMMUNICATION_ST	(0x18FF3180UL)	// PGN 0x0FF31 SA 0x80 100 ms
#define MOBILUS_MON_ID_VCU_DRV_MOT_ST      	(0x18FF3A80UL)	// PGN 0x0FF3A SA 0x80 50 ms
#define MOBILUS_MON_ID_VCU_DRV_MOT_ST2     	(0x18FF3B80UL)	// PGN 0x0FF3B SA 0x80 50 ms
#define MOBILUS_MON_ID_VCU_DRV_MOT_ST3     	(0x18FF3C80UL)	// PGN 0x0FF3C SA 0x80 50 ms
#define MOBILUS_MON_ID_VCU_DRV_MOT_ST4     	(0x18FF3D80UL)	// PGN 0x0FF3D SA 0x80 50 ms
#define MOBILUS_MON_ID_VCU_STEER_MOT_ST    	(0x18FF4080UL)	// PGN 0x0FF40 SA 0x80 50 ms
#define MOBILUS_MON_ID_VCU_STEER_MOT_ST2   	(0x18FF4180UL)	// PGN 0x0FF41 SA 0x80 100 ms
#define MOBILUS_MON_ID_VCU_BAT_ST          	(0x18FF4580UL)	// PGN 0x0FF45 SA 0x80 100 ms


#pragma pack(push, 1)

// VCU_SYS_ST | J1939 0x0CFF3080 | PGN 0x0FF30 | SA 0x80 | DLC 8
typedef struct tag_st_VCU_SYS_ST_0x0CFF3080
{
	uint8_t Alive_Counter : 4;    // 0~15 순환
	uint8_t ControlUnit : 4;    // Enum(0=None, 1=Remote, 2=CmdCtrl, 14=Error, 15=Not_Available)
	uint8_t Remote_Link : 2;    // Enum(0=No_Link, 1=Link_OK, 2=Error, 3=Not_Available)
	uint8_t CmdCtrl_Request : 2;    // Enum(0=None, 1=Requesting, 2=Error, 3=Not_Available)
	uint8_t Control_Mode : 2;    // Enum(0=Bulk, 1=Individual, 2=Error, 3=Not_Available)
	uint8_t Known1 : 2;
	uint8_t EMS_Vehicle : 2;    // Enum(0=Normal, 1=EMS, 2=Error, 3=Not_Available)
	uint8_t EMS_Remote : 2;    // Enum(0=Normal, 1=EMS, 2=Error, 3=Not_Available)
	uint8_t EMS_CmdCtrl : 2;    // Enum(0=Normal, 1=EMS, 2=Error, 3=Not_Available)
	uint8_t Known_EMS : 2;    // 공백 (EMS_VCU 삭제 : VCU 내부 오류는 VCU_Error_Level 로 알림, 미사용 비트 = 1)
	uint8_t VCU_Error_Level : 3;    // Enum(0=Alarm, 1=Warning1, 2=Warning2, 3=Warning3, 4=Emergency, 7=Not_Available)
	uint16_t VCU_Error_Code : 13;    // 0 = 오류 없음, 8191 = Not_Available
	uint32_t Known2 : 24;
}st_VCU_SYS_ST_0x0CFF3080, *pst_VCU_SYS_ST_0x0CFF3080;

typedef union tag_un_VCU_SYS_ST_0x0CFF3080
{
	st_VCU_SYS_ST_0x0CFF3080 CMD;
	uint8_t b8[8];
}un_VCU_SYS_ST_0x0CFF3080, *pun_VCU_SYS_ST_0x0CFF3080;

// VCU_BULK_DRV_ST | J1939 0x0CFF3580 | PGN 0x0FF35 | SA 0x80 | DLC 8
typedef struct tag_st_VCU_BULK_DRV_ST_0x0CFF3580
{
	uint8_t Drive_State : 4;    // Enum(0=NOT_READY, 1=LOCK, 2=READY, 3=DRIVE, 4=BRAKE, 5=ROLLBACK, 6=NEUTRAL, 7=EMG, 8=PARK, 9=TRQ_LACK, 14=Error, 15=Not_Available)
	uint8_t DrvMot_Mode : 2;    // Enum(0=Speed, 1=Torque, 2=Error, 3=Not_Available) = proc_comm.vcu_drive_mode
	uint8_t Vehicle_Gear : 2;    // Enum(0=P, 1=R, 2=N, 3=D)
	uint16_t Throttle_Applied : 16;    // F(0.1), Unit(%)
	uint16_t Brake_Applied : 16;    // F(0.1), Unit(%)
	uint16_t Vehicle_Speed : 16;    // F(0.001), O(-32), Unit(m/s)
	uint8_t Known1 : 8;
}st_VCU_BULK_DRV_ST_0x0CFF3580, *pst_VCU_BULK_DRV_ST_0x0CFF3580;

typedef union tag_un_VCU_BULK_DRV_ST_0x0CFF3580
{
	st_VCU_BULK_DRV_ST_0x0CFF3580 CMD;
	uint8_t b8[8];
}un_VCU_BULK_DRV_ST_0x0CFF3580, *pun_VCU_BULK_DRV_ST_0x0CFF3580;

// VCU_BULK_STR_ST | J1939 0x0CFF3680 | PGN 0x0FF36 | SA 0x80 | DLC 8
typedef struct tag_st_VCU_BULK_STR_ST_0x0CFF3680
{
	uint8_t StrCtrl_Mode : 4;    // Enum(0=Front, 1=Rear, 2=Crab, 3=4Wheel_Counter, 4=ZeroTurn_O, 5=SelfParking_X, 14=Error, 15=Not_Available)
	uint8_t Steer_State : 4;    // Enum(0=Aligned, 1=Moving, 2=ModeChangeWait, 14=Error, 15=Not_Available)
	uint8_t Str_AngVel_En : 2;    // Enum(0=Default_Limit, 1=Release_Limit, 2=Error, 3=Not_Available)
	uint8_t Known1 : 6;
	uint16_t Steering_Applied : 16;    // F(0.01), O(-320), Unit(%)
	uint16_t Steer_Deg : 16;    // F(0.01), O(-320), Unit(deg)
	uint16_t Known2 : 16;
}st_VCU_BULK_STR_ST_0x0CFF3680, *pst_VCU_BULK_STR_ST_0x0CFF3680;

typedef union tag_un_VCU_BULK_STR_ST_0x0CFF3680
{
	st_VCU_BULK_STR_ST_0x0CFF3680 CMD;
	uint8_t b8[8];
}un_VCU_BULK_STR_ST_0x0CFF3680, *pun_VCU_BULK_STR_ST_0x0CFF3680;

// VCU_COMMUNICATION_ST | J1939 0x18FF3180 | PGN 0x0FF31 | SA 0x80 | DLC 8
typedef struct tag_st_VCU_COMMUNICATION_ST_0x18FF3180
{
	uint8_t Remote_Comm_St : 2;    // Enum(0=OFF, 1=ON, 2=Error, 3=Not_Available)
	uint8_t CmdCtrl_Comm_St : 2;    // Enum(0=OFF, 1=ON, 2=Error, 3=Not_Available)
	uint8_t Known1 : 4;
	uint8_t DrvMot1_Comm_St : 2;    // Enum(0=OFF, 1=ON, 2=Error, 3=Not_Available)
	uint8_t DrvMot2_Comm_St : 2;    // Enum(0=OFF, 1=ON, 2=Error, 3=Not_Available)
	uint8_t DrvMot3_Comm_St : 2;    // Enum(0=OFF, 1=ON, 2=Error, 3=Not_Available)
	uint8_t DrvMot4_Comm_St : 2;    // Enum(0=OFF, 1=ON, 2=Error, 3=Not_Available)
	uint8_t SteerMot1_Comm_St : 2;    // Enum(0=OFF, 1=ON, 2=Error, 3=Not_Available)
	uint8_t SteerMot2_Comm_St : 2;    // Enum(0=OFF, 1=ON, 2=Error, 3=Not_Available)
	uint8_t SteerMot3_Comm_St : 2;    // Enum(0=OFF, 1=ON, 2=Error, 3=Not_Available)
	uint8_t SteerMot4_Comm_St : 2;    // Enum(0=OFF, 1=ON, 2=Error, 3=Not_Available)
	uint16_t Known2 : 16;
	// IMU 사용 안함 (비트 자리 유지)
	// uint8_t IMU_Comm_St : 2;    // Enum(0=OFF, 1=ON, 2=Error, 3=Not_Available)
	uint8_t Known_IMU : 2;
	uint8_t Battery_Comm_St : 2;    // Enum(0=OFF, 1=ON, 2=Error, 3=Not_Available)
	uint8_t Known3 : 4;
	uint16_t Known4 : 16;    // VCU_Error_Level / VCU_Error_Code -> VCU_SYS_ST 로 이동
}st_VCU_COMMUNICATION_ST_0x18FF3180, *pst_VCU_COMMUNICATION_ST_0x18FF3180;

typedef union tag_un_VCU_COMMUNICATION_ST_0x18FF3180
{
	st_VCU_COMMUNICATION_ST_0x18FF3180 CMD;
	uint8_t b8[8];
}un_VCU_COMMUNICATION_ST_0x18FF3180, *pun_VCU_COMMUNICATION_ST_0x18FF3180;

// VCU_DRV_MOT_ST | J1939 0x18FF3A80 | PGN 0x0FF3A | SA 0x80 | DLC 8
typedef struct tag_st_VCU_DRV_MOT_ST_0x18FF3A80
{
	uint16_t DrvMot1_Torque_Cmd : 16;    // F(0.01), O(-320), Unit(A)
	uint16_t DrvMot2_Torque_Cmd : 16;    // F(0.01), O(-320), Unit(A)
	uint16_t DrvMot3_Torque_Cmd : 16;    // F(0.01), O(-320), Unit(A)
	uint16_t DrvMot4_Torque_Cmd : 16;    // F(0.01), O(-320), Unit(A)
}st_VCU_DRV_MOT_ST_0x18FF3A80, *pst_VCU_DRV_MOT_ST_0x18FF3A80;

typedef union tag_un_VCU_DRV_MOT_ST_0x18FF3A80
{
	st_VCU_DRV_MOT_ST_0x18FF3A80 CMD;
	uint8_t b8[8];
}un_VCU_DRV_MOT_ST_0x18FF3A80, *pun_VCU_DRV_MOT_ST_0x18FF3A80;

// VCU_DRV_MOT_ST2 | J1939 0x18FF3B80 | PGN 0x0FF3B | SA 0x80 | DLC 8
typedef struct tag_st_VCU_DRV_MOT_ST2_0x18FF3B80
{
	uint16_t DrvMot1_RPM : 16;    // O(-32000), Unit(rpm)
	uint16_t DrvMot2_RPM : 16;    // O(-32000), Unit(rpm)
	uint16_t DrvMot3_RPM : 16;    // O(-32000), Unit(rpm)
	uint16_t DrvMot4_RPM : 16;    // O(-32000), Unit(rpm)
}st_VCU_DRV_MOT_ST2_0x18FF3B80, *pst_VCU_DRV_MOT_ST2_0x18FF3B80;

typedef union tag_un_VCU_DRV_MOT_ST2_0x18FF3B80
{
	st_VCU_DRV_MOT_ST2_0x18FF3B80 CMD;
	uint8_t b8[8];
}un_VCU_DRV_MOT_ST2_0x18FF3B80, *pun_VCU_DRV_MOT_ST2_0x18FF3B80;

// VCU_DRV_MOT_ST3 | J1939 0x18FF3C80 | PGN 0x0FF3C | SA 0x80 | DLC 8
typedef struct tag_st_VCU_DRV_MOT_ST3_0x18FF3C80
{
	uint16_t DrvMot1_Speed : 16;    // F(0.001), O(-32), Unit(m/s)
	uint16_t DrvMot2_Speed : 16;    // F(0.001), O(-32), Unit(m/s)
	uint16_t DrvMot3_Speed : 16;    // F(0.001), O(-32), Unit(m/s)
	uint16_t DrvMot4_Speed : 16;    // F(0.001), O(-32), Unit(m/s)
}st_VCU_DRV_MOT_ST3_0x18FF3C80, *pst_VCU_DRV_MOT_ST3_0x18FF3C80;

typedef union tag_un_VCU_DRV_MOT_ST3_0x18FF3C80
{
	st_VCU_DRV_MOT_ST3_0x18FF3C80 CMD;
	uint8_t b8[8];
}un_VCU_DRV_MOT_ST3_0x18FF3C80, *pun_VCU_DRV_MOT_ST3_0x18FF3C80;

// VCU_DRV_MOT_ST4 | J1939 0x18FF3D80 | PGN 0x0FF3D | SA 0x80 | DLC 8
typedef struct tag_st_VCU_DRV_MOT_ST4_0x18FF3D80
{
	uint16_t DrvMot1_Curr : 16;    // F(0.01), O(-320), Unit(A)
	uint16_t DrvMot2_Curr : 16;    // F(0.01), O(-320), Unit(A)
	uint16_t DrvMot3_Curr : 16;    // F(0.01), O(-320), Unit(A)
	uint16_t DrvMot4_Curr : 16;    // F(0.01), O(-320), Unit(A)
}st_VCU_DRV_MOT_ST4_0x18FF3D80, *pst_VCU_DRV_MOT_ST4_0x18FF3D80;

typedef union tag_un_VCU_DRV_MOT_ST4_0x18FF3D80
{
	st_VCU_DRV_MOT_ST4_0x18FF3D80 CMD;
	uint8_t b8[8];
}un_VCU_DRV_MOT_ST4_0x18FF3D80, *pun_VCU_DRV_MOT_ST4_0x18FF3D80;

// VCU_STEER_MOT_ST | J1939 0x18FF4080 | PGN 0x0FF40 | SA 0x80 | DLC 8
typedef struct tag_st_VCU_STEER_MOT_ST_0x18FF4080
{
	uint16_t StrMot1_Deg : 16;    // F(0.01), O(-320), Unit(deg)
	uint16_t StrMot2_Deg : 16;    // F(0.01), O(-320), Unit(deg)
	uint16_t StrMot3_Deg : 16;    // F(0.01), O(-320), Unit(deg)
	uint16_t StrMot4_Deg : 16;    // F(0.01), O(-320), Unit(deg)
}st_VCU_STEER_MOT_ST_0x18FF4080, *pst_VCU_STEER_MOT_ST_0x18FF4080;

typedef union tag_un_VCU_STEER_MOT_ST_0x18FF4080
{
	st_VCU_STEER_MOT_ST_0x18FF4080 CMD;
	uint8_t b8[8];
}un_VCU_STEER_MOT_ST_0x18FF4080, *pun_VCU_STEER_MOT_ST_0x18FF4080;

// VCU_STEER_MOT_ST2 | J1939 0x18FF4180 | PGN 0x0FF41 | SA 0x80 | DLC 8
typedef struct tag_st_VCU_STEER_MOT_ST2_0x18FF4180
{
	uint8_t StrMot1_Home_Done : 2;    // Enum(0=Not_Done, 1=Done, 2=Error, 3=Not_Available)
	uint8_t StrMot1_Pos_Mode : 2;    // Enum(0=Off, 1=Pos_Mode, 2=Error, 3=Not_Available)
	uint8_t StrMot1_In_Target : 2;    // Enum(0=Moving, 1=In_Target, 2=Error, 3=Not_Available)
	uint8_t StrMot1_Fault : 2;    // Enum(0=Normal, 1=Fault, 2=Error, 3=Not_Available)
	uint8_t StrMot2_Home_Done : 2;    // Enum(0=Not_Done, 1=Done, 2=Error, 3=Not_Available)
	uint8_t StrMot2_Pos_Mode : 2;    // Enum(0=Off, 1=Pos_Mode, 2=Error, 3=Not_Available)
	uint8_t StrMot2_In_Target : 2;    // Enum(0=Moving, 1=In_Target, 2=Error, 3=Not_Available)
	uint8_t StrMot2_Fault : 2;    // Enum(0=Normal, 1=Fault, 2=Error, 3=Not_Available)
	uint8_t StrMot3_Home_Done : 2;    // Enum(0=Not_Done, 1=Done, 2=Error, 3=Not_Available)
	uint8_t StrMot3_Pos_Mode : 2;    // Enum(0=Off, 1=Pos_Mode, 2=Error, 3=Not_Available)
	uint8_t StrMot3_In_Target : 2;    // Enum(0=Moving, 1=In_Target, 2=Error, 3=Not_Available)
	uint8_t StrMot3_Fault : 2;    // Enum(0=Normal, 1=Fault, 2=Error, 3=Not_Available)
	uint8_t StrMot4_Home_Done : 2;    // Enum(0=Not_Done, 1=Done, 2=Error, 3=Not_Available)
	uint8_t StrMot4_Pos_Mode : 2;    // Enum(0=Off, 1=Pos_Mode, 2=Error, 3=Not_Available)
	uint8_t StrMot4_In_Target : 2;    // Enum(0=Moving, 1=In_Target, 2=Error, 3=Not_Available)
	uint8_t StrMot4_Fault : 2;    // Enum(0=Normal, 1=Fault, 2=Error, 3=Not_Available)
	uint32_t Known1 : 32;
}st_VCU_STEER_MOT_ST2_0x18FF4180, *pst_VCU_STEER_MOT_ST2_0x18FF4180;

typedef union tag_un_VCU_STEER_MOT_ST2_0x18FF4180
{
	st_VCU_STEER_MOT_ST2_0x18FF4180 CMD;
	uint8_t b8[8];
}un_VCU_STEER_MOT_ST2_0x18FF4180, *pun_VCU_STEER_MOT_ST2_0x18FF4180;

// VCU_BAT_ST | J1939 0x18FF4580 | PGN 0x0FF45 | SA 0x80 | DLC 8
typedef struct tag_st_VCU_BAT_ST_0x18FF4580
{
	uint16_t HV_BAT_SOC : 16;    // F(0.1), Unit(%)
	uint16_t HV_BAT_VOL : 16;    // F(0.01), Unit(V)
	uint16_t HV_BAT_CURR : 16;    // F(0.1), O(-3200), Unit(A)
	uint16_t Known1 : 16;    // 공백 (LV_BAT_VOL 삭제 : M26027 사용 안함, 0xFFFF)
}st_VCU_BAT_ST_0x18FF4580, *pst_VCU_BAT_ST_0x18FF4580;

typedef union tag_un_VCU_BAT_ST_0x18FF4580
{
	st_VCU_BAT_ST_0x18FF4580 CMD;
	uint8_t b8[8];
}un_VCU_BAT_ST_0x18FF4580, *pun_VCU_BAT_ST_0x18FF4580;

typedef struct tag_st_MOBILUS_MON_SEND
{
	un_VCU_SYS_ST_0x0CFF3080 VCU_SYS_ST_0x0CFF3080;
	un_VCU_BULK_DRV_ST_0x0CFF3580 VCU_BULK_DRV_ST_0x0CFF3580;
	un_VCU_BULK_STR_ST_0x0CFF3680 VCU_BULK_STR_ST_0x0CFF3680;
	un_VCU_COMMUNICATION_ST_0x18FF3180 VCU_COMMUNICATION_ST_0x18FF3180;
	un_VCU_DRV_MOT_ST_0x18FF3A80 VCU_DRV_MOT_ST_0x18FF3A80;
	un_VCU_DRV_MOT_ST2_0x18FF3B80 VCU_DRV_MOT_ST2_0x18FF3B80;
	un_VCU_DRV_MOT_ST3_0x18FF3C80 VCU_DRV_MOT_ST3_0x18FF3C80;
	un_VCU_DRV_MOT_ST4_0x18FF3D80 VCU_DRV_MOT_ST4_0x18FF3D80;
	un_VCU_STEER_MOT_ST_0x18FF4080 VCU_STEER_MOT_ST_0x18FF4080;
	un_VCU_STEER_MOT_ST2_0x18FF4180 VCU_STEER_MOT_ST2_0x18FF4180;
	un_VCU_BAT_ST_0x18FF4580 VCU_BAT_ST_0x18FF4580;
}st_MOBILUS_MON_SEND, *pst_MOBILUS_MON_SEND;

#pragma pack(pop)

_Static_assert(sizeof(st_VCU_SYS_ST_0x0CFF3080) == 8U, "VCU_SYS_ST size");
_Static_assert(sizeof(st_VCU_BULK_DRV_ST_0x0CFF3580) == 8U, "VCU_BULK_DRV_ST size");
_Static_assert(sizeof(st_VCU_BULK_STR_ST_0x0CFF3680) == 8U, "VCU_BULK_STR_ST size");
_Static_assert(sizeof(st_VCU_COMMUNICATION_ST_0x18FF3180) == 8U, "VCU_COMMUNICATION_ST size");
_Static_assert(sizeof(st_VCU_DRV_MOT_ST_0x18FF3A80) == 8U, "VCU_DRV_MOT_ST size");
_Static_assert(sizeof(st_VCU_DRV_MOT_ST2_0x18FF3B80) == 8U, "VCU_DRV_MOT_ST2 size");
_Static_assert(sizeof(st_VCU_DRV_MOT_ST3_0x18FF3C80) == 8U, "VCU_DRV_MOT_ST3 size");
_Static_assert(sizeof(st_VCU_DRV_MOT_ST4_0x18FF3D80) == 8U, "VCU_DRV_MOT_ST4 size");
_Static_assert(sizeof(st_VCU_STEER_MOT_ST_0x18FF4080) == 8U, "VCU_STEER_MOT_ST size");
_Static_assert(sizeof(st_VCU_STEER_MOT_ST2_0x18FF4180) == 8U, "VCU_STEER_MOT_ST2 size");
_Static_assert(sizeof(st_VCU_BAT_ST_0x18FF4580) == 8U, "VCU_BAT_ST size");


extern st_MOBILUS_MON_SEND MOBILUS_MON_SEND;


#endif // __TZ_CAN_MOBILUS_MON_H_
