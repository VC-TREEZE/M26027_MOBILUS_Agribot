# M26027 MOBILUS Agribot — 전체 시스템 구조

> 작성일 : 2026-11-27 · 기준 커밋 : `125bca9` (작업 트리 수정분 포함)
> 대상 : TM23-01 보드 (STM32G474VET), FW `V100`
> 상세 문서 : [261127_M26027_조향.md](261127_M26027_조향.md) · [261127_M26027_구동.md](261127_M26027_구동.md)

경로 표기 : `Core/` = `FW/M26027_MOBILUS_Agribot/Core/`

---

## 1. 시스템 구성

```mermaid
flowchart LR
    RC["리모컨 수신기<br/>ER8GV (CRSF)"] -- "UART1 RX (DMA 원형+IDLE)" --> MCU
    PC["디버그 PC"] <-- "UART2 printf" --> MCU
    subgraph MCU["STM32G474 (TM23-01)"]
        direction TB
        P1[1. Parsing] --> P2[2. Active] --> P3[3. Notify]
    end
    MCU <-- "CAN1 500k" --> BUS1
    subgraph BUS1["CAN1 버스"]
        S1["조향 FL/FR/RL/RR<br/>Node 1~4<br/>AQMD6008NS-TBE"]
        D1["구동 FL/FR/RL/RR<br/>Node 5~8<br/>AQMD6030BLS-E2"]
        T1["시험 명령 0x010<br/>(UART_CMD 데모)"]
    end
    MCU <-- "CAN2" --> EPBF["W7 EPB Front<br/>0x376"]
    MCU <-- "CAN3" --> EPBR["W7 EPB Rear<br/>0x376"]
```

| 파트 | 인터페이스 | 수신 방식 | 문서 |
|---|---|---|---|
| **조향** | CAN1, CANopen Node 1~4 | FDCAN1 FIFO0 인터럽트 | [조향](261127_M26027_조향.md) |
| **구동** | CAN1, CANopen Node 5~8 | FDCAN1 FIFO0 인터럽트 (조향과 공유) | [구동](261127_M26027_구동.md) |
| **리모컨** | UART1, CRSF 프로토콜 | DMA 원형 버퍼 + IDLE 이벤트 | 본 문서 5장 |
| EPB (참고) | CAN2 / CAN3 | FDCAN2/3 FIFO0 인터럽트 | — |

---

## 2. 계층 구조 (공통 설계 규칙)

모든 통신 장치는 같은 4단 구조를 따른다.

```
[ISR]  수신 프레임 → XXX_RCV_DATA (volatile)     : 복사 + ALIVE 카운터만, 판단 없음
   │
[1. Parsing]  RCV_DATA → XXX_PARSING_DATA        : ALIVE 변화 시 복사, 무수신 타임아웃
              PARSING_DATA → proc_comm.*_st      : 단위 변환 (펌웨어 기준 값)
   │
[2. Active]   proc_comm.*_cmd → 채널 명령 → 채널 상태머신 → CAN 송신
   │
[3. Notify]   상태 송신 (주기)
```

| 규칙 | 내용 |
|---|---|
| 변수 이름 | `XXX_cmd` 송신(지령) / `XXX_st` 수신 / `_prev` 이전 값 / `_tick` 1ms 시각 |
| 장치 분리 | 조향(STR)과 구동(DRV)은 서로의 데이터를 직접 읽지 않는다. 차량 상태는 `proc_comm` 공용 변수로만 공유 |
| 상위 → 장치 | 상위(리모컨/주행 프로세스)는 `proc_comm.str_motor[ch]` / `drv_motor[ch]` 의 `*_cmd` 에 **값만** 넣는다. 채널 API 호출은 각 장치의 채널 명령(`str_ch_cmd.c`, `drv_ch_cmd.c`)이 한다 |
| 비차단 | 모든 처리는 STEP 상태머신 + `HAL_GetTick()` 타이머. 송신 실패(Tx FIFO 만석) 시 다음 루프에 같은 STEP 재실행 |

---

## 3. 부팅 시퀀스 ([main.c](../FW/M26027_MOBILUS_Agribot/Core/Src/main.c))

