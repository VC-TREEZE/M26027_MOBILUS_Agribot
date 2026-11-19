//#if  defined(STM32G474xx)
#include "Flash_STM32G474VET.h"


/////////////////////////////////////////////////
// USER /////////////////////////////////////////
/////////////////////////////////////////////////
const st_flash_valid_section g_flash_valid_info[_UPDATE_FLASH_USER_PAGE_MAX_NUM] =
{
	{	_UPDATE_FLASH_USER_PAGE_NUM_0,		_UPDATE_FLASH_USER_PAGE_ADDR_0,		_UPDATE_FLASH_USER_PAGE_SIZE_0	},
	{	_UPDATE_FLASH_USER_PAGE_NUM_1,		_UPDATE_FLASH_USER_PAGE_ADDR_1,		_UPDATE_FLASH_USER_PAGE_SIZE_1	},
	{	_UPDATE_FLASH_USER_PAGE_NUM_2,		_UPDATE_FLASH_USER_PAGE_ADDR_2,		_UPDATE_FLASH_USER_PAGE_SIZE_2	},
	{	_UPDATE_FLASH_USER_PAGE_NUM_3,		_UPDATE_FLASH_USER_PAGE_ADDR_3,		_UPDATE_FLASH_USER_PAGE_SIZE_3	},
	{	_UPDATE_FLASH_USER_PAGE_NUM_4,		_UPDATE_FLASH_USER_PAGE_ADDR_4,		_UPDATE_FLASH_USER_PAGE_SIZE_4	},
	{	_UPDATE_FLASH_USER_PAGE_NUM_5,		_UPDATE_FLASH_USER_PAGE_ADDR_5,		_UPDATE_FLASH_USER_PAGE_SIZE_5	},
	{	_UPDATE_FLASH_USER_PAGE_NUM_6,		_UPDATE_FLASH_USER_PAGE_ADDR_6,		_UPDATE_FLASH_USER_PAGE_SIZE_6	},
	{	_UPDATE_FLASH_USER_PAGE_NUM_7,		_UPDATE_FLASH_USER_PAGE_ADDR_7,		_UPDATE_FLASH_USER_PAGE_SIZE_7	}
};
/////////////////////////////////////////////////

static uint32_t GetSector(uint32_t Address);




uint8_t _Is_Unlock = 0;
void FLASH_If_Init(void)
{ 
	if(_Is_Unlock == 0)
	{
		HAL_FLASH_Unlock();
		_Is_Unlock = 1;
	}

  /* Clear pending flags (if any) */
  __HAL_FLASH_CLEAR_FLAG(FLASH_FLAG_EOP | FLASH_FLAG_OPERR | FLASH_FLAG_WRPERR |
		  	  	  	  	 FLASH_FLAG_PGAERR | FLASH_FLAG_PGSERR);
}
void FLASH_If_DeInit(void)
{
	if(_Is_Unlock == 1)
	{
		HAL_FLASH_Lock();
		_Is_Unlock = 0;
	}
}


