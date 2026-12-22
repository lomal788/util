/* 사양 값 상태 기계와 처음 값 (cfg.h) */
#include "cfg.h"

#include <string.h>

#include "nv.h"
#include "park.h"
#include "nv_mem.h"
#include "spas_ext.h"

uint8_t cfg_ram[CFG_HI - CFG_LO];
uint8_t cfg_idx[5] = { 0, 0, 1, 0, 0 };   /* 시작 코드가 [1038] 을 1 로 둔다 */
uint8_t cfg_set[3];
uint8_t cfg_fmt_req[1];
uint8_t cfg_e7_st[1];

#define R(a)   cfg_ram[(a) - CFG_LO]
#define X36    cfg_idx[0]     /* 1036 묶음 읽기 단계 */
#define X37    cfg_idx[1]     /* 1037 묶음 줄 0–3 */
#define X38    cfg_idx[2]     /* 1038 */
#define X39    cfg_idx[3]     /* 1039 처음 값 줄 */
#define X3A    cfg_idx[4]     /* 103A 처음 값 단계 */
#define SET_OLD cfg_set[0]    /* 159F */
#define SET_NEW cfg_set[1]    /* 15A0 */
#define SET_ST  cfg_set[2]    /* 15A1 */
#define ST     R(0x1380)
#define NVA(o) ((uint16_t)(nv_base() + (o)))
#define ROM(a) (&cfg_rom[(a) - CFG_ROM_BASE])
#define BG(a)  spas_bgnd((a))

void cfg_init(void)
{
	memset(&R(0x137C), 0, 5);
	memcpy(&R(0x136F), ROM(0x6634), 13);
	for (uint16_t i = 0; i < 52; i++) *nv_mem((uint16_t)(NVA(0x200) + i)) = *ROM(0x6600 + i);   /* NV 를 읽기 전 영상에 바로 */
	ST = 0;
	R(0x137F) = 1;
	memset(&R(0x1369), 0, 6);              /* 1369–136E */
	R(0x1368) = R(0x1367) = R(0x1366) = 1;
	R(0x1363) = 0xFF;
	R(0x1360) = R(0x1361) = 0;
	R(0x1365) = R(0x1364) = 0;
	R(0x134A) = 0;
}

/* ------------------------------------------------------------ 사양 묶음 번호 (E3:BA85–BD09) */

static uint8_t set_get(uint8_t *out)        /* E3:BCB1 */
{
	uint8_t v = SET_NEW;
	if (v >= 0xFF) v = SET_OLD;
	if (v >= 0xFF) return nv_read(NVA(0x1FF), out, 1);
	*out = v;
	return 1;
}

static void set_request(uint8_t b)          /* E3:BCE0 */
{
	uint8_t r = cfg_spec_find(b);
	if (r == 0) BG(0x78FCEAu);
	if (r == 1) SET_NEW = b;
}

static uint8_t set_stored(void)             /* E3:BCF7: 1 = NV 에 묶음이 다 들어 있다(+63E = A5), 2 = NV 아직 */
{
	uint8_t v = 0;
	if (SET_NEW < 0xFF || SET_OLD < 0xFF) return 0;
	if (nv_read(NVA(0x63E), &v, 1) == 0) return 2;
	return v == 0xA5;
}

void cfg_set_init(void)
{
	uint8_t v = 0;
	SET_NEW = SET_OLD = 0xFF;
	if (set_get(&v) == 0) { SET_ST = 0; return; }
	switch (cfg_spec_find(v)) {
	case 0:
		SET_ST = 1;
		SET_NEW = 0;
		return;
	case 1:
		switch (set_stored()) {
		case 0: SET_ST = 1; SET_NEW = v; return;
		case 1: SET_ST = 1; SET_NEW = 0xFF; return;
		case 2: SET_ST = 0; return;
		default: break;
		}
		break;
	case 2:
		SET_ST = 0;
		return;
	default:
		break;
	}
	BG(0x78FAB5u);
	SET_ST = 0;
}

