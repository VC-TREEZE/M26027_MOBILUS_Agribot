#ifndef ___FLASH_USER_SET_H_
#define ___FLASH_USER_SET_H_

#include "Flash_STM32G474VET.h"

#pragma pack(1)
typedef struct tag_st_Flash_Variable
{
	const uint8_t UserPage;
    uint8_t Is_Insert_Data;
    const uint32_t Addr;
    const uint32_t Size;
}st_Flash_Var, *pst_Flash_Var;

typedef struct tag_st_Flash_Section_Contents
{
    pst_flash_valid_section Section;
    uint8_t *Sec_Data;
    uint32_t Var_Max_Cnt;
    pst_Flash_Var *Variable;
}st_Flash_Section_Contents, *pst_Flash_Section_Contents;
#pragma pack(8)

extern st_Flash_Section_Contents FLASH_PAGE[];


///////////////////////////////////////
// USER CODE - FLASH MEMORY VARIABLE //
///////////////////////////////////////

extern st_Flash_Var PAGE_0_STR_CREEK_FL ;         // { UserPage, Variable_Address, Variable_Data_Size }
extern st_Flash_Var PAGE_0_STR_CREEK_FR ;         // { UserPage, Variable_Address, Variable_Data_Size }
extern st_Flash_Var PAGE_0_STR_CREEK_RL ;         // { UserPage, Variable_Address, Variable_Data_Size }
extern st_Flash_Var PAGE_0_STR_CREEK_RR ;         // { UserPage, Variable_Address, Variable_Data_Size }

extern st_Flash_Var PAGE_0_IMU_CAL_ACC_X ;         // { UserPage, Variable_Address, Variable_Data_Size }
extern st_Flash_Var PAGE_0_IMU_CAL_ACC_Y ;         // { UserPage, Variable_Address, Variable_Data_Size }
extern st_Flash_Var PAGE_0_IMU_CAL_ACC_Z ;         // { UserPage, Variable_Address, Variable_Data_Size }
extern st_Flash_Var PAGE_0_IMU_CAL_ANG_RATE_X ;         // { UserPage, Variable_Address, Variable_Data_Size }
extern st_Flash_Var PAGE_0_IMU_CAL_ANG_RATE_Y ;         // { UserPage, Variable_Address, Variable_Data_Size }
extern st_Flash_Var PAGE_0_IMU_CAL_ANG_RATE_Z ;         // { UserPage, Variable_Address, Variable_Data_Size }
extern st_Flash_Var PAGE_0_IMU_CAL_ANGLE_X ;         // { UserPage, Variable_Address, Variable_Data_Size }
extern st_Flash_Var PAGE_0_IMU_CAL_ANGLE_Y ;         // { UserPage, Variable_Address, Variable_Data_Size }
extern st_Flash_Var PAGE_0_IMU_CAL_ANGLE_Z ;         // { UserPage, Variable_Address, Variable_Data_Size }

extern st_Flash_Var PAGE_0_RMT_THR_MODE ;         // { UserPage, Variable_Address, Variable_Data_Size }
extern st_Flash_Var PAGE_0_MAX_SPD_KpH ;         // { UserPage, Variable_Address, Variable_Data_Size }

// extern st_Flash_Var PAGE_1_VAR0 ;
// extern st_Flash_Var PAGE_1_VAR1 ;
// extern st_Flash_Var PAGE_1_VAR2 ;
// extern st_Flash_Var PAGE_1_VAR3 ;
// extern st_Flash_Var PAGE_1_VAR4 ;
// extern st_Flash_Var PAGE_1_VAR5 ;



#endif // ___FLASH_USER_SET_H_
