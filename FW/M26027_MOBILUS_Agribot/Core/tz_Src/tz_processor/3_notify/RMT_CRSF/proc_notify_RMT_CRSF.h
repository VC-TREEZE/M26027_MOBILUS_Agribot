#ifndef __PROC_NOTIFY_RMT_CRSF_H_
#define __PROC_NOTIFY_RMT_CRSF_H_

#include "common_ot_util.h"

/*
 * ============================================================================================
 *  RMT_CRSF : VCU -> ER8GV 수신기 -> TX16S MK3 텔레메트리 송신 (LPUART1 TX DMA, CRSF 420000bps)
 * ============================================================================================
 *  - 패킷을 switch 단계로 하나씩 순환 송신 (멈춤 없음)
 *  - 송신 간격 RMT_CRSF_TX_INTERVAL_MS, 전체 주기 = RMT_CRSF_TX_INTERVAL_MS x RMT_CRSF_TX_STEP_CNT
 *  - DMA 시작 실패 / 송신 완료 안 됨 : 같은 단계 다시 송신, 송신 완료 : 다음 단계
 *  - 송신 값(CRSF_SND_DATA) 입력은 추후 Update_Data_RMT_CRSF() 에 작성
 *  - 송신기에서 보려면 ELRS Telem Ratio 를 Off 가 아닌 값으로 설정
 * ============================================================================================
 */

#define RMT_CRSF_TX_INTERVAL_MS			(50U)		// 패킷 송신 간격
#define RMT_CRSF_TX_DONE_TIMEOUT_MS		(20U)		// DMA 시작 후 이 시간 안에 완료 안 되면 실패 (64byte @420000bps = 약 1.5ms)

// 송신 단계 (순환 순서)
#define RMT_CRSF_TX_STEP_BATTERY		0			// 0x08 BATTERY_SENSOR
#define RMT_CRSF_TX_STEP_GPS			1			// 0x02 GPS
#define RMT_CRSF_TX_STEP_ATTITUDE		2			// 0x1E ATTITUDE
#define RMT_CRSF_TX_STEP_FLIGHT_MODE	3			// 0x21 FLIGHT_MODE
#define RMT_CRSF_TX_STEP_CNT			4			// 전체 주기 = 50ms x 4 = 200ms


void Initialize_Notify_RMT_CRSF(void);
uint8_t Notify_Data_RMT_CRSF(void);


#endif // __PROC_NOTIFY_RMT_CRSF_H_