static void set_step(void)                  /* E3:BAE0: 0 처음, 1 쉼, 2–B 옮기기 */
{
	if (SET_ST == 0) {
		if (SET_NEW <= 0xFB) SET_ST = 1;
		else cfg_set_init();
		return;
	}
	cfg_spec_step();
}

/* E0:B311(00 → +332, 01 → +334), B345(00 → +333, 01 → +335) → E3:BF7A */
static uint8_t set_byte(uint16_t off, uint8_t *out)
{
	uint8_t v = 0;
	if (set_get(&v) == 0) return 0;
	return cfg_spec_read(v, NVA(off), out, 1);
}

/* ------------------------------------------------------------ 사양 부호 */

/* E0:8000: 부호 3바이트 → 13바이트. 0 = 모르는 핸들 종류 */
static uint8_t parse(const uint8_t p[3], uint8_t o[13])
{
	uint8_t ok = 1, v;
	switch (p[0] & 0x0F) {
	case 3: o[0] = 3; break;
	case 4:
	case 5: o[0] = 4; break;
	case 6: o[0] = 6; break;
	default: o[0] = 8; ok = 0; break;
	}
	o[2] = p[1] & 1;
	o[8] = (p[1] & 2) >> 1;
	o[1] = (p[1] & 4) == 0;
	o[10] = 0;
	v = (p[1] & 0x38) >> 3;
	o[7] = v == 0 ? 0 : v == 1 ? 1 : 7;
	o[11] = (p[2] & 3) == 1;
	if (ok) {
		switch (o[0]) {
		case 3: o[12] = 0; break;
		case 4:
			if (o[7] == 0) o[12] = o[8] == 0 ? 1 : 2;
			else if (o[8] == 0) o[12] = 3;
			else o[12] = o[1] == 0 ? 4 : 5;
			break;
		case 6: o[12] = o[8] == 0 ? 7 : 8; break;
		default: break;
		}
	}
	o[9] = (p[0] & 0x40) != 0;
	o[3] = 2;
	o[4] = o[5] = o[6] = 0;
	return ok;
}

/* E0:8892: NV 사본 셋. 5 모두 같음, 2 첫째=둘째, 4 첫째=셋째, 3 둘째=셋째, 1 모두 다름, 0 NV 아직 */
static uint8_t vote(uint8_t out[3])
{
	uint8_t a[3], b[3], c[3];
	if (nv_read(NVA(0x1F1), a, 3) == 0) return 0;
	if (nv_read(NVA(0x1F4), b, 3) == 0) return 0;
	if (nv_read(NVA(0x1F7), c, 3) == 0) return 0;
	uint8_t ab = memcmp(a, b, 3) == 0, ac = memcmp(a, c, 3) == 0, bc = memcmp(b, c, 3) == 0;
	if (ab && ac && bc) { memcpy(out, a, 3); return 5; }
	if (ab) { memcpy(out, a, 3); return 2; }
	if (ac) { memcpy(out, a, 3); return 4; }
	if (bc) { memcpy(out, b, 3); return 3; }
	BG(0x7809BBu);
	return 1;
}

static void report(uint8_t st)               /* E0:86F7: 이벤트 44 사양 부호 이상 */
{
	if (R(0x137F) == 0) return;
	if (st == 0 && cfg_8343() == 7) st = 1;
	dem_report(0x44, st);
}

