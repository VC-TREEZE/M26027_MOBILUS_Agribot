"""Run the built STM32 firmware in Unicorn and check the drive command API and channel command flow
(Ctrl_Drive_Speed / Ctrl_Drive_Torque / Ctrl_Brake called every cycle like pedals : gear rules, mode change confirm,
torque ramp, brake -> lock wait -> absolute position lock -> release, stop, emergency stop, command timeout).

Build first, then run with Python 3 and `pip install unicorn`:
  python tests/test_canopen_drv_lock.py --tool-bin <ARM GCC bin directory> [--elf <elf>]
Default elf: FW/M26027_MOBILUS_Agribot/Debug/M26027_MOBILUS_Agribot.elf (with --gc-sections, keep unused APIs: -u Ctrl_Stop_DRV_CH -u Ctrl_Emg_Stop_DRV_CH -u Ctrl_Release_DRV_CH).
Generated metadata stays under artifacts/. No connected motor is required.
"""
import argparse
import importlib.util
import struct
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
if importlib.util.find_spec('unicorn') is None:
    sys.path.insert(0, str(ROOT / 'artifacts/test-deps'))
from unicorn import Uc, UC_ARCH_ARM, UC_MODE_THUMB, UC_MODE_MCLASS, UC_HOOK_CODE
from unicorn.arm_const import UC_ARM_REG_SP, UC_ARM_REG_LR, UC_ARM_REG_PC, UC_ARM_REG_R0, UC_ARM_REG_R1, UC_ARM_REG_R2, UC_ARM_REG_R3, UC_ARM_REG_S0, UC_ARM_REG_C1_C0_2

