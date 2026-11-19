#ifndef ___FLASH_USER_FUNC_H_
#define ___FLASH_USER_FUNC_H_

#include "Flash_User_Set.h"


HAL_StatusTypeDef Flash_Variable_Set(pst_Flash_Var var, uint8_t *dt);
void Flash_Variable_read(pst_Flash_Var var, uint8_t *dt);

HAL_StatusTypeDef Flash_Page_Load(uint8_t user_page);
HAL_StatusTypeDef Flash_Page_Save(uint8_t user_page);



#endif // ___FLASH_USER_FUNC_H_