/* E0:8E7A: 사본 셋을 차례로 쓰고 다시 읽어 맞춰 본다. 1 = 다 맞음 */
static uint8_t store3(uint8_t *st, const uint8_t *src)
{
	uint8_t v[3];
	switch (*st) {
	case 0:
		if (R(0x1369) == 0 && nv_write(src, NVA(0x1F1), 3) != 0) { R(0x1369) = 1; *st = 1; }
		return 0;
	case 1:
		if (nv_write(src, NVA(0x1F4), 3) != 0) *st = 2;
		return 0;
	case 2:
		if (nv_write(src, NVA(0x1F7), 3) != 0) *st = 3;
		return 0;
	case 3:
		switch (vote(v)) {
		case 0:
			return 0;
		case 5: {
			uint8_t r = 1;
			for (uint8_t i = 0; i < 3; i++) if (v[i] != src[i]) { *st = 0; r = 0; }
			if (r) R(0x1369) = 0;
			return r;
		}
		default:
			*st = 0;
			return 0;
		}
	default:
		BG(0x780E8Cu);
		*st = 0;
		return 0;
	}
}

/* E0:86A6: 255바이트씩 읽기. 0 = NV 아직 */
static uint8_t read_long(uint16_t src, uint8_t *dst, uint16_t len)
{
	uint8_t r = 1;
	while (r && len != 0) {
		uint8_t n = len < 0xFF ? (uint8_t)len : 0xFF;
		if (nv_read(src, dst, n)) { src = (uint16_t)(src + n); dst += n; len = (uint16_t)(len - n); }
		else r = 0;
	}
	return r;
}

/* E0:8F46: 134C–135F 가 NV +213 과 다르면 다른 범위만 쓴다. 0 = 다시 해야 함.
 * 원본은 쓰기 요청 뒤 NV 영상 20바이트를 쓰기 전 값으로 되돌려 놓는다 */
static uint8_t store_134c(void)
{
	uint8_t b[20], same = 1, first = 0, last = 0;
	uint8_t r = nv_read(NVA(0x213), b, 20);
	if (r == 0) return 0;
	for (uint8_t i = 0; i < 20; i++) {
		if (R(0x134C + i) == b[i]) continue;
		if (same) { first = i; same = 0; }
		last = i;
	}
	if (same) return r;
	for (uint8_t i = 0; i < 20; i++) b[i] = n8((uint16_t)(NVA(0x213) + i));
	r = nv_write(&R(0x134C + first), (uint16_t)(NVA(0x213) + first), (uint8_t)(last + 1u - first));
	for (uint8_t i = 0; i < 20; i++) nw8((uint16_t)(NVA(0x213) + i), b[i]);
	return r;
}

static uint8_t mode_a8b3(void)               /* E0:A8B3 */
{
	if (cfg_977d() == 0) return 0;
	return cfg_9781() != 0 ? 3 : 1;
}

/* 단계 6: 묶음에서 5바이트 × 4줄을 읽어 NV +213 에 */
static void set_rows(void)
{
	uint8_t v = 0;
	uint16_t row = (uint16_t)(NVA(0x213) + 5u * X37);
	switch (X36) {
	case 0:
		R(0x136C) = 0;
		if (set_byte(0x332, &v) == 0 || nv_write(&v, row, 1) == 0) return;
		X36++;
		if (X37 == 0) R(0x136C) = 0;
		return;
	case 1:
		if (set_byte(0x334, &v) && nv_write(&v, (uint16_t)(row + 2u), 1)) X36++;
		return;
	case 2:
		if (set_byte(0x333, &v) && nv_write(&v, (uint16_t)(row + 1u), 1)) X36++;
		return;
	case 3:
		if (set_byte(0x335, &v) && nv_write(&v, (uint16_t)(row + 3u), 1)) X36++;
		return;
	case 4:
		v = mode_a8b3();
		if (nv_write(&v, (uint16_t)(row + 4u), 1) == 0) return;
		X37++;
		if (X37 < 4) { X36 = 0; return; }
		X37 = 0;
		X36++;
		return;
	case 5:
		if (nv_write(ROM(0x6606), NVA(0x206), 1)) X36++;
		return;
	case 6:
		if (nv_write(ROM(0x6607), NVA(0x207), 1)) X36++;
		return;
	default:
		ST = 7;
		X36 = X37 = 0;
		return;
	}
}

