#include "Flash_User_Set.h"


// ####    Add include    #### //
//#include "../tz_flash/Flash_User_Func.h"


// Page Memory Size : 2K byte (0x800, STM32G474VET)
// Page_0 : 2K byte (0x800)
// Page_1 : 2K byte (0x800)
// Page_2 : 2K byte (0x800)
// ...
// Page_15 : 2K byte (0x800)


// # CAUTION # // 
// User_Page : 0 ~ 15 (0 ~ 15, _UPDATE_FLASH_USER_PAGE_MAX_NUM(Page count 16))
// Variable_Address : Input in multiples of 8. (Example: 0x000(0), 0x008(8), 0x010(16), 0x018(24), 0x020(32))
// Variable_Data_Size : 0~0x800 (The data area cannot exceed 0~0x800. Beware of data area duplication)

///////////////////////////////////////
// USER CODE - FLASH MEMORY VARIABLE //
///////////////////////////////////////
uint8_t PAGE_0_BUFFER[_UPDATE_FLASH_USER_PAGE_SIZE_0] = "";
uint8_t PAGE_1_BUFFER[0] = "";
uint8_t PAGE_2_BUFFER[0] = "";		//[_UPDATE_FLASH_USER_PAGE_SIZE_2] = "";
uint8_t PAGE_3_BUFFER[0] = "";		//[_UPDATE_FLASH_USER_PAGE_SIZE_3] = "";
uint8_t PAGE_4_BUFFER[0] = "";		//[_UPDATE_FLASH_USER_PAGE_SIZE_4] = "";
uint8_t PAGE_5_BUFFER[0] = "";		//[_UPDATE_FLASH_USER_PAGE_SIZE_5] = "";
uint8_t PAGE_6_BUFFER[0] = "";		//[_UPDATE_FLASH_USER_PAGE_SIZE_6] = "";
uint8_t PAGE_7_BUFFER[0] = "";		//[_UPDATE_FLASH_USER_PAGE_SIZE_7] = "";
uint8_t PAGE_8_BUFFER[0] = "";		//[_UPDATE_FLASH_USER_PAGE_SIZE_8] = "";
uint8_t PAGE_9_BUFFER[0] = "";		//[_UPDATE_FLASH_USER_PAGE_SIZE_9] = "";
uint8_t PAGE_10_BUFFER[0] = "";		//[_UPDATE_FLASH_USER_PAGE_SIZE_10] = "";
uint8_t PAGE_11_BUFFER[0] = "";		//[_UPDATE_FLASH_USER_PAGE_SIZE_11] = "";
uint8_t PAGE_12_BUFFER[0] = "";		//[_UPDATE_FLASH_USER_PAGE_SIZE_12] = "";
uint8_t PAGE_13_BUFFER[0] = "";		//[_UPDATE_FLASH_USER_PAGE_SIZE_13] = "";
uint8_t PAGE_14_BUFFER[0] = "";		//[_UPDATE_FLASH_USER_PAGE_SIZE_14] = "";
uint8_t PAGE_15_BUFFER[0] = "";		//[_UPDATE_FLASH_USER_PAGE_SIZE_15] = "";


// PAGE 0 - Variable //		//0x0800 byte
const uint8_t PAGE_0_VAR_MAX_COUNT = 15;
st_Flash_Var PAGE_0_STR_CREEK_FL = {0, 0, 0x100, 2};         // { UserPage, Variable_Address, Variable_Data_Size }
st_Flash_Var PAGE_0_STR_CREEK_FR = {0, 0, 0x108, 2};         // { UserPage, Variable_Address, Variable_Data_Size }
st_Flash_Var PAGE_0_STR_CREEK_RL = {0, 0, 0x110, 2};         // { UserPage, Variable_Address, Variable_Data_Size }
st_Flash_Var PAGE_0_STR_CREEK_RR = {0, 0, 0x118, 2};         // { UserPage, Variable_Address, Variable_Data_Size }

