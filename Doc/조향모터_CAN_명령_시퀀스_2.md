# 조향모터 펌웨어(`CANOPEN_STR`) 실측 반영 수정 패치

| 항목 | 내용 |
|---|---|
| 대상 모듈 | `FW/M26027_MOBILUS_Agribot/Core/tz_Src/` 내 `CANOPEN_STR` (Active / Parsing, 4채널 `FL`, `FR`, `RL`, `RR` 공통) |
| 적용 범위 | **부팅 시퀀스(Init) 및 TPDO 파싱** (※ 채널별 노드 ID `0x0121` 및 CANopen 모드 `0x0120=1` 저장은 PC/CAN 툴 사전 작업으로 펌웨어 제외) |
| 근거 | FL(N=1) 벤치 실측 로그 및 `조향모터_CAN_명령_시퀀스.md` (v0.3) |

---

## 패치 요약 (3건)

1. **`STR_XX_md_initialize.c` (`PARAM` 단계)**: 운전 파라미터(`0x2008` 최대속도, `0x2006` 가속도, `0x2007` 감속도) SDO 쓰기 명령을 2바이트(`0x2B`)에서 **4바이트(`0x23`)**로 수정 (`0x06070010` Abort 해결).
2. **`STR_XX_md_initialize.c` (`STROKE` 읽기 단계)**: `0x40C2` 응답 기대 코드를 `0x4B`(2바이트)에서 **`0x43`(4바이트)**로 수정하고, 32비트 전체 스트로크를 한 번에 파싱하며 불필요한 `STROKE_L`(`0x40C3`) 단계를 제거.
3. **`PAR_CANOPEN_STR.h` / `PAR_CANOPEN_STR_XX.c` (TPDO1 파싱)**: 역회전 시 음수 RPM(`0xFFFFFF04` = `-252 RPM`) 처리를 위해 `speed_rpm` 타입을 `uint32_t`에서 **`int32_t`**로 수정.

---

## Patch 1. 운전 파라미터 SDO 4바이트 쓰기(`0x23`) 수정

### 대상 파일
* `Core/tz_Src/tz_processor/2_active/CANOPEN_STR/STR_FL/STR_FL_md_initialize.c`
* `Core/tz_Src/tz_processor/2_active/CANOPEN_STR/STR_FR/STR_FR_md_initialize.c`
* `Core/tz_Src/tz_processor/2_active/CANOPEN_STR/STR_RL/STR_RL_md_initialize.c`
* `Core/tz_Src/tz_processor/2_active/CANOPEN_STR/STR_RR/STR_RR_md_initialize.c`

### 수정 이유
* 조향 드라이버(`AQMD6008NS-TBE`) 내부 객체 `0x2008`(최대속도), `0x2006`(가속도), `0x2007`(감속도)은 32비트(4바이트)로 정의되어 있어 `0x2B`(2바이트 쓰기) 송신 시 `80 .. 10 00 07 06` (`0x06070010`) 에러가 발생한다.
* 작업 전류 제한(`0x4087`)은 16비트 레지스터이므로 기존과 동일하게 `0x2B`(2바이트 쓰기)를 유지한다.

### 코드 패치 (`diff`)

