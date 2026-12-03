# M26027 USER_CMD 사용법 (0x010 조향 · 0x011 구동)

- 작성: 2026-12-03
- DBC: `M26027_USER_CMD_CTRL.dbc` (같은 폴더)
- 펌웨어: `FW/M26027_MOBILUS_Agribot/Core/tz_Src/tz_can/USER_CMD/`, `.../tz_processor/1_parsing/USER_CMD/`
- 용도: 프로세스 동작 검증용 데모(시험) 명령. 검증이 끝나면 삭제할 예정.

## 1. 통신 조건

| 항목 | 값 |
| --- | --- |
| 버스 | CAN1 (모니터링 · 유저 명령 버스) |
| 속도 | 500 kbps, Classic CAN |
| ID | 11bit 표준 ID `0x010` 조향, `0x011` 구동 |
| DLC | 8 (8이 아니면 무시) |
| 바이트 순서 | Little Endian (Intel, 하위 바이트 먼저) |
| 송신 주기 | 100 ms 권장 (DBC `GenMsgCycleTime` = 100) |
| 수신 끊김 | 1000 ms 동안 못 받으면 끊김 처리 (아래 3.3절, 4.3절) |

## 2. 처리 구조

명령 처리는 조향(0x010)과 구동(0x011)이 같은 구조입니다. 유저 명령 파싱부는 **제어 입력 값(`proc_comm`)만 채우고**, 모터로 보내는 일은 `2_active`의 채널 명령이 합니다.

