#ifndef __TZ_CAN_BAT_SPP121_H_
#define __TZ_CAN_BAT_SPP121_H_

#include "common_ot_util.h"

/*
 * ============================================================================================
 *  BAT_SPP121 : 배터리 BMS (SJTECH SPP121 48V 100Ah) -> VCU 수신  (CAN1, Standard 11-bit, 500 kbps)
 * ============================================================================================
 *  원본 DBC : Doc/CAN DBC/M26027_BAT_BMS_SPP121_48V_100Ah.dbc  (생성 코드 BAT_SPP121_CAN_Generated)
 *  - 인텔(LSB first) @1, 비트필드 구조 (바이트 교환 없음), BMS 송신 전용 (VCU 송신 없음)
 *  - 구조체는 원시값(배율 적용 전). F(배율) / 단위는 필드 주석 참고
 *  - DBC 는 모든 메시지 DLC 8 (실제 BMS DLC 는 다를 수 있음 : 0x504 원문 DLC 7) -> 받은 DLC 길이만큼 복사
 *
 *  사용 위치 : tz_can.c RXCAN1 (수신) / 1_parsing/BAT_SPP121 (파싱 + Proc_Parsing_Data_BAT_SPP121 -> proc_comm.bat)
 *  수신 필터 : main.c CAN1 표준 ID 0x000~0x7FF 전체 수신 (USER_CMD 삭제 후에도 0x501~0x519 수신 유지)
 *  CAN1 배치 : 0x501~0x504 가 CANopen RPDO4 기본 COB-ID(0x500 + Node) 와 같음 -> CANopen 장치 있는 CAN2/CAN3 피함
 * ============================================================================================
 */


#define BAT_SPP121_ID_BMS_Info1_PackStatus        (0x501U)	// 20 ms
#define BAT_SPP121_ID_BMS_Info2_PowerControl      (0x502U)	// 20 ms
#define BAT_SPP121_ID_BMS_Info3_CellTempMinMax    (0x503U)	// 100 ms
#define BAT_SPP121_ID_BMS_Info4_FlagStatus        (0x504U)	// 100 ms
#define BAT_SPP121_ID_BMS_Info5_Capacity          (0x507U)	// 100 ms
#define BAT_SPP121_ID_BMS_Info6_CellVolt01_04     (0x511U)	// 100 ms
#define BAT_SPP121_ID_BMS_Info7_CellVolt05_08     (0x512U)	// 100 ms
#define BAT_SPP121_ID_BMS_Info8_CellVolt09_12     (0x513U)	// 100 ms
#define BAT_SPP121_ID_BMS_Info9_CellVolt13_14     (0x514U)	// 100 ms
#define BAT_SPP121_ID_BMS_Info10_Temp1_3          (0x517U)	// 100 ms
#define BAT_SPP121_ID_BMS_Info11_Temp4_6          (0x518U)	// 100 ms
#define BAT_SPP121_ID_BMS_Info12_Temp7_8          (0x519U)	// 100 ms


#pragma pack(push, 1)


// BMS_Info1_PackStatus | Standard CAN 0x501 | DLC 8 | 20 ms
typedef struct tag_st_BMS_Info1_PackStatus_0x501
{
	uint16_t BMS_TotalVoltage : 16; 	 // F(0.01), Unit(V)
	int32_t BMS_Current : 32; 	 // F(0.001), Unit(A), Signed (충전/방전 부호 원문에 없음)
	uint8_t BMS_LiveSignal : 8;	 // 카운터 동작 원문에 없음 (사용 안함, 수신 확인은 ALIVE)
	uint8_t BMS_ActionCode : 8;	 // 코드표 원문에 없음
}st_BMS_Info1_PackStatus_0x501, *pst_BMS_Info1_PackStatus_0x501;

typedef union tag_un_BMS_Info1_PackStatus_0x501
{
	st_BMS_Info1_PackStatus_0x501 CMD;
	uint8_t b8[8];
}un_BMS_Info1_PackStatus_0x501, *pun_BMS_Info1_PackStatus_0x501;

// BMS_Info2_PowerControl | Standard CAN 0x502 | DLC 8 | 20 ms
typedef struct tag_st_BMS_Info2_PowerControl_0x502
{	// 신호 없음 (8 byte 모두 No Use)
	uint32_t Known1 : 32;
	uint32_t Known2 : 32;
}st_BMS_Info2_PowerControl_0x502, *pst_BMS_Info2_PowerControl_0x502;