st_Flash_Var PAGE_0_IMU_CAL_ACC_X = {0, 0, 0x200, 2};         // { UserPage, Variable_Address, Variable_Data_Size }
st_Flash_Var PAGE_0_IMU_CAL_ACC_Y = {0, 0, 0x208, 2};         // { UserPage, Variable_Address, Variable_Data_Size }
st_Flash_Var PAGE_0_IMU_CAL_ACC_Z = {0, 0, 0x210, 2};         // { UserPage, Variable_Address, Variable_Data_Size }
st_Flash_Var PAGE_0_IMU_CAL_ANG_RATE_X = {0, 0, 0x218, 2};         // { UserPage, Variable_Address, Variable_Data_Size }
st_Flash_Var PAGE_0_IMU_CAL_ANG_RATE_Y = {0, 0, 0x220, 2};         // { UserPage, Variable_Address, Variable_Data_Size }
st_Flash_Var PAGE_0_IMU_CAL_ANG_RATE_Z = {0, 0, 0x228, 2};         // { UserPage, Variable_Address, Variable_Data_Size }
st_Flash_Var PAGE_0_IMU_CAL_ANGLE_X = {0, 0, 0x230, 2};         // { UserPage, Variable_Address, Variable_Data_Size }
st_Flash_Var PAGE_0_IMU_CAL_ANGLE_Y = {0, 0, 0x238, 2};         // { UserPage, Variable_Address, Variable_Data_Size }
st_Flash_Var PAGE_0_IMU_CAL_ANGLE_Z = {0, 0, 0x240, 2};         // { UserPage, Variable_Address, Variable_Data_Size }

st_Flash_Var PAGE_0_RMT_THR_MODE = {0, 0, 0x300, 2};         // { UserPage, Variable_Address, Variable_Data_Size }
st_Flash_Var PAGE_0_MAX_SPD_KpH = {0, 0, 0x308, 2};         // { UserPage, Variable_Address, Variable_Data_Size }

pst_Flash_Var PAGE_0_VAR[] =
{
	//0x100-STR_CREEK
	&PAGE_0_STR_CREEK_FL,
	&PAGE_0_STR_CREEK_FR,
	&PAGE_0_STR_CREEK_RL,
	&PAGE_0_STR_CREEK_RR,

	//0x200-IMU CALIBRATION
	&PAGE_0_IMU_CAL_ACC_X,
	&PAGE_0_IMU_CAL_ACC_Y,
	&PAGE_0_IMU_CAL_ACC_Z,
	&PAGE_0_IMU_CAL_ANG_RATE_X,
	&PAGE_0_IMU_CAL_ANG_RATE_Y,
	&PAGE_0_IMU_CAL_ANG_RATE_Z,
	&PAGE_0_IMU_CAL_ANGLE_X,
	&PAGE_0_IMU_CAL_ANGLE_Y,
	&PAGE_0_IMU_CAL_ANGLE_Z,

	//0x300-REMOT_THROTTLE
	&PAGE_0_RMT_THR_MODE,
	&PAGE_0_MAX_SPD_KpH
};

// PAGE 1 - Variable //
const uint8_t PAGE_1_VAR_MAX_COUNT = 0;
// st_Flash_Var PAGE_1_VAR0 = {1, 0, 0x000, 2};         // { UserPage, Variable_Address, Variable_Data_Size }
// st_Flash_Var PAGE_1_VAR1 = {1, 0, 0x008, 4};         // { UserPage, Variable_Address, Variable_Data_Size }
// st_Flash_Var PAGE_1_VAR2 = {1, 0, 0x010, 6};         // { UserPage, Variable_Address, Variable_Data_Size }
// st_Flash_Var PAGE_1_VAR3 = {1, 0, 0x018, 8};         // { UserPage, Variable_Address, Variable_Data_Size }
// st_Flash_Var PAGE_1_VAR4 = {1, 0, 0x020, 16};        // { UserPage, Variable_Address, Variable_Data_Size }
// st_Flash_Var PAGE_1_VAR5 = {1, 0, 0x030, 16};        // { UserPage, Variable_Address, Variable_Data_Size }
pst_Flash_Var PAGE_1_VAR[] =
{
		// PAGE_1_VAR0,
		// PAGE_1_VAR1,
		// PAGE_1_VAR2,
		// PAGE_1_VAR3,
		// PAGE_1_VAR4,
		// PAGE_1_VAR5,
};

