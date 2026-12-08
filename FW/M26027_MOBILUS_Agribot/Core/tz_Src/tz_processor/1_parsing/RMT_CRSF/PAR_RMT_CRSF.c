#include "PAR_RMT_CRSF.h"

// RMT_CRSF : 리모컨 수신 파싱 (ER8GV, CRSF)


void Initialize_RMT_CRSF(void)
{
	uint32_t irq_state = __get_PRIMASK();
	__disable_irq();
	memset((void *)&CRSF_RCV_DATA, 0, sizeof(st_CRSF_RCV));
	__set_PRIMASK(irq_state);

	memset(&CRSF_PAR_DATA, 0, sizeof(st_CRSF_RCV));

	Proc_Parsing_Data_RMT_CRSF(false);		// proc_comm.rmt 무수신 값으로 시작
}


// 새 RC 프레임 복사 (ISR 과 동시 접근 방지), RMT_CRSF_PARSING_TIMEOUT_MS 미수신 시 수신 끊김 처리
//  무수신 시 채널 값은 0 으로 지우지 않는다 (원시값 0 = -100 %). 처리 단계에서 IS_READY 로 중립 값 사용
static uint8_t Receive_Data_Parsing_RMT_CRSF(void)
{
	if(CRSF_PAR_DATA.SYS_ALIVE_CNT != CRSF_RCV_DATA.SYS_ALIVE_CNT)
	{
		uint32_t irq_state = __get_PRIMASK();
		__disable_irq();
		memcpy(&CRSF_PAR_DATA, (const void *)&CRSF_RCV_DATA, sizeof(st_CRSF_RCV));
		__set_PRIMASK(irq_state);
	}

	if(CRSF_PAR_DATA.IS_READY == true)
	{
		// RC_LAST_TICK : 마지막 RC 프레임을 ISR 에서 받은 시각
		uint32_t diff_time = CAL_DIFF_TIMER_TICK(CRSF_PAR_DATA.RC_LAST_TICK, HAL_GetTick());
		if(diff_time > RMT_CRSF_PARSING_TIMEOUT_MS)
		{
			uint32_t irq_state = __get_PRIMASK();
			__disable_irq();
			CRSF_RCV_DATA.IS_READY = false;
			__set_PRIMASK(irq_state);

			CRSF_PAR_DATA.IS_READY = false;
		}
	}

	return CRSF_PAR_DATA.IS_READY;
}


uint8_t Data_Parsing_RMT_CRSF(void)
{
	uint8_t rcv_state = Receive_Data_Parsing_RMT_CRSF();

	Proc_Parsing_Data_RMT_CRSF(rcv_state);

	return rcv_state;
}
