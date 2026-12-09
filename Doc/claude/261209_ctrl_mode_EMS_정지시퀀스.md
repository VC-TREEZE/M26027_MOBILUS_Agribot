# 261209 ctrl_mode EMS · 정지 시퀀스

- 날짜 : 2026-12-09
- 관련 커밋 : (펌웨어 커밋) ctrl_mode EMS · 정지 시퀀스, (이 문서와 같은 커밋) 문서

## 1. 요청 내용

- ctrl_mode 에서 `emergency_stop_cmd` 와 `stop_cmd` 처리
  - EMS : 구동 모터 긴급정지 명령으로 정지 → 셀프 파킹. 리모컨 EMS 도 같은 과정. EMS 해제하면 기존 상태로 복귀
  - stop_cmd : 브레이크 값을 올려 순차 정지 → 위치 제어로 현 위치 고정
- 확인할 것은 먼저 묻고 진행

## 2. 진행 내용

### 2.1 사용자 확인 (모두 권장안)

| 질문 | 결정 |
| --- | --- |
| EMS 셀프 파킹 시작 시점 | 4륜 정지 확인 후 (굴러가는 중 조향 안 함) |
| EMS 해제 시 조향 | EMS 직전 STR_SYNC 명령으로 복귀, 직전 명령 없으면 전륜 직진 0 |
| stop_cmd 끝 | 4륜 위치 고정되면 `stop_cmd = 0` (VCU 와 같이) |
| EMS · 정지 중 USER_CMD | 막음 (파싱에서 읽기만) |

### 2.2 ctrl_mode (`ctrl_mode.c/.h`)

- `Processor_Ctrl_Mode` : 타이머 + STEP 틀, `CTRL_MODE_PERIOD_MS` 10 ms 마다 `Proc_Ctrl_Mode`
- `Proc_Ctrl_Mode` : EMS → 정지 → 제어 권한별 처리 순서 (EMS · 정지 중에는 권한별 처리 안 함, VCU 와 같은 구조)
- EMS `Proc_Emergency_Ctrl_Mode` (STEP `CTRL_EMS_STEP_*`)
  - IDLE : EMS 들어오면 직전 조향 명령 저장 (`Get_Cmd_STR_SYNC`), 진행 중 정지 시퀀스 중단, `Ctrl_Emg_Stop_DRV_CH(ALL)`
  - STOP_WAIT : 긴급정지 매 주기 유지, 준비된 채널 모두 `IS_Stopped_DRV_CH` → `Ctrl_Steer_STR_SYNC(STEER_MD_SELF_PARKING, 0)`
  - PARKING : 긴급정지 유지
  - 해제 (`emergency_stop_cmd == 0`) : `Ctrl_Release_DRV_CH(ALL)` (명령 API 가 가속 0 을 한 번 받아야 출발), 조향 직전 명령 복귀
- 정지 `Proc_Stop_Ctrl_Mode`
  - `CTRL_STOP_BRK_PERIOD_MS` 20 ms 마다 `CTRL_STOP_BRK_STEP_PCT` 1 % 증가 (최대 100 %) → `Ctrl_Brake_DRV_CH(ALL, %)` → 명령 API 역토크 제동 → 정지 근사 1 초 → 위치 고정
  - 준비된 채널 모두 `IS_Lock_DRV_CH` → `stop_cmd = 0`, 브레이크 명령 멈춤 (이후 명령 끊김 처리로 위치 고정 유지)
- 기존 VCU EMS · 정지 주석 코드 (`stop_cmd_proc_time_tick`, EPB 분기) 삭제. 제로턴 인터록 · EPB 상태 주석은 유지

### 2.3 STR_SYNC

- `Get_Cmd_STR_SYNC(&mode, &deg)` 추가 : 마지막 `Ctrl_Steer_STR_SYNC` 입력 (반환 true = 입력 있음)

### 2.4 USER_CMD (데모)

- `PAR_USER_CMD.c` : 권한 None 이면서 `emergency_stop_cmd == 0`, `stop_cmd == 0` 일 때만 처리

### 2.5 확인

- 전체 빌드 경고 없음 (text 99176 byte)
- 에뮬레이터 시험 (리포 밖 `test_ctrl_ems.py`, fw.elf `Processor_Ctrl_Mode` 1 ms 단위 실행, 구동 상태 함수 모의) PASS 15 항목
  - EMS : 긴급정지 ALL 매 주기, 굴러가는 중 셀프 파킹 안 함, 준비 채널 정지 후 셀프 파킹 1 회 (준비 안 된 RL 제외), 브레이크 명령 없음, EMS 중 stop_cmd 무시
  - 해제 : 구동 해제 1 회, 직전 조향 (크랩 10°) 복귀, 해제 후 긴급정지 없음, 직전 명령 없으면 전륜 0
  - 정지 : 1 % 부터 20 ms 마다 1 % (1 초 뒤 50 %), 최대 100 %, 1 륜이라도 고정 전이면 계속, 4 륜 고정 → stop_cmd 0, 이후 브레이크 명령 없음
- 실기 시험은 하지 않음

## 3. 정한 것

- 2.1 표의 4 가지
- EMS 는 정지 시퀀스보다 우선. EMS 해제 뒤 stop_cmd 가 남아 있으면 정지 시퀀스를 처음(브레이크 0 %)부터

## 4. 제한 · 주의

- 정지 · 고정 판단은 준비된(`IS_Ready_DRV_CH`) 채널만. 준비된 채널이 없으면 바로 끝
- 위치 고정이 안 되면(고장 등) stop_cmd 가 1 로 남아 브레이크 100 % 를 계속 줌
- ctrl_mode 가 sys_control 보다 먼저 돌아 EMS · 권한 값은 한 루프 늦게 반영됨 (Active 순서 기존과 같음)
- 셀프 파킹 · 복귀 조향은 STR_SYNC 가 조향 준비된 바퀴에만 보냄

## 5. 남은 일

- 실기 확인 : 리모컨 SF · J1939 EMS → 긴급정지 · 셀프 파킹 · 해제 복귀, 권한 해제 → 브레이크 순차 정지 · 위치 고정
- ctrl_mode 리모컨 · 명령 제어 처리 (기존 남은 일)