/* 단계 7: 다 읽을 수 있으면 사양 준비됨 */
static void finish_load(void)
{
	uint8_t v = set_stored() == 1 && R(0x136B) != 0;
	if (v) v = read_long(NVA(0x234), nv_mem(NVA(0x234)), 0x40A);   /* 제자리 복사: 원본도 NV 준비 확인으로만 쓰인다 */
	if (v) v = read_long(NVA(0x200), nv_mem(NVA(0x200)), 0x34);
	if (v) v = read_long(NVA(0x1FA), &R(0x1365), 1);
	if (v) v = read_long(NVA(0x213), &R(0x134C), 0x14);
	if (v) R(0x1362) = mode_a8b3();
	if (!v) return;
	R(0x1360) = R(0x1361) = 0;
	if (R(0x136A) != 0) reload_all();
	else R(0x136A) = 1;
	ST = 9;
}

static void idle_step(void)
{
	uint8_t o[13], v;
	if (R(0x136D) != 0) { R(0x1349) = 0; ST = 8; R(0x136D) = 0; return; }
	if (R(0x136E) != 0) { R(0x1349) = 0; ST = 2; R(0x136E) = 0; return; }
	if (R(0x136C) != 0) { ST = 5; R(0x136C) = 0; return; }
	uint16_t t = (uint16_t)(R(0x1360) << 8 | R(0x1361));
	if (t != 0) {
		t--;
		if (t == 0 && store_134c() == 0) t = 1;
		R(0x1360) = (uint8_t)(t >> 8);
		R(0x1361) = (uint8_t)t;
		return;
	}
	v = vote(&R(0x137C));
	switch (v) {
	case 0:
		return;
	case 2:
	case 3:
	case 4:
		if (parse(&R(0x137C), o)) {
			report(0);
			R(0x136E) = 1;                 /* 사본을 다시 맞춰 쓴다 */
			memcpy(&R(0x136F), o, 13);
			return;
		}
		report(1);
		return;
	case 5:
		report(parse(&R(0x137C), o) == 0);
		return;
	default:
		report(1);
		return;
	}
}

void cfg_periodic(void)
{
	uint8_t o[13], v;
	switch (ST) {
	case 0:
		if (R(0x136B) != 0) ST = 1;
		return;
	case 1:
		v = vote(&R(0x137C));
		if (v == 0) return;
		if (v == 1) { report(1); ST = 4; return; }
		if (parse(&R(0x137C), o)) {
			report(0);
			memcpy(&R(0x136F), o, 13);
			if (v == 5) { ST = 3; return; }
			R(0x1349) = 0;
			ST = 2;
		} else {
			report(1);
			o[12] = 0x82;                  /* 원본은 초기화 안 한 스택 칸을 복사한다. 실제로 켜면 늘 82 였다 (notes/nv_map.md) */
			memcpy(&R(0x136F), o, 13);
			ST = 4;
		}
		return;
	case 2:
		if (store3(&R(0x1349), &R(0x137C))) ST = 3;
		return;
	case 3:
		if (set_get(&v) == 0) return;
		if (v == R(0x137B)) { ST = 7; return; }
		set_request(R(0x137B));
		ST = 4;
		return;
	case 4:
		if (set_stored() != 1) return;
		ST = 5;
		X36 = X37 = 0;
		return;
	case 5:
		ST = 6;
		return;
	case 6:
		set_rows();
		return;
	case 7:
		finish_load();
		return;
	case 8:
		if (store3(&R(0x1349), &R(0x137C)) == 0) return;
		set_request(R(0x137B));
		ST = 4;
		return;
	case 9:
		idle_step();
		return;
	default:
		BG(0x780A29u);
		ST = 0;
		return;
	}
}

/* ------------------------------------------------------------ 쉬는 동안 (sched 의 90BE) */

static uint8_t format_done(void) { return cfg_e7_st[0] == 8; }      /* E7:80C3 */

