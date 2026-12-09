# 261209 리모컨 키 매칭과 ctrl_mode 구조 분석

## 1. 요청 내용

- 기준 코드 M26016 `VCU` 의 2_active (err_code · ctrl_mode) 를 참고해 ctrl_mode 를 리모컨 제어 · 명령 제어(일괄) · 개별 명령 제어로 만들 예정 → **이번에는 분석만**
- 리모컨 키를 Parsing PROC 에서 매칭 (좌 스틱 가속/브레이크, 우 스틱 최대 속도 · 조향, SF · SE · SA · SB · SC · SD)
- SG · SH 기능 추천, 버튼 기능 중 고치면 좋을 점

## 2. 진행 내용

- `PAR_RMT_CRSF_PROC.c` : `Proc_Remote_Key_RMT_CRSF()` (키 → `proc_comm.rmt.*_cmd`), `Reset_Remote_Key_RMT_CRSF()` (무수신)
- `PAR_RMT_CRSF.h` : 스위치 위치 `RMT_CRSF_SW_POS1/2/3`, `RMT_CRSF_SW2_POS2`, 최대 속도 `RMT_CRSF_MAX_SPD_MIN_MPS` 1.0 · `_MAX_MPS` 10.0
- `proc_common.h` `st_proc_rmt` : `acc_pct_cmd`, `brk_pct_cmd`, `steer_pct_cmd`, `max_spd_pct_cmd`, `max_spd_mps_cmd`, `ems_cmd`, `ctrl_cmd`, `drv_md_cmd`, `gear_cmd`, `parking_cmd`, `self_parking_cmd`, `steer_md_cmd`
- `remote_key_ctrl_mode_cmd` 를 `rmt.ctrl_cmd` 로 채움 → `sys_control.c` 제어권(1 = 리모컨) 판단에 연결
- 시스템 문서 `261127_M26027_TotalSystem.md` 5.4 키 매칭 표
- 확인 : 전체 빌드 · 링크, 구동 모의 시험 PASS (실기 미검증)

## 3. 정한 것

- 키 결과는 `proc_comm.rmt` 안 `*_cmd` 로 둠 (`c562955` 에서 쓰지 않는 `remote_key_*` 를 지웠으므로 다시 만들지 않음, `remote_key_ctrl_mode_cmd` 만 유지)
- 조향 모드 번호는 `vcu_steer_mode` 와 같게 (0 Front, 1 Rear, 2 Crab, 3 Opposite, 4 ZeroTurn, 5 Parking(X))
- SB P 이면 기어 = P (SA 무시), 조향 모드 우선 : 셀프 파킹 > SC (1)/(2) > SD
- 무수신 : 제어권 OFF, 입력 0, P (VCU 리모컨 동기 끊김과 같음)

## 4. ctrl_mode 구조 분석 (기준 VCU)

### 4.1 2_active 순서

- `Processor_ERR_CODE` → `Processor_ERR_FAIL_SAFE` (파싱된 명령 값을 덮어써 제한) → `Processor_Ctrl_Mode` → `Processor_Sys_Control` (제어권 · EMS 판단)
- 제어권은 Ctrl_Mode 뒤에 계산되어 한 루프 늦게 반영됨 (현재 C 도 같은 순서)

### 4.2 `Processor_Ctrl_Mode`

1. 제로턴 주인 확인 : 주인이 바뀌거나 EMS · 정지면 `Reset_Command_Zero_Turn()`
2. EMS : 구동 중이면 제동 +4 %/20 ms, 기어 N → EPB 체결 대기 → 제동 0 (`return`)
3. `stop_cmd` : 같은 순서, 제동 +1 %/20 ms, 끝나면 `stop_cmd = 0` (`return`)
4. `switch(vcu_ctrl_priority)` : 1 → `Proc_Remote_Ctrl_Mode()`, 2 → `Control_Mode` 0 `Proc_Command_Ctrl_Mode_Bulk()` / 1 `Proc_Command_Ctrl_Mode_Single()`

### 4.3 주인별 함수 (`ctrl_mode/ctrl_remote`, `ctrl_cmd_ctrl_bulk`, `ctrl_cmd_ctrl_unit`)

- 리모컨 : (설정 모드 · 기능 주행 먼저) → 기어 (모든 구동 정지일 때만 변경, 주행 중 변경 요청은 `soft_stop_cmd`) → 차속 → 조향 최대각 차속 감응 (≤ 5 km/h 30°, ≥ 20 km/h 10°) → 조향 모드 변경은 정지 중(또는 모드 0~3 사이에서 ±10° 이내)만 → 모드별 바퀴 각 → 제로턴 → 주행 (소프트 정지 / 주차 / 제동 / 가속) → `Calc_Wheel_Speed_Limits` 바퀴별 속도 제한 → 모터 명령
- 일괄 명령 : 같은 순서를 CMD 0x100 값으로, 조향 속도 제한 `Proc_Command_Steer_Limits` · 제로턴 `Proc_Command_Zero_Turn` 를 리모컨과 함께 씀
- 개별 명령 : 바퀴별 명령 메시지(0x105 ~ 0x108)를 바퀴별로 그대로 적용

### 4.4 M26027 에 옮길 때

