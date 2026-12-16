# 261209 조향 동기화 · 아커만 연산 모듈 (STR_SYNC)

- 날짜 : 2026-12-09
- 관련 커밋 : (펌웨어 커밋) STR_SYNC 추가, (이 문서와 같은 커밋) 문서

## 1. 요청 내용

1. `Doc/261209_M26027_코드설계규칙.md` 를 지키며 설계. 먼저 수정이 많은 현재 코드 흐름 확인
2. VCU 가 조향 모터에 보내는 주기로 다음 위치를 계산하고, 아커만 공식으로 좌 · 우 회전 각 차이의 비율로 각속도 · 각가감속도를 적용해 모터에 송신 (참고 : M25035 ECU_ECM `proc_active_ecm.c`)
3. 모터 기능이 아니므로 2_active 아래 폴더 하나에 .c / .h (폴더 위치 질문 → `2_active/STR_SYNC/` 선택)
4. 차량 치수를 넣고 그 값으로 계산 : 좌우 1200 mm, 앞뒤 1000 mm, 휠 암 0 mm
5. (추가) 좌 · 우 조향 각에 따라 회전 반경이 달라지므로 바퀴 속도를 다르게 하는 것도 계산 (참고 : M26016 VCU `Calc_Wheel_Speed_Limits`)

## 2. 진행 내용

### 2.1 코드 흐름 확인 (현재)

- 메인 : `Parsing_Communication_Data` → `Active_Processor` → `Notify_Communication_Data`
- 리모컨 : `PAR_RMT_CRSF_PROC.c` 가 키 → `proc_comm.rmt.*_cmd` (조향 % `steer_pct_cmd`, 조향 모드 `steer_md_cmd` 등)
- 2_active : `Processor_ERR_CODE` → `Processor_ERR_FAIL_SAFE` (틀만) → `Processor_Ctrl_Mode` (**제어권별 case 비어 있음**) → `Processor_Sys_Control` (SE → 제어권 1) → 조향 · 구동 채널 처리
- 조향 목표 `Calc_Steer_Target_Deg` · 명령 `Calc_Steer_Cmd`(바이패스) 는 **호출하는 곳 없음** → 지금 리모컨으로 조향 · 구동은 움직이지 않음
- 조향 채널 : `Ctrl_Steer_STR_CH(ch, 각, 각속도)` · `Ctrl_Set_Limit_STR_CH(ch, 가속, 감속)` → `str_ch_cmd` 10 ms → 위치 모드 RPDO1 (목표 바뀌면 도달 전에도 새 목표 송신, 같은 목표 100 ms 재송신), 가감속은 값이 바뀔 때 RPDO2

### 2.2 STR_SYNC (`2_active/STR_SYNC/STR_SYNC.c/.h`)

- 차량 치수 : `STR_SYNC_TRACK_WIDTH_MM` 1200, `STR_SYNC_WHEEL_BASE_MM` 1000, `STR_SYNC_WHEEL_ARM_MM` 0 (`ctrl_mode.h` 의 `Vehicle_*` 는 이 값을 가리킴)
- 입력 API : `Ctrl_Steer_STR_SYNC(조향 모드, 대표각)`, `Ctrl_Set_Limit_STR_SYNC(각속도, 각가속도, 각감속도)` (0 = 조향 기본값 18 °/s, 150 °/s²)
- 처리 `Processor_STR_SYNC` : 타이머 + STEP 틀, 주기 `STR_SYNC_PERIOD_MS` = 조향 채널 주기 10 ms, `Processor_Sys_Control` 뒤 · 조향 채널 처리 앞
  - TRACK (전륜 · 후륜 · 역위상 · 크랩) : 대표각 사다리꼴 한 주기 (반대 방향이면 먼저 감속) → 아커만 바퀴 각 → 바퀴별 비율 |d바퀴각/d대표각| × 대표 각속도 · 각가감속도 → 조향 API
  - 가장 빠른 바퀴가 `CANOPEN_STR_DEF_MAX_SPEED_DPS` 28 °/s 를 넘지 않게 대표 각속도를 줄임 (비율 유지)
  - MOVE (시작 · 조향 모드 변경 · 제로턴 · 셀프 파킹 · 준비 바퀴 변경) : 가장 먼 바퀴 거리로 프로파일, 바퀴별 = 거리 비율 → 4 바퀴 동시 도착 후 TRACK
  - 준비(IS_Ready + IS_Homed + IS_Angle_Valid) 안 된 바퀴는 명령하지 않고 계산에서 뺌, 준비 바퀴가 바뀌면 현재 바퀴 각에서 다시 시작
  - 송신 하한 각속도 0.5 °/s · 가감속 5 °/s² (조향 API 0 = 기본값), 가감속 5 °/s² 단위 (RPDO2 송신 줄임)
- 아커만 식 (M25035 와 같음, 휠 암 포함) : 2륜 Lx = L, 4륜 Lx = L/2, inner = atan((Lx − R sin)·tan / (Lx − T/2·tan)), outer = atan((Lx + R sin)·tan / (Lx + T/2·tan))
- 바퀴 각 부호 : 오른쪽 +, 우회전 오른쪽 바퀴가 안쪽. 후륜 = −(2륜), 역위상 뒤 = 앞의 반대, 크랩 = 대표각, 제로턴 FL + / FR − / RL − / RR + (atan(L/T)), 셀프 파킹 X (atan(T/L) = 50.2°, 이전 ±45°)
- 구동 바퀴 속도 비율 `proc_comm.steer.whl_spd_ratio[4]` : 바퀴 ~ 회전 중심 거리 / 차량 중심 ~ 회전 중심 거리 (차량 중심 속도 × 비율). 회전 중심 전륜 (−L/2, L/tan), 후륜 (+L/2, L/tan), 역위상 (0, L/2/tan). VCU 식((R ± T/2)/R, 앞 · 뒤 같은 비율)을 바퀴 위치 기준으로 계산. 크랩 · 제로턴 1, 셀프 파킹 0
- `proc_comm.steer` : `deg_cmd`, `whl_spd_ratio[]` 추가, `_cmd` 는 STR_SYNC 만 씀

