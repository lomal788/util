/* 사양 묶음: P-Flash 표 → NV +234–+63D (원본 E3:B6A9–BAE0, BD2C, BD91)
 *
 * 묶음 0–8 은 E3:924F 의 통째 표(40A 바이트씩)다. 그 위에 [1034] = FF:DC00 의 덧붙임 레코드가 얹힌다.
 * 레코드 자리는 [1034] + 4 부터 3EA 바이트이고, 머리 4바이트로 종류를 안다:
 *   ss aa al ll …  묶음 ss 의 레코드: NV +234 + aaa 에 올 lll 바이트가 뒤따른다
 *   FC xx xl ll …  건너뛸 lll 바이트    FD xx xx xx  건너뛸 4바이트    FE  채움 1바이트    FF  끝
 * 묶음 0–8 의 레코드는 통째 표를 옮긴 뒤 그 위에 덮어쓴다. 묶음 9 이상은 레코드로만 있다.
 */
#include <string.h>

#include "cfg.h"
#include "nv.h"
#include "nv_mem.h"
#include "spas_ext.h"

#define SET_OLD cfg_set[0]    /* 159F */
#define SET_NEW cfg_set[1]    /* 15A0 */
#define SET_ST  cfg_set[2]    /* 15A1 */
#define NVA(o)  ((uint16_t)(nv_base() + (o)))
#define BG(a)   spas_bgnd((a))

#define REC_LEN 0x3EAu
#define SPEC_LO NVA(0x234)
#define SPEC_HI NVA(0x63E)    /* 바로 뒤 바이트가 "다 옮김" 표시 A5 */

uint8_t cfg_rec_base[2] = { CFG_REC_ADDR >> 8, CFG_REC_ADDR & 0xFF };
uint8_t cfg_copy[9];
const uint8_t *cfg_rec = cfg_rec_rom;

/* cfg_copy 의 칸 (1498 부터) */
enum { C_LEN = 0, C_DST = 2, C_SRC = 4, C_POS = 6, C_TMP = 8 };
static uint16_t g(uint8_t o) { return (uint16_t)(cfg_copy[o] << 8 | cfg_copy[o + 1u]); }
static void s(uint8_t o, uint16_t v) { cfg_copy[o] = (uint8_t)(v >> 8); cfg_copy[o + 1u] = (uint8_t)v; }
static uint16_t rec_base(void) { return (uint16_t)(cfg_rec_base[0] << 8 | cfg_rec_base[1]); }

/* ------------------------------------------------------------ 덧붙임 레코드 */

/* E3:B6A9: 머리 4바이트. 끝에 가까우면 있는 만큼만 (그때 나머지는 원본에서 스택 찌꺼기지만 길이 검사에서 걸러져 쓰이지 않는다).
 * F6:BE1E 로 읽으므로 NV 가 준비되기 전에는 0 */
static uint8_t head(uint16_t pos, uint8_t h[4])
{
	uint16_t n = (uint16_t)(REC_LEN - pos);
	if (n > 4) n = 4;
	return nv_read((uint16_t)(rec_base() + pos + 4u), h, (uint8_t)n);
}

static uint16_t rec_off(const uint8_t h[4]) { return (uint16_t)((h[1] << 4) + (h[2] >> 4)); }           /* E3:B6D2 */
static uint16_t rec_len(const uint8_t h[4]) { return (uint16_t)(((h[2] & 0x0F) << 8) + h[3]); }         /* E3:B6EB */

enum { T_SET, T_SKIP, T_SKIP4, T_FILL, T_END, T_BAD };
static uint8_t kind(uint16_t pos, const uint8_t h[4])                                                  /* E3:B702 */
{
	uint8_t t;
	uint16_t n;
	switch (h[0]) {
	case 0xFC: t = T_SKIP; n = (uint16_t)(rec_len(h) + 4u); break;
	case 0xFD: t = T_SKIP4; n = 4; break;
	case 0xFE: t = T_FILL; n = 1; break;
	case 0xFF: t = T_END; n = 1; break;
	default:   t = T_SET; n = (uint16_t)(rec_len(h) + 4u); break;
	}
	return (uint16_t)(n + pos) > REC_LEN ? T_BAD : t;
}