```
CAN1 수신 (ISR)            tz_can.c RXCAN1 -> RXCAN_USER_CMD()        : ID별로 8바이트 복사
        |
파싱 (메인 루프)           PAR_USER_CMD.c  Data_Parsing_USER_CMD()     : 새 패킷 복사, 수신 끊김 판단
        |
값 입력                    PAR_USER_CMD_PROC.c
                             0x010 -> Proc_Parsing_Data_USER_CMD_STR() : proc_comm.str_motor[FL].angle_deg_cmd
                             0x011 -> Proc_Parsing_Data_USER_CMD_DRV() : proc_comm.drv_motor[ch].*_cmd
        |
모터 지령 (2_active)       str_ch_cmd.c / drv_ch_cmd.c                 : 입력 값 -> CANopen RPDO 송신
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

### 4.2 입력되는 값

대상 비트가 1인 채널마다 `proc_comm.drv_motor[ch]`의 아래 값만 바꿉니다.

| 명령 | 바뀌는 값 | 그대로 두는 값 |
| --- | --- | --- |
| 0x01 최대 속도 | `max_speed_mps_cmd` | 기어, 모드, 속도, 토크 |
| 0x02 속도 제어 | `gear_cmd`, `mode_cmd` = 속도, `speed_mps_cmd`, `acc_mps2_cmd`, `dec_mps2_cmd` | 최대 속도, 토크 |
| 0x03 토크 제어 | `gear_cmd`, `mode_cmd` = 토크, `torque_001a_cmd` | 최대 속도, 속도, 가감속 |

- 토크 스로틀 100 %는 `USER_CMD_DRV_TORQUE_MAX_001A` = `CANOPEN_DRV_TORQUE_CMD_MAX`(24.50 A, 드라이버 최대 부하전류)입니다. 예를 들어 20 %는 4.90 A입니다.
- 최대 속도는 한 번 보내면 다시 바꿀 때까지 유지됩니다(구동 채널이 RPDO2로 드라이버에 보냄).
- 기어 P는 잠김(드라이버 정상정지 0x10), N은 토크 0입니다. R/D에서 지령이 0보다 크면 잠김을 풀고 주행합니다(`drv_ch_cmd.h` 판단 순서).
- 브레이크·긴급 정지 입력은 이 명령으로 바꾸지 않습니다.
- `gear`가 3보다 크거나 대상 비트가 모두 0이면 패킷을 무시합니다.

### 4.3 수신 끊김

- 1000 ms 동안 0x011을 못 받으면, 끊긴 순간 1회 **모든 채널**의 `speed_mps_cmd`와 `torque_001a_cmd`를 0으로 만듭니다.
- 기어는 유지됩니다. 속도 제어(D/R)는 감속 정지하고, 토크 제어는 토크 0으로 대기합니다.
- 주행 중에는 0x011을 주기적으로(100 ms) 계속 보내야 합니다.

### 4.4 예시 프레임

| 동작 | 프레임 |
| --- | --- |
| 최대 속도 2.00 m/s (4륜) | `011 [8] 01 0F 00 00 C8 00 00 00` |
| 속도 D 1.50 m/s, 가속 1.0, 감속 2.0 (4륜) | `011 [8] 02 0F 03 00 96 00 0A 14` |
| 속도 R 0.50 m/s, 기본 가감속 (FL만) | `011 [8] 02 01 01 00 32 00 00 00` |
| 토크 D 20.0 % (4륜) | `011 [8] 03 0F 03 00 C8 00 00 00` |
| 토크 D 100.0 % (4륜) | `011 [8] 03 0F 03 00 E8 03 00 00` |
| 정지 (속도 0, 기어 D 유지) | `011 [8] 02 0F 03 00 00 00 00 00` |
| 잠김 (기어 P) | `011 [8] 02 0F 00 00 00 00 00 00` |

### 4.5 시험 순서 예 (PCAN-View 등에서 수동 송신)

1. 바퀴를 띄운 상태에서 전원을 켜고, 구동 드라이버 Init이 끝났는지(`proc_comm.drv_motor[ch].ready_st` = 1) 확인합니다.
2. 최대 속도 제한: `01 0F 00 00 64 00 00 00` (1.00 m/s)를 1회 보냅니다.
3. 저속 전진: `02 0F 03 00 32 00 00 00` (D 0.50 m/s)를 100 ms 주기로 보냅니다.
4. 최대 속도 확인: 같은 주기로 `02 0F 03 00 C8 00 00 00` (D 2.00 m/s)를 보내 1.00 m/s에서 제한되는지 봅니다.
5. 정지: `02 0F 03 00 00 00 00 00`을 보내 감속 정지를 확인한 뒤, `02 0F 00 00 00 00 00 00`(기어 P)으로 잠급니다.
6. 토크 제어: `03 0F 03 00 64 00 00 00` (D 10.0 %)부터 조금씩 올립니다.
7. 수신 끊김: 송신을 멈추고 1초 뒤 속도·토크가 0이 되는지 확인합니다.

Live Expressions에서 볼 값:
- `USER_CMD_PARSING_DATA.cmd_0x011.CMD` (받은 패킷)
- `proc_comm.drv_motor[0]` (입력 값과 `act_cmd`, `speed_mps_st`, `phase_curr_a_st`)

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

for _ in range(20):                                    # 정지 (속도 0) 2초
    send(ID_DRV, drv_speed(ALL, GEAR_D, 0.0))
    time.sleep(0.1)

send(ID_DRV, drv_speed(ALL, GEAR_P, 0.0))              # 잠김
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

`PAR_USER_CMD_PROC.c`의 처리 함수입니다. 값만 넣고, 모터 송신은 `drv_ch_cmd.c`가 합니다.

```c
uint8_t Proc_Parsing_Data_USER_CMD_DRV(uint8_t rcv_state)
{
	const st_USER_CMD_0x011 *pkt = &USER_CMD_PARSING_DATA.cmd_0x011.CMD;
	...
	if(rcv_state != true)
	{
		if(_rcv_st_prev_USER_CMD_DRV == true)	{Drv_Cmd_Zero_USER_CMD();}	// 끊긴 순간 1회 속도·토크 0
		_rcv_st_prev_USER_CMD_DRV = false;
		return false;
	}
	...
	for(ch = 0; ch < PROC_CH_CNT; ch++)
	{
		if((pkt->target & (1U << ch)) == 0U)	{continue;}
		drv = &proc_comm.drv_motor[ch];

		switch(pkt->cmd)
		{
			case USER_CMD_DRV_CMD_MAX_SPEED:
				drv->max_speed_mps_cmd = (float)pkt->max_speed_001mps * 0.01f;
				break;
			case USER_CMD_DRV_CMD_SPEED:
				drv->gear_cmd = pkt->gear;
				drv->mode_cmd = DRV_CH_MODE_SPEED;
				drv->speed_mps_cmd = (float)pkt->speed_001mps * 0.01f;
				drv->acc_mps2_cmd = (float)pkt->acc_01mps2 * 0.1f;
				drv->dec_mps2_cmd = (float)pkt->dec_01mps2 * 0.1f;
				break;
			case USER_CMD_DRV_CMD_TORQUE:
				throttle_pct = (float)pkt->throttle_01pct * 0.1f;		// 100 % 초과는 100 %
				drv->gear_cmd = pkt->gear;
				drv->mode_cmd = DRV_CH_MODE_TORQUE;
				drv->torque_001a_cmd = (uint16_t)(throttle_pct * 0.01f * (float)USER_CMD_DRV_TORQUE_MAX_001A + 0.5f);
				break;
		}
	}
	return true;
}
```

### 5.3 같은 동작을 펌웨어에서 직접 넣는 예

USER_CMD 없이 다른 프로세스(예: 리모컨, 통합 주행)에서 구동을 제어할 때도 같은 값을 넣으면 됩니다.

```c
// 4륜 전진 1.5 m/s, 가속 1.0 m/s^2, 감속 2.0 m/s^2, 최대 속도 2.0 m/s
for(ch = 0; ch < PROC_CH_CNT; ch++)
{
	proc_comm.drv_motor[ch].max_speed_mps_cmd = 2.0f;
	proc_comm.drv_motor[ch].gear_cmd = DRV_CH_GEAR_D;
	proc_comm.drv_motor[ch].mode_cmd = DRV_CH_MODE_SPEED;
	proc_comm.drv_motor[ch].speed_mps_cmd = 1.5f;
	proc_comm.drv_motor[ch].acc_mps2_cmd = 1.0f;
	proc_comm.drv_motor[ch].dec_mps2_cmd = 2.0f;
}

// FL 토크 20 % 전진 (24.50 A x 20 % = 4.90 A)
proc_comm.drv_motor[PROC_CH_FL].gear_cmd = DRV_CH_GEAR_D;
proc_comm.drv_motor[PROC_CH_FL].mode_cmd = DRV_CH_MODE_TORQUE;
proc_comm.drv_motor[PROC_CH_FL].torque_001a_cmd = 490;
```

※ USER_CMD 0x011을 받는 동안에는 USER_CMD가 같은 값을 덮어씁니다. 두 곳에서 동시에 넣지 않습니다.