### 2.3 ctrl_mode 변경

- `Calc_Steer_Target_Deg` : 대표각 최대 = `Get_Max_Deg_STR_SYNC(모드)`, 바퀴 목표 = `Calc_Wheel_Deg_STR_SYNC` (아커만 반영 → `IS_Steer_Aligned` 기준이 명령과 같음), 크랩 R 반전 후 `deg_target` 기록
- 바이패스 `Bypass_Steer_Cmd` · `Calc_Steer_Cmd*` 삭제 (STR_SYNC 로 대체), `STEER_ZERO_TURN_DEG` 45 삭제 → atan(L/T)
- `Vehicle_*` = STR_SYNC 치수 (기존 `Calc_2wheel/4wheel_Steer_Ackermann_Deg`, `Calc_Wheel_Speed_Limits` 도 Agribot 치수로 계산)

### 2.4 확인

- 전체 빌드 경고 없음, 구동 모의 시험 PASS
- STR_SYNC 에뮬레이터 시험 (리포 밖 `test_str_sync.py`, 실제 fw.elf 실행) PASS
  - 대표각 최대 : 2륜 23.21° · 4륜 18.83° (안쪽 바퀴 30.00°), 제로턴 39.81°
  - 바퀴 각 · 속도 비율 = Python 기준식 (전륜 · 후륜 · 역위상 · 크랩 · 제로턴 · 셀프 파킹)
  - 예 전륜 15° : FL 13.00° / FR 17.71°, 속도 비율 FL 1.181 · FR 0.873 · RL 1.150 · RR 0.832
  - 전륜 0 → 최대 : 매 주기 바퀴 각이 아커만 곡선 위, FL · FR 같은 주기 도착, 바퀴 각속도 비율 = 각 변화 비율, 최대 28 °/s
  - 이동 중 반대 목표 : 감속 후 반전 (바퀴 각가속도 ≤ 150 × 비율)
  - 제로턴 전환 : 4 바퀴 같은 주기 도착, 각속도 비율 = 이동 거리 비율
  - RL 미준비 : RL 명령 없음, 나머지 역위상 10° 도착

## 3. 정한 것

- 폴더 `2_active/STR_SYNC/` (모터 폴더와 같은 높이, 조향 API 만 사용)
- 대표각 최대는 안쪽 바퀴 30° 기준 (조향 입력 100 % = 안쪽 바퀴 30°) → 261216 정정 : 대표각 최대 30° (크랩 90°)
- 제로턴 바퀴 각은 차량 치수로 계산 (atan(L/T) = 39.8°, 이전 임시 45°)
- (추가 요청) 셀프 파킹 바퀴 각도 차량 치수로 계산 : `Get_Self_Parking_Deg_STR_SYNC` = atan(T/L) = 50.2° (= 90° − 제로턴 각), `STEER_SELF_PARKING_DEG` 45 삭제
- 치수 : 도면에서 바퀴가 원으로 보이는 옆모습 1000 mm = 축거 L, 타이어가 얇게 보이는 앞모습 1200 mm = 윤거 T (`STR_SYNC_WHEEL_BASE_MM` / `_TRACK_WIDTH_MM` 그대로)
- 구동 바퀴 속도 비율은 차량 중심 속도 기준 (바깥 바퀴 > 중심 속도, VCU 와 같은 기준)

## 4. 제한 · 주의

- 실기 미검증. ctrl_mode 리모컨 처리가 비어 있어 `Ctrl_Steer_STR_SYNC` 를 부르는 곳이 아직 없음 → 지금 동작 변화 없음 (부르기 전에는 아무것도 보내지 않음)
- 위치 모드에 10 ms 마다 가까운 새 목표를 보내는 방식 : 드라이버가 새 목표를 바로 따라가는지, 각속도를 현재 프로파일 속도로 줄 때 늦게 따라가지 않는지 실기 확인
- 조향 채널 최대 각속도 28 °/s · 기본 18 °/s 라 안쪽 바퀴 비율(최대 약 1.6)만큼 대표 각속도가 줄어들 수 있음
- 대표각을 아커만 최대로 자르므로 크랩 외 모드에서 바퀴 각은 ±30° 안
- `whl_spd_ratio` 는 계산만 함. 구동 명령(`Ctrl_Drive_Speed_DRV_CH` 등)에 곱하는 것은 ctrl_mode 작성 때 연결
- 휠 암이 생기면 아커만 각은 식에 반영되지만, 속도 비율 · 대표각 최대(이분법은 반영)의 휠 암 영향은 속도 비율에서 빠짐

## 5. 남은 일

- ctrl_mode 리모컨 · 명령 제어에서 `Calc_Steer_Target_Deg` → `Ctrl_Steer_STR_SYNC` 호출, 구동 속도에 `whl_spd_ratio` 적용
- 실기 : 10 ms 위치 스트리밍 추종, 좌우 동시 도착, 차량 치수 확정 값