// PAGE 2 - Variable //
const uint8_t PAGE_2_VAR_MAX_COUNT = 0;
// st_Flash_Var VAR_NAME = {2, 0, 0x000, 8};         // { Variable_Address, Variable_Data_Size }
pst_Flash_Var PAGE_2_VAR[] =
{
		//VAR_NAME
};

// PAGE 3 - Variable //
const uint8_t PAGE_3_VAR_MAX_COUNT = 0;
// st_Flash_Var VAR_NAME = {3, 0, 0x000, 8};         // { Variable_Address, Variable_Data_Size }
pst_Flash_Var PAGE_3_VAR[] =
{
		//VAR_NAME
};

// PAGE 4 - Variable //
const uint8_t PAGE_4_VAR_MAX_COUNT = 0;
// st_Flash_Var VAR_NAME = {4, 0, 0x000, 8};         // { Variable_Address, Variable_Data_Size }
pst_Flash_Var PAGE_4_VAR[] =
{
};

// PAGE 5 - Variable //
const uint8_t PAGE_5_VAR_MAX_COUNT = 0;
// st_Flash_Var VAR_NAME = {5, 0, 0x000, 8};         // { Variable_Address, Variable_Data_Size }
pst_Flash_Var PAGE_5_VAR[] =
{
		//VAR_NAME
};

// PAGE 6 - Variable //
const uint8_t PAGE_6_VAR_MAX_COUNT = 0;
// st_Flash_Var VAR_NAME = {6, 0, 0x000, 8};         // { Variable_Address, Variable_Data_Size }
pst_Flash_Var PAGE_6_VAR[] =
{
		//VAR_NAME
};

// PAGE 7 - Variable //
const uint8_t PAGE_7_VAR_MAX_COUNT = 0;
// st_Flash_Var VAR_NAME = {7, 0, 0x000, 8};         // { Variable_Address, Variable_Data_Size }
pst_Flash_Var PAGE_7_VAR[] =
{
		//VAR_NAME
};


//////// #### END - USER_CONE
////////////////////////////////////////////////////////////////////////////////






st_Flash_Section_Contents FLASH_PAGE[] =
{
		{(pst_flash_valid_section)(&g_flash_valid_info[0]),  PAGE_0_BUFFER,  (uint32_t)PAGE_0_VAR_MAX_COUNT,  &PAGE_0_VAR[0]},
		{(pst_flash_valid_section)(&g_flash_valid_info[1]),  PAGE_1_BUFFER,  (uint32_t)PAGE_1_VAR_MAX_COUNT,  &PAGE_1_VAR[0]},
		{(pst_flash_valid_section)(&g_flash_valid_info[2]),  PAGE_2_BUFFER,  (uint32_t)PAGE_2_VAR_MAX_COUNT,  &PAGE_2_VAR[0]},
		{(pst_flash_valid_section)(&g_flash_valid_info[3]),  PAGE_3_BUFFER,  (uint32_t)PAGE_3_VAR_MAX_COUNT,  &PAGE_3_VAR[0]},
		{(pst_flash_valid_section)(&g_flash_valid_info[4]),  PAGE_4_BUFFER,  (uint32_t)PAGE_4_VAR_MAX_COUNT,  &PAGE_4_VAR[0]},
		{(pst_flash_valid_section)(&g_flash_valid_info[5]),  PAGE_5_BUFFER,  (uint32_t)PAGE_5_VAR_MAX_COUNT,  &PAGE_5_VAR[0]},
		{(pst_flash_valid_section)(&g_flash_valid_info[6]),  PAGE_6_BUFFER,  (uint32_t)PAGE_6_VAR_MAX_COUNT,  &PAGE_6_VAR[0]},
		{(pst_flash_valid_section)(&g_flash_valid_info[7]),  PAGE_7_BUFFER,  (uint32_t)PAGE_7_VAR_MAX_COUNT,  &PAGE_7_VAR[0]}
};
