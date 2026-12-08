"""Run the built STM32 firmware in Unicorn and check the drive command API and channel command flow
(gear rules / accel / mode change confirm / brake -> lock wait -> absolute position lock -> release, stop, emergency stop).

Build first, then run with Python 3 and `pip install unicorn`:
  python tests/test_canopen_drv_lock.py --tool-bin <ARM GCC bin directory> [--elf <elf>]
Default elf: FW/M26027_MOBILUS_Agribot/Debug/M26027_MOBILUS_Agribot.elf (with --gc-sections, keep unused APIs: -u Ctrl_Brake_DRV_CH -u Ctrl_Stop_DRV_CH -u Ctrl_Emg_Stop_DRV_CH -u Ctrl_Emg_Release_DRV_CH).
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
DIR = {'FL': 1, 'FR': -1, 'RL': 1, 'RR': -1}            # CANOPEN_DRV_DIR_xx
GEAR_P, GEAR_R, GEAR_N, GEAR_D = 0, 1, 2, 3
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
        'st_proc_drv_motor': ['gear_cmd', 'mode_cmd', 'speed_mps_cmd', 'torque_001a_cmd', 'brake_pct_cmd', 'stop_cmd', 'emg_cmd',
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

        # Command API (drv_ch_api.h) for this channel
        def gear(g):
            return call('Ctrl_Gear_DRV_CH', idx, g) & 0xFF

        def speed(mps):
            return call('Ctrl_Speed_DRV_CH', idx, f0=mps) & 0xFF

        def torque(a001):
            return call('Ctrl_Torque_DRV_CH', idx, a001) & 0xFF

        def brake(pct):
            return call('Ctrl_Brake_DRV_CH', idx, f0=pct) & 0xFF

        def coast():
            return call('Ctrl_Coast_DRV_CH', idx) & 0xFF

        # 1. P : absolute position lock at the raw driver position
        run(50)
        assert act() == ACT['LOCK'], act()
        assert decode(frames[-1]) == (0x03, 100, 0, 12345), decode(frames[-1])
        assert d_get('lock_st') == 1
        assert speed(0.5) == 0                                  # accel refused in P

        # 2. D + speed 0.5 m/s : release -> speed mode with 0 -> echo confirmed -> drive (vehicle sign x wheel dir)
        frames.clear()
        assert gear(GEAR_D) == 1 and speed(0.5) == 1
        run(10)
        assert act() == ACT['RELEASE'], act()
        assert decode(frames[0])[:2] == (0x01, 0)
        run(30)
        assert act() == ACT['DRIVE'], act()
        assert decode(frames[-1])[:2] == (0x01, 796 * DIR[ch]), decode(frames[-1])

        # 3. moving forward : R / P refused, then brake 50% -> accel forced 0, reverse torque, gear sign + = forward
        motor['speed'] = 796 * DIR[ch]
        run(30)
        assert d_get('speed_01hz_st', 'i') == 796
        assert gear(GEAR_R) == 0 and gear(GEAR_P) == 0 and d_get('gear_cmd') == GEAR_D
        assert brake(50.0) == 1 and d_get('speed_mps_cmd', 'f') == 0.0
        run(30)
        assert act() == ACT['BRAKE']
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

        # 5. locked : brake 0 / gear R / gear N keep the lock and the same target
        brake(0.0)
        for g in (GEAR_R, GEAR_N, GEAR_D):
            assert gear(g) == 1
            run(150)
            assert act() == ACT['LOCK'], (g, act())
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
        speed(0.5)
        run(800)
        assert act() == ACT['LOCK'], act()
        assert d_get('lock_position_cmd', 'i') == 20000
        motor['echo'] = True
        n = len(frames)
        run(300)
        assert act() == ACT['LOCK'] and all(f[1][0] == 0x03 for f in frames[n:])
        coast()
        run(20)
        speed(0.5)
        run(60)
        assert act() == ACT['DRIVE'], act()

        # 8. accel 0 + brake 0 while moving : coast (torque 0)
        motor['speed'] = 300 * DIR[ch]
        coast()
        run(20)
        assert act() == ACT['COAST'] and decode(frames[-1])[:2] == (0x02, 0)

        # 9. mode change while moving : torque(coast) -> speed starts from the actual speed, value after echo
        frames.clear()
        speed(0.5)
        run(10)
        assert act() == ACT['MODE_CHG'], act()
        assert decode(frames[0])[:2] == (0x01, 300 * DIR[ch]), decode(frames[0])
        run(30)
        assert act() == ACT['DRIVE'] and decode(frames[-1])[:2] == (0x01, 796 * DIR[ch]), (act(), decode(frames[-1]))
        #    speed -> torque : torque 0 first, value after echo
        frames.clear()
        torque(200)
        run(10)
        assert act() == ACT['MODE_CHG'] and decode(frames[0])[:2] == (0x02, 0), (act(), decode(frames[0]))
        run(30)
        assert act() == ACT['DRIVE'] and decode(frames[-1])[:2] == (0x02, 200 * DIR[ch]), (act(), decode(frames[-1]))
        coast()
        run(20)

        # 10. D + accel 0 + rolling backwards : automatic brake in gear direction -> lock
        motor['speed'] = -200 * DIR[ch]
        run(20)
        assert act() == ACT['BRAKE'] and d_get('rollback_brk_cmd') == 1
        assert d_get('brake_torque_001a_cmd', 'h') == 400        # 50% x 8.00A, gear direction, no fade
        motor['speed'] = 0
        run(1100)
        assert act() == ACT['LOCK']

        # 11. R gear sign : moving backwards = + (wheel dir and gear applied in parsing)
        assert gear(GEAR_R) == 1
        motor['speed'] = -300 * DIR[ch]
        run(20)
        assert d_get('speed_01hz_st', 'i') == 300

        # 12. emergency stop : 0x11 only, accel refused, kept after release until accel
        motor['speed'] = 0
        frames.clear()
        call('Ctrl_Emg_Stop_DRV_CH', idx)
        run(50)
        assert act() == ACT['EMG'] and [f[1][0] for f in frames] == [0x11]
        assert speed(0.5) == 0
        call('Ctrl_Emg_Release_DRV_CH', idx)
        run(100)
        assert act() == ACT['EMG'] and [f[1][0] for f in frames] == [0x11]

        # 13. normal stop : 0x10 only, accel releases it (mode change confirm -> drive)
        frames.clear()
        call('Ctrl_Stop_DRV_CH', idx)
        run(50)
        assert act() == ACT['STOP'] and [f[1][0] for f in frames] == [0x10]
        assert speed(0.5) == 1 and d_get('stop_cmd') == 0
        run(60)
        assert act() == ACT['DRIVE'], act()

        # 14. N is always accepted (accel 0 -> coast), accel refused in N
        motor['speed'] = -300 * DIR[ch]
        assert gear(GEAR_N) == 1 and speed(0.5) == 0
        run(20)
        assert act() == ACT['COAST'], act()
        print(f'PASS {ch}: P lock, gear rules, release confirm, brake -> lock wait -> lock, gear change hold, fault no-stop, '
              f'release fail, coast, mode change confirm, rollback brake, R sign, EMG, STOP, N')

if __name__ == '__main__':
    main()
