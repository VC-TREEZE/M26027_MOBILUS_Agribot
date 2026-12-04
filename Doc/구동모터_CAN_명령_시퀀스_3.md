# 구동모터 CAN 제어 시퀀스

| 항목 | 내용 |
|---|---|
| 대상 | 구동모터 드라이버 AKELC AQMD6030BLS-E2 (DC 9~60V, 정격 25A / 최대 30A, 홀센서 BLDC), 4채널 (FL / FR / RL / RR) |
| 기구 상수 | 모터 극수 $P = 20$, 감속비 $G = 5:1$ (`power1.png` PC 설정 실측 확정) |
| 제어기 | STM32G4, CAN (FDCAN, 500kbps, 11비트 표준 ID) — 조향(`ID 1~4`)과 단일 버스 통합 또는 분리 운용 가능 |
| 근거 | 구동 드라이버 매뉴얼(중문/번역본), `20261113_M26027_구동모터_CAN통신정리.docx`, `power1.png` / `power 3.png`, `M26027_Power_CANopen_4CH_N5to8.dbc` |
| 펌웨어 | `CANOPEN_PWR (Active)`, `CANOPEN_PWR (Parsing)`, `tz_can_CANOPEN_PWR` (조향 `CANOPEN_STR` 아키텍처 준용) |
| 상태 | **벤치 검증 진행 중 (`v0.4`)**. 확인 완료된 실측 결과를 9장에 기록하며 펌웨어에 확정 반영한다 |

### 개정 이력

| 버전 | 날짜 | 내용 |
|---|---|---|
| 0.1 | 2026-11-13 | 구동모터 CANopen 통신 정리 초안 (docx 정리) |
| 0.2 | 2026-11-25 | 조향 시퀀스(`v0.3`) 기준 재정리: 부팅 Init(PDO + 초기 최대속도), 속도(`0x01`)·토크(`0x02`) 무충격 전환, 외부 리모컨 입력·이력 처리 함수 추가 |
| 0.3 | 2026-11-26 | 채널 1~4(FL/FR/RL/RR) 노드 ID를 `1~4` → **`5~8`**로 변경 (조향 `1~4`와 ID 충돌 방지), DIP 스위치 및 COB-ID 테이블 갱신 |
| 0.4 | 2026-12-04 | 벤치 검증 반영: `0x2008`(최대속도) SDO 쓰기를 16bit(`2B`) → **32bit(`23`)**로 수정 (`2B` 송신 시 `0x06070010` Abort 실측 확인), `0x2102`(32bit) TPDO1 매핑 정상 응답 확인 |

### 목차