/* E3:B763: 다음 묶음 레코드로. 0 찾음, 1 끝, 2 NV 아직(자리 그대로), 3 깨짐(자리 = 끝) */
static uint8_t next(uint16_t *ppos)
{
	uint16_t pos = *ppos;
	uint8_t h[4] = { 0 }, ret;
	for (;;) {
		if (pos == REC_LEN) { ret = 1; break; }
		if (pos > REC_LEN) { BG(0x78F84Au); pos = REC_LEN; ret = 3; break; }
		uint16_t left = (uint16_t)(REC_LEN - pos);
		uint8_t n = left > 4 ? 4 : (uint8_t)left, i;
		if (!head(pos, h)) { pos = *ppos; ret = 2; break; }
		uint8_t t = kind(pos, h);
		if (t == T_SET) {
			if (pos != *ppos) { ret = 0; break; }
			pos = (uint16_t)(pos + rec_len(h) + 4u);      /* 지금 서 있는 레코드는 지나간다 */
		} else if (t == T_SKIP) {
			pos = (uint16_t)(pos + rec_len(h) + 4u);
		} else if (t == T_SKIP4) {
			pos = (uint16_t)(pos + 4u);
		} else if (t == T_FILL) {
			for (i = 1; i < n && h[i] == 0xFE; i++) { }
			if (i < n && h[i] == 0xFF) { pos = REC_LEN; ret = 1; break; }
			pos = (uint16_t)(pos + i);
		} else if (t == T_END) {
			pos = REC_LEN; ret = 1; break;
		} else {
			BG(0x78F84Au); pos = REC_LEN; ret = 3; break;
		}
	}
	*ppos = pos;
	return ret;
}

/* E3:BD2C: 이 묶음이 있나. 0 없음, 1 있음, 2 NV 아직 */
uint8_t cfg_spec_find(uint8_t set)
{
	uint16_t pos = 0;
	uint8_t h[4] = { 0 }, found = 0, r;
	if (set < CFG_SPEC_SETS) return 1;
	do {
		if (!head(pos, h)) return 2;
		if (kind(pos, h) == T_SET && h[0] == set) found = 1;
		r = next(&pos);
		if (r == 2) return 2;
	} while (r == 0 && found == 0);
	return found;
}

/* ------------------------------------------------------------ 표에서 바로 읽기 */

/* 묶음 9 이상을 통째로 옮길 때 원본은 표 뒤의 코드 바이트(E3:B6A9–)를 옮긴다. 그런 묶음은 이 ROM 에 없어 닿지 않으므로
 * 여기서는 FF 로 채우고 표시(원본에는 없는 BGND)를 남긴다 */
static void spec_copy(uint8_t *out, uint16_t a, uint8_t n)
{
	if (a >= CFG_SPEC_ADDR && (uint32_t)a + n <= CFG_SPEC_ADDR + (uint32_t)CFG_SPEC_SETS * CFG_SPEC_LEN) {
		memcpy(out, &cfg_spec_rom[a - CFG_SPEC_ADDR], n);
		return;
	}
	spas_bgnd(0xD1A60000u | a);
	memset(out, 0xFF, n);
}
static uint16_t spec_addr(uint8_t set, uint16_t off) { return (uint16_t)(set * CFG_SPEC_LEN + off + CFG_SPEC_ADDR); }  /* E3:B758 */

static void spec_base(uint8_t set, uint16_t addr, uint8_t *out, uint8_t len)                           /* E3:BA2A */
{
	if (addr < SPEC_LO || (uint16_t)(addr + len) > SPEC_HI) BG(0x78FA4Eu);
	if (set < CFG_SPEC_SETS) spec_copy(out, spec_addr(set, (uint16_t)(addr - SPEC_LO)), len);
}

static uint16_t max16(uint16_t a, uint16_t b) { return a > b ? a : b; }
static uint16_t min16(uint16_t a, uint16_t b) { return a < b ? a : b; }

/* E3:BD91: 묶음 set 이 NV addr 에 둘 값을 표와 레코드에서 바로 읽는다. 1 = 읽음 */
uint8_t cfg_spec_read(uint8_t set, uint16_t addr, uint8_t *out, uint8_t len)
{
	uint8_t ok = SET_ST != 0 && len != 0, end = 0, first = 1, found = 0, h[4] = { 0 };
	uint16_t pos = 0;
	if (ok && (addr < SPEC_LO || (uint16_t)(addr + len - 1u) >= SPEC_HI)) { BG(0x78FDD0u); ok = 0; }
	if (set > 0xFB) ok = 0;
	if (ok) spec_base(set, addr, out, len);
	for (; ok && !end; first = 0) {
		if (!head(pos, h)) { ok = 0; break; }
		if (kind(pos, h) != T_SET || !first) {
			switch (next(&pos)) {
			case 0: break;
			case 2: ok = 0; break;
			default: end = 1; break;              /* 1 끝, 3 깨짐 */
			}
			if (!ok || end) break;
			if (!head(pos, h)) { ok = 0; break; }
		}
		if (h[0] != set) continue;
		found = 1;
		uint16_t off = (uint16_t)(addr - SPEC_LO), ro = rec_off(h);
		uint16_t from = max16(ro, off), to = min16((uint16_t)(rec_len(h) + ro), (uint16_t)(off + len));
		if (to > from && !nv_read((uint16_t)(from - ro + rec_base() + pos + 8u), out + (uint16_t)(SPEC_LO + from - addr), (uint8_t)(to - from))) ok = 0;
	}
	if (ok && !found && set >= CFG_SPEC_SETS) ok = 0;
	return ok;
}