typedef union tag_un_BMS_Info2_PowerControl_0x502
{
	st_BMS_Info2_PowerControl_0x502 CMD;
	uint8_t b8[8];
}un_BMS_Info2_PowerControl_0x502, *pun_BMS_Info2_PowerControl_0x502;

// BMS_Info3_CellTempMinMax | Standard CAN 0x503 | DLC 8 | 100 ms
typedef struct tag_st_BMS_Info3_CellTempMinMax_0x503
{
	uint16_t BMS_CellVoltageMin : 16; 	 // F(0.0001), Unit(V)
	uint16_t BMS_CellVoltageMax : 16; 	 // F(0.0001), Unit(V)
	int16_t BMS_TempMin : 16; 	 // F(0.01), Unit(degC)
	int16_t BMS_TempMax : 16; 	 // F(0.01), Unit(degC)
}st_BMS_Info3_CellTempMinMax_0x503, *pst_BMS_Info3_CellTempMinMax_0x503;

typedef union tag_un_BMS_Info3_CellTempMinMax_0x503
{
	st_BMS_Info3_CellTempMinMax_0x503 CMD;
	uint8_t b8[8];
}un_BMS_Info3_CellTempMinMax_0x503, *pun_BMS_Info3_CellTempMinMax_0x503;

// BMS_Info4_FlagStatus | Standard CAN 0x504 | DLC 8 | 100 ms
typedef struct tag_st_BMS_Info4_FlagStatus_0x504
{	// 원문 Detail DLC 7, DBC 는 DLC 8 (수신은 DLC 길이만큼 복사)
	uint8_t BMS_Idle : 1;
	uint8_t BMS_Discharging : 1;
	uint8_t BMS_Charging : 1;
	uint8_t BMS_Regenerating : 1;
	uint8_t Known1 : 2;
	uint8_t BMS_Driving : 1;
	uint8_t Known2 : 1;
	uint8_t BMS_Power : 1;
	uint8_t Known3 : 2;
	uint8_t BMS_ChargeIn : 1; 	 // Enum(1=Charger On, 0=Charger Off)
	uint8_t Known4 : 2;
	uint8_t BMS_RelayOn : 1; 	 // Enum(1=Relay On, 0=Relay Off)
	uint8_t BMS_SDCardIn : 1;
	uint8_t BMS_CellVoltCut : 1;
	uint8_t BMS_CellVoltDanger : 1;
	uint8_t Known5 : 4;
	uint8_t BMS_CellVoltTooUnder : 1;
	uint8_t BMS_PackVoltCut : 1;
	uint8_t BMS_PackVoltDanger : 1;
	uint8_t Known6 : 5;
	uint8_t BMS_PackVoltUnderCut : 1;
	uint8_t BMS_ModuleTempOver : 1;
	uint8_t BMS_ModuleTempHigh : 1;
	uint8_t BMS_ModuleTempLow : 1;
	uint8_t BMS_ModuleTempUnder : 1;
	uint8_t BMS_CellVoltDeviationTooHigh : 1;
	uint8_t BMS_CellVoltDeviationHigh : 1;
	uint8_t BMS_CurrentTooHigh : 1;
	uint8_t BMS_CurrentHigh : 1;
	uint8_t BMS_CurrentLow : 1;
	uint8_t BMS_CurrentTooLow : 1;
	uint32_t Known7 : 23;
}st_BMS_Info4_FlagStatus_0x504, *pst_BMS_Info4_FlagStatus_0x504;

typedef union tag_un_BMS_Info4_FlagStatus_0x504
{
	st_BMS_Info4_FlagStatus_0x504 CMD;
	uint8_t b8[8];
}un_BMS_Info4_FlagStatus_0x504, *pun_BMS_Info4_FlagStatus_0x504;

// BMS_Info5_Capacity | Standard CAN 0x507 | DLC 8 | 100 ms
typedef struct tag_st_BMS_Info5_Capacity_0x507
{
	uint16_t BMS_SOH : 16; 	 // F(0.1), Unit(Ah) : 이름은 SOH 이나 원문 정의는 잔여 용량 Ah
	uint8_t BMS_UserSOC : 8; 	 // Unit(%)
	uint8_t BMS_RealSOC : 8; 	 // Unit(%)
	uint32_t Known1 : 32;
}st_BMS_Info5_Capacity_0x507, *pst_BMS_Info5_Capacity_0x507;