/* FD:6643 + 6 × 줄: +0 자리(134B 기준), +2 길이, +3 처음 값 ROM, +5 종류(0 마지막 바이트가 FF, 1 모두 FF 면 쓴다) */
void cfg_defaults_step(void)
{
	if (!format_done()) return;
	switch (X3A) {
	case 0: break;
	case 2: R(0x136B) = 1; X3A = 3; return;
	case 3: return;
	default: BG(0x7810F8u); return;
	}
	if (X39 >= 13) { X3A = 2; return; }
	const uint8_t *t = ROM(0x6643 + 6u * X39);
	uint16_t dst = (uint16_t)((t[0] << 8 | t[1]) - 0x134Bu + nv_base()), src = (uint16_t)(t[3] << 8 | t[4]);
	uint8_t len = t[2], b[0x46], blank;
	if (len == 0 || src == 0) return;
	if (len > 0x46) { BG(0x781132u); len = 0x46; }                  /* 표에는 34 까지만 있다 */
	if (nv_read(dst, b, len) == 0) return;
	if (t[5] == 0) {
		blank = b[len - 1] == 0xFF;
	} else if (t[5] == 1) {
		blank = 1;
		for (uint8_t i = 0; i < len; i++) if (b[i] != 0xFF) blank = 0;
	} else {
		BG(0x781155u);
		blank = 0;
	}
	if (blank && nv_write(ROM(src), dst, len) == 0) return;
	X39++;
}

void cfg_idle(void)
{
	if (format_done()) set_step();
	if (dem_state(0x44) == 2) {              /* E0:9022 */
		X38 = 0;
		e1_82de(0);
		e1_82de(1);
	} else if (X38 != 1) {
		X38 = 1;
		e1_82fa(0);
		e1_82fa(1);
	}
}

/* ------------------------------------------------------------ E7: 페이지 영역 다시 만들기 */

void cfg_format_init(void)
{
	cfg_e7_st[0] = 0;
	if (cfg_fmt_req[0] != 0) {
		if (nv_req_format() == 0) BG(0x79C018u);
		cfg_e7_st[0] = 1;
	} else {
		cfg_e7_st[0] = 8;
	}
}

void cfg_format_step(void)
{
	static const uint8_t ff = 0xFF;
	uint8_t ok = 0;
	switch (cfg_e7_st[0]) {
	case 1: ok = nv_not_ready() == 0; break;
	case 2: ok = nv_write(ROM(0x65DC), NVA(0x43), 4); break;
	case 3: ok = nv_write(ROM(0x65CA), NVA(0x31), 1); break;
	case 4: ok = nv_write(ROM(0x65CB), NVA(0x32), 2); break;
	case 5:
	case 6: ok = 1; break;
	case 7: ok = nv_write(&ff, NVA(0), 1); break;
	default: return;
	}
	if (ok) cfg_e7_st[0]++;
}

/* ------------------------------------------------------------ getter */

void cfg_92ca(void) { R(0x136C) = 1; }
uint8_t cfg_92d4(void) { return R(0x136A); }
uint8_t cfg_976d(void) { return R(0x136F); }
uint8_t cfg_9771(void) { return R(0x1370); }
uint8_t cfg_9775(void) { return R(0x1371); }
uint8_t cfg_9779(void) { return R(0x1372); }
uint8_t cfg_977d(void) { return R(0x1373); }
uint8_t cfg_9781(void) { return R(0x1374); }
uint8_t cfg_9785(void) { return R(0x1375); }
uint8_t cfg_833f(void) { return R(0x1377); }
uint8_t cfg_8343(void) { return R(0x1376); }
uint8_t cfg_8347(void) { return R(0x1378); }
uint8_t cfg_834b(void) { return R(0x1379); }
uint8_t cfg_98d4(void) { return R(0x1364); }
void cfg_9956(uint8_t v) { R(0x1364) = v; }
uint8_t cfg_row(void) { return R(0x1363); }
void cfg_942a(uint8_t v) { R(0x137F) = v; }

