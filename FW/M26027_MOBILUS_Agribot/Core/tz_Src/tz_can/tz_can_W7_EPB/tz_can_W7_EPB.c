#include "tz_can_W7_EPB.h"


volatile st_W7_EPB_RCV W7_EPB_FRONT_RCV_DATA;
st_W7_EPB_RCV W7_EPB_FRONT_PARSING_DATA;
st_W7_EPB_SEND W7_EPB_FRONT_SEND;

void RXCAN_W7_EPB_FRONT(FDCAN_RxHeaderTypeDef *head, uint8_t *receive)
{
	/* Function Description : Rx CAN Data (CAN2) */
	switch (head->Identifier)
	{
		// FarDriver -> User(ECU#2 (=SUB#2))
		case 0x376:
			{
				fast_memory_copy(receive, W7_EPB_FRONT_RCV_DATA.EPB_STATUS_0x376.b8, sizeof(W7_EPB_FRONT_RCV_DATA.EPB_STATUS_0x376.CMD));
				W7_EPB_FRONT_RCV_DATA.IS_RD_EPB_STATUS_0x376 = true;
				W7_EPB_FRONT_RCV_DATA.ALIVE_EPB_STATUS_0x376++;

				W7_EPB_FRONT_RCV_DATA.IS_READY = true;
				W7_EPB_FRONT_RCV_DATA.SYS_ALIVE_CNT++;
			}
			break;
	}

}


volatile st_W7_EPB_RCV W7_EPB_REAR_RCV_DATA;
st_W7_EPB_RCV W7_EPB_REAR_PARSING_DATA;
st_W7_EPB_SEND W7_EPB_REAR_SEND;

void RXCAN_W7_EPB_REAR(FDCAN_RxHeaderTypeDef *head, uint8_t *receive)
{
	/* Function Description : Rx CAN Data (CAN2) */
	switch (head->Identifier)
	{
		// FarDriver -> User(ECU#2 (=SUB#2))
		case 0x376:
			{
				fast_memory_copy(receive, W7_EPB_REAR_RCV_DATA.EPB_STATUS_0x376.b8, sizeof(W7_EPB_REAR_RCV_DATA.EPB_STATUS_0x376.CMD));
				W7_EPB_REAR_RCV_DATA.IS_RD_EPB_STATUS_0x376 = true;
				W7_EPB_REAR_RCV_DATA.ALIVE_EPB_STATUS_0x376++;

				W7_EPB_REAR_RCV_DATA.IS_READY = true;
				W7_EPB_REAR_RCV_DATA.SYS_ALIVE_CNT++;
			}
			break;
	}

}



