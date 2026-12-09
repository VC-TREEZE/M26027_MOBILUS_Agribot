# 261209 USER_CMD 테스트 베드 CAN2 수신 · 제어 권한 조건

- 날짜 : 2026-12-09
- 관련 커밋 : (펌웨어 커밋) USER_CMD CAN2 · 제어 권한, (이 문서와 같은 커밋) 문서

## 1. 요청 내용

1. CAN의 USER 명령(USER_CMD 데모)을 CAN2로 바꿔 진행 (테스트 베드)
2. 명령에서 구동 모터를 제어할 명령을 만들고, parsing에서 명령 API로 입력
3. 제어 권한 : 아무도 권한이 없을 때 유저 명령 값을 처리
4. 유저 명령 데모 변수를 active에 두지 않음. 주어진 함수(명령 API)로 액추에이터에 명령을 던지는 것이 목표. 데모의 사용 범위를 넓히지 않음
5. (앞 질문) 12/4 CANopen 구동 수동 명령 로그와 현재 Init SDO 비교

## 2. 진행 내용

### 2.1 12/4 구동 로그 비교 (코드 변경 없음)

- 로그 : Node 5 (FL) 수동 명령, SDO 50건 모두 응답 0x60
- Init SDO 테이블 49건 + 파라미터 3건을 바이트 단위로 비교 (명령 바이트 2F/2B/23, 인덱스, 서브, 값) → FL · FR · RL · RR 모두 같음
- 다른 곳 : TPDO2 매핑만 다름. 로그는 0x2100 · 0x210C 2개(개수 2)를 매핑했고, 코드는 0x2101 · 0x210F를 더해 4개를 매핑함 (12/8 `6483401`에서 의도적으로 추가, 실기 미확인)
- 운전 : 속도 지령 ↔ 실제 속도 일치(부호 · 0.1 Hz 단위), 모드 에코 01 ↔ 10 정상. 무부하 최고 속도 약 7900 (0.1 Hz) = 0.6 m 바퀴 기준 약 4.96 m/s

### 2.2 USER_CMD 수신 CAN2

- `tz_can.c` : `RXCAN_USER_CMD` 호출을 `RXCAN1`에서 `RXCAN2`로 옮김 (전륜 조향 · 구동 CANopen 버스)
- CAN2 필터는 이미 표준 ID 0x000~0x7FF라 그대로 둠. `main.c`는 주석만 바꿈 (CAN1 필터는 배터리 때문에 범위 유지)
- ID 겹침 없음 : 0x010 · 0x011은 CANopen COB-ID(NMT 0x000, EMCY 0x080+, PDO 0x180+, SDO 0x580+/0x600+, HB 0x700+) 및 W7 EPB와 다름

### 2.3 구동 명령 (0x011)

- 0x011 구동 명령은 12/3 `61b97e4`부터 있음 (최대 속도 / 속도 제어 / 토크 제어, 대상 비트 FL · FR · RL · RR, 기어 P/R/N/D, 가 · 감속)
- `PAR_USER_CMD_PROC.c`가 명령 API(`Ctrl_Set_Limit_DRV_CH`, `Ctrl_Drive_Speed_DRV_CH`, `Ctrl_Drive_Torque_DRV_CH`, `Ctrl_Brake_DRV_CH`)만 호출. 이번에 구조는 바꾸지 않음
- 확인 : 명령 API는 부팅 후 해제 절차 없이 접수함 (Init 전에는 `DRV_CMD_REJ_NOT_READY`, Init 뒤 접수)

### 2.4 제어 권한 조건

- `PAR_USER_CMD.c` `Data_Parsing_USER_CMD` : `proc_comm.vcu_ctrl_priority == 0` (None)일 때만 조향 · 구동 처리 함수에 수신 정상(true)을 넘김
- 권한이 있으면(1 리모컨 / 2 명령 제어) 수신 끊김과 같이 처리
  - 조향 : 명령 API를 부르지 않음 → 마지막 지령 유지
  - 구동 : 기억한 주행 명령을 지움 → 명령 API를 부르지 않음 → `DRV_CMD_TIMEOUT_MS` 뒤 채널 명령이 제동 → 위치 고정
  - 권한이 다시 None이 되면 새로 받은 패킷부터 처리
- 권한 값은 `Processor_Sys_Control`(active)이 정하고, 파싱은 읽기만 함. active에는 USER_CMD 변수 · 함수를 추가하지 않음

### 2.5 확인

- 전체 빌드 경고 없음 (text 98372 byte)
- 실기 · 에뮬레이터 시험은 하지 않음

## 3. 정한 것

- USER_CMD 수신 버스 = CAN2 (테스트 베드)
- 유저 명령은 제어 권한 None일 때만 처리. 판단 위치는 1_parsing/USER_CMD (데모 범위를 넓히지 않음)

## 4. 제한 · 주의

- CAN2는 전륜 CANopen 버스라 USER_CMD 송신(100 ms 권장)도 같은 버스 부하에 더해짐
- 지금 권한은 리모컨 SE(`remote_key_ctrl_mode_cmd`)로만 1이 됨. 리모컨이 없거나 SE가 꺼져 있으면 None → 유저 명령 처리
- 리모컨 권한(1)일 때 `Processor_Ctrl_Mode`는 아직 비어 있어 아무도 명령 API를 부르지 않음 → 구동은 명령 끊김 제동 → 위치 고정

## 5. 남은 일

- 실기 확인 : CAN2 USER_CMD 0x010 · 0x011 수신, 권한 None ↔ 리모컨 전환 시 구동 제동 → 위치 고정
- USER_CMD 시험 명령 검증 후 삭제 (기존 남은 일)