typedef union tag_un_BMS_Info5_Capacity_0x507
{
	st_BMS_Info5_Capacity_0x507 CMD;
	uint8_t b8[8];
}un_BMS_Info5_Capacity_0x507, *pun_BMS_Info5_Capacity_0x507;

// BMS_Info6_CellVolt01_04 | Standard CAN 0x511 | DLC 8 | 100 ms
typedef struct tag_st_BMS_Info6_CellVolt01_04_0x511
{
	uint16_t BMS_CellVoltage01 : 16; 	 // F(0.0001), Unit(V)
	uint16_t BMS_CellVoltage02 : 16; 	 // F(0.0001), Unit(V)
	uint16_t BMS_CellVoltage03 : 16; 	 // F(0.0001), Unit(V)
	uint16_t BMS_CellVoltage04 : 16; 	 // F(0.0001), Unit(V)
}st_BMS_Info6_CellVolt01_04_0x511, *pst_BMS_Info6_CellVolt01_04_0x511;

typedef union tag_un_BMS_Info6_CellVolt01_04_0x511
{
	st_BMS_Info6_CellVolt01_04_0x511 CMD;
	uint8_t b8[8];
}un_BMS_Info6_CellVolt01_04_0x511, *pun_BMS_Info6_CellVolt01_04_0x511;

// BMS_Info7_CellVolt05_08 | Standard CAN 0x512 | DLC 8 | 100 ms
typedef struct tag_st_BMS_Info7_CellVolt05_08_0x512
{
	uint16_t BMS_CellVoltage05 : 16; 	 // F(0.0001), Unit(V)
	uint16_t BMS_CellVoltage06 : 16; 	 // F(0.0001), Unit(V)
	uint16_t BMS_CellVoltage07 : 16; 	 // F(0.0001), Unit(V)
	uint16_t BMS_CellVoltage08 : 16; 	 // F(0.0001), Unit(V)
}st_BMS_Info7_CellVolt05_08_0x512, *pst_BMS_Info7_CellVolt05_08_0x512;

typedef union tag_un_BMS_Info7_CellVolt05_08_0x512
{
	st_BMS_Info7_CellVolt05_08_0x512 CMD;
	uint8_t b8[8];
}un_BMS_Info7_CellVolt05_08_0x512, *pun_BMS_Info7_CellVolt05_08_0x512;

// BMS_Info8_CellVolt09_12 | Standard CAN 0x513 | DLC 8 | 100 ms
typedef struct tag_st_BMS_Info8_CellVolt09_12_0x513
{
	uint16_t BMS_CellVoltage09 : 16; 	 // F(0.0001), Unit(V)
	uint16_t BMS_CellVoltage10 : 16; 	 // F(0.0001), Unit(V)
	uint16_t BMS_CellVoltage11 : 16; 	 // F(0.0001), Unit(V)
	uint16_t BMS_CellVoltage12 : 16; 	 // F(0.0001), Unit(V)
}st_BMS_Info8_CellVolt09_12_0x513, *pst_BMS_Info8_CellVolt09_12_0x513;

typedef union tag_un_BMS_Info8_CellVolt09_12_0x513
{
	st_BMS_Info8_CellVolt09_12_0x513 CMD;
	uint8_t b8[8];
}un_BMS_Info8_CellVolt09_12_0x513, *pun_BMS_Info8_CellVolt09_12_0x513;

// BMS_Info9_CellVolt13_14 | Standard CAN 0x514 | DLC 8 | 100 ms
typedef struct tag_st_BMS_Info9_CellVolt13_14_0x514
{
	uint16_t BMS_CellVoltage13 : 16; 	 // F(0.0001), Unit(V)
	uint16_t BMS_CellVoltage14 : 16; 	 // F(0.0001), Unit(V)
	uint32_t Known1 : 32;
}st_BMS_Info9_CellVolt13_14_0x514, *pst_BMS_Info9_CellVolt13_14_0x514;

typedef union tag_un_BMS_Info9_CellVolt13_14_0x514
{
	st_BMS_Info9_CellVolt13_14_0x514 CMD;
	uint8_t b8[8];
}un_BMS_Info9_CellVolt13_14_0x514, *pun_BMS_Info9_CellVolt13_14_0x514;