```diff
--- a/Core/tz_Src/tz_processor/2_active/CANOPEN_STR/STR_FL/STR_FL_md_initialize.c
+++ b/Core/tz_Src/tz_processor/2_active/CANOPEN_STR/STR_FL/STR_FL_md_initialize.c
@@ -145,27 +145,30 @@
 /* Step: PARAM (최대속도 0x2008, 가속도 0x2006, 감속도 0x2007, 전류제한 0x4087) */
-uint8_t sdo_tx[8] = {0};
+uint8_t sdo_tx[8] = {0};
+uint32_t param_val32 = 0;
 
 switch(param_idx)
 {
     case 0: // 0x2008 최대 속도 (RPM) - 32bit (0x23)
-        sdo_tx[0] = 0x2B;
+        param_val32 = (uint32_t)CANOPEN_STR_FL_PROC_DATA.limit_max_speed_rpm;
+        sdo_tx[0] = 0x23;
         sdo_tx[1] = 0x08;
         sdo_tx[2] = 0x20;
         sdo_tx[3] = 0x00;
-        sdo_tx[4] = (uint8_t)(CANOPEN_STR_FL_PROC_DATA.limit_max_speed_rpm & 0xFF);
-        sdo_tx[5] = (uint8_t)((CANOPEN_STR_FL_PROC_DATA.limit_max_speed_rpm >> 8) & 0xFF);
-        sdo_tx[6] = 0x00;
-        sdo_tx[7] = 0x00;
+        sdo_tx[4] = (uint8_t)(param_val32 & 0xFF);
+        sdo_tx[5] = (uint8_t)((param_val32 >> 8) & 0xFF);
+        sdo_tx[6] = (uint8_t)((param_val32 >> 16) & 0xFF);
+        sdo_tx[7] = (uint8_t)((param_val32 >> 24) & 0xFF);
         break;
 
     case 1: // 0x2006 가속도 (RPM/s) - 32bit (0x23)
-        sdo_tx[0] = 0x2B;
+        param_val32 = (uint32_t)CANOPEN_STR_FL_PROC_DATA.limit_acc_rpm_s;
+        sdo_tx[0] = 0x23;
         sdo_tx[1] = 0x06;
         sdo_tx[2] = 0x20;
         sdo_tx[3] = 0x00;
-        sdo_tx[4] = (uint8_t)(CANOPEN_STR_FL_PROC_DATA.limit_acc_rpm_s & 0xFF);
-        sdo_tx[5] = (uint8_t)((CANOPEN_STR_FL_PROC_DATA.limit_acc_rpm_s >> 8) & 0xFF);
-        sdo_tx[6] = 0x00;
-        sdo_tx[7] = 0x00;
+        sdo_tx[4] = (uint8_t)(param_val32 & 0xFF);
+        sdo_tx[5] = (uint8_t)((param_val32 >> 8) & 0xFF);
+        sdo_tx[6] = (uint8_t)((param_val32 >> 16) & 0xFF);
+        sdo_tx[7] = (uint8_t)((param_val32 >> 24) & 0xFF);
         break;
 
     case 2: // 0x2007 감속도 (RPM/s) - 32bit (0x23)
-        sdo_tx[0] = 0x2B;
+        param_val32 = (uint32_t)CANOPEN_STR_FL_PROC_DATA.limit_dec_rpm_s;
+        sdo_tx[0] = 0x23;
         sdo_tx[1] = 0x07;
         sdo_tx[2] = 0x20;
         sdo_tx[3] = 0x00;
-        sdo_tx[4] = (uint8_t)(CANOPEN_STR_FL_PROC_DATA.limit_dec_rpm_s & 0xFF);
-        sdo_tx[5] = (uint8_t)((CANOPEN_STR_FL_PROC_DATA.limit_dec_rpm_s >> 8) & 0xFF);
-        sdo_tx[6] = 0x00;
-        sdo_tx[7] = 0x00;
+        sdo_tx[4] = (uint8_t)(param_val32 & 0xFF);
+        sdo_tx[5] = (uint8_t)((param_val32 >> 8) & 0xFF);
+        sdo_tx[6] = (uint8_t)((param_val32 >> 16) & 0xFF);
+        sdo_tx[7] = (uint8_t)((param_val32 >> 24) & 0xFF);
         break;
 
     case 3: // 0x4087 작업 전류 제한 (0.01A) - 16bit (0x2B 유지, 0이면 생략)
         /* 기존 코드 유지 */
         break;
 }
```

---

## Patch 2. 전체 스트로크(`0x40C2`) 4바이트 단일 읽기 및 `STROKE_L` 제거

### 대상 파일
* `Core/tz_Src/tz_processor/2_active/CANOPEN_STR/STR_FL/STR_FL_md_initialize.c` (및 `FR`, `RL`, `RR` 동일 파일)
* 관련 상태 정의 헤더(있는 경우 `INIT_STEP_STROKE_L` 제거)

### 수정 이유
* `0x40C2` 읽기 요청(`40 C2 40 00 00 00 00 00`)에 대해 드라이버는 **`43 C2 40 00 64 71 02 00`**(`0x43` = 4바이트 응답, `0x00027164` = `160100`)을 반환한다.
* 기존처럼 `0x4B`(2바이트)만 검사하고 `0x40C3`을 추가로 읽어 `H * 65536 + L`로 합산하면 값이 왜곡되거나 응답 코드 불일치가 발생하므로, `0x40C2` 단일 4바이트 읽기로 통일하고 `STROKE_L` 단계를 제거한다.

### 코드 패치 (`diff`)

