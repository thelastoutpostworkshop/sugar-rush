"""Optional native backend for the offline campaign simulator.

Generate straight-line C from the *linked* instructions decoded by xtensa.py.
This only handles the same integer subset and call8 ABI as the test interpreter.
Build in a temporary directory, using the local C compiler. No firmware upload.
"""

import ctypes as ct
from pathlib import Path
import os
import shutil
import subprocess
import sys
import tempfile

from xtensa import MASK, Xtensa


PRELUDE = """
#include <stdint.h>
#include <string.h>
#include <setjmp.h>
typedef uint32_t word;
typedef int32_t sword;
typedef struct {
    uint8_t *mem;
    const uint8_t *flash;
    unsigned limit, loops;
    jmp_buf error;
} Machine;

static inline uint8_t *ram(Machine *m, word p, unsigned n, unsigned pc) {
    if (p < 4096 || p > 65536-n || (p & (n-1))) longjmp(m->error, pc);
    return m->mem+p;
}
static inline const uint8_t *readable(Machine *m, word p, unsigned n, unsigned pc) {
    if (p < 65536) return ram(m, p, n, pc);
    if (p > m->limit-n || (p & (n-1))) longjmp(m->error, pc);
    return m->flash + (p-65536);
}
static inline word load32(Machine *m, word p, unsigned pc) {
    word v;
    memcpy(&v, readable(m,p,4,pc), 4);
    return v;
}
static inline void store32(Machine *m, word p, word v, unsigned pc) {
    memcpy(ram(m,p,4,pc), &v, 4);
}
"""


def instruction(pc, op, d, a, b, c):
    """Return C source and any direct branch target."""
    dst, x, y = f'r[{d}]', f'r[{a}]', f'r[{b}]'
    address = f'{x}+{b}u'
    if op == 'entry':
        return f'r[1] -= {a};', None
    if op == 'retw':
        return 'return;', None
    if op == 'call8':
        # A call rotates the register window. Caller a10..a15 become
        # callee a2..a7, and callee a0..a7 overlap caller a8..a15.
        return (f'{{ word child[16]; '
                'child[0]=0; child[1]=r[1]; memcpy(child+2,r+10,24); '
                'for (int i=8;i<16;i++) child[i]=0xdeadbeefu; '
                f'f{d}(m,child); memcpy(r+8,child,32); }}'), None
    if op == 'nop':
        return ';', None
    if op == 'ill':
        return f'longjmp(m->error,{pc});', None
    if op == 's8i':
        return f'*ram(m,{address},1,{pc}) = (uint8_t){dst};', None
    if op == 's32i':
        return f'store32(m,{address},{dst},{pc});', None
    if op == 'j':
        return f'goto L{d};', d
    if op.startswith('b'):
        name = op[1:].rstrip('iuz')
        sign = '' if op.endswith('u') else '(sword)'
        cmp = {'eq': '==', 'ne': '!=', 'lt': '<', 'ge': '>='}[name]
        rhs = '0' if op.endswith('z') else str(a) if op.endswith('i') else sign+x
        target = a if op.endswith('z') else b
        return f'if ({sign}{dst} {cmp} {rhs}) goto L{target};', target

    binary = {'add': '+', 'sub': '-', 'mull': '*', 'and': '&', 'or': '|', 'xor': '^'}
    if op in binary:
        expr = f'{x} {binary[op]} {y}'
    elif op in ('addi', 'addmi'):
        expr = f'{x} + {b & MASK}u'
    elif op in ('min', 'max'):
        cmp = '<' if op == 'min' else '>'
        expr = f'(sword){x} {cmp} (sword){y} ? {x} : {y}'
    elif op == 'abs':
        expr = f'(sword){x} < 0 ? 0u-{x} : {x}'
    elif op == 'neg':
        expr = f'0u-{x}'
    elif op == 'remu':
        return f'if (!{y}) longjmp(m->error,{pc}); {dst} = {x} % {y};', None
    elif op in ('slli', 'srli'):
        expr = f"{x} {'<<' if op == 'slli' else '>>'} {b}"
    elif op == 'extui':
        expr = f'({x} >> {b}) & {(1 << c)-1}u'
    elif op == 'mov':
        expr = x
    elif op == 'movi':
        expr = f'{a & MASK}u'
    elif op == 'l8ui':
        expr = f'*readable(m,{address},1,{pc})'
    elif op == 'l32i':
        expr = f'load32(m,{address},{pc})'
    else:
        raise NotImplementedError(f'{op} at {pc:#x}')
    return f'{dst} = {expr};', None


