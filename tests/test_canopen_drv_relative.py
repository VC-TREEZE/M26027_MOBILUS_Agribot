"""Run the built STM32 firmware in Unicorn, replacing CAN I/O and the HAL clock.

Build Debug first, then run with Python 3 and `pip install unicorn`:
  python tests/test_canopen_drv_relative.py --tool-bin <ARM GCC bin directory>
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
from unicorn.arm_const import UC_ARM_REG_SP, UC_ARM_REG_LR, UC_ARM_REG_PC, UC_ARM_REG_R0, UC_ARM_REG_R1, UC_ARM_REG_R2, UC_ARM_REG_R3, UC_ARM_REG_C1_C0_2


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--tool-bin', type=Path, required=True)
    args = parser.parse_args()
    project = ROOT / 'FW/M26027_MOBILUS_Agribot'
    out = ROOT / 'artifacts/relative-position-tests'
    out.mkdir(parents=True, exist_ok=True)
    elf = project / 'Debug/M26027_MOBILUS_Agribot.elf'
    symbols = {}
    nm = subprocess.check_output([str(args.tool_bin / 'arm-none-eabi-nm.exe'), str(elf)], text=True)
    for line in nm.splitlines():
        words = line.split()
        if len(words) == 3:
            symbols[words[2]] = int(words[0], 16)

    # Read structure offsets from the production headers with the target compiler.
    fields = {
        'st_CANOPEN_DRV_PROC': ['IS_SET_MOT_INIT', 'IS_SET_COMM', 'IS_DEFAULT_SENT', 'mot_mode_comm', 'mot_mode_run', 'test_step', 'err_code', 'set_limit.MaxSpeed'],
        'st_CANOPEN_DRV_RCV': ['IS_READY', 'IS_RD_tpdo1', 'IS_RD_tpdo3', 'ALIVE_tpdo3', 'TIMER_tpdo1', 'TIMER_tpdo3', 'tpdo1.CMD.speed_01hz', 'tpdo3.CMD.mode', 'tpdo3.CMD.fault', 'tpdo3.CMD.err_register'],
        'st_proc_drv_motor': ['ready_st', 'mode_cmd', 'gear_cmd', 'relative_position_cmd', 'position_speed_01hz_cmd', 'position_request_cmd', 'position_request_st', 'emg_cmd', 'speed_01hz_st', 'act_cmd'],
    }
    names, values = [], []
    for typename, members in fields.items():
        names.append(typename + '.size')
        values.append(f'sizeof({typename})')
        for member in members:
            names.append(typename + '.' + member)
            values.append(f'offsetof({typename}, {member})')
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
    data = elf.read_bytes()
    phoff = struct.unpack_from('<I', data, 28)[0]
    phsize, phnum = struct.unpack_from('<HH', data, 42)
    for i in range(phnum):
        kind, offset, vaddr, _, size, _, _, _ = struct.unpack_from('<8I', data, phoff + i * phsize)
        if kind == 1 and size:
            uc.mem_write(vaddr, data[offset:offset + size])
    tick = 1000
    fifo = True
    frames = []

    def ret(value):
        uc.reg_write(UC_ARM_REG_R0, value & 0xFFFFFFFF)
        uc.reg_write(UC_ARM_REG_PC, uc.reg_read(UC_ARM_REG_LR))

    def hook(_uc, address, _size, _user):
        if address == (symbols['HAL_GetTick'] & ~1):
            ret(tick)
        elif address == (symbols['CANOPEN_DRV_RPDO1_Write'] & ~1):
            if fifo:
                frames.append((uc.reg_read(UC_ARM_REG_R0), bytes(uc.mem_read(uc.reg_read(UC_ARM_REG_R1), 8))))
            ret(int(fifo))
        elif address in ((symbols['CANOPEN_DRV_RPDO2_Write'] & ~1), (symbols['CANOPEN_DRV_NMT_Write'] & ~1)):
            ret(1)
    uc.hook_add(UC_HOOK_CODE, hook)

    def call(name, *params):
        uc.reg_write(UC_ARM_REG_SP, 0x2001F000)
        uc.reg_write(UC_ARM_REG_LR, 0x1001)
        for reg, value in zip([UC_ARM_REG_R0, UC_ARM_REG_R1, UC_ARM_REG_R2, UC_ARM_REG_R3], params):
            uc.reg_write(reg, value & 0xFFFFFFFF)
        uc.emu_start(symbols[name] | 1, 0x1000, count=100000)
        assert uc.reg_read(UC_ARM_REG_PC) == 0x1000, name + ' did not return'
        return uc.reg_read(UC_ARM_REG_R0)

    def put(base, typename, member, value, fmt='B'):
        uc.mem_write(base + layout[typename + '.' + member], struct.pack('<' + fmt, value))

    def get(base, typename, member, fmt='B'):
        return struct.unpack('<' + fmt, uc.mem_read(base + layout[typename + '.' + member], struct.calcsize(fmt)))[0]

    for idx, ch in enumerate(['FL', 'FR', 'RL', 'RR']):
        proc = symbols[f'CANOPEN_DRV_{ch}_PROC_DATA']
        rcv = symbols[f'CANOPEN_DRV_{ch}_RCV_DATA']
        par = symbols[f'CANOPEN_DRV_{ch}_PARSING_DATA']
        api = f'Ctrl_Relative_Position_Mode_CANOPEN_DRV_{ch}'
        process = f'Processor_Active_CANOPEN_DRV_{ch}'

        def fresh():
            for member in ['IS_RD_tpdo1', 'IS_RD_tpdo3']:
                put(par, 'st_CANOPEN_DRV_RCV', member, 1)
            for member in ['TIMER_tpdo1', 'TIMER_tpdo3']:
                put(par, 'st_CANOPEN_DRV_RCV', member, tick, 'I')

        def ready():
            call(f'Reset_Active_CANOPEN_DRV_{ch}')
            uc.mem_write(par, bytes(layout['st_CANOPEN_DRV_RCV.size']))
            put(rcv, 'st_CANOPEN_DRV_RCV', 'IS_READY', 1)
            put(proc, 'st_CANOPEN_DRV_PROC', 'IS_SET_MOT_INIT', 1)
            put(proc, 'st_CANOPEN_DRV_PROC', 'IS_DEFAULT_SENT', 1)
            fresh()
            frames.clear()

        ready()
        # Init must emit 0x23 for 0x2008 immediately; accel remains independently 16-bit.
        request = 0x2001E000
        assert call(f'Init_Param_Make_CANOPEN_DRV_{ch}', 0, request) == 1
        assert bytes(uc.mem_read(request, 4)) == b'\x23\x08\x20\x00'
        assert call(f'Init_Param_Make_CANOPEN_DRV_{ch}', 1, request) == 1
        assert bytes(uc.mem_read(request, 4)) == b'\x2b\x06\x20\x00'

        for delta in [0, 300, -300]:
            ready()
            assert call(api, delta, 100) == 1
            fifo = False
            call(process)
            assert not frames
            fifo = True
            call(process)
            expected = delta * (1 if ch in ['FL', 'RL'] else -1)
            assert frames == [(idx + 5, b'\x03\x64\x00\x01' + struct.pack('<i', expected))]
            # Stale echo must not activate the request.
            put(par, 'st_CANOPEN_DRV_RCV', 'tpdo3.CMD.mode', 3)
            call(process)
            assert get(proc, 'st_CANOPEN_DRV_PROC', 'test_step') == 1
            put(par, 'st_CANOPEN_DRV_RCV', 'ALIVE_tpdo3', 1)
            call(process)
            assert get(proc, 'st_CANOPEN_DRV_PROC', 'test_step') == 2
            for _ in range(20):
                tick += 50
                fresh()
                call(process)
            assert len(frames) == 1, 'relative command was replayed'
            # Feedback loss requests stop; the relative command is never retried.
            tick += 101
            call(process)
            assert get(proc, 'st_CANOPEN_DRV_PROC', 'err_code') == 7
            call(process)
            assert frames[-1][1][0] == 0x10

        ready()
        for speed in [0, 32768, 65535]:
            assert call(api, 0, speed) == 0
        put(par, 'st_CANOPEN_DRV_RCV', 'tpdo1.CMD.speed_01hz', 1000, 'i')
        assert call(api, 0, 100) == 0
        put(par, 'st_CANOPEN_DRV_RCV', 'tpdo1.CMD.speed_01hz', 0, 'i')
        put(par, 'st_CANOPEN_DRV_RCV', 'tpdo3.CMD.fault', 3)
        assert call(api, 0, 100) == 0
        put(par, 'st_CANOPEN_DRV_RCV', 'tpdo3.CMD.fault', 0)
        if ch in ['FR', 'RR']:
            assert call(api, -2147483648, 100) == 0

        ready()
        assert call(api, 100, 100) == 1
        call(process)
        tick += 200
        fresh()
        call(process)
        assert get(proc, 'st_CANOPEN_DRV_PROC', 'err_code') == 4
        call(process)
        assert [frame[1][0] for frame in frames] == [3, 0x10]

        ready()
        put(proc, 'st_CANOPEN_DRV_PROC', 'IS_DEFAULT_SENT', 0)
        assert call(api, 0, 100) == 1
        call(process)
        assert frames[0][1][0] == 3, 'startup default overwrote position'
        put(par, 'st_CANOPEN_DRV_RCV', 'tpdo3.CMD.mode', 3)
        put(par, 'st_CANOPEN_DRV_RCV', 'ALIVE_tpdo3', 1)
        call(process)
        put(par, 'st_CANOPEN_DRV_RCV', 'tpdo3.CMD.fault', 3)
        call(process)
        assert get(proc, 'st_CANOPEN_DRV_PROC', 'err_code') == 6
        call(process)
        assert frames[-1][1][0] == 0x10

        ready()
        assert call(api, 0, 100) == 1
        put(par, 'st_CANOPEN_DRV_RCV', 'tpdo1.CMD.speed_01hz', 1000, 'i')
        call(process)
        call(process)
        assert [frame[1][0] for frame in frames] == [0x10]

        ready()
        assert call(api, 300, 100) == 1
        call(f'Ctrl_Stop_CANOPEN_DRV_{ch}', 0x11)
        call(process)
        assert [frame[1][0] for frame in frames] == [0x11]
        ready()
        assert get(proc, 'st_CANOPEN_DRV_PROC', 'IS_SET_COMM') == 0
        print(f'PASS {ch}: Init width, frame/direction, FIFO retry, fresh echo, one-shot hold, feedback loss, rejection, mode timeout')

    # Exercise the actual periodic command layer: sequence latch, same-delta rearm,
    # emergency override, mode exit, and discard of stale requests on reconnect.
    call('Initialize_Ch_Cmd_CANOPEN_DRV')
    for idx, ch in enumerate(['FL', 'FR', 'RL', 'RR']):
        call(f'Reset_Active_CANOPEN_DRV_{ch}')
        put(symbols[f'CANOPEN_DRV_{ch}_PROC_DATA'], 'st_CANOPEN_DRV_PROC', 'IS_SET_MOT_INIT', 1)
        put(symbols[f'CANOPEN_DRV_{ch}_PROC_DATA'], 'st_CANOPEN_DRV_PROC', 'IS_DEFAULT_SENT', 1)
    # Invoke the production periodic worker with its own channel function table.
    table = symbols['DRV_CH_CMD_FUNC']
    drv = 0x2001D000
    latch = 0x2001D800
    uc.mem_write(drv, bytes(layout['st_proc_drv_motor.size']))
    put(drv, 'st_proc_drv_motor', 'ready_st', 1)
    put(drv, 'st_proc_drv_motor', 'mode_cmd', 2)
    put(drv, 'st_proc_drv_motor', 'position_request_cmd', 1, 'I')
    put(drv, 'st_proc_drv_motor', 'relative_position_cmd', 300, 'i')
    par = symbols['CANOPEN_DRV_FL_PARSING_DATA']
    uc.mem_write(par, bytes(layout['st_CANOPEN_DRV_RCV.size']))
    fresh()
    call('Proc_Ch_CANOPEN_DRV', drv, table, latch)
    assert get(drv, 'st_proc_drv_motor', 'position_request_st', 'I') == 1
    frames.clear()
    call('Processor_Active_CANOPEN_DRV_FL')
    put(par, 'st_CANOPEN_DRV_RCV', 'tpdo3.CMD.mode', 3)
    put(par, 'st_CANOPEN_DRV_RCV', 'ALIVE_tpdo3', 1)
    call('Processor_Active_CANOPEN_DRV_FL')
    for _ in range(20):
        tick += 50
        fresh()
        call('Proc_Ch_CANOPEN_DRV', drv, table, latch)
        call('Processor_Active_CANOPEN_DRV_FL')
    assert len(frames) == 1
    put(drv, 'st_proc_drv_motor', 'position_request_cmd', 2, 'I')
    call('Proc_Ch_CANOPEN_DRV', drv, table, latch)
    call('Processor_Active_CANOPEN_DRV_FL')
    assert len(frames) == 2
    put(drv, 'st_proc_drv_motor', 'emg_cmd', 1)
    call('Proc_Ch_CANOPEN_DRV', drv, table, latch)
    call('Processor_Active_CANOPEN_DRV_FL')
    assert frames[-1][1][0] == 0x10
    put(drv, 'st_proc_drv_motor', 'emg_cmd', 0)
    call('Proc_Ch_CANOPEN_DRV', drv, table, latch)
    assert get(drv, 'st_proc_drv_motor', 'act_cmd') == 1
    put(drv, 'st_proc_drv_motor', 'ready_st', 0)
    put(drv, 'st_proc_drv_motor', 'position_request_cmd', 3, 'I')
    call('Proc_Ch_CANOPEN_DRV', drv, table, latch)
    assert get(drv, 'st_proc_drv_motor', 'position_request_st', 'I') == 3
    print('PASS channel command layer: periodic hold, explicit repeat, emergency override, stale request discard')


if __name__ == '__main__':
    main()
