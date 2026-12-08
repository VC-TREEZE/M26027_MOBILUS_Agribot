#ifndef __PROC_NOTIFY_RMT_CRSF_H_
#define __PROC_NOTIFY_RMT_CRSF_H_

#include "common_ot_util.h"

/*
 * ============================================================================================
 *  RMT_CRSF : VCU -> ER8GV 수신기 -> TX16S MK3 텔레메트리 송신 (LPUART1 TX DMA, CRSF 420000bps)
 * ============================================================================================
 *  - 사용자 타입 0x7F (AGRIBOT) 1 프레임 = 64 byte, RMT_CRSF_TX_INTERVAL_MS 마다 송신
 *    페이로드 = J1939 모니터링 7개 메시지(MOBILUS_MON_SEND) 바이트 그대로 + 형식 번호 + 순번 + 예약 2
 *    문서 : Doc/CAN DBC/리모컨 텔레메트리/M26027_CRSF_텔레메트리_프레임.md
 *  - 송신기 화면 = 리모컨 Lua 위젯 (crossfireTelemetryPop 으로 수신, 표준 센서 아님)
 *  - 패킷을 switch 단계로 하나씩 순환 송신 (현재 1단계, 프레임을 늘릴 때 단계 추가)
 *  - DMA 시작 실패 / 송신 완료 안 됨 : 같은 단계 다시 송신, 송신 완료 : 순번 +1, 다음 단계
 *  - 송신기에서 보려면 ELRS Telem Ratio 를 Off 가 아닌 값으로 설정 (64 byte 프레임 : 1:2 ~ 1:4 권장)
 * ============================================================================================
 */

#define RMT_CRSF_TX_INTERVAL_MS			(200U)		// 패킷 송신 간격 (5 Hz)
#define RMT_CRSF_TX_DONE_TIMEOUT_MS		(20U)		// DMA 시작 후 이 시간 안에 완료 안 되면 실패 (64byte @420000bps = 약 1.5ms)

// 송신 단계 (순환 순서)
#define RMT_CRSF_TX_STEP_AGRIBOT		0			// 0x7F AGRIBOT (사용자 타입)
#define RMT_CRSF_TX_STEP_CNT			1			// 전체 주기 = 200ms x 1 = 200ms


void Initialize_Notify_RMT_CRSF(void);
uint8_t Notify_Data_RMT_CRSF(void);


#endif // __PROC_NOTIFY_RMT_CRSF_H_
