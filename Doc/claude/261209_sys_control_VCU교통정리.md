# 261209 sys_control VCU 교통정리 (EMS · 제어 권한 요청)

- 날짜 : 2026-12-09
- 관련 커밋 : (펌웨어 커밋) sys_control, (이 문서와 같은 커밋) 문서

## 1. 요청 내용

- 참고 코드 M26016 VCU `2_active/sys_control/sys_control.c` : EMS 눌린 곳, 권한 요청 상태 등 VCU가 메인으로 교통정리 하는 곳 → 같게 처리

## 2. 진행 내용

### 2.1 VCU 처리 (`Processor_Sys_Control`)

| 순서 | VCU 함수 | 하는 일 |
| --- | --- | --- |
| 1 | `Check_Ignition` | `ignition_cmd = 1`, `bat_ign_cmd = 1` (점화 스위치 · 절전은 주석) |
| 2 | `Check_Emergency_Stop` | `emergency_stop_cmd` = 명령 제어 EMS `<< 2` \| 리모컨 EMS `<< 1` (\| 차량 스위치 bit0 주석) |
| 3 | `Check_Prioritize_Control_Mode` | 리모컨 요청 → 1, 아니면 명령 제어 `Request_Cmd_Ctrl_Md == 1` → 2, 아니면 0. 권한 얻으면 `stop_cmd = 0`, None 이 되면 `stop_cmd = 1`. 권한별 `vcu_ctrl_mode` (명령 제어는 `Control_Mode`) |
| 4 | `Ctrl_Steer_Locking_xx` | 조향 잠금 GPIO (DO00~03) |

### 2.2 M26027 적용 (`sys_control.c`)

- `Check_Ignition` : 주석 해제 (VCU 와 같이 1 · 1, 점화 스위치 · 절전 부분은 주석 유지, `Enter_StopMode` 주석 유지)
- `Check_Emergency_Stop` : 리모컨 EMS = `proc_comm.rmt.ems_cmd` (SF), 명령 제어 EMS = `MOBILUS_CMD_PARSING_DATA.VCU_SYS_CMD_0x0CFF0081.CMD.Emergency` (J1939). 비트 배치 VCU 와 같음
- `Check_Prioritize_Control_Mode` : 명령 제어 요청 (J1939 `Request_Cmd_Ctrl_Md == 1` → 권한 2) 추가, 권한 2 의 `vcu_ctrl_mode` = `Control_Mode`
- `Processor_Sys_Control` : Ignition → Emergency → Priority 순서 호출
- `proc_common.h` : `emergency_stop_cmd` 주석을 비트 설명으로

### 2.3 VCU 와 다르게 한 것

- 조향 잠금 (`steer_locking_*_cmd`, `Ctrl_Steer_Locking_xx`) 제외 : M26027 에 조향 잠금 없음 (`Doc/261201_M26027_J1939_통신설계.md` : Locking 삭제), 보드에 DO00 정의도 없음
- EMS 2bit 값 : VCU 는 원시 값을 그대로 shift (2 Error / 3 N/A 이면 다른 비트까지 침범). M26027 은 0 외 값이면 1 로 바꿔 shift → EMS 판단(0 이 아니면 EMS)은 같음
- `Control_Mode` : VCU 는 원시 값 대입. M26027 은 1 이면 Individual, 그 외(0 · 2 Error · 3 N/A) Bulk

### 2.4 확인

- 전체 빌드 경고 없음 (text 98492 byte)
- 실기 · 에뮬레이터 시험은 하지 않음

## 3. 정한 것

- 교통정리 순서 · 비트 배치 · 권한 우선순위는 VCU 와 같게 (리모컨 > 명령 제어 > 없음)
- J1939 무수신(`MOBILUS_CMD_PARSING_TIMEOUT_MS`) 시 수신 값 0 → 요청 Release · EMS Normal 로 처리됨 (파싱 기존 동작)

## 4. 제한 · 주의

- `emergency_stop_cmd` · `stop_cmd` 를 받아 모터에 적용하는 곳(`Processor_Ctrl_Mode` EMS · 정지 시퀀스)은 아직 주석. 지금은 값만 정해짐
- 명령 제어 권한(2)이 생기면 USER_CMD 데모는 처리하지 않음 (권한 None 일 때만)

## 5. 남은 일

- ctrl_mode 에서 `emergency_stop_cmd` · `stop_cmd` 처리 (VCU 와 같이 EMS · 정지 시퀀스 → 명령 API `Ctrl_Emg_Stop_DRV_CH` / 브레이크)
- 실기 확인 : 리모컨 SE · J1939 요청에 따른 권한 전환, EMS 비트
