# M26027 USER_CMD 사용법 (0x010 조향 · 0x011 구동)

- 작성: 2026-12-03
- 수정: 2026-12-08 (구동·조향 명령 API 적용), 2026-12-09 (테스트 베드 CAN2 수신 · 제어 권한 조건)
- DBC: `M26027_USER_CMD_CTRL.dbc` (같은 폴더)
- 펌웨어: `FW/M26027_MOBILUS_Agribot/Core/tz_Src/tz_can/USER_CMD/`, `.../tz_processor/1_parsing/USER_CMD/`
- 용도: 프로세스 동작 검증용 데모(시험) 명령. 검증이 끝나면 삭제할 예정.

## 1. 통신 조건

| 항목 | 값 |
| --- | --- |
| 버스 | CAN2 (테스트 베드, 전륜 조향·구동 CANopen 버스와 같은 버스) |
| 속도 | 500 kbps, Classic CAN |
| ID | 11bit 표준 ID `0x010` 조향, `0x011` 구동 |
| DLC | 8 (8이 아니면 무시) |
| 바이트 순서 | Little Endian (Intel, 하위 바이트 먼저) |
| 송신 주기 | 100 ms 권장 (DBC `GenMsgCycleTime` = 100) |
| 수신 끊김 | 1000 ms 동안 못 받으면 끊김 처리 (아래 3.3절, 4.3절) |
| 제어 권한 | 아무도 권한이 없을 때(`proc_comm.vcu_ctrl_priority` = 0)만 처리. 리모컨·명령 제어가 권한을 가지거나 EMS(`emergency_stop_cmd`)·정지 시퀀스(`stop_cmd`) 중이면 수신 끊김과 같이 처리 |

## 2. 처리 구조

명령 처리는 조향(0x010)과 구동(0x011)이 같은 구조입니다. 유저 명령 파싱부는 **명령 API(`str_ch_api.h`, `drv_ch_api.h`)만 호출하고**, 조건 판단과 모터 송신은 `2_active`의 채널 명령이 합니다.

```
CAN2 수신 (ISR)            tz_can.c RXCAN2 -> RXCAN_USER_CMD()        : ID별로 8바이트 복사
        |
파싱 (메인 루프)           PAR_USER_CMD.c  Data_Parsing_USER_CMD()     : 새 패킷 복사, 수신 끊김 · 제어 권한(None) 판단
        |
값 입력                    PAR_USER_CMD_PROC.c
                             0x010 -> Proc_Parsing_Data_USER_CMD_STR() : Ctrl_Steer_STR_CH / Ctrl_Home_STR_CH
                             0x011 -> Proc_Parsing_Data_USER_CMD_DRV() : Ctrl_Set_Limit_DRV_CH / Ctrl_Drive_Speed_DRV_CH / Ctrl_Drive_Torque_DRV_CH
        |
모터 지령 (2_active)       str_ch_cmd.c / drv_ch_cmd.c                 : 조건 판단 -> CANopen RPDO 송신
```

## 3. 0x010 조향

### 3.1 패킷

| Byte | 신호 | 형식 | 값 |
| --- | --- | --- | --- |
| B0 | `cmd` | uint8 | 0x00 없음 / 0x01 원점 / 0x02 조향 값 / 0x03 스트로크 측정(측정 후 원점) |
| B1 | `target` | uint8 | 0x00 조향 FL |
| B2~B3 | `steer_01pct` | int16, 0.1 % | -1000 ~ 1000 = -100.0 ~ 100.0 % (0 = 직진) |
| B4~B7 | `reserved` | - | 0 |

- 100 %는 스트로크의 절반(`CANOPEN_STR_STROKE_DEG / 2`)입니다. 조향 값은 원점이 끝난 뒤에 적용됩니다.
- 원점과 스트로크 측정은 명령 값이 그 명령으로 **바뀔 때 1회**만 실행합니다.

### 3.2 예시 프레임

| 동작 | 프레임 |
| --- | --- |
| 원점 | `010 [8] 01 00 00 00 00 00 00 00` |
| 스트로크 측정 | `010 [8] 03 00 00 00 00 00 00 00` |
| +50.0 % | `010 [8] 02 00 F4 01 00 00 00 00` |
| -100.0 % | `010 [8] 02 00 18 FC 00 00 00 00` |

