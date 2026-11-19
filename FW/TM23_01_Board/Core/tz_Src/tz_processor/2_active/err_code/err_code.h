#ifndef __PROC_ACTIVE_ERR_CODE_H_
#define __PROC_ACTIVE_ERR_CODE_H_

#include <stdint.h>


#pragma pack(1)


typedef struct tag_st_ERR_CODE
{
	//Warnings 1~3: maximum speed 1 m/s (3.6 km/h).
	//0:Notification, 1:Speed limit, 2:Front Only, 3:Rear Only, 4:Emergency
	uint8_t Err_Level : 3;          //0:알림, 1:경고1, 2:경고2, 3:경고3, 4:긴급
	uint16_t Err_Code : 13;         //Error code 0~8191
}st_ERR_CODE, *pst_ERR_CODE;

typedef union tag_un_ERR_CODE
{
	st_ERR_CODE CMD;
	uint16_t b16;
}un_ERR_CODE, *pun_ERR_CODE;

#pragma pack(0)

extern un_ERR_CODE g_ERR_CODE_Alarm[256];
extern un_ERR_CODE _err_code[8];
extern uint8_t _err_code_count;

void Cycle_ERR_CODE(void);
void Processor_ERR_CODE(void);
void Processor_ERR_FAIL_SAFE(void);

#endif // __PROC_ACTIVE_ERR_CODE_H_
