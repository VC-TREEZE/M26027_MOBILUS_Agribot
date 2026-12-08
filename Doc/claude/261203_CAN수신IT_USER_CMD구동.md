# 261203 CAN 수신 인터럽트 · USER_CMD 구동 명령

- 날짜 : 2026-12-03
- 작업 도구 : Claude Code (커밋 Co-Authored-By 기준)
- 관련 커밋
  - `33f395f` 입출력 헤더 pragma pack 범위 수정
  - `1f60b36` 빌드 오류 확인 중 주석 처리한 CRSF 수신 복구 / `c9f7ec8` 클린 로그 삭제 · 설명 정정
  - `fbf8c5d` CAN2 · CAN3 수신 인터럽트 라인 설정
  - `75ae717` CANOPEN_STR 헤더 빈 줄 (동작 변경 없음)
  - `61b97e4` USER_CMD 0x011 구동모터 명령 / `570764d` DBC · 사용법 문서
- 정리 근거 : Git 커밋 기록, `Doc/revisions/구동모터_개발현황_및_주간이력_2026-11-30_2026-12-04.md` (요청 원문은 남아 있지 않음, 2026-12-08 정리)

---

## 1. 요청 내용

커밋 기록으로 본 작업 목적.

1. 빌드 오류 확인과 헤더 정렬(pragma pack) 문제 수정.
2. CAN2 · CAN3 수신이 안 되는 문제 수정.
3. CAN1 시험 명령으로 구동모터(최대속도 · 속도 · 토크)를 움직일 수 있게 하기, DBC · 사용법 작성.

## 2. 진행 내용

- pragma pack (`33f395f`) : `tz_io_input.h` pack(1) 뒤 닫는 pack(0) 추가, `tz_io_output.h` 끝 pack(8) → pack(0).
- 빌드 오류 e=87 (`1f60b36`, `c9f7ec8`) : 코드 문제가 아니었고 PC 재시작으로 해결. 확인 중 주석 처리했던 CRSF 수신 복구. `.cproject`는 병렬 빌드 켜진 상태로 커밋됨.
- CAN 수신 인터럽트 (`fbf8c5d`)
  - 원인 : HAL 기본은 RX FIFO 인터럽트를 IT0 라인으로 보내는데, CAN2 · CAN3은 NVIC에 IT1만 켜져 있음.
  - `tz_can.c`에 `FDCAN_RxIT_Line_Config()` 추가, 필터 초기화에서 ActivateNotification 전에 호출. ioc · CubeMX 생성 코드는 그대로.
- USER_CMD 0x011 (`61b97e4`)

  | 바이트 | 내용 |
  | --- | --- |
  | B0 | 0x01 최대속도 / 0x02 속도 / 0x03 토크 |
  | B1 | bit0 FL, bit1 FR, bit2 RL, bit3 RR |
  | B2 | 기어 0 P / 1 R / 2 N / 3 D |
  | B4~B5 | 0.01 m/s 또는 0.1 % (LE) |
  | B6 / B7 | 가속 / 감속 0.1 m/s² (0 = 기본값) |

  - 파싱부는 `proc_comm.drv_motor[ch]` 입력만 채움 (모터 송신은 `drv_ch_cmd`).
  - 토크 스로틀 100 % = `CANOPEN_DRV_TORQUE_CMD_MAX` (24.50 A).
  - 1000ms 미수신 시 끊긴 순간 1회 모든 채널 속도 · 토크 0 (기어 유지).
- 문서 (`570764d`) : `M26027_USER_CMD_CTRL.dbc` 0x011 추가, `M26027_USER_CMD_사용법.md` (패킷 표 · 예시 · Python 송신 예제).

## 3. 정한 것

- 속도값은 크기만, 방향은 기어(R/D)로 결정.
- 0x011 송신 주기 100ms.

## 4. 제한 · 주의

- USER_CMD는 시험용 (검증 후 삭제 예정, `proc_parsing.c` 주석).
- 실차 방향 · 응답 미검증.

## 5. 남은 일

- USER_CMD 시험 후 정식 명령(J1939 / 리모컨)으로 대체.