```
HAL_Init → SystemClock_Config (HSE 20MHz → PLL 160MHz)
MX_GPIO / DMA / USART1·2·3 / FDCAN1·2·3 / SPI2 / TIM6 Init
HAL_TIM_Base_Start_IT(&htim6)                       ← 500us 주기 인터럽트
set_uart_target(UART1, &huart1)                     ← UART1 DMA IDLE 수신 시작 (CRSF)
set_uart_target(UART2, &huart2); set_uart_printf(&huart2)
initialize_switch_key(); isr_io_output_initialize()
FDCAN_Filter_FIFO0_Init(CAN1, 0x010~0x7FF)          ← 필터 + 수신 인터럽트 + FDCAN Start
FDCAN_Filter_FIFO0_Init(CAN2, 0x100~0x7FF)
FDCAN_Filter_FIFO0_Init(CAN3, 0x100~0x7FF)
FDCANx_Classic_Header_Init()
HAL_Delay(500); 보드 정보 printf
Flash_Page_Load(0)
Processor_Data_Initialize()                         ← proc_common.c
   ├ Common_Data_Initialize   (Flash 변수, 현재 비어 있음)
   ├ Porsing_Data_Initialize  (EPB, STR×4, DRV×4, UART_CMD 버퍼 클리어)
   ├ Active_Data_Initialize   (STR/DRV 채널 리셋, 채널 명령 초기화)
   └ Notify_Data_Initialize
while(1) { ... }                                    ← 4장
```

---

## 4. 메인 루프와 인터럽트

### 4.1 메인 루프 ([main.c:167](../FW/M26027_MOBILUS_Agribot/Core/Src/main.c#L167))

```c
while (1)
{
    CAN_Recovery_Process();         // CAN1~3 버스오프/FIFO 이상 복구 상태머신
    Parsing_Communication_Data();   // 1. 수신 데이터 파싱
    Active_Processor();             // 2. 명령 처리
    Notify_Communication_Data();    // 3. 상태 송신
}
```

고정 주기 스케줄러가 없는 **슈퍼루프**다. 주기가 필요한 처리는 각자 `HAL_GetTick()` 비교로 실행한다 (채널 명령 10ms, RPDO 최소 10ms 등).