uint8_t cfg_row_put(uint8_t w, uint8_t o, uint8_t v)
{
	if (R(0x136A) == 0) BG(o ? 0x783075u : 0x782FFBu);
	if (v == 0 || v > 9) { BG(o ? 0x7830E2u : 0x783068u); return 1; }
	uint8_t i = R(0x1363);
	if (i < 4) return nv_write(&v, (uint16_t)(NVA(0x213) + 5u * i + 2u * w + o), 1);
	nw8((uint16_t)(NVA(0x332) + 2u * w + o), v);      /* 원본도 영상만 바꾼다: D-Flash 에는 남지 않는다 */
	return 1;
}

uint8_t cfg_row_used(uint8_t i)
{
	if (i >= 8) BG(0x781747u);
	return i == 1 || i == 2 || (i >= 4 && i <= 6);
}

uint16_t cfg_row_addr(uint8_t i, uint8_t d, uint8_t e)
{
	static const uint16_t a[7] = { 0x234, 0x244, 0x254, 0x254, 0x274, 0x284, 0x294 };
	return (uint16_t)((i == 4 && e ? 0x264u : a[i]) + 8u * d);
}

static void code_take(const uint8_t c[3], const uint8_t o[13])
{
	memcpy(&R(0x136F), o, 13);
	memcpy(&R(0x137C), c, 3);
}

uint8_t cfg_code_now(uint8_t out[3])
{
	uint8_t o[13];
	if (R(0x1369) != 0 || R(0x136D) != 0 || R(0x136E) != 0) { memcpy(out, &R(0x137C), 3); return 0; }
	switch (vote(out)) {
	case 0:
		return 1;
	case 2:
	case 3:
	case 4:                                /* 한 사본이 다르다: 셋을 다시 쓰게 한다 (E0:89C7) */
		if (!parse(out, o)) break;
		code_take(out, o);
		R(0x136E) = 1;
		report(0);
		return 0;
	case 5:
		if (!parse(out, o)) break;
		memcpy(&R(0x136F), o, 13);
		report(0);
		return 0;
	default:
		break;
	}
	report(1);
	return 2;
}

void cfg_code_change(const uint8_t c[3], uint8_t *st)
{
	uint8_t o[13], idle = R(0x136D) == 0 && R(0x136E) == 0 && R(0x136C) == 0 && ST == 9;
	switch (*st) {
	case 0:
	case 1:
	case 2:
		if (!parse(c, o)) { *st = 1; return; }
		if (!idle) { *st = 2; return; }
		code_take(c, o);
		R(0x136D) = 1;
		*st = 3;
		return;
	case 3:
		if (idle) *st = 4;
		return;
	case 4:
		return;
	default:
		BG(0x7817A4u);
		*st = 4;
		return;
	}
}
uint8_t cfg_a294(void) { return R(0x136A) != 0 ? n8(NVA(0x227)) : 0; }
uint8_t cfg_8473(void) { return cfg_8347() != 1; }
uint8_t boot_req_80cf(void) { return nv_req_backup(); }
uint8_t boot_req_80d4(void) { return nv_not_ready() == 0; }

/* ------------------------------------------------------------ PAS 가 읽는 값 (E0:8484, 9440, 9A16, A02D–A31F, AAD0–AB05) */

#define READY R(0x136A)
static uint8_t nvv(uint16_t o) { return n8(NVA(o)); }