def translate(cpu):
    entries = sorted(pc for pc, ins in cpu.code.items() if ins[1] == 'entry')
    source = [PRELUDE]
    for entry in entries:
        source.append(f'static void f{entry}(Machine *, word *);')
    # Emit just reachable code. ObjDump may also decode alignment padding.
    for entry in entries:
        work = [entry]
        emitted = {}
        targets = {entry}
        loops = {entry}
        while work:
            pc = work.pop()
            if pc in emitted:
                continue
            nxt, op, *args = cpu.code[pc]
            emitted[pc], target = instruction(pc, op, *args)
            if target is not None:
                work.append(target)
                targets.add(target)
                if target <= pc:
                    loops.add(target)
            if op not in ('retw', 'ill', 'j'):
                work.append(nxt)
        source.append(f'static void f{entry}(Machine *m, word *r) {{')
        # Shared return paths can be located before this entry in the ELF.
        source.append(f'goto L{entry};')
        for pc, stmt in sorted(emitted.items()):
            if pc in targets:
                source.append(f'L{pc}:')
            if pc in loops:
                source.append(f'if (!--m->loops) longjmp(m->error,{pc});')
            source.append(stmt)
        source.append('}')

    source.append("""
unsigned run(uint8_t *mem, const uint8_t *flash, unsigned limit, unsigned pc, word *r) {
    Machine state;
    state.mem=mem; state.flash=flash; state.limit=limit; state.loops=2000000;
    int error=setjmp(state.error);
    if (error) return error;
    switch (pc) {
""")
    source.extend(f'case {entry}: f{entry}(&state,r); break;' for entry in entries)
    source.append('default: return pc; } return 0; }')
    return '\n'.join(source)


class Native(Xtensa):
    """Same memory buffer and call interface as the reference interpreter."""

    def __init__(self, disassembly=None):
        super().__init__(disassembly)
        if sys.byteorder != 'little':
            raise RuntimeError('Native simulation requires a little-endian host')
        cc = shutil.which(os.getenv('CC', 'cc')) or shutil.which('gcc')
        if not cc:
            raise RuntimeError('Install GCC or Clang, or set CC to its path')
        self.build = tempfile.TemporaryDirectory()
        folder = Path(self.build.name)
        src, lib = folder / 'engine.c', folder / ('engine.dll' if os.name == 'nt' else 'engine.so')
        src.write_text(translate(self))
        subprocess.run([cc, '-std=c99', '-O3', '-shared', '-fPIC', str(src), '-o', str(lib)],
                       check=True)
        self.run = ct.CDLL(str(lib)).run
        self.run.restype = ct.c_uint32
        self.run.argtypes = [ct.c_void_p, ct.c_void_p, ct.c_uint32, ct.c_uint32, ct.c_void_p]
        self.limit = max(self.flash) + 1
        self.rom = bytes(self.flash.get(i, 0) for i in range(65536, self.limit))
        self.ram = (ct.c_uint8 * 65536).from_buffer(self.mem)
        self.registers = (ct.c_uint32 * 16)()
        self.initial = (ct.c_uint32 * 16)(*([0xDEADBEEF, 65536] + [0xDEADBEEF] * 14))

    def call(self, symbol, *args):
        r = self.registers
        ct.memmove(r, self.initial, 64)
        r[2:2+len(args)] = args
        pc = self.run(self.ram, self.rom, self.limit, self.symbols[symbol], r)
        if pc:
            raise RuntimeError(f'Invalid instruction, address or loop in {symbol} near {pc:#x}')
        return r[2]