CH = ['FL', 'FR', 'RL', 'RR']
DIR = {'FL': 1, 'FR': 1, 'RL': -1, 'RR': -1}            # CANOPEN_DRV_DIR_xx (앞 / 뒤 반대 장착)
GEAR_P, GEAR_R, GEAR_N, GEAR_D = 0, 1, 2, 3
OK, REJ_GEAR, REJ_EMG, REJ_WAIT = 0, 4, 3, 5          # DRV_CMD_*
RAMP_STEP = 10                                          # DRV_TORQUE_RAMP_001A_S 1000 x 10ms
ACT = {'NONE': 0, 'LOCK': 1, 'DRIVE': 2, 'BRAKE': 3, 'COAST': 4, 'LOCK_WAIT': 5, 'RELEASE': 6, 'STOP': 7, 'EMG': 8, 'MODE_CHG': 9}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--tool-bin', type=Path, required=True)
    parser.add_argument('--elf', type=Path, default=ROOT / 'FW/M26027_MOBILUS_Agribot/Debug/M26027_MOBILUS_Agribot.elf')
    args = parser.parse_args()
    project = ROOT / 'FW/M26027_MOBILUS_Agribot'
    out = ROOT / 'artifacts/lock-tests'
    out.mkdir(parents=True, exist_ok=True)
    symbols = {}
    nm = subprocess.check_output([str(args.tool_bin / 'arm-none-eabi-nm.exe'), str(args.elf)], text=True)
    for line in nm.splitlines():
        words = line.split()
        if len(words) == 3:
            symbols[words[2]] = int(words[0], 16)

    # Structure offsets from the production headers, compiled with the target compiler.
    fields = {
        'st_CANOPEN_DRV_PROC': ['IS_SET_MOT_INIT', 'IS_DEFAULT_SENT', 'mot_mode_comm', 'mot_mode_run', 'mot_state'],
        'st_CANOPEN_DRV_RCV': ['IS_READY', 'IS_RD_tpdo1', 'IS_RD_tpdo3', 'TIMER_tpdo1', 'TIMER_tpdo3',
                               'tpdo1.CMD.speed_01hz', 'tpdo1.CMD.position', 'tpdo3.CMD.mode', 'tpdo3.CMD.fault'],
        'st_proc_drv_motor': ['torque_ramp_001a_cmd', 'cmd_lost_st', 'gear_cmd', 'mode_cmd', 'speed_mps_cmd', 'torque_001a_cmd', 'brake_pct_cmd', 'stop_cmd', 'emg_cmd',
                              'act_cmd', 'brake_torque_001a_cmd', 'rollback_brk_cmd', 'lock_position_cmd',
                              'ready_st', 'fault_st', 'fb_lost_st', 'lock_st', 'speed_01hz_st', 'position_st', 'position_raw_st'],
    }
    names, values = [], []
    for typename, members in fields.items():
        names.append(typename + '.size')
        values.append(f'sizeof({typename})')
        for member in members:
            names.append(typename + '.' + member)
            values.append(f'offsetof({typename}, {member})')
    names.append('proc_comm.drv_motor')
    values.append('offsetof(st_proc_common_set, drv_motor)')
    source = out / 'layout.c'
    source.write_text('#include "common_ot_util.h"\n#include <stddef.h>\nconst unsigned int layout[] = {\n' + ',\n'.join(values) + '\n};\n', encoding='utf-8')
    include_dirs = ['Core/Inc', 'Drivers/STM32G4xx_HAL_Driver/Inc', 'Drivers/STM32G4xx_HAL_Driver/Inc/Legacy', 'Drivers/CMSIS/Device/ST/STM32G4xx/Include', 'Drivers/CMSIS/Include']
    include_dirs += ['Core/tz_Src/' + d for d in ['include', 'tz_1ms_proc', 'tz_can', 'tz_converter', 'tz_delay', 'tz_fast_memory', 'tz_gpio', 'tz_serial', 'tz_timer', 'tz_flash', 'tz_processor']]
    subprocess.run([str(args.tool_bin / 'arm-none-eabi-gcc.exe'), '-c', str(source), '-o', str(out / 'layout.o'), '-mcpu=cortex-m4', '-mthumb', '-mfpu=fpv4-sp-d16', '-mfloat-abi=hard', '-DUSE_HAL_DRIVER', '-DSTM32G474xx'] + ['-I' + str(project / d) for d in include_dirs], check=True)
    subprocess.run([str(args.tool_bin / 'arm-none-eabi-objcopy.exe'), '-O', 'binary', '-j', '.rodata', str(out / 'layout.o'), str(out / 'layout.bin')], check=True)
    layout = dict(zip(names, struct.unpack('<' + 'I' * len(names), (out / 'layout.bin').read_bytes())))

    uc = Uc(UC_ARCH_ARM, UC_MODE_THUMB | UC_MODE_MCLASS)
    uc.mem_map(0x08000000, 0x80000)
    uc.mem_map(0x20000000, 0x20000)
    uc.mem_map(0x1000, 0x1000)
    uc.reg_write(UC_ARM_REG_C1_C0_2, 0xF << 20)  # Cortex-M4 FPU
    data = args.elf.read_bytes()
    phoff = struct.unpack_from('<I', data, 28)[0]
    phsize, phnum = struct.unpack_from('<HH', data, 42)
    for i in range(phnum):
        kind, offset, vaddr, _, size, _, _, _ = struct.unpack_from('<8I', data, phoff + i * phsize)
        if kind == 1 and size:
            uc.mem_write(vaddr, data[offset:offset + size])
    state = {'tick': 1000}
    frames = []

    def ret(value):
        uc.reg_write(UC_ARM_REG_R0, value & 0xFFFFFFFF)
        uc.reg_write(UC_ARM_REG_PC, uc.reg_read(UC_ARM_REG_LR))

    def hook(_uc, address, _size, _user):
        if address == (symbols['HAL_GetTick'] & ~1):
            ret(state['tick'])
        elif address == (symbols['CANOPEN_DRV_RPDO1_Write'] & ~1):
            frames.append((uc.reg_read(UC_ARM_REG_R0), bytes(uc.mem_read(uc.reg_read(UC_ARM_REG_R1), 8))))
            ret(1)
        elif address in ((symbols['CANOPEN_DRV_RPDO2_Write'] & ~1), (symbols['CANOPEN_DRV_NMT_Write'] & ~1)):
            ret(1)
    uc.hook_add(UC_HOOK_CODE, hook)

    def call(name, *params, f0=None):
        uc.reg_write(UC_ARM_REG_SP, 0x2001F000)
        uc.reg_write(UC_ARM_REG_LR, 0x1001)
        for reg, value in zip([UC_ARM_REG_R0, UC_ARM_REG_R1, UC_ARM_REG_R2, UC_ARM_REG_R3], params):
            uc.reg_write(reg, value & 0xFFFFFFFF)
        if f0 is not None:                                    # hard-float ABI : first float argument in S0
            uc.reg_write(UC_ARM_REG_S0, struct.unpack('<I', struct.pack('<f', f0))[0])
        uc.emu_start(symbols[name] | 1, 0x1000, count=200000)
        assert uc.reg_read(UC_ARM_REG_PC) == 0x1000, name + ' did not return'
        return uc.reg_read(UC_ARM_REG_R0)

    def put(base, typename, member, value, fmt='B'):
        uc.mem_write(base + layout[typename + '.' + member], struct.pack('<' + fmt, value))

    def get(base, typename, member, fmt='B'):
        return struct.unpack('<' + fmt, uc.mem_read(base + layout[typename + '.' + member], struct.calcsize(fmt)))[0]

    def decode(frame):
        mode, value, ref, target = struct.unpack('<BhBi', frame[1])
        return mode, value, ref, target

    for idx, ch in enumerate(CH):
        proc = symbols[f'CANOPEN_DRV_{ch}_PROC_DATA']
        rcv = symbols[f'CANOPEN_DRV_{ch}_RCV_DATA']
        par = symbols[f'CANOPEN_DRV_{ch}_PARSING_DATA']
        drv = symbols['proc_comm'] + layout['proc_comm.drv_motor'] + idx * layout['st_proc_drv_motor.size']
        motor = {'speed': 0, 'pos': 12345, 'fault': 0, 'echo': True}
        # pedal : called every cycle through the command API (on = False -> no call -> command timeout)
        pedal = {'on': True, 'gear': GEAR_P, 'torque': False, 'value': 0.0, 'brake': 0.0, 'ret': 0}

        def send_pedal():
            name = 'Ctrl_Drive_Torque_DRV_CH' if pedal['torque'] else 'Ctrl_Drive_Speed_DRV_CH'
            pedal['ret'] = call(name, idx, pedal['gear'], f0=pedal['value']) & 0xFF
            call('Ctrl_Brake_DRV_CH', idx, f0=pedal['brake'])

        def d_put(member, value, fmt='B'):
            put(drv, 'st_proc_drv_motor', member, value, fmt)

        def d_get(member, fmt='B'):
            return get(drv, 'st_proc_drv_motor', member, fmt)

        def run(ms=10):
            # 10ms cycle : motor feedback (driver raw) -> parsing -> channel command -> channel sequence (x2)
            for _ in range(ms // 10):
                state['tick'] += 10
                put(par, 'st_CANOPEN_DRV_RCV', 'IS_RD_tpdo1', 1)
                put(par, 'st_CANOPEN_DRV_RCV', 'IS_RD_tpdo3', 1)
                put(par, 'st_CANOPEN_DRV_RCV', 'TIMER_tpdo1', state['tick'], 'I')
                put(par, 'st_CANOPEN_DRV_RCV', 'TIMER_tpdo3', state['tick'], 'I')
                put(par, 'st_CANOPEN_DRV_RCV', 'tpdo1.CMD.speed_01hz', motor['speed'], 'i')
                put(par, 'st_CANOPEN_DRV_RCV', 'tpdo1.CMD.position', motor['pos'], 'i')
                put(par, 'st_CANOPEN_DRV_RCV', 'tpdo3.CMD.fault', motor['fault'])
                if motor['echo'] and frames:
                    put(par, 'st_CANOPEN_DRV_RCV', 'tpdo3.CMD.mode', frames[-1][1][0])
                call(f'Proc_Parsing_Data_CANOPEN_DRV_{ch}', 1)
                if pedal['on']:
                    send_pedal()
                call('Proc_Ch_Cmd_CANOPEN_DRV')
                call(f'Processor_Active_CANOPEN_DRV_{ch}')
                call(f'Processor_Active_CANOPEN_DRV_{ch}')

        def act():
            return d_get('act_cmd')

        call('Initialize_Active_CANOPEN_DRV')
        put(rcv, 'st_CANOPEN_DRV_RCV', 'IS_READY', 1)
        put(proc, 'st_CANOPEN_DRV_PROC', 'IS_SET_MOT_INIT', 1)
        put(proc, 'st_CANOPEN_DRV_PROC', 'IS_DEFAULT_SENT', 1)
        frames.clear()

        def set_pedal(**kw):
            pedal.update(kw)

        # 1. P : absolute position lock at the raw driver position, accel ignored in P
        run(50)
        assert act() == ACT['LOCK'], act()
        assert decode(frames[-1]) == (0x03, 100, 0, 12345), decode(frames[-1])
        assert d_get('lock_st') == 1
        set_pedal(value=0.5)
        run(50)
        assert act() == ACT['LOCK'] and pedal['ret'] == OK

        # 2. D + speed 0.5 m/s : release -> speed mode with 0 -> echo confirmed -> drive (vehicle sign x wheel dir)
        frames.clear()
        set_pedal(gear=GEAR_D, value=0.5)
        run(10)
        assert act() == ACT['RELEASE'], act()
        assert decode(frames[0])[:2] == (0x01, 0)
        run(30)
        assert act() == ACT['DRIVE'], act()
        assert decode(frames[-1])[:2] == (0x01, 796 * DIR[ch]), decode(frames[-1])

        # 3. moving forward : R / P refused (old gear kept, accel 0 -> coast), brake 50% ignores accel
        motor['speed'] = 796 * DIR[ch]
        run(30)
        assert d_get('speed_01hz_st', 'i') == 796
        for g in (GEAR_R, GEAR_P):
            set_pedal(gear=g)
            run(10)
            assert pedal['ret'] == REJ_GEAR and d_get('gear_cmd') == GEAR_D and act() == ACT['COAST'], (g, pedal['ret'], act())
        set_pedal(gear=GEAR_D, value=0.5, brake=50.0)
        run(30)
        assert act() == ACT['BRAKE'] and d_get('speed_mps_cmd', 'f') == 0.5        # accel kept but ignored
        brake_tq = d_get('brake_torque_001a_cmd', 'h')
        assert brake_tq == -400, brake_tq
        mode, value, _, _ = decode(frames[-1])
        assert (mode, value) == (0x02, -400 * DIR[ch]), (mode, value)

        # 4. slows down -> stop approx -> lock wait keeps the last reverse torque -> after 1s absolute lock
        motor['speed'] = 50 * DIR[ch]
        run(20)
        hold = d_get('brake_torque_001a_cmd', 'h')
        motor['speed'] = 0
        motor['pos'] = 20000
        run(20)
        assert act() == ACT['LOCK_WAIT'], act()
        assert d_get('brake_torque_001a_cmd', 'h') == hold and hold < 0, hold
        run(900)
        assert act() == ACT['LOCK_WAIT']
        run(200)
        assert act() == ACT['LOCK'], act()
        assert decode(frames[-1]) == (0x03, 100, 0, 20000), decode(frames[-1])

        # 5. locked : brake 0 + accel 0 / gear R / gear N keep the lock and the same target
        set_pedal(value=0.0, brake=0.0)
        for g in (GEAR_R, GEAR_N, GEAR_D):
            set_pedal(gear=g)
            run(150)
            assert pedal['ret'] == OK and act() == ACT['LOCK'], (g, act())
            assert decode(frames[-1])[3] == 20000

        # 6. fault / feedback lost while locked : no stop command, status only
        n = len(frames)
        motor['fault'] = 2
        run(100)
        assert d_get('fault_st') == 2 and act() == ACT['LOCK']
        assert all(f[1][0] == 0x03 for f in frames[n:])
        motor['fault'] = 0

        # 7. release fails (no echo) -> stays locked at the original target, no retry until accel goes to 0
        motor['echo'] = False
        set_pedal(value=0.5)
        run(800)
        assert act() == ACT['LOCK'], act()
        assert d_get('lock_position_cmd', 'i') == 20000
        motor['echo'] = True
        n = len(frames)
        run(300)
        assert act() == ACT['LOCK'] and all(f[1][0] == 0x03 for f in frames[n:])
        set_pedal(value=0.0)
        run(20)
        set_pedal(value=0.5)
        run(60)
        assert act() == ACT['DRIVE'], act()

        # 8. accel 0 + brake 0 while moving : coast (torque 0)
        motor['speed'] = 300 * DIR[ch]
        set_pedal(value=0.0)
        run(20)
        assert act() == ACT['COAST'] and decode(frames[-1])[:2] == (0x02, 0)

        # 9. mode change while moving : torque(coast) -> speed starts from the actual speed, value after echo
        frames.clear()
        set_pedal(value=0.5)
        run(10)
        assert act() == ACT['MODE_CHG'], act()
        assert decode(frames[0])[:2] == (0x01, 300 * DIR[ch]), decode(frames[0])
        run(30)
        assert act() == ACT['DRIVE'] and decode(frames[-1])[:2] == (0x01, 796 * DIR[ch]), (act(), decode(frames[-1]))
        #    speed -> torque 20 % (= 300) : torque 0 first, after echo ramp up RAMP_STEP per cycle
        frames.clear()
        set_pedal(torque=True, value=20.0)
        run(10)
        assert act() == ACT['MODE_CHG'] and decode(frames[0])[:2] == (0x02, 0), (act(), decode(frames[0]))
        run(30)
        ramp = d_get('torque_ramp_001a_cmd', 'h')
        assert act() == ACT['DRIVE'] and 0 < ramp < 300 and ramp % RAMP_STEP == 0, (act(), ramp)
        run(400)
        assert d_get('torque_ramp_001a_cmd', 'h') == 300 and decode(frames[-1])[:2] == (0x02, 300 * DIR[ch]), decode(frames[-1])
        #    accel 0 : ramp down (still DRIVE) -> coast at 0
        set_pedal(value=0.0)
        run(50)
        assert act() == ACT['DRIVE'] and d_get('torque_ramp_001a_cmd', 'h') == 300 - 5 * RAMP_STEP
        run(300)
        assert act() == ACT['COAST'] and d_get('torque_ramp_001a_cmd', 'h') == 0
        #    brake while ramping : brake at once, ramp reset
        set_pedal(value=20.0)
        run(100)
        assert act() == ACT['DRIVE'] and d_get('torque_ramp_001a_cmd', 'h') > 0
        set_pedal(brake=50.0)
        run(10)
        assert act() == ACT['BRAKE'] and d_get('torque_ramp_001a_cmd', 'h') == 0
        set_pedal(torque=False, value=0.0, brake=0.0)
        run(20)
        assert act() == ACT['COAST'], act()

        # 10. D + accel 0 + rolling backwards : automatic brake in gear direction -> lock
        motor['speed'] = -200 * DIR[ch]
        run(20)
        assert act() == ACT['BRAKE'] and d_get('rollback_brk_cmd') == 1
        assert d_get('brake_torque_001a_cmd', 'h') == 400        # 50% x 8.00A, gear direction, no fade
        motor['speed'] = 0
        run(1100)
        assert act() == ACT['LOCK']

        # 11. R gear sign : moving backwards = + (wheel dir and gear applied in parsing)
        set_pedal(gear=GEAR_R)
        run(10)
        motor['speed'] = -300 * DIR[ch]
        run(20)
        assert d_get('gear_cmd') == GEAR_R and d_get('speed_01hz_st', 'i') == 300

        # 12. emergency stop : 0x11 only, drive refused, after release accel must go 0 once
        motor['speed'] = 0
        frames.clear()
        call('Ctrl_Emg_Stop_DRV_CH', idx)
        set_pedal(value=0.5)
        run(50)
        assert act() == ACT['EMG'] and [f[1][0] for f in frames] == [0x11] and pedal['ret'] == REJ_EMG
        call('Ctrl_Release_DRV_CH', idx)
        run(100)
        assert act() == ACT['EMG'] and [f[1][0] for f in frames] == [0x11] and pedal['ret'] == REJ_WAIT
        set_pedal(value=0.0)
        run(10)
        assert pedal['ret'] == OK
        set_pedal(value=0.5)
        run(60)
        assert act() == ACT['DRIVE'], act()

        # 13. normal stop (FailSafe) : 0x10 only, accel does not release it, Release does (mode change confirm -> drive)
        set_pedal(value=0.0)
        run(20)
        frames.clear()
        call('Ctrl_Stop_DRV_CH', idx)
        run(50)
        assert act() == ACT['STOP'] and [f[1][0] for f in frames] == [0x10]
        set_pedal(value=0.5)
        run(200)
        assert d_get('stop_cmd') == 1 and act() == ACT['STOP'] and [f[1][0] for f in frames] == [0x10], act()
        call('Ctrl_Release_DRV_CH', idx)
        run(60)
        assert d_get('stop_cmd') == 0 and act() == ACT['DRIVE'], act()

        # 14. N is always accepted while moving, accel ignored -> coast
        motor['speed'] = -300 * DIR[ch]
        set_pedal(gear=GEAR_N)
        run(20)
        assert pedal['ret'] == OK and d_get('gear_cmd') == GEAR_N and act() == ACT['COAST'], act()

        # 15. command timeout : no API call for 300ms -> brake -> lock
        motor['speed'] = 0
        set_pedal(gear=GEAR_D)
        run(20)
        motor['speed'] = 300 * DIR[ch]
        run(60)
        assert act() == ACT['DRIVE'], act()
        pedal['on'] = False
        run(250)
        assert d_get('cmd_lost_st') == 0 and act() == ACT['DRIVE']
        run(100)
        assert d_get('cmd_lost_st') == 1 and act() == ACT['BRAKE'], act()
        motor['speed'] = 0
        run(1100)
        assert act() == ACT['LOCK'], act()
        pedal['on'] = True
        set_pedal(value=0.0)
        run(20)
        assert d_get('cmd_lost_st') == 0 and act() == ACT['LOCK']
        print(f'PASS {ch}: P lock, gear rules, release confirm, brake ignores accel -> lock wait -> lock, gear change hold, '
              f'fault no-stop, release fail, coast, mode change confirm, torque ramp, rollback brake, R sign, EMG wait, STOP release, N, timeout')

if __name__ == '__main__':
    main()
