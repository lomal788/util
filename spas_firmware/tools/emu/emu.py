"""build/emu/emu_s12x.dll 의 ctypes 바인딩(검증 스크립트용). tools/emu/build.ps1 로 먼저 빌드한다."""
import ctypes as C
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
PFLASH_SIZE, DFLASH_SIZE = 0x60000, 0x8000
RUNNING, WAIT, STOP, HALT = range(4)


class BgndEvent(C.Structure):
    _fields_ = [('pc', C.c_uint32), ('cycle', C.c_uint64), ('tick', C.c_uint16)]


class PwmWrite(C.Structure):
    _fields_ = [('cycle', C.c_uint64), ('addr', C.c_uint16), ('value', C.c_uint8)]


class CanFrame(C.Structure):
    _fields_ = [('id', C.c_uint32), ('ext', C.c_uint8), ('rtr', C.c_uint8), ('dlc', C.c_uint8), ('data', C.c_uint8 * 8)]


BGND_LOG, PWM_LOG = 1024, 4096


class Indirect(C.Structure):
    _fields_ = [('src', C.c_uint32), ('dst', C.c_uint32), ('count', C.c_uint32)]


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
    ('emu_set_bgnd_halt', None, [_P, C.c_bool]),
    ('emu_set_hang_reset', None, [_P, C.c_bool]),
    ('emu_hang_log', C.c_void_p, [_P, C.POINTER(C.c_size_t), C.POINTER(C.c_uint32)]),
    ('emu_reset_warm', None, [_P]),
    ('emu_indirect_log', C.c_void_p, [_P, C.POINTER(C.c_size_t)]),
    ('emu_bgnd_log', C.c_void_p, [_P, C.POINTER(C.c_size_t), C.POINTER(C.c_uint32)]),
    ('emu_pwm_log', C.c_uint32, [_P, C.c_void_p, C.c_size_t, C.POINTER(C.c_size_t)]),
    ('emu_can_push', C.c_bool, [_P, C.c_void_p]),
    ('emu_can_pop_tx', C.c_bool, [_P, C.c_void_p, C.POINTER(C.c_uint64)]),
    ('emu_run_ticks', C.c_uint32, [_P, C.c_uint32, C.c_uint64]),
    ('emu_run_cycles', C.c_int, [_P, C.c_uint64]),
    ('emu_cover_map', C.c_void_p, [_P, C.POINTER(C.c_size_t)]),
    ('emu_atd_set', None, [_P, C.c_int, C.c_uint16]),
    ('emu_can_rx_stats', None, [_P, C.POINTER(C.c_uint32), C.POINTER(C.c_uint32), C.POINTER(C.c_uint32)]),
    ('emu_ect_edge', None, [_P, C.c_int]),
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
    def set_bgnd_halt(self, halt): _lib.emu_set_bgnd_halt(self.h, bool(halt))

    def set_hang_reset(self, reset): _lib.emu_set_hang_reset(self.h, bool(reset))
    def reset_warm(self): _lib.emu_reset_warm(self.h)

    def indirect_log(self):
        """[(출발 글로벌 PC, 도착 글로벌 PC, 횟수)] 인덱스 JMP/JSR/CALL"""
        n = C.c_size_t()
        arr = C.cast(_lib.emu_indirect_log(self.h, C.byref(n)), C.POINTER(Indirect))
        return sorted((arr[i].src, arr[i].dst, arr[i].count) for i in range(n.value) if arr[i].count)

    def hang_log(self):
        """(자기 분기 대기 → 리셋 목록 [(글로벌 PC, 사이클, 틱)], 전체 건수)"""
        return self._event_log(_lib.emu_hang_log)

    def bgnd_log(self):
        """(기록된 BGND 목록 [(글로벌 PC, 사이클, 틱)], 전체 건수)"""
        return self._event_log(_lib.emu_bgnd_log)

    def _event_log(self, fn):
        n, total = C.c_size_t(), C.c_uint32()
        ptr = fn(self.h, C.byref(n), C.byref(total))
        arr = C.cast(ptr, C.POINTER(BgndEvent))
        return [(arr[i].pc, arr[i].cycle, arr[i].tick) for i in range(n.value)], total.value

    def pwm_log(self):
        """(최근 PWM 쓰기 [(사이클, 주소, 값)], 전체 건수)"""
        buf = (PwmWrite * PWM_LOG)()
        n = C.c_size_t()
        total = _lib.emu_pwm_log(self.h, buf, PWM_LOG, C.byref(n))
        return [(buf[i].cycle, buf[i].addr, buf[i].value) for i in range(n.value)], total

    def can_push(self, cid, data, ext=False):
        f = CanFrame(cid, int(ext), 0, len(data))
        for i, v in enumerate(data):
            f.data[i] = v
        return _lib.emu_can_push(self.h, C.byref(f))

    def can_pop_tx(self):
        f, at = CanFrame(), C.c_uint64()
        if not _lib.emu_can_pop_tx(self.h, C.byref(f), C.byref(at)):
            return None
        return f.id, bytes(f.data[:f.dlc]), at.value

    def can_rx_stats(self):
        a, f, d = C.c_uint32(), C.c_uint32(), C.c_uint32()
        _lib.emu_can_rx_stats(self.h, C.byref(a), C.byref(f), C.byref(d))
        return a.value, f.value, d.value

    def run_ticks(self, ticks, max_cycles): return _lib.emu_run_ticks(self.h, ticks, max_cycles)
    def run_cycles(self, cycles): return _lib.emu_run_cycles(self.h, cycles)

    def cover(self):
        n = C.c_size_t()
        ptr = _lib.emu_cover_map(self.h, C.byref(n))
        return C.string_at(ptr, n.value)

    def atd_set(self, ch, value): _lib.emu_atd_set(self.h, ch, value)
    def ect_edge(self, ch): _lib.emu_ect_edge(self.h, ch)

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
