#include "Flash_User_Func.h"

// ####    Add include    #### //
// #include "../tz_flash/Flash_User_Func.h"

// Example Code -> void Flash_Example_Function();

// Example Function
void Flash_Example_Function()
{
   uint8_t data[32] = {1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,
   	   	   	   	   	   17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32};
   uint8_t data_rcv[16][32] = {};

	// Flash Memory Data Load - (Initialize)
   Flash_Page_Load(0);	// Page_number_0 data load.   [FALSH_PAGE_0_DATA] -> [Internal Buffer](FLASH_PAGE[0].Sec_Data)
   //Flash_Page_Load(1);	// Page_number_1 data load.   [FALSH_PAGE_1_DATA] -> [Internal Buffer](FLASH_PAGE[1].Sec_Data)
   //

   // Init Value Setting
   // Set_data -> Buffer
   // Page_0
   Flash_Variable_Set(&PAGE_0_STR_CREEK_FL, &data[0]);
   Flash_Variable_Set(&PAGE_0_STR_CREEK_FR, &data[8]);
   Flash_Variable_Set(&PAGE_0_STR_CREEK_RL, &data[16]);
   Flash_Variable_Set(&PAGE_0_STR_CREEK_RR, &data[24]);

//    // Page_1
//    Flash_Variable_Set(PAGE_1_VAR0, &data[24]);
//    Flash_Variable_Set(PAGE_1_VAR1, &data[16]);
//    Flash_Variable_Set(PAGE_1_VAR2, &data[8]);
//    Flash_Variable_Set(PAGE_1_VAR3, &data[0]);
//    Flash_Variable_Set(PAGE_1_VAR4, &data[16]);
//    Flash_Variable_Set(PAGE_1_VAR5, &data[0]);


   // Write : Buffer -> Rcv_Data
   // Page_0
   Flash_Variable_read(&PAGE_0_STR_CREEK_FL, data_rcv[0]);
   Flash_Variable_read(&PAGE_0_STR_CREEK_FR, data_rcv[1]);
   Flash_Variable_read(&PAGE_0_STR_CREEK_RL, data_rcv[2]);
   Flash_Variable_read(&PAGE_0_STR_CREEK_RR, data_rcv[3]);

//    // Page_1
//    Flash_Variable_read(PAGE_1_VAR0, data_rcv[8]);
//    Flash_Variable_read(PAGE_1_VAR1, data_rcv[9]);
//    Flash_Variable_read(PAGE_1_VAR2, data_rcv[10]);
//    Flash_Variable_read(PAGE_1_VAR3, data_rcv[11]);
//    Flash_Variable_read(PAGE_1_VAR4, data_rcv[12]);
//    Flash_Variable_read(PAGE_1_VAR5, data_rcv[13]);


// Flash Memory Data Save.
   Flash_Page_Save(0);
   //Flash_Page_Save(1);


// Flash Memory Data Erase.
   //FLASH_Erase_UserPage(0);
   //FLASH_Erase_UserPage(1);

}












HAL_StatusTypeDef Flash_Variable_Set(pst_Flash_Var var, uint8_t *dt)
{
	uint8_t page_num = var->UserPage;
	uint32_t page_addr = var->Addr;
	uint32_t page_size = var->Size;
	uint32_t dt_cnt = 0;

	for(dt_cnt = 0; dt_cnt < page_size; dt_cnt++)
	{
		if(FLASH_PAGE[page_num].Sec_Data[page_addr + dt_cnt] != dt[dt_cnt])
		{
			var->Is_Insert_Data = 1;
			break;
		}
	}

	memcpy(&FLASH_PAGE[page_num].Sec_Data[page_addr], dt, page_size);

	return HAL_OK;
}

void Flash_Variable_read(pst_Flash_Var var, uint8_t *dt)
{
	uint8_t page_num = var->UserPage;
	uint32_t page_addr = var->Addr;
	uint32_t page_size = var->Size;

	memcpy(dt, &FLASH_PAGE[page_num].Sec_Data[page_addr], page_size);
}





HAL_StatusTypeDef Flash_Page_Load(uint8_t user_page)
{
	uint8_t *pdata ;
	uint32_t data_addr = 0;

	uint32_t var_num = 0;
	uint32_t size = 0;

	if(user_page >= _UPDATE_FLASH_USER_PAGE_MAX_NUM)
	{
		return HAL_ERROR;
	}

	while(var_num < FLASH_PAGE[user_page].Var_Max_Cnt)
	{
		data_addr = FLASH_PAGE[user_page].Variable[var_num]->Addr;
		size = FLASH_PAGE[user_page].Variable[var_num]->Size;

		pdata = POINTER_ADDRESS(FLASH_PAGE[user_page].Section->F_Address + data_addr);

		memcpy(&FLASH_PAGE[user_page].Sec_Data[data_addr], (uint8_t*)pdata, size);

		FLASH_PAGE[user_page].Variable[var_num]->Is_Insert_Data = 0;
		var_num++;
	}
	
	return HAL_OK;
}

HAL_StatusTypeDef Flash_Page_Save(uint8_t user_page)
{
//	uint8_t *pdata ;
//	uint32_t data_addr = 0;
	uint8_t is_inserted = 0;
	uint32_t var_num = 0;
//	uint32_t size = 0;

	uint8_t retry = 0;

	if(user_page >= _UPDATE_FLASH_USER_PAGE_MAX_NUM)
	{
		return HAL_ERROR;
	}

	while(var_num < FLASH_PAGE[user_page].Var_Max_Cnt)
	{
		if(FLASH_PAGE[user_page].Variable[var_num]->Is_Insert_Data == 1)
		{
			is_inserted = 1;
			break;
		}		
		var_num++;
	}
	if(is_inserted != 1)
	{
		return HAL_OK;
	}

	if(HAL_ERROR == FLASH_Erase_UserPage(user_page))
	{
		return HAL_ERROR;
	}
	HAL_Delay(100);

	var_num = 0;
	FLASH_If_Init();
	while(var_num < FLASH_PAGE[user_page].Var_Max_Cnt)
    {
        // [핵심 수정 사항] 
        // 기존의 if(FLASH_PAGE[user_page].Variable[var_num]->Is_Insert_Data == 1) 조건을 완전히 제거합니다.
        // 페이지가 통째로 지워졌으므로 변경 여부와 상관없이 RAM 버퍼(Sec_Data)의 모든 데이터를 플래시에 다시 써야 합니다.
        
        uint16_t data_addr = FLASH_PAGE[user_page].Variable[var_num]->Addr;
        uint8_t* pdata = &FLASH_PAGE[user_page].Sec_Data[data_addr];
        uint16_t size = FLASH_PAGE[user_page].Variable[var_num]->Size;
        
        if(FLASH_UserPage_Write(user_page, data_addr, pdata, size) != HAL_OK)
        {
            retry++;
            if(retry >= 10)
            {
                FLASH_If_DeInit(); // 오타(FLASH_If_DeInit 등)가 있다면 원래 코드에 맞게 수정
                return HAL_ERROR;
            }
            else
            {
                HAL_Delay(100);
                continue;
            }
        }
        
        // 저장이 정상적으로 완료되면 변경 플래그 초기화
        FLASH_PAGE[user_page].Variable[var_num]->Is_Insert_Data = 0;

        var_num++;
    }
	FLASH_If_DeInit();
	return HAL_OK;
}