| 단계 | 함수 | 호출 순서 |
|---|---|---|
| 1. Parsing | `Parsing_Communication_Data()` ([proc_parsing.c:25](../FW/M26027_MOBILUS_Agribot/Core/tz_Src/tz_processor/1_parsing/proc_parsing.c#L25)) | EPB Front → EPB Rear → **STR FL/FR/RL/RR** → **DRV FL/FR/RL/RR** → UART_CMD(시험) |
| 2. Active | `Active_Processor()` ([proc_active.c:12](../FW/M26027_MOBILUS_Agribot/Core/tz_Src/tz_processor/2_active/proc_active.c#L12)) | `Processor_ERR_CODE` → `Processor_ERR_FAIL_SAFE` → `Processor_Ctrl_Mode` → `Processor_Sys_Control` → **`Processor_Active_CANOPEN_STR`** → **`Processor_Active_CANOPEN_DRV`** |
| 3. Notify | `Notify_Communication_Data()` ([proc_notify.c:12](../FW/M26027_MOBILUS_Agribot/Core/tz_Src/tz_processor/3_notify/proc_notify.c#L12)) | 부팅 2s 후부터 EPB Front/Rear 송신 |

> 리모컨(CRSF)은 1. Parsing 단계에 **들어 있지 않다** (5장 참고).

### 4.2 인터럽트 목록

| IRQ | 핸들러 경로 | 처리 | 결과 |
|---|---|---|---|
| `SysTick` | `HAL_IncTick()` | 1ms 틱 | `HAL_GetTick()` 기준 시간 |
| `TIM6_DAC` (500us) | `HAL_TIM_PeriodElapsedCallback` → `timer6_callback` | `_time_tick_us` 누적, IO 출력 제어. 2회마다 `HAL_SYSTICK_Callback` (키 입력/출력 처리) | — |
| `FDCAN1_IT0` | `HAL_FDCAN_RxFifo0Callback` → `RXCAN1` | **조향 + 구동 + 시험명령** 프레임 분배 | `CANOPEN_STR/DRV_xx_RCV_DATA`, `UART_CMD_RCV_DATA` |
| `FDCAN2_IT1` / `FDCAN3_IT1` | 같은 콜백 → `RXCAN2` / `RXCAN3` | EPB 0x376 | `W7_EPB_FRONT/REAR_RCV_DATA` |
| `USART1` + `DMA1_CH1` | `HAL_UARTEx_RxEventCallback` → `uart_rx_proc` → `CRSF_Received_data` | **CRSF 패킷 파싱까지 ISR에서 수행** | `CRSF_RCV_DATA` |
| `USART1` 오류 | `HAL_UART_ErrorCallback` | DMA 수신 중단 → 플러시 → 재시작, 파서 리셋 | `g_uart_error_count[]` |
| `USART2/3`, `DMA1_CH2~6` | HAL 기본 | 디버그 출력 등 | — |
| `EXTI9_5` / `EXTI15_10` | `HAL_GPIO_EXTI_Callback` | 비어 있음 | — |

**모든 IRQ 우선순위가 0** 이므로 서로 선점하지 않는다 (먼저 들어온 ISR이 끝날 때까지 다른 ISR 대기).

---

## 5. 리모컨 (CRSF, UART1)

### 5.1 수신 경로

```mermaid
sequenceDiagram
    participant RX as ER8GV 수신기
    participant DMA as DMA1_CH1 (원형 256B)
    participant ISR as HAL_UARTEx_RxEventCallback
    participant P as CRSF_Received_data
    participant D as CRSF_RCV_DATA
    RX->>DMA: 바이트 스트림 (CRSF)
    DMA-->>ISR: IDLE / Half / Full 이벤트
    ISR->>ISR: write_pos = 256 - DMA 카운터
    loop _uart_rx_idle_pos != write_pos
        ISR->>P: uart_rx_proc(UART1, byte)
        P->>P: STX(주소) → LEN → DATA → CRC8(0xD5)
        P->>D: RC 채널 16CH × 11bit 디코드<br/>CH_RAW / CH_US / SYS_ALIVE_CNT++ / IS_READY
    end
```

| 단계 | 파일 / 함수 | 내용 |
|---|---|---|
| 수신 시작 | [tz_serial.c](../FW/M26027_MOBILUS_Agribot/Core/tz_Src/tz_serial/tz_serial.c) `start_uart_rx_dma()` | `UART1_RX_MODE = OT_UART_MODE_IDLE` → `HAL_UARTEx_ReceiveToIdle_DMA(256B)` (DMA Circular) |
| 이벤트 | `HAL_UARTEx_RxEventCallback()` ([tz_serial.c:440](../FW/M26027_MOBILUS_Agribot/Core/tz_Src/tz_serial/tz_serial.c#L440)) | 콜백 인자 대신 DMA 현재 위치로 새 데이터 범위 계산 → 1바이트씩 `push_get_data` + `uart_rx_proc` |
| 오류 | `HAL_UART_ErrorCallback()` ([:427](../FW/M26027_MOBILUS_Agribot/Core/tz_Src/tz_serial/tz_serial.c#L427)) | Abort → RX 플러시 → 플래그 클리어 → `CRSF_Reset_Receiver` → DMA 재시작 |
| 무수신 감시 | `service_uart_rx_watchdog()` (main 루프) | `CRSF_RCV_DATA.SYS_ALIVE_CNT` 가 1초(`UART_RX_WATCHDOG_MS`) 동안 그대로면 수신 DMA 재시작 (오류 콜백 없이 멈춘 경우 복구), `g_uart_watchdog_count[]` |
| 수신 시작 | `set_uart_target()` | 재시작 함수로 시작 : 부팅 중 쌓인 데이터 · 오류 플래그 비움 |
| 패킷 파서 | `CRSF_Received_data()` ([tz_serial_CRSF.c:166](../FW/M26027_MOBILUS_Agribot/Core/tz_Src/tz_serial/tz_serial_CRSF/tz_serial_CRSF.c#L166)) | 마지막 바이트 후 5ms 초과 시 미완성 패킷 폐기. 길이/CRC 오류 시 첫 바이트만 버리고 나머지 재검색(재동기화) |
| 패킷 처리 | `_crsf_pk_accept()` ([:57](../FW/M26027_MOBILUS_Agribot/Core/tz_Src/tz_serial/tz_serial_CRSF/tz_serial_CRSF.c#L57)) | `0x16` RC 채널(LEN 24) → 16CH 디코드, `CH_US = (raw−992)×5/8+1500` / `0x14` 링크 통계 → `LINK_UPLINK_LQ` / 그 외 → `DIAG_IGNORED_CNT++` |

`CRSF_RCV_DATA` 필드 : `IS_READY`, `SYS_ALIVE_CNT`(+`_PREV` 예약), `RC_LAST_TICK`, `CH_RAW[16]`, `CH_US[16]`, `LINK_LQ_READY`, `LINK_UPLINK_LQ`, `LINK_LAST_TICK`, 진단 카운터(CRC/LEN/IGNORED).

### 5.2 파싱 단계 (1_parsing/RMT_CRSF)

| 항목 | CAN(조향/구동) | 리모컨(CRSF) |
|---|---|---|
| ISR에서 하는 일 | 프레임 복사 + ALIVE++ | **프레임 조립 + CRC + 채널 디코드까지** |
| ISR 버퍼 | `volatile` RCV_DATA → 메인에서 PARSING_DATA로 복사 | `volatile CRSF_RCV_DATA` → 메인에서 `CRSF_PAR_DATA` 로 복사 (`SYS_ALIVE_CNT` 변화 시, 인터럽트 잠금) |
| 무수신 감시 | 파싱 단계 1000ms 타임아웃 | `RC_LAST_TICK` 기준 **500ms** (`RMT_CRSF_PARSING_TIMEOUT_MS`) → `IS_READY = false` |
| 메인 루프 파싱 | `Data_Parsing_*` | `Data_Parsing_RMT_CRSF()` → `Proc_Parsing_Data_RMT_CRSF()` |
| 처리 결과 | `proc_comm.str_motor[] / drv_motor[]` 의 `*_st` | `proc_comm.rmt` (스틱 % · 스위치 위치 · 다이얼 %) |

채널 배정 (TX16S MK3 모델 Mixes 기본 순서, 스틱 Mode 1 = 스로틀 우 스틱 상하. 261211 실기 확인으로 코드를 리모컨에 맞춤, [PAR_RMT_CRSF.h](../FW/M26027_MOBILUS_Agribot/Core/tz_Src/tz_processor/1_parsing/RMT_CRSF/PAR_RMT_CRSF.h)) :

| CH | 입력 | `proc_comm.rmt` | CH | 입력 | `proc_comm.rmt` |
|---|---|---|---|---|---|
| 1 | 우 스틱 좌우 (Ail) | `r_stick_x_pct_st` | 9 | SD (3단) | `sw_st[PROC_RMT_SW_D]` |
| 2 | 좌 스틱 상하 (Ele, 중립 복귀) | `l_stick_y_pct_st` | 10 | SE (3단) | `sw_st[PROC_RMT_SW_E]` |
| 3 | 우 스틱 상하 (Thr, 위치 유지) | `r_stick_y_pct_st` | 11 | S1 다이얼 (최대 속도, 261216) | `pot_pct_st[PROC_RMT_POT_S1]` |
| 4 | 좌 스틱 좌우 (Rud) | `l_stick_x_pct_st` | 12 | S2 다이얼 | `pot_pct_st[PROC_RMT_POT_S2]` |
| 5 | SF (2단, ELRS AUX1) | `sw_st[PROC_RMT_SW_F]` | 13 | SG (3단) | `sw_st[PROC_RMT_SW_G]` |
| 6 | SA (3단) | `sw_st[PROC_RMT_SW_A]` | 14 | SH (2단 복귀형) | `sw_st[PROC_RMT_SW_H]` |
| 7 | SB (3단) | `sw_st[PROC_RMT_SW_B]` | 15 | TltX (사용 안 함) | - |
| 8 | SC (3단) | `sw_st[PROC_RMT_SW_C]` | 16 | TltY (사용 안 함) | - |

- 스틱 −100 ~ +100 % (종 = 위 +, 횡 = 오른쪽 +, 중립 불감대 3 %). 스위치 −100 % = UP, 0 % = MID, +100 % = DOWN.
- 무수신 시 스틱·다이얼 = 0, 스위치 = `PROC_RMT_SW_UNKNOWN`, `ready_st = 0`.
- ELRS AUX1(CH5)은 2단만 전달 → 2단 스위치 SF 배정. ELRS Packet Rate `100Hz Full` · Switch Mode `16ch Rate/2` 필요 (8ch 이면 CH9 이후 전달 안 됨, 수신기 전원 끈 상태에서만 바꿀 수 있음).
- LS · RS 슬라이더는 Mixes CH17 · 18 이라 CRSF(16 채널)로 전달되지 않아 쓰지 않음.

### 5.3 텔레메트리 송신 (3_notify/RMT_CRSF)

| 항목 | 내용 |
|---|---|
| 경로 | `MOBILUS_MON_SEND` 7개 메시지 → `CRSF_SND_DATA.AGRIBOT` → `CRSF_Generate_Packet(CRSF_UART_TYPE_AGRIBOT)` (tz_serial_CRSF.c) → `HAL_UART_Transmit_DMA(&hlpuart1)` → ER8GV → 송신기 |
| 프레임 | 사용자 타입 0x7F 1 프레임 : `0xC8` + LEN + `0x7F` + PAYLOAD 60 byte(FORMAT · SEQ + J1939 MON 바이트 그대로) + CRC8(0xD5) = 64 byte (DEC-002) |
| 간격 | 200 ms (`RMT_CRSF_TX_INTERVAL_MS`), STEP0 송신 → 대기 → STEP1 |
| 실패 | 이전 송신이 안 끝났으면 중단(`HAL_UART_AbortTransmit`) 후 실패 카운트, 다음 간격에 다시 만듦 |
| 값 | 표시 · 해석은 리모컨 Lua 위젯 (`Doc/CAN DBC/리모컨 텔레메트리/M26027_CRSF_텔레메트리_프레임.md`) |
| 표준 타입 | 0x02 GPS · 0x08 배터리 · 0x1E 자세 · 0x21 비행 모드 송신 안 함. 구조체 설계만 `tz_serial_CRSF.h` 끝에 주석으로 남김 |
| 송신기 설정 | ELRS Telem Ratio 를 Off 가 아닌 값으로 두어야 송신기에 표시 |

### 5.4 리모컨 키 → 차량 명령 (1_parsing/RMT_CRSF `Proc_Remote_Key_RMT_CRSF`)

스위치 위치 : (1) 바깥으로 민 위치(기본, 채널 −100 %) / (2) 가운데 / (3) 당긴 위치(+100 %). 2단 스위치는 (1) / (2)=당긴 위치.

스틱 : 좌 스틱 종 · 횡, 우 스틱 횡 = 중립 복귀, 우 스틱 종 = 위치 유지. 부호(EdgeTX 기본) 위 = +, 오른쪽 = + → VCU 조향 % 는 반전해 왼쪽 = + (차량 조향각 부호, 261231 ISO 8855).

| 입력 | 기능 | `proc_comm.rmt` |
|---|---|---|
| 좌 스틱 종 | 위 = 가속 0 ~ 100.0 %, 아래 = 브레이크 0 ~ 100.0 % (중앙 ±20 불감대, 밖 800 폭 = 100 %) | `acc_pct_cmd`, `brk_pct_cmd` |
| S1 다이얼 (CH11) | 최대 속도 : 끝 1 m/s · 중앙 3 m/s · 끝 5 m/s (`RMT_CRSF_MAX_SPD_MIN/MID/MAX_MPS`, 261216 우 스틱 종에서 옮김) | `max_spd_pct_cmd`, `max_spd_mps_cmd` |
| 우 스틱 횡 | 조향 −100.0 ~ +100.0 % (스틱 오른쪽 + → VCU 왼쪽 + 로 반전, 261231). 제로턴은 방향만 (±10 % 불감대) | `steer_pct_cmd`, `zero_turn_dir_cmd` (+1 오른쪽, −1 왼쪽) |
| SF (2단) | (1) EMS OFF, (2) EMS ON | `ems_cmd` |
| SE | (1) 제어권 OFF, (2) 제어권 ON · 속도 제어, (3) 제어권 ON · 토크 제어 | `ctrl_cmd`, `drv_md_cmd` (+ `remote_key_ctrl_mode_cmd`) |
| SA | (1) D, (2) N, (3) R | `gear_cmd` (0:P, 1:R, 2:N, 3:D) |
| SB | (1) P (위치 고정), (2) P 해제 · 셀프 파킹 해제 (기본 제어), (3) 정지 + 셀프 파킹 — (1) · (3) 기어 = P (SA 무시) | `parking_cmd`, `stop_cmd`, `self_parking_cmd`, `gear_cmd` |
| SC | 2륜 조향 (1) 전륜, (2) 후륜, (3) 2륜 해제 → SD | `steer_md_cmd` |
| SD | 4륜 조향 (1) 크랩(동위상), (2) 4WS(역위상), (3) 제로턴 | `steer_md_cmd` |
| SH (2단 복귀형) | 누름 = 부저 (EMS 부저가 우선, 리모컨으로 끄지 못함) | `buzzer_cmd` → `sys_control` `Check_Buzzer` → DO_RO_1 |
| SG | 미정 | — |
| 차량 EMS 버튼 | DIO_SP_6 (PC5), 눌러야 1 → `emergency_stop_cmd` bit0 (bit1 리모컨 SF, bit2 명령 제어). EMS 중 부저 DO_RO_1 ON | — |

- 조향 모드 번호 = `vcu_steer_mode` 와 같음 (0 Front, 1 Rear, 2 Crab, 3 Opposite, 4 ZeroTurn, 5 Parking(X)). 우선 : 셀프 파킹 > SC (1)/(2) > SD.
- 무수신 : 제어권 OFF, 가속 · 브레이크 · 조향 0, P, 셀프 파킹 해제, 최대 속도 1 m/s.
- 적용 조건(정지 중 기어 · 조향 모드 변경 등)은 Active `ctrl_mode` 에서 함 (작성 전).
- SE 는 리모컨 설정 그대로 : 이미 (2)/(3) 인 채로 켜지거나 링크가 붙으면 바로 제어권 ON.
- SE 속도 ↔ 토크 전환 (ctrl_mode 규칙) : 전환 중 가속 = 0 → 정상 채널 4축 모두 모드 전환 완료 → 설정 모드 · 가속 값 적용.

**조향 각 (`ctrl_mode.c`, `proc_comm.steer`)**

| 항목 | 값 |
|---|---|
| 최대 · 최소 조향각 | 기구 ±90° (`STEER_ANGLE_MAX_DEG`, 명령 각 제한), 차속 감응 최대각 없음 |
| 전륜 · 후륜 · 역위상 | 대표각 입력 제한 ±30° (`STEER_ACKERMANN_MAX_DEG`). 바퀴 각 = 대표각의 아커만 (안쪽 바퀴는 더 큼 : 전륜 약 41.5°, 역위상 약 62°), 바퀴 제한 ±90° |
| 크랩 | 입력 제한 ±90° (`STEER_CRAB_MAX_DEG`, 4륜 같은 각), R 에서 뒤집음 |
| 각도 부호 | 직진 0, 왼쪽 + (261231 ISO 8855, 이전 오른쪽 +) |
| 제로턴 | FL +z, FR −z, RL −z, RR +z, z = atan(L/T) ≈ 39.8° (L 1000, T 1200, `Get_Zero_Turn_Deg_STR_SYNC`) |
| 셀프 파킹 (X) | FL −p, FR +p, RL +p, RR −p, p = atan(T/L) ≈ 50.2° (`Get_Self_Parking_Deg_STR_SYNC`), 구동 불가 |
| 목표 / 명령 | `Calc_Steer_Target_Deg` → `whl_deg_target[]`, `Calc_Steer_Cmd` (전륜 · 후륜 `_Ackermann_2WS`, 역위상 `_Ackermann_4WS`) → `whl_deg_cmd[]` · `whl_dps_cmd[]` · `whl_acc/dec_dps2_cmd[]` |
| 지금 | 바이패스 `_cmd = _target` (각속도 · 각가감속도 0 = 기본값). 나중에 전송 주기마다 실시간 아커만 · 좌우 속도 동기 |

**조향 모드별 노드 입력 (조향 Node 1 FL · 2 FR · 3 RL · 4 RR, 구동 Node 5 FL · 6 FR · 7 RL · 8 RR)**

| 모드 | 조향 | 구동 (모터 입력 값) |
|---|---|---|
| 전륜 | 1 · 2 = 각, 3 · 4 = 0 | 5 · 6 같은 값, 7 · 8 은 반대 값 |
| 후륜 | 1 · 2 = 0, 3 · 4 = −각 | 5 · 6 / 7 · 8 반대 |
| 크랩 | 1 ~ 4 = 각 (R 에서 뒤집음) | 5 · 6 / 7 · 8 반대 |
| 역위상 | 1 · 2 = 각, 3 · 4 = −각 | 5 · 6 / 7 · 8 반대 |
| 제로턴 | FL +45, FR −45, RL −45, RR +45 | 5 · 8 / 6 · 7 반대 |
| 셀프 파킹 | FL −45, FR +45, RL +45, RR −45 | 구동 불가 |

- 구동 "반대 값"은 장착 방향 `CANOPEN_DRV_DIR_xx` (앞 +1, 뒤 −1)이 채널 안에서 곱해서 만듦. 상위(ctrl_mode)는 차량 기준 기어(D/R)만 줌.
- 제로턴 차량 기준 기어 (`Calc_Zero_Turn_Gear`) 우회전 FL D · FR R · RL D · RR R → 모터 입력 5 · 8 (+) / 6 · 7 (−).

**리모컨 제어 규칙 (ctrl_mode 작성 예정)**

| 상황 | 처리 |
|---|---|
| 정지 시퀀스 | 브레이크(역토크) 감속 : +`CTRL_STOP_BRK_STEP_PCT` 1 % / `CTRL_STOP_BRK_PERIOD_MS` 20 ms, 리모컨 브레이크 값이 더 크면 큰 값 |
| SB (1) P, 주행 중 | 1 정지 시퀀스 → 2 위치 고정 (P). P 는 위치 고정 락 유지, 셀프 파킹 자동 전환 없음 |
| SB (3) 셀프 파킹, 주행 중 | 1 정지 시퀀스 → 2 위치 고정 → 3 셀프 파킹 (X자), 구동 불가 |
| 조향 정렬 | 4 바퀴 \|현재 각 − 목표 각\| ≤ `STEER_ALIGN_TOL_DEG` 3° (`IS_Steer_Aligned`) 전에는 구동 금지 |
| SE 속도 ↔ 토크 전환 | 가속 0 → 정상 채널 4축 모드 전환 완료 → 설정 모드 · 가속 값 |
| 제로턴 | 차량 기어 D 일 때만. 우 스틱 횡 = 방향, 좌 스틱 가속 = 바퀴별 속도 (가속 % × `ZERO_TURN_MAX_SPD_MPS` 1 m/s, 최대 속도 설정 무관), 스틱 중앙 = 관성 회전 (N), 멈출 때 = 브레이크 |
| 제로턴 바퀴 기어 (`Calc_Zero_Turn_Gear`) | 우회전 FL D · FR R · RL D · RR R, 좌회전 FL R · FR D · RL R · RR D |
| 제로턴 방향 바꿈 | 4축 모두 정지 + 기어 변경 완료 후 진행 |

```
CRSF_PAR_DATA → proc_comm.rmt (*_st, *_cmd)          ← 여기까지 동작
   ↓ rmt.ctrl_cmd → remote_key_ctrl_mode_cmd
Processor_Sys_Control()   remote_key_ctrl_mode_cmd == 1 → vcu_ctrl_priority = 1(Remote)
   ✗
Processor_Ctrl_Mode()     switch(priority) 각 case 비어 있음 (리모컨 · 명령 일괄 · 명령 개별 작성 예정)
```

---

## 6. CAN1 공유 자원

| 자원 | 공유 주체 | 처리 |
|---|---|---|
| Rx FIFO0 / 인터럽트 | 조향 4 + 구동 4 + 시험명령 | 한 콜백(`RXCAN1`)에서 9개 핸들러가 COB-ID로 걸러냄 |
| Tx FIFO (3칸) | 조향 4 + 구동 4 | 송신 전 `HAL_FDCAN_GetTxFifoFreeLevel() > 0` 확인, 없으면 다음 루프 재시도. 각 장치 안에서 시작 채널을 매 루프 회전. 조향이 구동보다 먼저 실행 |
| 버스 복구 | CAN1~3 | `CAN_Recovery_Process()` (메인 루프 선두) + `TXCAN` 실패 시 `CAN_Recovery_OnTxError()`. 복구 중에는 `CAN_Recovery_CanTransmit()` 이 송신 차단 |

**CAN1 수신 부하(추정)** : 조향 4 × (TPDO1 50 + TPDO2 20) = 280 frame/s, 구동 4 × (TPDO1 100 + TPDO2 100 + TPDO3 20) = 880 frame/s → 합계 약 1160 frame/s (500kbps 대비 약 25~30%). 여기에 RPDO 송신이 더해진다.

### 6.1 CAN1 ID 맵

| COB-ID | 방향 | 조향 (N=1~4) | 구동 (N=5~8) |
|---|---|---|---|
| `0x000` | M→S | NMT | NMT |
| `0x010` | 외부→M | 시험 명령 (UART_CMD 데모) | — |
| `0x180+N` | S→M | TPDO1 위치/RPM (20ms) | TPDO1 위치/정류주파수 (10ms) |
| `0x200+N` | M→S | RPDO1 모드/지령/위치기준/목표 | RPDO1 모드/지령 |
| `0x280+N` | S→M | TPDO2 전류/상태 (50ms) | TPDO2 상전류/전원전류 (10ms) |
| `0x300+N` | M→S | RPDO2 가속/감속/최대속도 | RPDO2 가속/감속/최대속도 |
| `0x380+N` | S→M | — | TPDO3 고장/스톨/모드/오류 (50ms) |
| `0x580+N` / `0x600+N` | S→M / M→S | SDO 응답 / 요청 | SDO 응답 / 요청 |
| `0x700+N` | S→M | Heartbeat / Boot-up | Heartbeat / Boot-up |

---

## 7. 공용 데이터 `proc_comm` ([proc_common.h](../FW/M26027_MOBILUS_Agribot/Core/tz_Src/tz_processor/proc_common.h))

| 그룹 | 필드 | 쓰는 곳 | 상태 |
|---|---|---|---|
| 차량 제어 | `vcu_ctrl_priority`, `vcu_ctrl_mode`, `stop_cmd` | `Processor_Sys_Control` | 동작 (입력이 없어 항상 None/stop=1) |
| | `vcu_gear_mode`, `vcu_steer_mode`, `vcu_drive_mode`(0 RPM / 1 Torque) | `ctrl_remote` (리모컨 제어) | 동작 (261209) |
| | `is_vehicle_driving` | — | **미사용** |
| 리모컨 | `remote_key_*` | — | **미사용** (5.3) |
| 명령 제어 | `cmd` (`st_proc_cmd`, `*_cmd`) | 파싱 `PAR_MOBILUS_CMD_PROC.c` → `sys_control`(제어권 요청 · EMS · 제어 모드), `ctrl_cmd_ctrl_bulk`(Bulk 구동 · 조향) | 동작 (261209, Individual 미처리) |
| 오류 | `err_code`, `total_Err_Level` | `Processor_ERR_CODE` | 동작하나 오류 수집 함수가 모두 주석 처리 → 항상 0 |
| 조향 | `str_motor[4]` (`*_cmd` 입력, `*_st` 피드백) | 상위 / 파싱 | 동작 ([조향 문서](261127_M26027_조향.md)) |
| 구동 | `drv_motor[4]` (`*_cmd` 입력, `*_st` 피드백) | 상위 / 파싱 | 동작 ([구동 문서](261127_M26027_구동.md)) |

---

## 8. 파트별 처리 요약

| 단계 | 조향 | 구동 | 리모컨 |
|---|---|---|---|
| 수신 IRQ | FDCAN1_IT0 | FDCAN1_IT0 | USART1 IDLE / DMA1_CH1 HT·TC |
| ISR 처리 | COB-ID 판별 → `RCV_DATA` 복사 | 동일 (+TPDO3, DLC 6 대체) | 바이트 → CRSF 패킷 조립 → 채널 디코드 |
| 파싱 | ALIVE 복사, 1s 무수신 → 채널 재초기화, 위치→각도 | ALIVE 복사, 1s 무수신 → 재초기화, 0.1Hz→m/s·DIR | **없음** |
| 상위 입력 | `str_motor[].angle_deg_cmd` (현재 시험 명령 0x010만 FL 입력) | `drv_motor[].gear/mode/speed/torque/brake/emg_cmd` (입력 없음 → P/잠김) | — |
| 채널 명령 | `str_ch_cmd.c` 10ms : 각도 → 위치 지령 | `drv_ch_cmd.c` 10ms : 잠김/주행/제동/대기 판단 | — |
| 채널 상태머신 | Heartbeat → Init(SDO 42건) → 원점 → 중앙 → 위치 제어 | Heartbeat → Init(SDO 47건, Abort 대체) → 속도 0 → 속도/토크/정지 | — |
| 송신 | RPDO1/2, SDO, NMT (CAN1) | RPDO1/2, SDO, NMT (CAN1) | — |

---

## 9. 점검 사항 (전체)

| # | 구분 | 내용 | 영향 |
|---|---|---|---|
| 1 | **리모컨** | `huart1.Init.BaudRate = 115200` ([main.c:448](../FW/M26027_MOBILUS_Agribot/Core/Src/main.c#L448)), CRSF는 **420000bps** 필요 (`tz_serial.h`, `tz_serial_CRSF.c` 주석). `.ioc` 에도 USART1 보레이트 설정 없음 | 현재 설정으로는 CRSF 수신 불가 — 실기 확인 필요 |
| 2 | **리모컨** | `CRSF_RCV_DATA` → `proc_comm.remote_key_*` 파싱 단계와 `Processor_Ctrl_Mode` 가 비어 있음 | 리모컨으로 조향/구동 조작 불가 |
| 3 | 리모컨 | CRSF 파서가 ISR 안에서 동작, `CRSF_RCV_DATA` 가 `volatile` 아님 + 메인 복사 단계 없음 | 연결 시 CAN 장치처럼 ALIVE 복사 + `RC_LAST_TICK` 기반 무수신(Failsafe) 처리 필요 |
| 4 | 공통 | `proc_comm.is_vehicle_driving` 설정 코드 없음 | 조향 기본 지령(원점·중앙 이동)과 구동 기본 지령이 항상 "정지 상태"로 동작 |
| 5 | 공통 | 오류 수집(`ErrorCheck_*`)·Fail-safe 처리 모두 주석 처리 | 조향/구동 `err_code`, `fault_code` 가 차량 오류 레벨로 올라가지 않음 |
| 6 | CAN | `RxFifo0Callback` 이 인터럽트 1회에 메시지 1개만 읽음. `FIFO0_FULL` / `MESSAGE_LOST` 알림은 켜져 있으나 처리 코드 없음 | 인터럽트 지연 중 2개 이상 쌓이면 FIFO에 남아 다음 수신 때 1개씩 밀려 읽힘 — `GetRxFifoFillLevel` 루프로 비우는 방식 검토 |
| 7 | CAN | 조향/구동 TPDO 8바이트 복사(파싱)가 IRQ 차단 없이 수행 (SDO 응답만 차단) | 드물게 위치·속도 값이 섞일 수 있음 |
| 8 | 구조 | 파싱 단계가 Active 함수 호출 : `Initialize_CANOPEN_xx_yy()` → `Reset_Active_…()`, 시험 명령 → `Ctrl_Home_CANOPEN_STR_FL()` | 계층 규칙 예외 (시험 명령은 삭제 예정) |
| 9 | 설정 | CAN1 필터 0x010~0x7FF 는 시험 명령용 (주석 : 삭제 시 0x100 복원) | 시험 명령 삭제 시 함께 정리 |
| 10 | 실측 | 조향 중앙 보정/방향/체배, 구동 바퀴 외경/장착 방향/홀 카운트 | "실차 확인 필요" 상태 |
| 11 | CAN2/3 (EPB) | NVIC는 `FDCAN2_IT1` / `FDCAN3_IT1` 만 켜져 있고 `HAL_FDCAN_ConfigInterruptLines()` 호출이 없음 → RX FIFO0 알림은 기본 인터럽트 라인 0(IT0)으로 나가는데 IT0은 NVIC 비활성 | EPB 수신 인터럽트가 발생하지 않을 가능성 — 실기 확인 필요 (조향/구동 CAN1은 IT0 사용으로 해당 없음) |