/* ------------------------------------------------------------ 표 → NV 옮기기 */

static uint8_t inside(uint16_t a, uint16_t n, uint16_t lo, uint16_t hi) { return a >= lo && (uint16_t)(n + a) <= hi; }

/* E3:B86A: 255바이트까지 한 조각을 nv_write 로 옮기고 C_SRC C_DST C_LEN 을 나아간다. 0 다 옮김, 1 더 있음(또는 NV 바쁨), 2 범위가 틀림.
 * rom = 1 이면 E3 페이지의 통째 표에서, 0 이면 레코드 자리에서 */
static uint8_t copy_step(uint8_t rom)
{
	uint16_t src = g(C_SRC), dst = g(C_DST), len = g(C_LEN);
	uint16_t rlo = (uint16_t)(rec_base() + 4u), rhi = (uint16_t)(rec_base() + 4u + REC_LEN);
	uint8_t buf[0xFF], n = 0xFF;
	if ((!inside(dst, len, rlo, rhi) && !inside(dst, len, SPEC_LO, SPEC_HI)) ||
	    (!rom && !inside(src, len, rlo, rhi)) ||
	    (src < dst && (uint16_t)(len + src) > dst) || (dst < src && (uint16_t)(len + dst) > src)) {
		BG(0x78F909u);
		return 2;
	}
	uint16_t end = inside(dst, len, rlo, rhi) ? rhi : SPEC_HI;
	if ((uint16_t)(dst + 0xFFu) >= end) n = (uint8_t)(end - dst);
	if (n > len) n = (uint8_t)len;
	if (n == 0) {
		if (len == 0) return 0;
		BG(0x78F909u);
		return 2;
	}
	if (rom) spec_copy(buf, src, n);
	else if (!nv_read(src, buf, n)) return 1;
	if (!nv_write(buf, dst, n)) return 1;
	s(C_SRC, (uint16_t)(src + n));
	s(C_DST, (uint16_t)(dst + n));
	s(C_LEN, (uint16_t)(len - n));
	return len != n;
}

static uint8_t put(uint8_t v, uint16_t off)
{
	cfg_copy[C_TMP] = v;
	return nv_write(&cfg_copy[C_TMP], NVA(off), 1);
}

/* E3:BAE0 의 단계 1–B 가운데 한 단계 (0 은 cfg.c) */
void cfg_spec_step(void)
{
	uint8_t h[4] = { 0 };
	uint16_t pos = g(C_POS);
	switch (SET_ST) {
	case 1:
		if (SET_NEW > 0xFB) return;
		SET_OLD = SET_NEW;
		s(C_POS, 0);
		s(C_SRC, spec_addr(SET_OLD, 0));
		s(C_DST, SPEC_LO);
		s(C_LEN, CFG_SPEC_LEN);
		SET_ST = 2;
		SET_NEW = 0xFF;
		return;
	case 2:
		SET_ST = 3;
		return;
	case 3:                                               /* 옮기는 중 표시: 도중에 꺼지면 다음에 처음부터 */
		if (put(0x5A, 0x63E)) SET_ST = 4;
		return;
	case 4:
		if (put(SET_OLD, 0x1FF)) SET_ST = 6;
		return;
	case 6:
		if (copy_step(1) != 1) SET_ST = 8;
		return;
	case 7:
		switch (next(&pos)) {
		case 0: SET_ST = 9; break;
		case 1: SET_ST = 0xB; break;
		case 2: break;
		default: BG(0x78FBD3u); SET_ST = 0xB; break;
		}
		s(C_POS, pos);
		return;
	case 8:                                               /* 첫 자리가 레코드면 거기서, 아니면 다음 것부터 */
		if (!head(pos, h)) return;
		SET_ST = kind(pos, h) == T_SET && pos == 0 ? 9 : 7;
		return;
	case 9:
		if (!head(pos, h)) return;
		if (kind(pos, h) != T_SET) { BG(0x78FC58u); SET_ST = 7; return; }
		if (h[0] != SET_OLD) { SET_ST = 7; return; }
		s(C_SRC, (uint16_t)(rec_base() + pos + 8u));
		s(C_DST, (uint16_t)(rec_off(h) + SPEC_LO));
		s(C_LEN, rec_len(h));
		SET_ST = 0xA;
		return;
	case 0xA:
		if (copy_step(0) != 1) SET_ST = 7;
		return;
	case 0xB:
		if (put(0xA5, 0x63E) == 0) return;
		SET_OLD = 0xFF;
		SET_ST = 1;
		if (SET_NEW > 0xFB) cfg_92ca();
		return;
	default:                                              /* 5 는 표에서 오류로 간다 */
		BG(0x78FB05u);
		return;
	}
}