### 3.3 수신 끊김

- 마지막 조향 지령을 유지합니다.

## 4. 0x011 구동

### 4.1 패킷

B0 `drv_cmd`(명령)에 따라 B4~B7의 뜻이 바뀝니다. DBC에서는 `drv_cmd`를 멀티플렉서로 정의했습니다.

| Byte | 신호 | 형식 | 값 |
| --- | --- | --- | --- |
| B0 | `drv_cmd` | uint8 | 0x00 없음 / 0x01 최대 속도 / 0x02 속도 제어 / 0x03 토크 제어 |
| B1 | `target_FL`~`target_RR` | bit0~bit3 | 1 = 적용. bit0 FL, bit1 FR, bit2 RL, bit3 RR (0x0F = 4륜) |
| B2 | `gear` | uint8 | 0 P(잠김) / 1 R / 2 N / 3 D. 속도·토크 제어에서 사용, 최대 속도에서는 무시 |
| B3 | - | - | 0 |
| B4~B5 | `max_speed` (cmd 0x01) | uint16, 0.01 m/s | 최대 속도. 0 = 기본 13.9 m/s |
| B4~B5 | `speed` (cmd 0x02) | uint16, 0.01 m/s | 목표 속도 크기 (방향 = 기어) |
| B6 | `acc` (cmd 0x02) | uint8, 0.1 m/s² | 가속도. 0 = 기본 5.0 m/s² |
| B7 | `dec` (cmd 0x02) | uint8, 0.1 m/s² | 감속도. 0 = 기본 5.0 m/s² |
| B4~B5 | `torque_throttle` (cmd 0x03) | uint16, 0.1 % | 0 ~ 1000 = 0 ~ 100.0 % (방향 = 기어) |

### 4.2 호출되는 명령 API

대상 비트가 1인 채널마다 받은 명령을 기억하고, 수신 중에는 **매 루프** 아래 API를 부릅니다(명령 끊김 판단 300 ms 갱신).

| 명령 | 호출 | 그대로 두는 값 |
| --- | --- | --- |
| 0x01 최대 속도 | `Ctrl_Set_Limit_DRV_CH` 최대 속도 | 주행 명령(기어, 모드, 속도, 토크) |
| 0x02 속도 제어 | `Ctrl_Set_Limit_DRV_CH` 가감속 + `Ctrl_Drive_Speed_DRV_CH(ch, gear, speed)` | 최대 속도 |
| 0x03 토크 제어 | `Ctrl_Drive_Torque_DRV_CH(ch, gear, throttle %)` | 최대 속도, 가감속 |

- 토크 스로틀 100 %는 `DRV_TORQUE_100PCT_001A`(15.00 A, `drv_ch_api.h`)입니다. 예를 들어 20 %는 3.00 A입니다. 토크는 `DRV_TORQUE_RAMP_001A_S`(10.00 A/s)로 순차 변화합니다.
- 최대 속도는 한 번 보내면 다시 바꿀 때까지 유지됩니다.
- 기어 조건은 명령 API가 처리합니다. P는 정지 상태에서만(위치 고정), N은 관성, R/D는 정지 또는 같은 방향 주행 중에만 바뀝니다. 거부되면 기존 기어를 유지하고 관성입니다.
- 속도·스로틀 0은 관성(토크 0)입니다. 감속 정지가 필요하면 송신을 멈추면 됩니다(4.3절 자동 제동).
- 브레이크·긴급 정지는 이 명령으로 보내지 않습니다.
- `gear`가 3보다 크거나 대상 비트가 모두 0이면 패킷을 무시합니다.

### 4.3 수신 끊김

- 1000 ms 동안 0x011을 못 받으면 명령 API 호출을 멈춥니다.
- 이후 300 ms(`DRV_CMD_TIMEOUT_MS`)가 지나면 구동 채널 명령이 가속 0 + 제동 50 %(`DRV_CMD_TIMEOUT_BRAKE_PCT`)를 걸고, 정지 1초 뒤 위치를 고정합니다.
- 다시 받으면 새 패킷부터 적용합니다(끊기기 전 주행 명령은 쓰지 않음).
- 주행 중에는 0x011을 주기적으로(100 ms) 계속 보내야 합니다.