// BMS_Info10_Temp1_3 | Standard CAN 0x517 | DLC 8 | 100 ms
typedef struct tag_st_BMS_Info10_Temp1_3_0x517
{
	int16_t BMS_Temp1 : 16; 	 // F(0.01), Unit(degC)
	int16_t BMS_Temp2 : 16; 	 // F(0.01), Unit(degC)
	int16_t BMS_Temp3 : 16; 	 // F(0.01), Unit(degC)
	uint16_t Known1 : 16;
}st_BMS_Info10_Temp1_3_0x517, *pst_BMS_Info10_Temp1_3_0x517;

typedef union tag_un_BMS_Info10_Temp1_3_0x517
{
	st_BMS_Info10_Temp1_3_0x517 CMD;
	uint8_t b8[8];
}un_BMS_Info10_Temp1_3_0x517, *pun_BMS_Info10_Temp1_3_0x517;

// BMS_Info11_Temp4_6 | Standard CAN 0x518 | DLC 8 | 100 ms
typedef struct tag_st_BMS_Info11_Temp4_6_0x518
{
	int16_t BMS_Temp4 : 16; 	 // F(0.01), Unit(degC)
	int16_t BMS_Temp5 : 16; 	 // F(0.01), Unit(degC)
	int16_t BMS_Temp6 : 16; 	 // F(0.01), Unit(degC)
	uint16_t Known1 : 16;
}st_BMS_Info11_Temp4_6_0x518, *pst_BMS_Info11_Temp4_6_0x518;

typedef union tag_un_BMS_Info11_Temp4_6_0x518
{
	st_BMS_Info11_Temp4_6_0x518 CMD;
	uint8_t b8[8];
}un_BMS_Info11_Temp4_6_0x518, *pun_BMS_Info11_Temp4_6_0x518;

// BMS_Info12_Temp7_8 | Standard CAN 0x519 | DLC 8 | 100 ms
typedef struct tag_st_BMS_Info12_Temp7_8_0x519
{
	int16_t BMS_Temp7 : 16; 	 // F(0.01), Unit(degC)
	int16_t BMS_Temp8 : 16; 	 // F(0.01), Unit(degC)
	uint32_t Known1 : 32;
}st_BMS_Info12_Temp7_8_0x519, *pst_BMS_Info12_Temp7_8_0x519;

typedef union tag_un_BMS_Info12_Temp7_8_0x519
{
	st_BMS_Info12_Temp7_8_0x519 CMD;
	uint8_t b8[8];
}un_BMS_Info12_Temp7_8_0x519, *pun_BMS_Info12_Temp7_8_0x519;