| VCU | M26027 |
| --- | --- |
| `Set_HL_MANDO_INVERTER_xx_CMD(gear, throttle, limit)` | `Ctrl_Drive_Speed_DRV_CH` / `Ctrl_Drive_Torque_DRV_CH` (SE 속도/토크), 300 ms 안에 다시 호출 |
| 유압 제동 `vcu_brake_press_target` | `Ctrl_Brake_DRV_CH` (역토크) |
| EPB · 기어 P | 위치 고정 (`Ctrl_Stop_DRV_CH` → 고정) |
| EMS 제동 램프 + EPB | `Ctrl_Emg_Stop_DRV_CH(DRV_CH_ALL)`, 해제 `Ctrl_Release_DRV_CH` |
| `stop_cmd` 램프 | `Ctrl_Stop_DRV_CH(DRV_CH_ALL)` |
| 구동 busy 판정 | `IS_Stopped_DRV_CH`, API 반환 `DRV_CMD_REJ_GEAR` |
| `steer_mt_xx_deg_cmd` | `Ctrl_Steer_STR_CH(ch, angle_deg, speed_dps)` (`IS_Homed_STR_CH` 확인) |
| CMD_CTRL 0x100 / 0x105 ~ 0x108 | MOBILUS_CMD `VCU_SYS_CMD` · `BULK_DRV/STR_CMD` (일괄), `DRV_MOT1/2_CMD` · `STEER_FL~RR_CMD` (개별) |
| 리모컨 설정 모드(LCD) · 기능 주행(H 패턴) · IMU 보정 | 사용 안함 (리모컨 구성이 다름) |

- 폴더 : `2_active/ctrl_mode/ctrl_remote/`, `ctrl_cmd_ctrl_bulk/`, `ctrl_cmd_ctrl_unit/` (VCU 와 같은 이름), 공통(조향 모드 → 바퀴 각, 기어 연동, 제로턴)은 `ctrl_mode.c`
- 주기 처리는 타이머 + STEP 틀 (VCU 의 함수 안 `static tick` 은 옮기지 않음)
- `ctrl_mode.h` 차량 치수(`Vehicle_WheelBase_L_mm 2064`, `TrackWidth 957.3`, 제로턴 각 65.12°)는 HL 차량 값 → Agribot 치수로 바꿔야 함
- `sys_control.c` 명령 제어(2) 분기 · EMS 비트(bit0 차량, bit1 리모컨, bit2 명령) 복원 필요
- FailSafe 는 VCU 처럼 입력 값(`rmt.*_cmd`, MOBILUS_CMD 파싱 값)을 덮어쓰는 방식

## 5. 키 기능 검토 (사용자 검토용)

- 좌 스틱 종(Throttle)은 TX16S 기본이 중립 복귀 없음 → 손을 떼도 가속이 남음. 스프링 복귀형으로 바꾸거나(짐벌 설정), 제어권 획득 · 링크 복구 때 가속 0 확인 필요
- 우 스틱 종은 중립 복귀 → 손을 떼면 50 % = 5.5 m/s, 조향하며 위아래로 흔들리면 최대 속도도 바뀜 → 최대 속도는 S1 다이얼 · LS/RS 슬라이더(값 유지)가 알맞음
- SE 가 이미 (2)/(3) 인 상태로 링크가 연결되면 바로 제어권 ON → (1) 을 한 번 거친 뒤에만 받도록(엣지 조건) 권장
- SE (2)↔(3) 속도/토크 전환은 정지 또는 가속 0 에서만 받도록
- SB 기본 위치 (1) = 셀프 파킹 → 제어권을 잡자마자 바퀴가 X 자로 움직임 → (1) P, (2) P + 셀프 파킹 으로 바꾸는 것 검토
- SA 기본 위치 (1) = D → P 해제(SB (3)) 순간 바로 D. 기본을 N 으로 두는 배치 검토
- SC (3) 로 넘기는 순간 SD 위치로 모드가 바뀜 (예 : SD (3) 이면 바로 제로턴) → Active 에서 정지 중에만 모드 변경 (VCU 와 같음)
- 추천 SH (2단 복귀형) : 확인 · 리셋 버튼 — EMS 해제 확인(SF OFF + SH 누름 → `Ctrl_Release_DRV_CH`), 고장 리셋, P 에서 길게 눌러 조향 원점 재실행
- 추천 SG (3단) : 가감속 단계 (1) 부드럽게 (2) 보통 (3) 빠르게 → `Ctrl_Set_Limit_DRV_CH` 가속 · 감속. (최대 속도를 다이얼로 옮기지 않으면) 속도 단 (저 · 중 · 고) 도 가능

## 6. 제한 · 주의

- 실기 미검증 : 스위치 방향((1) = 채널 −100 %), 스틱 방향, 2단 SF 위치
- 키 값은 아직 차량을 움직이지 않음 (ctrl_mode 리모컨 case 비어 있음). 제어권 우선순위(`vcu_ctrl_priority`)만 SE 로 바뀜

## 7. 남은 일

- 키 기능 사용자 결정 (5절) 반영
- ctrl_mode 작성 : 리모컨 → 명령 일괄 → 명령 개별 (4절 구조)
- 차량 치수 · 제로턴 각 Agribot 값