### 4.4 예시 프레임

| 동작 | 프레임 |
| --- | --- |
| 최대 속도 2.00 m/s (4륜) | `011 [8] 01 0F 00 00 C8 00 00 00` |
| 속도 D 1.50 m/s, 가속 1.0, 감속 2.0 (4륜) | `011 [8] 02 0F 03 00 96 00 0A 14` |
| 속도 R 0.50 m/s, 기본 가감속 (FL만) | `011 [8] 02 01 01 00 32 00 00 00` |
| 토크 D 20.0 % (4륜) | `011 [8] 03 0F 03 00 C8 00 00 00` |
| 토크 D 100.0 % (4륜) | `011 [8] 03 0F 03 00 E8 03 00 00` |
| 관성 (속도 0, 기어 D 유지) | `011 [8] 02 0F 03 00 00 00 00 00` |
| 위치 고정 (기어 P, 정지 상태에서만) | `011 [8] 02 0F 00 00 00 00 00 00` |

### 4.5 시험 순서 예 (PCAN-View 등에서 수동 송신)

1. 바퀴를 띄운 상태에서 전원을 켜고, 구동 드라이버 Init이 끝났는지(`proc_comm.drv_motor[ch].ready_st` = 1) 확인합니다.
2. 최대 속도 제한: `01 0F 00 00 64 00 00 00` (1.00 m/s)를 1회 보냅니다.
3. 저속 전진: `02 0F 03 00 32 00 00 00` (D 0.50 m/s)를 100 ms 주기로 보냅니다.
4. 최대 속도 확인: 같은 주기로 `02 0F 03 00 C8 00 00 00` (D 2.00 m/s)를 보내 1.00 m/s에서 제한되는지 봅니다.
5. 정지: `02 0F 03 00 00 00 00 00`(관성)을 보내 바퀴가 멈춘 뒤, `02 0F 00 00 00 00 00 00`(기어 P)으로 위치를 고정합니다. 움직이는 중에는 P가 거부됩니다.
6. 토크 제어: `03 0F 03 00 64 00 00 00` (D 10.0 % = 1.50 A)부터 조금씩 올립니다.
7. 수신 끊김: 주행 중 송신을 멈추고 약 1.3초 뒤 제동 → 위치 고정(`act_cmd` = 1)이 되는지 확인합니다.

Live Expressions에서 볼 값:
- `USER_CMD_PARSING_DATA.cmd_0x011.CMD` (받은 패킷)
- `proc_comm.drv_motor[0]` (`act_cmd`, `cmd_lost_st`, `torque_ramp_001a_cmd`, `speed_mps_st`, `phase_curr_a_st`)

## 5. 예제 코드

### 5.1 PC 송신 (Python, python-can)

DBC 없이 바이트를 직접 만드는 예입니다. `pip install python-can`, PCAN-USB 기준입니다.

```python
import struct, time
import can

ID_STR = 0x010
ID_DRV = 0x011

CMD_MAX_SPEED, CMD_SPEED, CMD_TORQUE = 0x01, 0x02, 0x03
FL, FR, RL, RR, ALL = 0x01, 0x02, 0x04, 0x08, 0x0F
GEAR_P, GEAR_R, GEAR_N, GEAR_D = 0, 1, 2, 3


def drv_max_speed(target, max_mps):
    # B0 cmd, B1 target, B2 gear, B3 0, B4~5 0.01 m/s, B6~7 0
    return struct.pack('<BBBBHBB', CMD_MAX_SPEED, target, 0, 0, round(max_mps * 100), 0, 0)


def drv_speed(target, gear, mps, acc=0.0, dec=0.0):
    # acc/dec 0 = 기본 5.0 m/s^2
    return struct.pack('<BBBBHBB', CMD_SPEED, target, gear, 0, round(mps * 100), round(acc * 10), round(dec * 10))


def drv_torque(target, gear, throttle_pct):
    return struct.pack('<BBBBHBB', CMD_TORQUE, target, gear, 0, round(throttle_pct * 10), 0, 0)


def str_steer(pct):
    return struct.pack('<BBhI', 0x02, 0x00, round(pct * 10), 0)


bus = can.Bus(interface='pcan', channel='PCAN_USBBUS1', bitrate=500000)
send = lambda can_id, data: bus.send(can.Message(arbitration_id=can_id, data=data, is_extended_id=False))

send(ID_DRV, drv_max_speed(ALL, 1.0))                 # 최대 속도 1.00 m/s

t_end = time.time() + 5.0                              # 5초 동안 D 0.5 m/s, 100 ms 주기
while time.time() < t_end:
    send(ID_DRV, drv_speed(ALL, GEAR_D, 0.5, acc=1.0, dec=2.0))
    time.sleep(0.1)

for _ in range(20):                                    # 관성 (속도 0) 2초
    send(ID_DRV, drv_speed(ALL, GEAR_D, 0.0))
    time.sleep(0.1)

send(ID_DRV, drv_speed(ALL, GEAR_P, 0.0))              # 위치 고정 (정지 상태)
bus.shutdown()
```