1. [한 장 요약](#1-한-장-요약)
2. [공통 규칙](#2-공통-규칙)
3. [최초 1회 설정 (펌웨어 제외 — DIP 스위치 및 사전 설정)](#3-최초-1회-설정-펌웨어-제외--dip-스위치-및-사전-설정)
4. [부팅 시퀀스 (Init)](#4-부팅-시퀀스-init)
5. [실시간 제어 시퀀스 (리모컨 입력·이력 처리 및 속도/토크 전환)](#5-실시간-제어-시퀀스-리모컨-입력이력-처리-및-속도토크-전환)
6. [통신 감시와 복구](#6-통신-감시와-복구)
7. [피드백 (TPDO1 / TPDO2 / TPDO3)](#7-피드백-tpdo1--tpdo2--tpdo3)
8. [펌웨어 타이밍 및 제어 상수](#8-펌웨어-타이밍-및-제어-상수)
9. [벤치 / 실차 확인 항목과 결과 기록](#9-벤치--실차-확인-항목과-결과-기록)
10. [부록: 단위 환산, 프레임 예제, 실시간 제어 함수 코드](#10-부록-단위-환산-프레임-예제-실시간-제어-함수-코드)

---

## 1. 한 장 요약

채널(CH1~CH4: FL/FR/RL/RR)마다 아래 상태 흐름을 독립적으로 수행한다. `N` = 노드 ID (**CH1 FL=5, CH2 FR=6, CH3 RL=7, CH4 RR=8**).

```
 [전원 ON]  (※ DIP SW8=ON, SW1~7=노드 ID 5~8, CANopen 모드 0x0120=1 사전 저장 완료 전제)
     │
     ▼
 ① 통신 대기 ──── 0x700+N (0x705~0x708, Boot-up 00 / Heartbeat) 수신 → IS_READY
     │            미수신 2000ms마다 NMT Reset Comm (0x000: 82 N) 재요청
     │ 500ms 지연
     ▼
 ② NMT Pre-Op ─── 0x000: 80 N  (응답 없음, 50ms 대기)
     ▼
 ③ SDO 설정 ───── 0x600+N → 0x580+N  44건 (감시 OFF / 정지 모드 / TPDO1·2·3 / RPDO1·2)
     │            각 100ms 대기, 무응답 재시도 2회 → 실패 시 ①부터 다시
     ▼
 ④ 초기 파라미터 ─ SDO 최대속도(0x2008) [23, 32bit 쓰기] / 가속(0x2006) / 감속(0x2007)
     ▼
 ⑤ NMT Operational ─ 0x000: 01 N → 1000ms 안에 TPDO1(0x180+N) + TPDO2(0x280+N) + TPDO3(0x380+N) 수신
     │            미수신 시 NMT 재송신 2회 → 실패 시 ①부터 다시
     ▼
 [Ready]  IS_Ready = true  (TPDO 1000ms 끊기면 지령 이력 초기화 후 ①부터 재초기화)
     │
     ▼
 ⑥ 실시간 제어 ── [외부 리모컨 입력 & 지령 이력 처리 함수]
     │            ├─ 모드 전환 감지 (속도 0x01 ↔ 토크 0x02): 현재 피드백(속도/전류)을 초기값으로 시드(무충격 전환)
     │            ├─ 방향 반전 보호: 주행 중 정↔역 부호 반전 시 감속(0 지령) 후 정지 확인 뒤 반전 허용
     │            ├─ 토크 모드(0x02): SW 전류 램프(CurrentRate) + SW 과속 제한(TPDO1 속도 감시) 적용
     │            └─ RPDO1(0x200+N) 송신 → TPDO3 B2(모드 에코) 확인, 값 변경 시 최소 10ms / 유지 시 100ms 재송신
     ▼
 ⑦ 정지 ───────── RPDO1: 10 정상정지 / 11 비상제동(6A) / 12 자유정지 → TPDO3 B2 모드 확인
```

### 단계별 송신 / 수신 / 대기 요약

| 단계 | 송신 (CAN ID : 데이터) | 기대 수신 | 대기 / 주기 | 재시도 | 실패 처리 |
|---|---|---|---|---|---|
| ① 통신 대기 | (미수신 시) `0x000 : 82 N` | `0x705~0x708 : 00` 또는 Heartbeat | 수신 후 500ms | 2000ms 주기 반복 | 계속 대기 |
| ② Pre-Op | `0x000 : 80 N` | 없음 (Heartbeat `7F`) | 50ms | - | - |
| ③ SDO 설정 | `0x605~0x608 : 2F/2B/23 ..` ×44 | `0x585~0x588 : 60 ..` | 건당 응답 대기 100ms | 무응답 2회 | 3회 무응답 → ① / Abort(`80`) → 기록 후 다음 항목 |
| ④ 초기 파라미터 | `0x605~0x608 : 23 08 20 00 ..` 등 | `0x585~0x588 : 60 ..` | 100ms | 2회 | ③과 같음 (`0x2008`은 반드시 **`23` 32bit** 사용) |
| ⑤ Operational | `0x000 : 01 N` | TPDO1 + TPDO2 + TPDO3 모두 | 1000ms | 2회 (NMT 재송신) | → ① |
| 감시 (Ready 후) | - | TPDO1 / TPDO2 / TPDO3 | 1000ms 무수신 | - | 지령 이력 리셋 및 채널 재초기화 → ① |
| ⑥ 모드 전환 | `0x205~0x208 : 01/02 vv vv 00 ..` | TPDO3 B2 = `01` 또는 `02` | 200ms | 2회 | 에러 `MODE_SET` |
| ⑥ 지령 갱신 | `0x205~0x208 : 01/02 vv vv 00 ..` | TPDO1 속도 / TPDO2 전류 | 최소 10ms, 유지 시 100ms 재송신 | - | - |
| ⑦ 정지 | `0x205~0x208 : 10/11/12 00 ..` | TPDO3 B2 = 해당 모드 | 200ms | 2회 | 에러 `MODE_SET` |
| 제한값 변경 | `0x305~0x308 : acc acc dec dec max max` (DLC 6) | 없음 | 값 변경 시 1회 | - | - |

---

## 2. 공통 규칙

| 항목 | 내용 |
|---|---|
| 통신 | CAN 2.0A 11비트 표준 ID, 500kbps, CANopen 모드 (CiA 301 제한 지원, CiA 402 미지원) |
| 노드 ID `N` | **CH1(FL)=5, CH2(FR)=6, CH3(RL)=7, CH4(RR)=8** (조향모터 `1~4`와 ID 대역을 분리하여 전방향 모듈 내부 CAN 병렬 결선 시에도 충돌 없음) |
| 바이트 순서 | 다중 바이트 값은 하위 바이트 먼저 (리틀 엔디언) |
| SDO 쓰기/읽기 | 요청 `0x600+N`, 응답 `0x580+N`, DLC 8. 채널당 SDO는 한 번에 1건만 진행 |
| 드라이버 레지스터 접근 | 객체 인덱스 = `0x4000 + Modbus 레지스터 주소`, 서브 0, 2바이트 쓰기(`2B`) |
| 제어 모드 | 속도 폐루프(`0x01`) 및 토크(전류) 제어(`0x02`) 실시간 전환 (원점 복귀 불필요) |
| 바퀴 회전 방향 보정 | 드라이버 내부에 회전 반전 설정이 없으므로 펌웨어 상수 `MOT_DIR[4]` (`+1` 또는 `-1`)를 지령과 피드백에 곱해 좌·우측 바퀴 전진 방향을 통일 |
| 하드웨어 전기 절연 | `AQMD6030BLS-E2`는 **CAN 통신 비절연** 구조이므로 제어기 보드 측에 절연형 CAN 트랜시버 사용 필수 |

### 채널별 CAN COB-ID 전체 매핑 (`N = 5~8`)

| 채널 | 위치 | 노드 ID | RPDO1 (운전지령) | RPDO2 (가감속) | TPDO1 (위치/속도) | TPDO2 (전류) | TPDO3 (상태) | EMCY | Heartbeat | SDO Req / Res |
|---|---|---|---|---|---|---|---|---|---|---|
| **CH1** | **FL** | **5** | `0x205` | `0x305` | `0x185` | `0x285` | `0x385` | `0x085` | `0x705` | `0x605` / `0x585` |
| **CH2** | **FR** | **6** | `0x206` | `0x306` | `0x186` | `0x286` | `0x386` | `0x086` | `0x706` | `0x606` / `0x586` |
| **CH3** | **RL** | **7** | `0x207` | `0x307` | `0x187` | `0x287` | `0x387` | `0x087` | `0x707` | `0x607` / `0x587` |
| **CH4** | **RR** | **8** | `0x208` | `0x308` | `0x188` | `0x288` | `0x388` | `0x088` | `0x708` | `0x608` / `0x588` |

* **공통 전역 메시지**: `0x000` NMT (`[명령, 노드ID]`, `00`은 전체 노드), `0x080` SYNC (미사용), `0x77F` 마스터 Heartbeat (미사용).

---

## 3. 최초 1회 설정 (펌웨어 제외 — DIP 스위치 및 사전 설정)

> 아래 설정은 출하 상태에서 본체 DIP 스위치 및 PC/CAN 툴로 한 번만 수행하며, **STM32 펌웨어는 부팅 시퀀스(4장)부터 실행**한다.

### 3.1 하드웨어 DIP 스위치 설정 (`AQMD6030BLS-E2`)

구동 드라이버는 본체 측면의 **8핀 DIP 스위치**로 통신 모드와 노드 ID를 결정한다.
* **SW8 = ON**: RS485 / CAN 통신 제어 모드 활성화 (OFF 시 포트/아날로그 모드)
* **SW1 ~ SW7 = 노드 ID (`이진수 합 + 1` 공식, `0x0121 = 0` 기준: SW1=+1, SW2=+2, SW3=+4, SW4=+8, 전부 ON 금지)**

| 채널 | 위치 | 노드 ID | SW1 (+1) | SW2 (+2) | SW3 (+4) | SW4~7 | SW8 (통신모드) |
|---|---|---|---|---|---|---|---|
| **CH1** | **FL** | **5** (`4+1`) | OFF | OFF | **ON** | OFF | **ON** |
| **CH2** | **FR** | **6** (`1+4+1`) | **ON** | OFF | **ON** | OFF | **ON** |
| **CH3** | **RL** | **7** (`2+4+1`) | OFF | **ON** | **ON** | OFF | **ON** |
| **CH4** | **RR** | **8** (`1+2+4+1`) | **ON** | **ON** | **ON** | OFF | **ON** |

### 3.2 CANopen 모드 활성화 및 저장 (PC/CAN 툴 1회 실행)

DIP 스위치로 각 채널 노드 ID(`5~8`)를 설정한 뒤, 해당 `0x605~0x608` 주소로 아래 SDO를 1회 송신·저장한다.

| No | 명칭 | CAN ID (`N=5~8`) | 송신 (DLC 8) | 정상 응답 | 내용 |
|---|---|---|---|---|---|
| 1 | SET_COMM_MODE | `0x600+N` | `2B 20 41 00 01 00 00 00` | `60 20 41 00 ..` | 통신 모드 = CANopen (`0x0120 = 1`) |
| 2 | SET_AUTO_START | `0x600+N` | `2B 28 41 00 00 00 00 00` | `60 28 41 00 ..` | 부팅 후 Pre-Op 대기 (`0x0128 = 0`) |
| 3 | SET_HEARTBEAT | `0x600+N` | `2B 29 41 00 64 00 00 00` | `60 29 41 00 ..` | 하트비트 100ms (`0x0129 = 100`) |
| 4 | SAVE_CAN | `0x600+N` | `2B E0 41 00 01 00 00 00` | `60 E0 41 00 ..` | CAN 설정 저장 (`0x01E0`), 응답 후 500ms 대기 |
| 5 | SAVE_CANOPEN | `0x600+N` | `2B E8 41 00 01 00 00 00` | `60 E8 41 00 ..` | CANopen 설정 저장 (`0x01E8`), 응답 후 500ms 대기 |
| 6 | POWER_CYCLE | - | - | - | **전원 OFF → ON** (재투입 후 `0x705~0x708 : 00` 수신 확인) |

### 3.3 PC 프로그램 확인 세팅값 (`power1.png`, `power 3.png` 실측 기준)

PC 툴(USB-RS485, `9600bps, 무패리티, 2스톱비트` 또는 `짝수패리티, 1스톱비트`)로 모터 파라미터 학습 완료 상태.

| 항목 | 설정값 | 비고 |
|---|---|---|
| 모터 극수 / 감속비 | **20극** / **5:1** | 모터 상순 학습 완료 (`06 04 05 01 03 02`), 속도 ×10 해제 |
| 정격 / 최대 부하전류 | **24.50 A / 24.50 A** | 전류 배증: 2배 출력 3초 허용 |
| 최대 제동 / 자가잠금 전류 | **6.00 A / 3.00 A** | 내부 제동저항 역토크 제동 (기계 브레이크 없음) |
| 기본 최대 속도 / 가감속 | **2000.0 Hz / 800.0 Hz/s** | 모터 2000 RPM / 바퀴 400 RPM 상한 (부팅 시 SDO로 상한 재설정) |
| 보호 임계값 | 과열 105℃ / 과전압 62.0V / 과전류 80.0A | 홀센서 오류 100ms 지속 시 차단 |

---

## 4. 부팅 시퀀스 (Init)

> 전원 ON 또는 통신 재초기화마다 채널별(`N = 5~8`)로 실행한다. 조향 드라이버와 달리 **부팅 시 원점 복귀가 필요 없으며**, Init 완료 즉시 속도/토크 제어 지령을 받을 수 있다.

### 4.1 순서

| No | 단계 (STEP) | CAN ID | 송신 | 수신 / 대기 | 완료 조건 / 실패 처리 |
|---|---|---|---|---|---|
| 1 | `BOOT_WAIT` | `0x000` | (미수신 시) `82 N` | `0x700+N` 아무 상태값 | 수신 → `IS_READY`, **500ms 지연** 후 2번. 미수신 시 2000ms마다 `82 N`(Reset Comm) |
| 2 | `NMT_PRE_OPERATION` | `0x000` | `80 N` | 응답 없음, **50ms 대기** | Tx FIFO 여유 없으면 다음 루프 재송신 |
| 3 | `SDO_TABLE` | `0x600+N` | 4.2절 44건 | `0x580+N : 60 ..` | 건당 100ms, 무응답 재시도 2회 → 실패 시 1번 (`INIT_SDO_TIMEOUT`). Abort → 기록 후 다음 진행 |
| 4 | `PARAM` | `0x600+N` | 4.3절 3~4건 | `60 ..` | 초기 **최대속도(`0x2008`, `23` 32bit 쓰기)**, 가속(`0x2006`), 감속(`0x2007`) 설정 |
| 5 | `NMT_OPERATION` | `0x000` | `01 N` | Heartbeat `05` | 송신 직전 TPDO1·2·3 수신 카운터 저장 |
| 6 | `OPERATION_WAIT` | - | - | TPDO1 + TPDO2 + TPDO3 모두 | **1000ms** 안에 3종 모두 수신 시 완료. 미수신 시 5번 재송신(최대 2회) → 실패 시 1번 |
| 7 | `END` | - | - | - | `IS_SET_MOT_INIT = true` → `IS_Ready = true`, 지령 이력(`PWR_CMD_HISTORY`) 초기화 |

### 4.2 SDO 설정 테이블 (Pre-Op, 44건)

**감시 OFF / 안전 초기 모드 (4건)**

| 송신 (`0x605~0x608`) | 정상 응답 | 내용 |
|---|---|---|
| `23 16 10 01 00 00 00 00` | `60 16 10 01 ..` | `0x1016` 마스터 하트비트 감시 OFF |
| `23 06 10 00 00 00 00 00` | `60 06 10 00 ..` | `0x1006` SYNC 감시 OFF |
| `2B 95 40 00 00 00 00 00` | `60 95 40 00 ..` | `0x4095` 통신 단절 정지 시간 = 0 (OFF) |
| `2F 00 20 00 10 00 00 00` | `60 00 20 00 ..` | `0x2000` 제어 모드 = 정상 정지 (`0x10`) |

**채널별 PDO COB-ID 리틀 엔디언 값 (`N = 5~8`)**

| PDO | CH1 FL (`N=5`) | CH2 FR (`N=6`) | CH3 RL (`N=7`) | CH4 RR (`N=8`) |
|---|---|---|---|---|
| TPDO1 (`0x180+N`) | `85 01 00 00` | `86 01 00 00` | `87 01 00 00` | `88 01 00 00` |
| TPDO2 (`0x280+N`) | `85 02 00 00` | `86 02 00 00` | `87 02 00 00` | `88 02 00 00` |
| TPDO3 (`0x380+N`) | `85 03 00 00` | `86 03 00 00` | `87 03 00 00` | `88 03 00 00` |
| RPDO1 (`0x200+N`) | `05 02 00 00` | `06 02 00 00` | `07 02 00 00` | `08 02 00 00` |
| RPDO2 (`0x300+N`) | `05 03 00 00` | `06 03 00 00` | `07 03 00 00` | `08 03 00 00` |

아래 `<COB>`는 위 표의 값, `<COB|80>`은 마지막 바이트를 `80`으로 바꾼 정지(Invalid) 값이다 (예: `N=5` TPDO1 정지 = `85 01 00 80`).

**TPDO1 (`0x185~0x188`): 위치(4) / 정류주파수 속도(4), 10ms — 8건**

| 송신 (`0x605~0x608`) | 내용 |
|---|---|
| `23 00 18 01 <COB\|80>` | PDO 정지 |
| `2F 00 1A 00 00 00 00 00` | 매핑 해제 |
| `23 00 1A 01 20 00 05 21` | `0x2105` 모터 홀 위치 카운트 (`int32`, 32bit) |
| `23 00 1A 02 20 00 02 21` | `0x2102` 정류 주파수 `0.1Hz` (`int32`, 32bit — *실기 `60` 응답 확인 완료*) |
| `2F 00 1A 00 02 00 00 00` | 매핑 2개 활성 |
| `2F 00 18 02 FF 00 00 00` | 전송 타입 255 (비동기 주기) |
| `2B 00 18 05 0A 00 00 00` | 이벤트 주기 10ms (`0x000A`) |
| `23 00 18 01 <COB>` | PDO 시작 |

**TPDO2 (`0x285~0x288`): 상전류(2) / 전원전류(2), 10ms — 8건**

| 송신 (`0x605~0x608`) | 내용 |
|---|---|
| `23 01 18 01 <COB\|80>` | PDO 정지 |
| `2F 01 1A 00 00 00 00 00` | 매핑 해제 |
| `23 01 1A 01 10 00 00 21` | `0x2100` 모터 상전류 `0.01A` (`uint16`, 부호 없음) |
| `23 01 1A 02 10 00 0C 21` | `0x210C` 전원(배터리) 전류 `0.01A` (`uint16`, 부호 없음) |
| `2F 01 1A 00 02 00 00 00` | 매핑 2개 활성 |
| `2F 01 18 02 FF 00 00 00` | 전송 타입 255 |
| `2B 01 18 05 0A 00 00 00` | 이벤트 주기 10ms (`0x000A`) |
| `23 01 18 01 <COB>` | PDO 시작 |

**TPDO3 (`0x385~0x388`): 고장(1) / 스톨(1) / 제어모드 에코(1) / 오류레지스터(1), 50ms — 10건**

| 송신 (`0x605~0x608`) | 내용 |
|---|---|
| `23 02 18 01 <COB\|80>` | PDO 정지 |
| `2F 02 1A 00 00 00 00 00` | 매핑 해제 |
| `23 02 1A 01 08 00 12 21` | `0x2112` 고장 상태 코드 (`uint8`) |
| `23 02 1A 02 08 00 11 21` | `0x2111` 스톨 상태 (`uint8`) |
| `23 02 1A 03 08 00 00 20` | `0x2000` 현재 제어 모드 에코 (`uint8` — 모드 전환 확인용) |
| `23 02 1A 04 08 00 01 10` | `0x1001` 오류 레지스터 (`uint8`) |
| `2F 02 1A 00 04 00 00 00` | 매핑 4개 활성 |
| `2F 02 18 02 FF 00 00 00` | 전송 타입 255 |
| `2B 02 18 05 32 00 00 00` | 이벤트 주기 50ms (`0x0032`) |
| `23 02 18 01 <COB>` | PDO 시작 |

**RPDO1 (`0x205~0x208`): 모드(1) / 지령값(2) / 위치기준(1) / 목표위치(4) — 9건**

| 송신 (`0x605~0x608`) | 내용 |
|---|---|
| `23 00 14 01 <COB\|80>` | PDO 정지 |
| `2F 00 16 00 00 00 00 00` | 매핑 해제 |
| `23 00 16 01 08 00 00 20` | `0x2000` 제어 모드 (`01` 속도 / `02` 토크 / `10~12` 정지) |
| `23 00 16 02 10 00 01 20` | `0x2001` 지령값 (`int16`: 속도 `0.1Hz` 또는 토크 `0.01A`) |
| `23 00 16 03 08 00 02 20` | `0x2002` 위치 기준 (`00` 고정, 속도/토크 모드 미사용) |
| `23 00 16 04 20 00 03 20` | `0x2003` 목표 위치 (`00000000` 고정, 속도/토크 모드 미사용) |
| `2F 00 16 00 04 00 00 00` | 매핑 4개 활성 |
| `2F 00 14 02 FF 00 00 00` | 수신 즉시 적용 |
| `23 00 14 01 <COB>` | PDO 시작 |

**RPDO2 (`0x305~0x308`): 가속(2) / 감속(2) / 최대속도(2) — 8건**

| 송신 (`0x605~0x608`) | 내용 |
|---|---|
| `23 01 14 01 <COB\|80>` | PDO 정지 |
| `2F 01 16 00 00 00 00 00` | 매핑 해제 |
| `23 01 16 01 10 00 06 20` | `0x2006` 가속도 (`0.1Hz/s`, 16bit) |
| `23 01 16 02 10 00 07 20` | `0x2007` 감속도 (`0.1Hz/s`, 16bit) |
| `23 01 16 03 10 00 08 20` | `0x2008` 최대 속도 (`0.1Hz`, 16bit) |
| `2F 01 16 00 03 00 00 00` | 매핑 3개 활성 |
| `2F 01 14 02 FF 00 00 00` | 수신 즉시 적용 |
| `23 01 14 01 <COB>` | PDO 시작 |

### 4.3 초기 운전 파라미터 SDO (`PARAM`, 3~4건)

> **주의**: `0x2008`(최대속도)은 실기 테스트 결과 **32비트(4바이트) 객체**로 동작하므로 반드시 **`23`**으로 송신해야 한다 (`2B` 송신 시 `0x06070010` 길이 불일치 Abort 발생).

| 송신 (`0x605~0x608`) | 정상 응답 | 내용 (기본 설계값) |
|---|---|---|
| `23 08 20 00 98 3A 00 00` | `60 08 20 00 ..` | `0x2008` **초기 최대 속도** `15000` (`1500.0 Hz` = 모터 1500 RPM / 바퀴 300 RPM, **32bit `23` 쓰기 실측 확정**) |
| `2B 06 20 00 40 1F 00 00` | `60 06 20 00 ..` | `0x2006` 가속도 `8000` (`800.0 Hz/s` = 바퀴 160 RPM/s — *실기 `0x06070010` 시 `23` 사용*) |
| `2B 07 20 00 40 1F 00 00` | `60 07 20 00 ..` | `0x2007` 감속도 `8000` (`800.0 Hz/s` = 바퀴 160 RPM/s — *실기 `0x06070010` 시 `23` 사용*) |
| `2B 87 40 00 <lo> <hi> 00 00` | `60 87 40 00 ..` | `0x4087` 최대 부하전류 `0.01A` (**기본값 0 → 송신 생략**, PC 설정 24.50A 유지) |

---

## 5. 실시간 제어 시퀀스 (리모컨 입력·이력 처리 및 속도/토크 전환)

> 전제: `IS_Ready_CANOPEN_PWR_XX() == true`. 외부 리모컨(조이스틱/스위치)으로부터 **목표 제어 모드(`SPEED` / `TORQUE`)**와 **정규화 입력값(`-1000 ~ +1000`)**이 주기적으로 입력된다.

### 5.1 RPDO1 공통 프레임 구조 (`0x205~0x208`, DLC 8)

| B0 (`0x2000`) | B1~B2 (`0x2001`, `int16`) | B3 (`0x2002`) | B4~B7 (`0x2003`) |
|---|---|---|---|
| `01` 속도 / `02` 토크 / `10` 정상정지 / `11` 비상제동 / `12` 자유정지 | 속도 모드: 목표 주파수 (`0.1Hz`)<br>토크 모드: 목표 상전류 (`0.01A`) | `00` 고정 | `00 00 00 00` 고정 |

### 5.2 외부 리모컨 입력 및 지령 이력 처리 파이프라인

실시간 제어 함수(`Ctrl_Process_Remote_CANOPEN_PWR`)는 매 제어 루프(권장 **10ms 주기**)마다 **이전 루프의 지령 이력(`PWR_CMD_HISTORY_t`)**과 **현재 TPDO 피드백**을 비교하여 아래 5단계를 순서대로 수행한다.

1. **입력 데드밴드 및 스케일링 (Input Conditioning)**
   * 리모컨 원시 입력(`raw_input`, `-1000 ~ +1000`)의 절댓값이 데드밴드(`CANOPEN_PWR_REMOTE_DEADBAND`, 기본 `30` = 3%) 미만이면 목표값을 `0`으로 처리한다.
   * 유효 입력은 선택된 모드에 따라 물리 단위로 변환하고 채널 방향 상수 `MOT_DIR[ch]` (`+1` 또는 `-1`)를 곱한다:
     * **속도 모드(`0x01`)**: `target_val = (int16_t)(norm * max_speed_01hz / 1000) * MOT_DIR[ch]`
     * **토크 모드(`0x02`)**: `target_val = (int16_t)(norm * max_torque_001a / 1000) * MOT_DIR[ch]`

2. **모드 전환 감지 및 무충격 전환 이력 처리 (Bumpless Mode Transfer)**
   * 리모컨 모드 스위치 변경으로 `req_mode != hist.active_mode`가 감지되면, 급격한 토크/속도 단차를 막기 위해 **전환 직전의 실제 피드백을 새 모드의 첫 번째 지령 이력(`hist.cmd_val`)으로 시드(Seed)**한다:
     * **속도(`0x01`) → 토크(`0x02`) 전환 시**: 현재 `TPDO2` 상전류(`current_001a`)에 현재 회전 방향 부호(`sign(TPDO1.speed_01hz)` 또는 `sign(hist.cmd_val)`)를 부여한 값을 `hist.cmd_val`에 대입한 뒤 1회 즉시 송신하고, 다음 루프부터 리모컨 목표 전류로 램프 이동한다.
     * **토크(`0x02`) → 속도(`0x01`) 전환 시**: 현재 `TPDO1` 정류주파수(`speed_01hz`)를 `hist.cmd_val`에 대입한 뒤 1회 즉시 송신하고, 다음 루프부터 리모컨 목표 속도로 이동한다.
   * 모드 전환 후 **200ms(`MODE_SET_WAIT_MS`)** 이내에 `TPDO3 B2`가 요청 모드와 일치하는지 확인하며, 불일치 시 최대 **2회(`MODE_SET_RETRY`)** 재송신한다.

3. **주행 중 정↔역회전 방향 반전 보호 (Zero-Crossing Guard)**
   * 현재 목표(`target_val`)의 부호와 실제 회전속도(`TPDO1.speed_01hz`)의 부호가 반대이고 `|TPDO1.speed_01hz| > ZERO_CROSS_THRESH_01HZ` (기본 `50` = `5.0 Hz`, 바퀴 1 RPM)인 동안에는 **내부 지령을 `0`으로 강제 클램프**하여 감속 정지시킨다.
   * 속도가 `ZERO_CROSS_THRESH_01HZ` 이하로 떨어진 것이 확인된 루프부터 반대 방향 목표값 추종을 허용한다.

4. **토크 모드(`0x02`) 전용 SW 램프 및 SW 과속 보호**
   * **SW 토크 램프**: 경과 시간 `dt_ms`와 변화율 상수 `CurrentRate` (`0.01A/s`)를 이용해 `hist.cmd_val`을 단계적으로 증감시킨다 (`step = CurrentRate * dt_ms / 1000`).
   * **SW 과속 제한(Overspeed Limiter)**: 무부하/슬립 시 토크 제어로 인한 폭주를 방지하기 위해 `|TPDO1.speed_01hz| > max_speed_01hz`가 되면 상한 초과 방향 구동 전류를 `0`으로 차단한다.

5. **송신 주기 및 이력 갱신 (`RPDO1` Transmission)**
   * 최종 산출된 `(req_mode, cmd_val)`이 이전 송신 이력(`hist.last_tx_mode`, `hist.last_tx_val`)과 다르면 **최소 10ms(`RPDO_MIN_PERIOD_MS`)** 간격으로 즉시 송신한다.
   * 값이 동일하더라도 통신 생존 유지를 위해 **100ms(`RPDO_REFRESH_MS`)**마다 주기 재송신하고 `hist` 구조체를 갱신한다.

---

## 6. 통신 감시와 복구

| 상황 | 감지 | 처리 | 이후 |
|---|---|---|---|
| 전원 투입 / Boot-up 놓침 | `0x705~0x708` 미수신 | 2000ms마다 `82 N` (Reset Comm) | Boot-up 수신 시 Init |
| Init 중 SDO 무응답 | 100ms × 3회 | `IS_READY = false`, `INIT_SDO_TIMEOUT` | Heartbeat 재수신 시 Init 처음부터 |
| Operational 진입 실패 | TPDO1·2·3 중 1개라도 1000ms × 3회 미수신 | `INIT_OPERATIONAL` | Init 처음부터 |
| 운전 중 통신 단절 | TPDO1·2·3 모두 **1000ms** 미수신 | 채널 상태 및 `PWR_CMD_HISTORY` 안전 초기화(지령 0) | Init 재수행 |
| 드라이버 고장 / 스톨 | `TPDO3 B0(fault)` 또는 `B1(stall)` ≠ 0 | 해당 채널 지령을 `0`으로 리셋, 상위 VCU에 고장 보고 | 지령 `0` 또는 정지 모드(`0x10`) 송신으로 해제 |
| 비절연 GND 노이즈 주의 | CAN 에러 프레임 증가 / Bus-Off | STM32 FDCAN Bus-Off 자동 복구 활성화 + 절연 트랜시버 적용 | - |

---

## 7. 피드백 (TPDO1 / TPDO2 / TPDO3)

### TPDO1 (`0x185~0x188`, 10ms)

| 바이트 | 내용 | 펌웨어 필드 | 비고 |
|---|---|---|---|
| B0~B3 | 모터 홀 위치 카운트 (`int32`) | `tpdo1.CMD.pos_cnt` | 주행 거리 적산(Odometry)용 |
| B4~B7 | 정류 주파수 `0.1Hz` (`int32`, 부호 있음) | `tpdo1.CMD.speed_01hz` | 바퀴 RPM = `speed_01hz * 0.02 * MOT_DIR[ch]` |

### TPDO2 (`0x285~0x288`, 10ms)

| 바이트 | 내용 | 펌웨어 필드 | 비고 |
|---|---|---|---|
| B0~B1 | 모터 상전류 `0.01A` (`uint16`, **부호 없음**) | `tpdo2.CMD.phase_curr_001a` | 토크 모드 무충격 전환 시 지령/속도 부호와 결합해 방향 판별 |
| B2~B3 | 전원(배터리) 전류 `0.01A` (`uint16`, **부호 없음**) | `tpdo2.CMD.bus_curr_001a` | 배터리 소비전력 모니터링용 |

### TPDO3 (`0x385~0x388`, 50ms)

| 바이트 | 내용 | 펌웨어 필드 | 비고 |
|---|---|---|---|
| B0 | 고장 코드 (`uint8`) | `tpdo3.CMD.fault` | `0` 정상 / `2` 스톨 / `6` 과전류 / `7` 과열 / `8` 과전압 / `9` 저전압 / `10` 단락·제동 |
| B1 | 스톨 상태 (`uint8`) | `tpdo3.CMD.stall` | `0` 없음 / `1` 정회전 스톨 / `2` 역회전 스톨 |
| B2 | 현재 제어 모드 에코 (`uint8`) | `tpdo3.CMD.mode` | `01` 속도 / `02` 토크 / `10` 정상정지 / `11` 비상제동 |
| B3 | 오류 레지스터 `0x1001` (`uint8`) | `tpdo3.CMD.err_register` | `0` 정상 |

---

## 8. 펌웨어 타이밍 및 제어 상수

위치: `CANOPEN_PWR_common.h`

| 분류 | 상수 | 설계값 | 의미 |
|---|---|---|---|
| 부팅 | `CANOPEN_PWR_INIT_DELAY_MS` | 500 ms | Heartbeat 수신 후 Init 시작 지연 |
| 부팅 | `CANOPEN_PWR_BOOTUP_RETRY_MS` | 2000 ms | Heartbeat 미수신 시 Reset Comm 재요청 주기 |
| 부팅 | `CANOPEN_PWR_NMT_WAIT_MS` | 50 ms | NMT 송신 후 대기 |
| 부팅 | `CANOPEN_PWR_OPERATIONAL_WAIT_MS` | 1000 ms | Operational 후 TPDO1·2·3 수신 대기 |
| SDO | `CANOPEN_PWR_SDO_TIMEOUT_MS` | 100 ms | SDO 응답 대기 (재시도 최대 2회) |
| PDO | `CANOPEN_PWR_TPDO1_EVENT_MS` | 10 ms | TPDO1 송신 주기 (위치·속도) |
| PDO | `CANOPEN_PWR_TPDO2_EVENT_MS` | 10 ms | TPDO2 송신 주기 (상전류·전원전류) |
| PDO | `CANOPEN_PWR_TPDO3_EVENT_MS` | 50 ms | TPDO3 송신 주기 (고장·스톨·모드 에코) |
| 감시 | `CANOPEN_PWR_PARSING_TIMEOUT_MS` | 1000 ms | 운전 중 TPDO 미수신 단절 판정 시간 |
| 모드 | `CANOPEN_PWR_MODE_SET_WAIT_MS` | 200 ms | 모드 전환(`01 ↔ 02`) 후 TPDO3 B2 에코 확인 대기 |
| 모드 | `CANOPEN_PWR_MODE_SET_RETRY` | 2 | 모드 전환 재시도 횟수 |
| 지령 | `CANOPEN_PWR_RPDO_MIN_PERIOD_MS` | 10 ms | RPDO1 최소 송신 간격 |
| 지령 | `CANOPEN_PWR_RPDO_REFRESH_MS` | 100 ms | 동일 지령 주기 재송신 간격 |
| 리모컨 | `CANOPEN_PWR_REMOTE_DEADBAND` | 30 (3.0%) | 리모컨 입력(`-1000~1000`) 중립 데드밴드 |
| 안전 | `CANOPEN_PWR_ZERO_CROSS_01HZ` | 50 (5.0 Hz) | 정↔역 방향 전환 허용 속도 임계값 (바퀴 1 RPM) |
| 초기값 | `CANOPEN_PWR_DEF_MAX_SPEED_01HZ` | 15000 (1500.0 Hz) | 부팅 시 `0x2008` 초기 최대 속도 (바퀴 300 RPM, **`23` 32bit 쓰기**) |
| 초기값 | `CANOPEN_PWR_DEF_ACC_01HZ_S` | 8000 (800.0 Hz/s) | 부팅 시 `0x2006` 가속도 |
| 초기값 | `CANOPEN_PWR_DEF_DEC_01HZ_S` | 8000 (800.0 Hz/s) | 부팅 시 `0x2007` 감속도 |
| 토크 | `CANOPEN_PWR_DEF_MAX_TORQUE_001A` | 1500 (15.00 A) | 리모컨 풀스케일(`1000`) 시 최대 토크 전류 지령 |
| 토크 | `CANOPEN_PWR_DEF_CURRENT_RATE` | 1000 (10.00 A/s) | 토크 모드 SW 전류 램프 변화율 |
| 토크 | `CANOPEN_PWR_RAMP_DT_MAX_MS` | 100 ms | 램프 계산 시 루프 간격 상한 |

---

## 9. 벤치 / 실차 확인 항목과 결과 기록

| No | 항목 | 설계값 | 실측 결과 | 펌웨어 반영 |
|---|---|---|---|---|
| P1 | DIP 스위치 노드 ID | **CH1 FL=5, CH2 FR=6, CH3 RL=7, CH4 RR=8** (SW8=ON) | **확인 완료** (`이진수합 + 1`, CH1 FL=5 `SW3+SW8=ON` 동작) | 확정 |
| P2 | `0x2102` TPDO1 속도 매핑 길이 | 32bit (`20 00 02 21`) vs 16bit (`10 00 02 21`) | **확인 완료** (`32bit` 매핑 `60` 정상 응답) | 확정 |
| P3 | `0x2008` 초기 최대속도 SDO 쓰기 길이 | 32bit (`23`) vs 16bit (`2B`) | **확인 완료** (`23` 32bit 쓰기 `60` 응답, 읽기 `43` 반환) | 확정 (`v0.4`) |
| P4 | `0x2006`·`0x2007` 가감속 SDO 쓰기 길이 | 16bit (`2B`) vs 32bit (`23`) | | |
| P5 | **토크 모드(`0x02`) 시 `0x2008` 상한 개입 여부** | 무부하 공중 회전 시 `0x2008`에서 속도 제한되는지 확인 | | |
| P6 | TPDO3 B2 모드 에코 (`01` / `02` / `10`) | 지령 모드와 동일 값 반환 | | |
| P7 | `MOT_DIR[4]` 바퀴 전진 방향 부호 | FL/FR/RL/RR 각 축 정회전 방향 확인 | | |
| T1 | 속도 ↔ 토크 무충격 전환 충격 여부 | 주행 중 `0x01 ↔ 0x02` 전환 시 울컥거림 측정 | | |
| T2 | 정↔역 방향 반전 보호 동작 | `ZERO_CROSS_01HZ = 50` 감속 후 반전 자연스러움 | | |
| T3 | 비상 제동(`0x11`) 제동 거리 / 전류 | `power1.png` 설정 `6.00A` 기준 정지 응답 확인 | | |

---

## 10. 부록: 단위 환산, 프레임 예제, 실시간 제어 함수 코드

### 10.1 단위 환산 공식 ($P = 20$, 감속비 $G = 5:1$)

* **정류주파수 지령값 $C$ (`0.1 Hz` 단위) ↔ 회전수**:
  $$\text{RPM}_{\text{motor}} = 0.1 \times C, \qquad \text{RPM}_{\text{wheel}} = 0.02 \times C$$
  $$C = \text{RPM}_{\text{motor}} \times 10 = \text{RPM}_{\text{wheel}} \times 50$$
* **차량 선속도 $v$ ($\text{m/s}$, 바퀴 외경 $D\,[\text{m}]$ 기준)**:
  $$v = \frac{\pi D \times \text{RPM}_{\text{wheel}}}{60} = \frac{\pi D \times 0.02 \times C}{60}$$
* **토크 지령값 $I_{\text{cmd}}$ (`0.01 A` 단위)**:
  $$I_{\text{cmd}} = I\,[\text{A}] \times 100 \quad (\text{예: } 5.50\,\text{A} \rightarrow 550 = \text{0x0226})$$

### 10.2 CAN 프레임 예제 (`CH1 FL, N=5` 기준)

| No | 동작 | 송신 ID | 송신 데이터 (DLC 8) | 비고 |
|---|---|---|---|---|
| 1 | 초기 최대속도 1500.0 Hz (바퀴 300 RPM) | `0x605` | `23 08 20 00 98 3A 00 00` | Init `PARAM` 단계 (**`23` 32bit 쓰기**) |
| 2 | 속도 모드 전진 500.0 Hz (바퀴 100 RPM) | `0x205` | `01 88 13 00 00 00 00 00` | `0x01` + `5000`(`0x1388`) |
| 3 | 속도 모드 후진 -250.0 Hz (바퀴 -50 RPM) | `0x205` | `01 3C F6 00 00 00 00 00` | `0x01` + `-2500`(`0xF63C`) |
| 4 | 토크 모드 전진 +4.50 A | `0x205` | `02 C2 01 00 00 00 00 00` | `0x02` + `450`(`0x01C2`) |
| 5 | 토크 모드 후진 -3.00 A | `0x205` | `02 D4 FE 00 00 00 00 00` | `0x02` + `-300`(`0xFED4`) |
| 6 | 정상 정지 (감속 정지) | `0x205` | `10 00 00 00 00 00 00 00` | 모드 `0x10` |
| 7 | 비상 제동 (역토크 전기제동) | `0x205` | `11 00 00 00 00 00 00 00` | 모드 `0x11` |

### 10.3 실시간 모드 전환 및 리모컨 입력·이력 처리 함수 (`C` 참조 구현)

```c
/* 채널별 노드 ID 매핑 (CH1:FL=5, CH2:FR=6, CH3:RL=7, CH4:RR=8) */
static const uint8_t PWR_NODE_ID[4] = { 5, 6, 7, 8 };

/* 제어 모드 정의 */
typedef enum {
    PWR_MODE_SPEED  = 0x01,   // 속도 폐루프 (0.1 Hz 단위)
    PWR_MODE_TORQUE = 0x02,   // 토크(전류) 제어 (0.01 A 단위)
    PWR_MODE_STOP   = 0x10,   // 정상 정지
    PWR_MODE_EMG    = 0x11    // 비상 제동
} PWR_DRV_MODE_e;

/* 채널별 지령 이력 및 상태 추적 구조체 */
typedef struct {
    PWR_DRV_MODE_e active_mode;     // 현재 활성화된 제어 모드 (0x01 / 0x02 / 0x10)
    int16_t        cmd_val;         // 현재 내부 램프/보정된 지령값 (0.1Hz 또는 0.01A)
    PWR_DRV_MODE_e last_tx_mode;    // 직전 CAN 송신 모드
    int16_t        last_tx_val;     // 직전 CAN 송신 지령값
    uint32_t       last_tx_tick;    // 직전 RPDO1 송신 시각 (ms)
    uint32_t       last_proc_tick;  // 직전 입력 처리 시각 (ms, dt 계산용)
    uint8_t        mode_sync_ok;    // TPDO3 B2 에코 일치 여부
} PWR_CMD_HISTORY_t;

static inline int16_t clamp_i16(int32_t v, int16_t lo, int16_t hi)
{
    if (v < lo) return lo;
    if (v > hi) return hi;
    return (int16_t)v;
}

/**
 * @brief  외부 리모컨 입력 및 지령 이력 기반 실시간 속도/토크 제어 처리 함수
 * @param  ch            채널 인덱스 (0:CH1_FL_N5, 1:CH2_FR_N6, 2:CH3_RL_N7, 3:CH4_RR_N8)
 * @param  req_mode      외부 리모컨 요청 모드 (PWR_MODE_SPEED 또는 PWR_MODE_TORQUE)
 * @param  remote_norm   외부 리모컨 정규화 입력 (-1000 ~ +1000, 전진 +, 후진 -)
 * @param  now_ms        현재 시스템 틱 (ms)
 */
void Ctrl_Process_Remote_CANOPEN_PWR(uint8_t ch, PWR_DRV_MODE_e req_mode, int16_t remote_norm, uint32_t now_ms)
{
    PWR_PROC_DATA_t   *p_drv  = &CANOPEN_PWR_PROC_DATA[ch];
    PWR_CMD_HISTORY_t *p_hist = &p_drv->cmd_hist;

    /* 0. Init 미완료 또는 통신 단절 시 이력 초기화 후 리턴 */
    if (!p_drv->IS_Ready) {
        p_hist->active_mode    = PWR_MODE_STOP;
        p_hist->cmd_val        = 0;
        p_hist->mode_sync_ok   = 0;
        p_hist->last_proc_tick = now_ms;
        return;
    }

    uint32_t dt_ms = now_ms - p_hist->last_proc_tick;
    if (dt_ms > CANOPEN_PWR_RAMP_DT_MAX_MS) dt_ms = CANOPEN_PWR_RAMP_DT_MAX_MS;
    p_hist->last_proc_tick = now_ms;

    /* 1. 리모컨 중립 데드밴드 및 물리 목표값 스케일링 (바퀴 장착 방향 MOT_DIR 반영) */
    if (remote_norm > -CANOPEN_PWR_REMOTE_DEADBAND && remote_norm < CANOPEN_PWR_REMOTE_DEADBAND) {
        remote_norm = 0;
    }
    remote_norm = clamp_i16(remote_norm, -1000, 1000);

    int32_t raw_target = 0;
    if (req_mode == PWR_MODE_SPEED) {
        raw_target = ((int32_t)remote_norm * p_drv->max_speed_01hz) / 1000;
    } else if (req_mode == PWR_MODE_TORQUE) {
        raw_target = ((int32_t)remote_norm * p_drv->max_torque_001a) / 1000;
    }
    int16_t target_val = clamp_i16(raw_target * p_drv->mot_dir, -32000, 32000);

    /* 2. 모드 전환 감지 및 무충격 전환(Bumpless Transfer) 이력 시드 */
    int32_t act_speed = p_drv->tpdo1.CMD.speed_01hz; // 부호 있는 실제 정류주파수 (0.1Hz)

    if (req_mode != p_hist->active_mode) {
        if (req_mode == PWR_MODE_TORQUE) {
            /* 속도 -> 토크 전환: 현재 상전류(부호 없음)에 회전/지령 방향 부호를 부여하여 초기 지령으로 시드 */
            int8_t dir_sign = (act_speed > 10) ? 1 : ((act_speed < -10) ? -1 :
                              ((p_hist->cmd_val >= 0) ? 1 : -1));
            int32_t seed_curr = (int32_t)p_drv->tpdo2.CMD.phase_curr_001a * dir_sign;
            p_hist->cmd_val = clamp_i16(seed_curr, -p_drv->max_torque_001a, p_drv->max_torque_001a);
        } else if (req_mode == PWR_MODE_SPEED) {
            /* 토크 -> 속도 전환: 현재 실제 회전속도를 초기 속도 지령으로 시드 */
            p_hist->cmd_val = clamp_i16(act_speed, -p_drv->max_speed_01hz, p_drv->max_speed_01hz);
        } else {
            p_hist->cmd_val = 0;
        }
        p_hist->active_mode  = req_mode;
        p_hist->mode_sync_ok = 0;
    }

    /* 3. 주행 중 정↔역 방향 반전 보호 (속도가 0 근처로 떨어질 때까지 0 지령 유지) */
    if ((target_val > 0 && act_speed < -CANOPEN_PWR_ZERO_CROSS_01HZ) ||
        (target_val < 0 && act_speed >  CANOPEN_PWR_ZERO_CROSS_01HZ)) {
        target_val = 0;
    }

    /* 4. 모드별 지령값 연산 (속도 모드 즉시 추종 / 토크 모드 SW 램프 + 과속 제한) */
    if (req_mode == PWR_MODE_SPEED) {
        p_hist->cmd_val = target_val;
    } else if (req_mode == PWR_MODE_TORQUE) {
        /* 4-1. SW 토크 램프 (CurrentRate: 0.01A/s) */
        int32_t max_step = ((int32_t)p_drv->current_rate * (int32_t)dt_ms) / 1000;
        if (max_step < 1) max_step = 1;

        int32_t diff = (int32_t)target_val - (int32_t)p_hist->cmd_val;
        if (diff > max_step)       p_hist->cmd_val += (int16_t)max_step;
        else if (diff < -max_step) p_hist->cmd_val -= (int16_t)max_step;
        else                       p_hist->cmd_val  = target_val;

        /* 4-2. 토크 모드 과속 보호: 무부하/슬립 시 설정 최대 속도 초과 방지 */
        int32_t abs_spd = (act_speed >= 0) ? act_speed : -act_speed;
        if (abs_spd > p_drv->max_speed_01hz) {
            if ((act_speed > 0 && p_hist->cmd_val > 0) ||
                (act_speed < 0 && p_hist->cmd_val < 0)) {
                p_hist->cmd_val = 0; // 상한 초과 방향 구동 토크 차단
            }
        }
    }

    /* 5. TPDO3 B2 모드 에코 확인 및 RPDO1 (0x200 + PWR_NODE_ID[ch]) 송신 주기 판정 */
    if (p_drv->tpdo3.CMD.mode == (uint8_t)p_hist->active_mode) {
        p_hist->mode_sync_ok = 1;
    }

    uint32_t elapsed = now_ms - p_hist->last_tx_tick;
    uint8_t  changed = (p_hist->active_mode != p_hist->last_tx_mode) ||
                       (p_hist->cmd_val     != p_hist->last_tx_val);

    if ((!p_hist->mode_sync_ok && elapsed >= CANOPEN_PWR_RPDO_MIN_PERIOD_MS) ||
        (changed               && elapsed >= CANOPEN_PWR_RPDO_MIN_PERIOD_MS) ||
        (elapsed               >= CANOPEN_PWR_RPDO_REFRESH_MS))
    {
        if (CAN_Send_PWR_RPDO1(PWR_NODE_ID[ch], (uint8_t)p_hist->active_mode, p_hist->cmd_val)) {
            p_hist->last_tx_mode = p_hist->active_mode;
            p_hist->last_tx_val  = p_hist->cmd_val;
            p_hist->last_tx_tick = now_ms;
        }
    }
}
```