HAL_StatusTypeDef FLASH_Section_Erase(uint32_t StartSector, uint32_t EndSector)
{
	__IO uint32_t UserStartSector = 0;
	__IO uint32_t UserEndtSector = 0;
	__IO uint32_t NbOfSectors = 0;
	FLASH_EraseInitTypeDef pEraseInit;
	uint32_t SectorError = 0;
	HAL_StatusTypeDef status = 0;

/* Get the sector where start the user flash area */
	if(_Is_Unlock == 0)
	{
		HAL_FLASH_Unlock();
		_Is_Unlock = 1;
	}

	UserStartSector = StartSector;			                //APPLICATION_ADDRESS
	UserEndtSector = EndSector;			                //APPLICATION_ADDRESS
	if(UserStartSector == 0xFFFFFFFF || UserEndtSector == 0xFFFFFFFF)
	{
		return HAL_ERROR;
	}

	if(UserStartSector < 128)
	{
		if(UserEndtSector < 128)
		{
			NbOfSectors = UserEndtSector - UserStartSector + 1;			//USER_FLASH_END_ADDRESS

			pEraseInit.TypeErase = FLASH_TYPEERASE_PAGES;						//FLASH_TYPEERASE_SECTORS;
			pEraseInit.Banks = FLASH_BANK_1;
			pEraseInit.Page = UserStartSector;
			pEraseInit.NbPages = NbOfSectors;
			status = HAL_FLASHEx_Erase(&pEraseInit, &SectorError);
		}
		else
		{
			NbOfSectors = 127 - UserStartSector + 1;			//USER_FLASH_END_ADDRESS

			pEraseInit.TypeErase = FLASH_TYPEERASE_PAGES;						//FLASH_TYPEERASE_SECTORS;
			pEraseInit.Banks = FLASH_BANK_1;
			pEraseInit.Page = UserStartSector;
			pEraseInit.NbPages = NbOfSectors;
			status = HAL_FLASHEx_Erase(&pEraseInit, &SectorError);
			
			NbOfSectors = UserEndtSector - 128 + 1;			//USER_FLASH_END_ADDRESS

			pEraseInit.TypeErase = FLASH_TYPEERASE_PAGES;						//FLASH_TYPEERASE_SECTORS;
			pEraseInit.Banks = FLASH_BANK_2;
			pEraseInit.Page = 0;
			pEraseInit.NbPages = NbOfSectors;
			status = HAL_FLASHEx_Erase(&pEraseInit, &SectorError);
		}
	}
	else
	{
			NbOfSectors = UserEndtSector - UserStartSector + 1;			//USER_FLASH_END_ADDRESS

			pEraseInit.TypeErase = FLASH_TYPEERASE_PAGES;						//FLASH_TYPEERASE_SECTORS;
			pEraseInit.Banks = FLASH_BANK_2;
			pEraseInit.Page = UserStartSector - 128;
			pEraseInit.NbPages = NbOfSectors;
			status = HAL_FLASHEx_Erase(&pEraseInit, &SectorError);
	}

	if(_Is_Unlock == 1)
	{
		HAL_FLASH_Lock();
		_Is_Unlock = 0;
	}

	if (status != HAL_OK)
	{
		return HAL_ERROR;
	}

	return HAL_OK;
}

HAL_StatusTypeDef FLASH_Erase_Section(uint32_t StartSection, uint32_t SectionCount)
{
	__IO uint32_t UserStartSector = 0;
	__IO uint32_t UserEndtSector = 0;

	UserStartSector = StartSection;			                					//APPLICATION_ADDRESS
	UserEndtSector = StartSection + SectionCount -1;			                //APPLICATION_ADDRESS
	if(UserStartSector >= 256
	 || UserEndtSector > 256
	 || SectionCount == 0)
	{
		return HAL_ERROR;
	}

	return FLASH_Section_Erase(UserStartSector, UserEndtSector);
}

HAL_StatusTypeDef FLASH_Erase_Addr(uint32_t StartAddress, uint32_t EndAddress)
{
	__IO uint32_t UserStartSector = 0;
	__IO uint32_t UserEndtSector = 0;

	UserStartSector = GetSector(StartAddress);			                //APPLICATION_ADDRESS
	UserEndtSector = GetSector(EndAddress);			                //APPLICATION_ADDRESS
	if(UserStartSector == 0xFFFFFFFF || UserEndtSector == 0xFFFFFFFF)
	{
		return HAL_ERROR;
	}

	return FLASH_Section_Erase(UserStartSector, UserEndtSector);
}

