"""build/emu/emu_s12x.dll 의 ctypes 바인딩(검증 스크립트용). tools/emu/build.ps1 로 먼저 빌드한다."""
import ctypes as C
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
PFLASH_SIZE, DFLASH_SIZE = 0x60000, 0x8000
RUNNING, WAIT, STOP, HALT = range(4)


class Regs(C.Structure):
    _fields_ = [('a', C.c_uint8), ('b', C.c_uint8), ('x', C.c_uint16), ('y', C.c_uint16), ('sp', C.c_uint16),
                ('pc', C.c_uint16), ('ccr', C.c_uint16), ('ppage', C.c_uint8), ('rpage', C.c_uint8),
                ('epage', C.c_uint8), ('gpage', C.c_uint8), ('direct', C.c_uint8)]


_lib = C.CDLL(str(ROOT / 'build/emu/emu_s12x.dll'))
_P = C.c_void_p
for name, res, args in [
    ('emu_create', _P, [C.c_char_p, C.c_char_p]), ('emu_destroy', None, [_P]), ('emu_reset', None, [_P]),
    ('emu_step', C.c_int, [_P]), ('emu_state', C.c_int, [_P]), ('emu_halt_reason', C.c_char_p, [_P]),
    ('emu_get_regs', None, [_P, C.POINTER(Regs)]), ('emu_set_regs', None, [_P, C.POINTER(Regs)]),
    ('emu_read_global', C.c_uint8, [_P, C.c_uint32]), ('emu_write_global', None, [_P, C.c_uint32, C.c_uint8]),
    ('emu_local_to_global', C.c_uint32, [_P, C.c_uint16]), ('emu_cycles', C.c_uint64, [_P]),
    ('emu_instructions', C.c_uint64, [_P]),
    ('emu_write_block', None, [_P, C.c_uint32, C.c_char_p, C.c_size_t]),
    ('emu_read_block', None, [_P, C.c_uint32, C.c_void_p, C.c_size_t]),
    ('emu_port_input', None, [_P, C.c_uint16, C.c_uint8, C.c_uint8]),
]:
    f = getattr(_lib, name)
    f.restype, f.argtypes = res, args


def pflash_offset(g):
    page, off = (g >> 14) & 0xFF, g & 0x3FFF
    if 0xE0 <= page <= 0xE7:
        return (page - 0xE0) * 0x4000 + off
    if page >= 0xF0:
        return 0x20000 + (page - 0xF0) * 0x4000 + off
    return None


class Emu:
    def __init__(self, pflash=None, dflash=None):
        self.pflash = pflash if pflash is not None else (ROOT / 'org/P-Flash.bin').read_bytes()
        self.dflash = dflash if dflash is not None else (ROOT / 'org/D-Flash.bin').read_bytes()
        assert len(self.pflash) == PFLASH_SIZE and len(self.dflash) == DFLASH_SIZE
        self.h = _lib.emu_create(self.pflash, self.dflash)

    def __del__(self):
        if getattr(self, 'h', None):
            _lib.emu_destroy(self.h)

    def reset(self): _lib.emu_reset(self.h)
    def step(self): return _lib.emu_step(self.h)
    def state(self): return _lib.emu_state(self.h)
    def halt_reason(self): return _lib.emu_halt_reason(self.h).decode()
    def cycles(self): return _lib.emu_cycles(self.h)
    def insns(self): return _lib.emu_instructions(self.h)
    def l2g(self, a): return _lib.emu_local_to_global(self.h, a)
    def rg(self, g): return _lib.emu_read_global(self.h, g)
    def wg(self, g, v): _lib.emu_write_global(self.h, g, v)
    def port_input(self, reg, mask, value): _lib.emu_port_input(self.h, reg, mask, value)

    def regs(self):
        r = Regs()
        _lib.emu_get_regs(self.h, C.byref(r))
        return r

    def set_regs(self, r): _lib.emu_set_regs(self.h, C.byref(r))

    def read(self, g, n):
        buf = C.create_string_buffer(n)
        _lib.emu_read_block(self.h, g, buf, n)
        return buf.raw

    def write(self, g, data): _lib.emu_write_block(self.h, g, bytes(data), len(data))
    def read_local(self, a, n): return bytes(self.rg(self.l2g((a + i) & 0xFFFF)) for i in range(n))

    def write_local(self, a, data):
        for i, v in enumerate(data):
            self.wg(self.l2g((a + i) & 0xFFFF), v)

    def gpc(self): return self.l2g(self.regs().pc)
