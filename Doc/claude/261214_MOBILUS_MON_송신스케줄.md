# 261214 MOBILUS_MON 송신 스케줄 분리

- 날짜 : 2026-12-14
- 관련 커밋 : 708b3d1 261214 [수정] MOBILUS_MON 송신 스케줄 20ms / 50·100ms 두 그룹으로 분리

## 1. 요청 내용

- `proc_notify_MOBILUS_MON.c` 송신 스텝 구조 문제
  - 한 스텝에 3개 등록 (송신 FIFO 한정), 다른 Notify 가 CAN1 을 쓰면 더 처리 안 됨
  - 주기를 맞추려고 같은 메시지를 여러 스텝에 넣어 둠
- 20ms 와 50/100ms 를 두 switch 로 나누고, 두 그룹이 동시에 송신하지 않게 시작에 1~5ms 차이
- STEP0 에서 먼저 지연, 다음 스텝부터 1주기 시간을 맞춤

## 2. 진행 내용

- STM32G474 FDCAN 송신 FIFO 는 3칸 (`HAL_FDCAN_AddMessageToTxFifoQ`). 기존 STEP0 는 SYS_ST · BULK_DRV_ST · BULK_STR_ST 3개를 한 번에 넣어 FIFO 를 다 씀
- 두 그룹, 스텝당 1개

| 그룹 | 스텝 | 송신 (그룹 시작 기준 ms) | 1주기 |
|---|---|---|---|
| `_STEP_NOTIFY_MOBILUS_MON_20` | STEP0 지연 0ms, STEP1~3 | 0 SYS_ST, 2 BULK_DRV_ST, 4 BULK_STR_ST, 16ms 대기 | 20ms |
| `_STEP_NOTIFY_MOBILUS_MON_50` | STEP0 지연 1ms, STEP1~12 | 0~8 DRV_MOT_ST · ST2 · ST3 · ST4 · STEER_MOT_ST, 10 COMMUNICATION_ST, 12 BAT_ST, 38ms 대기 / 50~58 DRV_MOT_ST ~ STEER_MOT_ST, 42ms 대기 | 100ms (50ms 메시지 2번) |

- 20ms 그룹은 짝수 ms, 50/100ms 그룹은 홀수 ms 에 송신 (시작 1ms 차이 + 대기 시간 모두 짝수)
- 시간 기준
  - `Notify_Data_MOBILUS_MON` 시작에 tick 을 한 번 읽어 (`_tick_now_MOBILUS_MON`) 두 그룹이 같은 tick 사용 → 두 STEP0 의 기준이 같음
  - 다음 대기는 이전 송신 예정 시각부터 셈 (`Next_Wait_Time_Notify_MOBILUS_MON`) → 루프 지연이 쌓이지 않아 1주기 20 / 100ms 유지, 짝수 / 홀수 엇갈림 유지
  - 예정 시각보다 `MOBILUS_MON_RESYNC_MS`(10ms) 넘게 늦으면 두 그룹을 STEP0 부터 다시 시작
- 설정 (`proc_notify_MOBILUS_MON.h`) : `MOBILUS_MON_20_START_MS` 0, `MOBILUS_MON_50_START_MS` 1, `MOBILUS_MON_RESYNC_MS` 10
- 확인 : `proc_notify_MOBILUS_MON.c` 문법 검사 (`-fsyntax-only -Wall`) 오류 · 경고 0

## 3. 정한 것

- 그룹 사이 시작 차이 1ms (요청 범위 1~5ms). 대기 시간을 짝수로만 두어 두 그룹이 같은 ms 에 송신하지 않음

## 4. 제한 · 주의

- 실기 미검증 (CAN 분석기로 메시지별 주기 · 간격 확인 필요)
- CAN1 의 다른 송신 (현재 MOBILUS_MON 만 CAN1 송신) 이 생기면 그 송신은 이 짝수 / 홀수 배치를 모름. 같은 방식으로 시작 시각을 나눠야 함
- 메시지별 송신 시각이 바뀜 (예 : BAT_ST 8ms → 13ms 위치). 주기는 DBC 와 같음

## 5. 남은 일

- 실기 확인 : MOBILUS_MON 10개 메시지 주기 (20 / 50 / 100ms) 와 송신 실패 (`_txcan1_err_count`) 없는지
