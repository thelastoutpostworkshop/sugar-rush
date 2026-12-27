"""Run the engine's linked instructions on a host with Python 3.10+ and Xtensa GCC.

This is a test helper for engine.S, not a CPU or peripheral simulator. GNU
objdump decodes the opcodes. Only the integer subset and call8 ABI used by
the engine are modeled. Register windows are unbounded, with no interrupts.
"""

from functools import lru_cache
from pathlib import Path
import re
import shutil
import struct
import subprocess
import tempfile

MASK = 0xFFFFFFFF
SOURCE = Path(__file__).resolve().parents[1] / 'engine.S'


@lru_cache(maxsize=1)
def disassemble():
    prefix = 'xtensa-esp32s3-elf-'
    gcc = shutil.which(prefix + 'gcc')
    if not gcc:
        tools = Path.home() / 'AppData/Local/Arduino15/packages/esp32/tools'
        installed = sorted(tools.glob(f'esp-x32/*/bin/{prefix}gcc.exe'))
        if not installed:
            raise FileNotFoundError(f'Add {prefix}gcc and its binutils to PATH')
        gcc = installed[-1]
    dump = Path(gcc).with_name(prefix + 'objdump' + Path(gcc).suffix)
    with tempfile.TemporaryDirectory() as tmp:
        elf = Path(tmp) / 'engine.elf'
        subprocess.run([gcc, '-nostdlib', '-Wl,-Ttext=0x10000,-e,0x10000',
                        SOURCE, '-o', elf], check=True)
        return subprocess.check_output([dump, '-s', '-d', '-j', '.text', '-j', '.rodata', elf], text=True)


def signed(n):
    return n if n < 0x80000000 else n - 0x100000000


class Xtensa:
    def __init__(self, disassembly=None):
        # Poison unallocated memory and trap accidental absolute references.
        # All public ABI tests place game state at or above the first page.
        self.mem = bytearray([0xa5]) * 65536
        self.code = {}
        self.symbols = {}
        # Use the bytes from the linked ELF for both the literal pool and
        # read-only campaign data. Game state stays in separate writable RAM.
        flash = {}
        for line in (disassembly or disassemble()).splitlines():
            if line.startswith('Disassembly of section .rodata'):
                break
            data = re.match(r'^ ([0-9a-f]+) ((?:[0-9a-f]{8} ){1,4})', line)
            if data:
                addr = int(data[1], 16)
                for i, value in enumerate(bytes.fromhex(data[2])):
                    flash[addr+i] = value
                continue
            label = re.match(r'^([0-9a-f]+) <(.*)>:', line)
            if label:
                self.symbols[label[2]] = int(label[1], 16)
                continue
            ins = re.match(r'^\s*([0-9a-f]+):\s+([0-9a-f]+)\s*(.*)', line)
            if not ins:
                continue
            pc, raw, asm = int(ins[1], 16), ins[2], ins[3]
            if not asm or asm.startswith('.'):
                continue
            op, *operands = asm.split('<')[0].replace(',', ' ').split()
            op = op.removesuffix('.n')
            args = [0] * 4
            for i, value in enumerate(operands):
                if op == 'l32r' and i == 1:
                    args[i] = int(value, 16)
                elif i == len(operands) - 1 and (op.startswith('b') or op in ('j', 'call8')):
                    args[i] = int(value, 16)
                elif value.startswith('a'):
                    args[i] = int(value[1:])
                else:
                    args[i] = int(value, 0)
            if op == 'l32r':
                op, args[1] = 'movi', sum(flash[args[1]+i] << (8*i) for i in range(4))
            self.code[pc] = (pc + len(raw) // 2, op, *args)

        self.flash = flash

    def call(self, symbol, *args):
        r = [0xDEADBEEF] * 16
        r[1] = 65536
        r[2:2 + len(args)] = [v & MASK for v in args]
        stack = []
        pc = self.symbols[symbol]
        code, mem = self.code, self.mem
        for _ in range(2_000_000):
            nxt, op, d, a, b, c = code[pc]
            if op in ('l8ui','s8i','l32i','s32i') and r[a]+b < 4096:
                raise ValueError(f'Invalid low address {r[a]+b:#x} in {pc:#x}')
            match op:
                case 'entry': r[1] -= a
                case 'call8':
                    stack.append((nxt, r))
                    r = [0, r[1]] + r[10:] + [0xDEADBEEF] * 8
                    nxt = d
                case 'retw':
                    if not stack:
                        return r[2]
                    nxt, caller = stack.pop()
                    caller[8:] = r[:8]
                    r = caller
                case 'mov': r[d] = r[a]
                case 'movi': r[d] = a & MASK
                case 'l8ui':
                    addr = r[a] + b
                    r[d] = mem[addr] if addr < len(mem) else self.flash[addr]
                case 's8i': mem[r[a] + b] = r[d] & 255
                case 'l32i' | 's32i':
                    addr = r[a] + b
                    if addr & 3:
                        raise ValueError(f'Unaligned word at {addr:#x} in {pc:#x}')
                    if op == 'l32i' and addr >= len(mem):
                        r[d] = sum(self.flash[addr+i] << (8*i) for i in range(4))
                    elif op == 'l32i':
                        r[d] = struct.unpack_from('<I', mem, addr)[0]
                    else:
                        struct.pack_into('<I', mem, addr, r[d])
                case 'add': r[d] = (r[a] + r[b]) & MASK
                case 'addi' | 'addmi': r[d] = (r[a] + b) & MASK
                case 'sub': r[d] = (r[a] - r[b]) & MASK
                case 'neg': r[d] = -r[a] & MASK
                case 'abs': r[d] = abs(signed(r[a]))
                case 'min': r[d] = min(signed(r[a]), signed(r[b])) & MASK
                case 'max': r[d] = max(signed(r[a]), signed(r[b])) & MASK
                case 'mull': r[d] = (r[a] * r[b]) & MASK
                case 'remu': r[d] = r[a] % r[b]
                case 'and': r[d] = r[a] & r[b]
                case 'or': r[d] = r[a] | r[b]
                case 'xor': r[d] = r[a] ^ r[b]
                case 'slli': r[d] = (r[a] << b) & MASK
                case 'srli': r[d] = r[a] >> b
                case 'extui': r[d] = (r[a] >> b) & ((1 << c) - 1)
                case 'j': nxt = d
                case 'bltz': nxt = a if signed(r[d]) < 0 else nxt
                case 'beqz': nxt = a if r[d] == 0 else nxt
                case 'bnez': nxt = a if r[d] != 0 else nxt
                case 'beq': nxt = b if r[d] == r[a] else nxt
                case 'bne': nxt = b if r[d] != r[a] else nxt
                case 'blt': nxt = b if signed(r[d]) < signed(r[a]) else nxt
                case 'bge': nxt = b if signed(r[d]) >= signed(r[a]) else nxt
                case 'bltu': nxt = b if r[d] < r[a] else nxt
                case 'bgeu': nxt = b if r[d] >= r[a] else nxt
                case 'beqi': nxt = b if signed(r[d]) == a else nxt
                case 'bnei': nxt = b if signed(r[d]) != a else nxt
                case 'blti': nxt = b if signed(r[d]) < a else nxt
                case 'bgei': nxt = b if signed(r[d]) >= a else nxt
                case 'nop': pass
                case _: raise NotImplementedError(f'{op} at {pc:#x}')
            pc = nxt
        raise RuntimeError(f'Instruction limit in {symbol} at {pc:#x}')