typedef struct tag_st_BAT_SPP121_RCV
{
	uint8_t IS_READY;
	uint32_t live_count;

	un_BMS_Info1_PackStatus_0x501 BMS_Info1_PackStatus_0x501;
	uint8_t IS_RD_BMS_Info1_PackStatus_0x501;
	uint8_t ALIVE_BMS_Info1_PackStatus_0x501;
	uint32_t TIMER_BMS_Info1_PackStatus_0x501;

	un_BMS_Info2_PowerControl_0x502 BMS_Info2_PowerControl_0x502;
	uint8_t IS_RD_BMS_Info2_PowerControl_0x502;
	uint8_t ALIVE_BMS_Info2_PowerControl_0x502;
	uint32_t TIMER_BMS_Info2_PowerControl_0x502;

	un_BMS_Info3_CellTempMinMax_0x503 BMS_Info3_CellTempMinMax_0x503;
	uint8_t IS_RD_BMS_Info3_CellTempMinMax_0x503;
	uint8_t ALIVE_BMS_Info3_CellTempMinMax_0x503;
	uint32_t TIMER_BMS_Info3_CellTempMinMax_0x503;

	un_BMS_Info4_FlagStatus_0x504 BMS_Info4_FlagStatus_0x504;
	uint8_t IS_RD_BMS_Info4_FlagStatus_0x504;
	uint8_t ALIVE_BMS_Info4_FlagStatus_0x504;
	uint32_t TIMER_BMS_Info4_FlagStatus_0x504;

	un_BMS_Info5_Capacity_0x507 BMS_Info5_Capacity_0x507;
	uint8_t IS_RD_BMS_Info5_Capacity_0x507;
	uint8_t ALIVE_BMS_Info5_Capacity_0x507;
	uint32_t TIMER_BMS_Info5_Capacity_0x507;

	un_BMS_Info6_CellVolt01_04_0x511 BMS_Info6_CellVolt01_04_0x511;
	uint8_t IS_RD_BMS_Info6_CellVolt01_04_0x511;
	uint8_t ALIVE_BMS_Info6_CellVolt01_04_0x511;
	uint32_t TIMER_BMS_Info6_CellVolt01_04_0x511;

	un_BMS_Info7_CellVolt05_08_0x512 BMS_Info7_CellVolt05_08_0x512;
	uint8_t IS_RD_BMS_Info7_CellVolt05_08_0x512;
	uint8_t ALIVE_BMS_Info7_CellVolt05_08_0x512;
	uint32_t TIMER_BMS_Info7_CellVolt05_08_0x512;

	un_BMS_Info8_CellVolt09_12_0x513 BMS_Info8_CellVolt09_12_0x513;
	uint8_t IS_RD_BMS_Info8_CellVolt09_12_0x513;
	uint8_t ALIVE_BMS_Info8_CellVolt09_12_0x513;
	uint32_t TIMER_BMS_Info8_CellVolt09_12_0x513;

	un_BMS_Info9_CellVolt13_14_0x514 BMS_Info9_CellVolt13_14_0x514;
	uint8_t IS_RD_BMS_Info9_CellVolt13_14_0x514;
	uint8_t ALIVE_BMS_Info9_CellVolt13_14_0x514;
	uint32_t TIMER_BMS_Info9_CellVolt13_14_0x514;

	un_BMS_Info10_Temp1_3_0x517 BMS_Info10_Temp1_3_0x517;
	uint8_t IS_RD_BMS_Info10_Temp1_3_0x517;
	uint8_t ALIVE_BMS_Info10_Temp1_3_0x517;
	uint32_t TIMER_BMS_Info10_Temp1_3_0x517;

	un_BMS_Info11_Temp4_6_0x518 BMS_Info11_Temp4_6_0x518;
	uint8_t IS_RD_BMS_Info11_Temp4_6_0x518;
	uint8_t ALIVE_BMS_Info11_Temp4_6_0x518;
	uint32_t TIMER_BMS_Info11_Temp4_6_0x518;

	un_BMS_Info12_Temp7_8_0x519 BMS_Info12_Temp7_8_0x519;
	uint8_t IS_RD_BMS_Info12_Temp7_8_0x519;
	uint8_t ALIVE_BMS_Info12_Temp7_8_0x519;
	uint32_t TIMER_BMS_Info12_Temp7_8_0x519;

}st_BAT_SPP121_RCV, *pst_BAT_SPP121_RCV;

#pragma pack(pop)

_Static_assert(sizeof(st_BMS_Info1_PackStatus_0x501) == 8U, "BMS_Info1_PackStatus size");
_Static_assert(sizeof(st_BMS_Info2_PowerControl_0x502) == 8U, "BMS_Info2_PowerControl size");
_Static_assert(sizeof(st_BMS_Info3_CellTempMinMax_0x503) == 8U, "BMS_Info3_CellTempMinMax size");
_Static_assert(sizeof(st_BMS_Info4_FlagStatus_0x504) == 8U, "BMS_Info4_FlagStatus size");
_Static_assert(sizeof(st_BMS_Info5_Capacity_0x507) == 8U, "BMS_Info5_Capacity size");
_Static_assert(sizeof(st_BMS_Info6_CellVolt01_04_0x511) == 8U, "BMS_Info6_CellVolt01_04 size");
_Static_assert(sizeof(st_BMS_Info7_CellVolt05_08_0x512) == 8U, "BMS_Info7_CellVolt05_08 size");
_Static_assert(sizeof(st_BMS_Info8_CellVolt09_12_0x513) == 8U, "BMS_Info8_CellVolt09_12 size");
_Static_assert(sizeof(st_BMS_Info9_CellVolt13_14_0x514) == 8U, "BMS_Info9_CellVolt13_14 size");
_Static_assert(sizeof(st_BMS_Info10_Temp1_3_0x517) == 8U, "BMS_Info10_Temp1_3 size");
_Static_assert(sizeof(st_BMS_Info11_Temp4_6_0x518) == 8U, "BMS_Info11_Temp4_6 size");
_Static_assert(sizeof(st_BMS_Info12_Temp7_8_0x519) == 8U, "BMS_Info12_Temp7_8 size");


void RXCAN_BAT_SPP121(FDCAN_RxHeaderTypeDef *head, uint8_t *receive);

extern volatile st_BAT_SPP121_RCV BAT_SPP121_RCV_DATA;
extern st_BAT_SPP121_RCV BAT_SPP121_PARSING_DATA;

#endif // __TZ_CAN_BAT_SPP121_H_