DBC를 쓰는 경우(`pip install cantools`):

```python
import cantools
db = cantools.database.load_file('M26027_USER_CMD_CTRL.dbc')
msg = db.get_message_by_name('USER_CMD_DRV_0x011')
data = msg.encode({'drv_cmd': 'SPEED', 'target_FL': 1, 'target_FR': 1, 'target_RL': 1, 'target_RR': 1,
                   'gear': 'D', 'speed': 1.5, 'acc': 1.0, 'dec': 2.0}, strict=False)
# data = 02 0F 03 00 96 00 0A 14
```

### 5.2 펌웨어 처리부 (0x011)

`PAR_USER_CMD_PROC.c`의 처리 함수입니다. 명령 API만 부르고, 조건 판단과 모터 송신은 `drv_ch_cmd.c`가 합니다.

```c
	for(ch = 0; ch < PROC_CH_CNT; ch++)
	{
		c = &_drv_ch_USER_CMD[ch];
		if((pkt->target & (1U << ch)) != 0U)
		{
			// 0x01 : c->max_speed_mps / 0x02 : c->gear, 속도, 가감속 / 0x03 : c->gear, 스로틀 % 저장
		}

		// 매 루프 명령 API 호출 (끊김 판단 DRV_CMD_TIMEOUT_MS 갱신)
		Ctrl_Set_Limit_DRV_CH(ch, c->max_speed_mps, c->acc_mps2, c->dec_mps2);
		if(c->valid != true)	{continue;}
		if(c->torque_md == true)	{Ctrl_Drive_Torque_DRV_CH(ch, c->gear, c->value);}
		else						{Ctrl_Drive_Speed_DRV_CH(ch, c->gear, c->value);}
		Ctrl_Brake_DRV_CH(ch, 0.0f);
	}
```

### 5.3 같은 동작을 펌웨어에서 직접 넣는 예

USER_CMD 없이 다른 프로세스(예: 리모컨, 통합 주행)에서 구동을 제어할 때도 같은 명령 API를 300 ms 이내 주기로 부릅니다. `proc_comm.drv_motor[]`에 값을 직접 넣지 않습니다.

```c
// 4륜 전진 1.5 m/s, 최대 속도 2.0 m/s, 가속 1.0 m/s^2, 감속 2.0 m/s^2
Ctrl_Set_Limit_DRV_CH(DRV_CH_ALL, 2.0f, 1.0f, 2.0f);
Ctrl_Drive_Speed_DRV_CH(DRV_CH_ALL, DRV_CH_GEAR_D, 1.5f);
Ctrl_Brake_DRV_CH(DRV_CH_ALL, 0.0f);

// FL 토크 20 % 전진 (15.00 A x 20 % = 3.00 A, 램프로 증가)
Ctrl_Drive_Torque_DRV_CH(DRV_CH_FL, DRV_CH_GEAR_D, 20.0f);

// 제동 50 % -> 정지 -> 위치 고정 (가속은 그대로 두어도 무시됨)
Ctrl_Brake_DRV_CH(DRV_CH_ALL, 50.0f);

// 조향 4륜 10도, 15 deg/s
Ctrl_Steer_STR_CH(STR_CH_ALL, 10.0f, 15.0f);
```

※ USER_CMD 0x011을 받는 동안에는 USER_CMD가 같은 API를 부릅니다. 두 곳에서 동시에 부르지 않습니다.