```diff
--- a/Core/tz_Src/tz_processor/2_active/CANOPEN_STR/STR_FL/STR_FL_md_initialize.c
+++ b/Core/tz_Src/tz_processor/2_active/CANOPEN_STR/STR_FL/STR_FL_md_initialize.c
@@ -210,36 +210,24 @@
-case INIT_STEP_STROKE_H:
+case INIT_STEP_STROKE_READ:
     /* 송신: 40 C2 40 00 00 00 00 00 */
     if (sdo_rx_done)
     {
-        if (sdo_rx[0] == 0x4B)
+        if (sdo_rx[0] == 0x43)  // 4바이트(32bit) 전체 스트로크 응답 확인
         {
-            stroke_h = (uint16_t)sdo_rx[4] | ((uint16_t)sdo_rx[5] << 8);
-            init_step = INIT_STEP_STROKE_L;
+            CANOPEN_STR_FL_PROC_DATA.stroke =
+                ((uint32_t)sdo_rx[4])       |
+                ((uint32_t)sdo_rx[5] << 8)  |
+                ((uint32_t)sdo_rx[6] << 16) |
+                ((uint32_t)sdo_rx[7] << 24);
+            init_step = INIT_STEP_NMT_OPERATION;
         }
         else if (sdo_rx[0] == 0x80)
         {
             /* Abort 시 stroke = 0 (소프트 리밋 미적용 후 진행) */
             CANOPEN_STR_FL_PROC_DATA.stroke = 0;
             init_step = INIT_STEP_NMT_OPERATION;
         }
     }
     break;
-
-case INIT_STEP_STROKE_L:
-    /* 삭제됨: 0x40C2 단일 조회에서 32비트 전체 stroke를 이미 수신함 */
-    break;
```

---

## Patch 3. TPDO1 회전속도(`speed_rpm`) 부호 있는 정수(`int32_t`) 수정

### 대상 파일
* `Core/tz_Src/tz_processor/1_parsing/CANOPEN_STR/PAR_CANOPEN_STR.h`
* `Core/tz_Src/tz_processor/1_parsing/CANOPEN_STR/PAR_CANOPEN_STR_FL.c` (및 `FR`, `RL`, `RR` 동일 파일)

### 수정 이유
* 드라이버 TPDO1(`0x180+N`)의 B4~B7(`0x210A` 모터 회전속도)은 카운트가 감소하는 역방향 회전 시 2의 보수 음수(예: `0xFFFFFF04` = `-252 RPM`)를 출력한다.
* `uint32_t`로 파싱하면 `4294967044 RPM`으로 오버플로 해석되므로 `int32_t`로 변경해야 한다.

### 코드 패치 (`diff`)

```diff
--- a/Core/tz_Src/tz_processor/1_parsing/CANOPEN_STR/PAR_CANOPEN_STR.h
+++ b/Core/tz_Src/tz_processor/1_parsing/CANOPEN_STR/PAR_CANOPEN_STR.h
@@ -24,8 +24,8 @@
 typedef union {
     uint8_t raw[8];
     struct __attribute__((packed)) {
-        int32_t  position;   // B0~B3: 엔코더 위치 count (signed 32-bit)
-        uint32_t speed_rpm;  // B4~B7: 모터 회전속도 RPM
+        int32_t position;    // B0~B3: 엔코더 위치 count (signed 32-bit)
+        int32_t speed_rpm;   // B4~B7: 모터 회전속도 RPM (signed 32-bit, 역회전 음수)
     } CMD;
 } STR_TPDO1_t;
```

```diff
--- a/Core/tz_Src/tz_processor/1_parsing/CANOPEN_STR/PAR_CANOPEN_STR_FL.c
+++ b/Core/tz_Src/tz_processor/1_parsing/CANOPEN_STR/PAR_CANOPEN_STR_FL.c
@@ -52,7 +52,7 @@
 /* TPDO1 (0x180 + N) 파싱부 */
 tpdo1.CMD.position  = (int32_t)((uint32_t)rx_data[0] | ((uint32_t)rx_data[1] << 8) |
                                 ((uint32_t)rx_data[2] << 16) | ((uint32_t)rx_data[3] << 24));
-tpdo1.CMD.speed_rpm = (uint32_t)rx_data[4] | ((uint32_t)rx_data[5] << 8) |
-                      ((uint32_t)rx_data[6] << 16) | ((uint32_t)rx_data[7] << 24);
+tpdo1.CMD.speed_rpm = (int32_t)((uint32_t)rx_data[4] | ((uint32_t)rx_data[5] << 8) |
+                                ((uint32_t)rx_data[6] << 16) | ((uint32_t)rx_data[7] << 24));
```

---

## 적용 후 검증 체크리스트 (4채널 공통)

* [ ] `FL`, `FR`, `RL`, `RR` 4개 채널의 `*_md_initialize.c` 및 `PAR_CANOPEN_STR_*.c` 모두에 Patch 1~3 동일 반영 확인
* [ ] 부팅 완료(`IS_Ready_CANOPEN_STR_XX() == true`) 직후 디버거/워치 창에서 아래 3개 값 확인:
  * `sdo_err_abort == 0` (Init 중 SDO Abort 0건)
  * `stroke == 160100` (또는 각 모듈 실측 스트로크 값, `0`이 아님)
  * `IS_HOMED == false` 상태에서 `Ctrl_Home_CANOPEN_STR_XX()` 호출 후 `IS_HOMED == true` 전환 확인
* [ ] 위치 이동 명령 실행 시 정회전/역회전 방향에 따라 `tpdo1.CMD.speed_rpm`이 양수(`+`)와 음수(`-`)로 정상 표기되는지 확인