uint8_t cfg_8484(void) { return cfg_8347() == 1; }
void cfg_9440(uint8_t v) { if (v != 0 && v < 5) R(0x1363) = (uint8_t)(v - 1u); }
uint8_t cfg_9758(void) { return 1; }
uint8_t cfg_9a16(void) { return cfg_92d4() ? nvv(0x33D) : 0x2D; }
uint8_t cfg_a02d(void)
{
	if (READY == 0) BG(0x782035u);
	return nvv(0x31E) != 0;
}
uint8_t cfg_a049(void) { return READY == 0 || nvv(0x200) != 0; }
uint8_t cfg_a0cc(void)
{
	if (READY == 0) return 0x0F;
	if (cfg_9785() != 0) return nvv(0x32F);
	return nvv(cfg_977d() != 0 ? 0x331 : 0x330);
}
uint8_t cfg_a176(void)
{
	if (READY == 0) BG(0x78217Bu);
	return nvv(0x209);
}
uint8_t cfg_a185(void)
{
	if (READY == 0) BG(0x78218Au);
	return nvv(0x20A);
}
uint8_t cfg_a266(void)
{
	if (READY == 0) return 5;
	uint8_t v = cfg_9775();
	if (v > 1) { BG(0x782276u); return 0; }
	return nvv(v ? 0x229 : 0x228);
}
uint8_t cfg_a2b7(void) { return READY == 0 ? 5 : nvv(0x22B); }
uint8_t cfg_a2e8(void) { return READY == 0 ? 0x65 : nvv(0x22E); }
uint8_t cfg_a2fe(void)
{
	uint8_t v = READY == 0 ? 2 : nvv(0x22F);
	return v > 0x7F ? 0xFF : (uint8_t)(v << 1);
}
uint16_t cfg_aad0(void) { return (uint16_t)(5u * (READY == 0 ? 0x0A : nvv(0x203))); }
uint16_t cfg_aaeb(void) { return (uint16_t)(5u * (READY == 0 ? 0x0A : nvv(0x204))); }

/* ---- 주차가 읽는 값 */
static uint8_t nvd(uint16_t o, uint8_t dflt) { return READY == 0 ? dflt : nvv(o); }
static uint8_t plus3(uint8_t v) { return v >= 0xFC ? 0xFF : (uint8_t)(v + 3u); }
uint8_t cfg_8140(void) { return 0; }
/* 앞뒤 가까움 문턱 cm: [136F] = 2 이거나 [1377] = 0 이면 앞의 것 */
static uint8_t near_cm(uint16_t o, uint32_t g)
{
	if (cfg_976d() == 2) return nvv(o);
	switch (cfg_833f()) {
	case 0: break;
	case 1: return nvv((uint16_t)(o + 1));
	default: spas_bgnd(g); break;
	}
	return nvv(o);
}
uint8_t cfg_84ed(void) { return near_cm(0x5DC, 0x780508u); }
uint8_t cfg_851e(void) { return near_cm(0x5DE, 0x780539u); }
uint8_t cfg_995a(void) { return nvd(0x33B, 0x1B); }
uint8_t cfg_9972(void) { return nvd(0x33C, 0x11); }
uint8_t cfg_99ea(void) { return plus3(cfg_995a()); }
uint8_t cfg_9a00(void) { return plus3(cfg_9972()); }
uint8_t cfg_9a58(void) { return nvd(0x33E, 0x0A); }
uint8_t cfg_9a70(void) { return nvd(0x33F, 7); }
uint8_t cfg_9a88(void) { return nvd(0x340, 5); }
uint16_t cfg_9aa0(void) { return (uint16_t)(0x32u * nvd(0x341, 0xFF)); }
uint8_t cfg_9abd(void) { return nvd(0x342, 0x14); }
uint16_t cfg_9ad5(void) { return (uint16_t)(0x64u * nvd(0x343, 0x1E)); }
uint8_t cfg_9b16(void) { return nvv(0x345); }                         /* 준비 전에는 부르지 않는다 */
uint8_t cfg_9b28(void) { return nvd(0x347, 2); }
uint8_t cfg_9b40(void) { return nvd(0x348, 0x32); }
uint8_t cfg_9bee(void) { return 0; }
uint8_t cfg_9bf0(void) { return 0; }
uint8_t cfg_9bf2(void) { return 0; }
uint8_t cfg_9bf4(void) { return R(0x134A); }
void cfg_9ee1(uint8_t v) { R(0x134A) = v; }
uint8_t cfg_a2a1(void) { return nvd(0x22A, 5); }
