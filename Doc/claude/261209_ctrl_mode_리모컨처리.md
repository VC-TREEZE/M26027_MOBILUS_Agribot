# 261209 ctrl_mode 리모컨 처리

- 날짜 : 2026-12-09
- 관련 커밋 : 0a194e4 ctrl_mode 리모컨 제어 처리, (이 문서와 같은 커밋) 문서

## 1. 요청 내용

- ctrl_mode 리모컨 처리 작성 (`vcu_ctrl_priority = 1`)
- 확인할 것은 먼저 묻고 진행

## 2. 진행 내용

### 2.1 사용자 확인

| 질문 | 결정 |
| --- | --- |
| SE 속도 ↔ 토크 전환 | 가속 0 후 적용 (가속 스틱 0 을 받을 때까지 가속 0) |
| 주행 중 조향 모드 바꿈 | VCU 와 같게 (정지 = 모든 모드, 주행 중 대표각 \|deg\| ≤ 10 일 때 전륜 · 후륜 · 크랩 · 역위상끼리) |
| 조향 정렬 전 | 가속 0 (관성) |
| 바퀴 속도 비율 `whl_spd_ratio` | 속도 · 토크 모두 적용 |

### 2.2 파일

- `2_active/ctrl_mode/ctrl_remote/ctrl_remote.c/.h` 추가 (VCU `ctrl_remote.c` `Proc_Remote_Ctrl_Mode` 구조)
- `ctrl_mode.h` 끝에서 `ctrl_remote/ctrl_remote.h` include, `IS_Drv_All_Stopped_Ctrl_Mode` · `IS_Drv_All_Lock_Ctrl_Mode` 공개
- `Proc_Ctrl_Mode` : case 1 → `Proc_Remote_Ctrl_Mode()`, EMS · 정지 시퀀스 중이거나 권한이 리모컨이 아니면 `Reset_Remote_Ctrl_Mode()`

### 2.3 처리 순서 (`CTRL_MODE_PERIOD_MS` 10 ms 마다)

1. 조향 모드 : `Steer_Mode_Remote_Ctrl` (2.1 VCU 규칙) → `proc_comm.vcu_steer_mode`. 바뀌면 정렬 대기, 제로턴이 아니면 제로턴 방향 지움
2. 차량 기어 : 4륜 정지 중에만 `vcu_gear_mode = rmt.gear_cmd` (크랩 R 반전 기준)
3. 조향 : `Calc_Steer_Target_Deg` → `Ctrl_Steer_STR_SYNC(mode, deg_target)`
4. SB P · 정지 (`parking_cmd` · `stop_cmd`) : 가속 0, 주행 중 브레이크 `CTRL_STOP_BRK_STEP_PCT` 1 % / `CTRL_STOP_BRK_PERIOD_MS` 20 ms 증가 (리모컨 브레이크와 큰 값), 4륜 정지 후 0 (기어 P 위치 고정)
5. SE 속도 ↔ 토크 바뀜 : 가속 스틱 0 받을 때까지 가속 0
6. 정렬 대기 : `IS_Steer_Aligned` 전까지 가속 0
7. 바퀴별 기어 · 최대 속도
   - 제로턴 : `Zero_Turn_Gear_Remote_Ctrl` (D 만 회전, 방향 바꿈은 4륜 정지 후 · 그 전 가속 0, 스틱 중앙 N, D 외 N, P 는 P), 최대 `ZERO_TURN_MAX_SPD_MPS` 4 m/s
   - 그 외 : 4륜 `rmt.gear_cmd`, 최대 `rmt.max_spd_mps_cmd`
8. 구동 (바퀴별, 비율 = `whl_spd_ratio[ch]`)
   - `Ctrl_Set_Limit_DRV_CH(ch, 최대 속도 x 비율)` : `RMT_CTRL_LIMIT_STEP_MPS` 0.05 단위, 최소 `RMT_CTRL_LIMIT_MIN_MPS` 0.1 (0 = 드라이버 기본값)
   - 속도 모드 `Ctrl_Drive_Speed_DRV_CH(가속 % x 최대 속도 x 비율)`, 토크 모드 `Ctrl_Drive_Torque_DRV_CH(가속 % x 비율)`
   - `Ctrl_Brake_DRV_CH(브레이크 %)`

### 2.4 확인

- 전체 빌드 경고 없음 (text 100536 byte)
- 에뮬레이터 시험 (리포 밖 `test_ctrl_rmt.py`, fw.elf `Processor_Ctrl_Mode` 1 ms 단위, 구동 상태 · 정렬 함수 모의) PASS 23 항목
  - 권한 None 구동 명령 없음, 진입 시 스틱 0 전 가속 0, D 50 % x 4 m/s = 2.0, 비율 0.8 → 1.6 · 제한 3.2
  - 토크 전환 대기 · 50 % x 비율 (40 %), 크랩 전환 시 정렬 전 가속 0 · 정렬 후 복귀 · 모드 그대로면 조향 지연에도 가속 유지
  - 주행 중 제로턴 요청 무시 · 차량 기어 유지, P : 가속 0 · 브레이크 20 ms 1 % · 정지 후 0 · 바퀴 기어 P
  - 제로턴 바퀴별 D/R · 4 m/s 제한, 주행 중 방향 반대 → 기어 유지 가속 0, 정지 후 반대 방향, 중앙 N
  - EMS 중 리모컨 구동 명령 없음, 해제 후 스틱 0 전 가속 0
- 기존 EMS · 정지 시험 (`test_ctrl_ems.py`) 다시 PASS
- 실기 시험은 하지 않음

## 3. 정한 것

- SE 대기 · 정렬 대기는 리모컨 제어권을 얻을 때(EMS · 정지 시퀀스 · 다른 권한 뒤 포함)도 적용 : 스틱을 밀어 둔 채 권한이 넘어와도 바로 출발하지 않도록
- 정렬 대기는 조향 모드가 바뀐 뒤 · 제어권 얻은 뒤에만. 같은 모드에서 조향 지연마다 막으면 선회 중 가속이 끊김
- 바퀴 최대 속도 제한은 0.05 m/s 단위로 맞춰 RPDO2 재송신을 줄임
- ~~`vcu_drive_mode` 는 쓰지 않음~~ → 261209 사용자가 `vcu_drive_mode` 를 0 RPM / 1 Torque 로 바꿔 적용 (261209_구동모드_번호통일)

## 4. 제한 · 주의

- 정지 판단 `IS_Drv_All_Stopped_Ctrl_Mode` 는 준비된 구동 채널만 봄
- 기어 접수(P 정지 중만, 반대 방향 정지 후만)는 명령 API 가 판단. 거부되면 이전 기어 · 가속 0
- SB (3) 셀프 파킹 조향은 `steer_md_cmd` 5 가 정지 중에 들어와야 적용 (주행 중 모드 5 바꿈은 VCU 규칙상 안 됨)
- 좌 스틱 횡 · SG 는 아직 기능 없음

## 5. 남은 일

- 실기 확인 : 리모컨 주행 (속도 · 토크, 최대 속도 스틱), 조향 모드 전환 · 정렬 대기, SB P · 정지 감속, 제로턴 방향 바꿈, 바퀴 속도 비율
- ctrl_mode 명령 제어 (`vcu_ctrl_priority = 2`, 일괄 · 개별) 처리
- SG · 좌 스틱 횡 기능 결정