HAL_StatusTypeDef FLASH_Erase_UserPage(uint8_t Start_UserPageNum)
{
	__IO uint32_t UserStartSector = 0;
	__IO uint32_t UserEndtSector = 0;
	
	if(Start_UserPageNum >= _UPDATE_FLASH_USER_PAGE_MAX_NUM)
	{
		return HAL_ERROR;
	}

	UserStartSector = g_flash_valid_info[Start_UserPageNum].F_Section;			                //APPLICATION_ADDRESS
	UserEndtSector = 1;       //APPLICATION_ADDRESS

	return FLASH_Erase_Section(UserStartSector, UserEndtSector);
}

HAL_StatusTypeDef FLASH_Addr_Write(uint32_t FlashAddress, uint8_t* _Data, uint32_t _DataLength)
{
  uint32_t i = 0;
  uint32_t byteLength = _DataLength;
  uint64_t data = 0;
  uint32_t write_count = 0;

	if(byteLength % 8 == 0)
	{
		write_count = byteLength / 8;
	}
	else
	{
		write_count = (byteLength / 8) + 1;
	}
	FLASH_If_Init();

  for(i=0; i<write_count; i++)
  {
	data = 0;
	if(byteLength >= 8)
	{
		data = *((uint64_t *)&_Data[i*8]);		//memcopy((uint8_t *)&data, _Data, 8);
		byteLength -= 8;
	}
	else
	{
		memcpy((uint8_t *)&data, _Data, byteLength);
	}

	if(HAL_FLASH_Program(FLASH_TYPEPROGRAM_DOUBLEWORD, (FlashAddress+(i*8)), data) != HAL_OK)
	{
		if(_Is_Unlock == 1)
		{
			HAL_FLASH_Lock();
			_Is_Unlock = 0;
		}
		return HAL_ERROR;
	}
  }
  if(_Is_Unlock == 1)
  {
	HAL_FLASH_Lock();
	_Is_Unlock = 0;
  }

  return HAL_OK;
}

HAL_StatusTypeDef FLASH_UserPage_Write(uint32_t UserPageNum, uint32_t PageAddress, uint8_t* _Data, uint32_t _DataLength)
{
  uint32_t i = 0;
  uint32_t byteLength = _DataLength;
  uint32_t Address = 0;
  uint64_t data = 0;
  uint32_t write_count = 0;

	if(byteLength % 8 == 0)
	{
		write_count = byteLength / 8;
	}
	else
	{
		write_count = (byteLength / 8) + 1;
	}
	FLASH_If_Init();

  for(i=0; i<write_count; i++)
  {
	data = 0;
	if(byteLength >= 8)
	{
		data = *((uint64_t *)(&_Data[i*8]));		//memcopy((uint8_t *)&data, _Data, 8);
		byteLength -= 8;
	}
	else
	{
		memcpy((uint8_t *)&data, _Data, byteLength);
	}

	Address = g_flash_valid_info[UserPageNum].F_Address + (PageAddress+(i*8));
	if(HAL_FLASH_Program(FLASH_TYPEPROGRAM_DOUBLEWORD, Address, data) != HAL_OK)
	{
		// if(_Is_Unlock == 1)
		// {
		// 	HAL_FLASH_Lock();
		// 	_Is_Unlock = 0;
		// }
		return HAL_ERROR;
	}
  }
//   if(_Is_Unlock == 1)
//   {
// 	HAL_FLASH_Lock();
// 	_Is_Unlock = 0;
//   }

  return HAL_OK;
}





static uint32_t GetSector(uint32_t Address)
{
	uint16_t index = 0;

	if(Address < g_flash_valid_info[0].F_Address)
	{
		return 0xFFFFFFFF;
	}

	for(index=0; index<_UPDATE_FLASH_USER_PAGE_MAX_NUM; index++)
	{
		if( g_flash_valid_info[index].F_Address <= Address
				&& Address < (g_flash_valid_info[index].F_Address + g_flash_valid_info[index].F_Size) )
		{
			return g_flash_valid_info[index].F_Section;
		}
	}
	return 0xFFFFFFFF;
}




//#endif
