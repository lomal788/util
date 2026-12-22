/* 초음파 측정 차례와 상태 기계 (원본 E5:8000–93FF, F9:A2D5–A5E8)
 *
 * 상태 기계 [1836]: 0 사양 → 패턴 표, 1 센서 설정 명령 보내기, 2 명령이 끝나면 기록 셋 준비, 3 끝난 기록 처리.
 * 패턴(기록 +0 의 아래 4비트): 0–4 거리, 5·6 센서 진단. 차례 칸 35B1–35B5 가 패턴마다 측정 창 길이(0–2)를 정한다.
 */
#include "cfg.h"
#include "spas_ext.h"
#include "us.h"
#include "us_mem.h"

static void cp(uint16_t dst, uint16_t src, uint8_t n)
{
	for (uint8_t i = 0; i < n; i++) sb(AT(dst, i), ub(AT(src, i)));
}
static void fill(uint16_t a, uint8_t v, uint8_t n)
{
	for (uint8_t i = 0; i < n; i++) sb(AT(a, i), v);
}

/* ------------------------------------------------------------ 차례 (F9) */

#define Q_FLG  0x35B0u    /* b0 진단 패턴 5·6 교대, b1 진단 바로 뒤, b2 진단 차례, b3 요청 있음, b4 창 고정, b5 요청의 창 고정 */
#define Q_WIN  0x35B1u    /* 패턴 0–4 의 창 번호 0–2 */
#define Q_UNIT 0x35B6u
#define Q_BASE 0x35B7u
#define Q_RVAL 0x35B8u    /* 요청: 창 번호, 종류, 패턴 */
#define Q_RKND 0x35B9u
#define Q_RPAT 0x35BAu
#define Q_ALT  0x35BBu
#define Q_PAT  0x35BCu
#define Q_CNT  0x35BDu
#define Q_KIND 0x35BEu    /* 0 차례로, 1–3 = 몇 번마다 정한 패턴 */
#define Q_LAST 0x35BFu
#define Q_NOW  0x35C0u
#define Q_MAX  0x35C1u    /* 마지막 패턴 번호 */
#define Q_SKIP 0x35C2u
#define Q_HOLD 0x35C3u    /* 패턴 비트: 창을 늘리지 않음 */
#define Q_WAIT 0x35C4u    /* 패턴 비트: 한 번 건너뛰지 않음 */

static void win_default(void) { cp(Q_WIN, 0x7C9D, 5); }

void us_seq_init(uint8_t n)
{
	sb(Q_MAX, n);
	sb(Q_BASE, 2);
	sb(Q_UNIT, 0xA);
	sb(Q_KIND, 1);
	sb(Q_NOW, 0);
	sb(Q_LAST, 0xFF);
	sb(Q_PAT, 0);
	sb(Q_ALT, 0);
	sb(Q_CNT, 1);
	sb(Q_SKIP, 0);
	sb(Q_FLG, 0);
	sb(Q_WAIT, 0);
	sb(Q_HOLD, 0);
	win_default();
}

/* 다음 기록의 패턴과 앞 창. 창 = 2 + 10 × 번호 (512 µs 단위) */
void us_seq_next(uint8_t *win, uint8_t *type)
{
	uint8_t now = ub(Q_NOW), t = 0;
	if (now >= 5) spas_bgnd(0x7E6322u);
	uint8_t bit = ub(AT(0x7CA2, now));
	if (!(ub(Q_FLG) & 4)) {
		if (ub(Q_WAIT) & bit) bclr(Q_WAIT, bit);
		else us_seq_step();
	}
	if (!(ub(M_TEST) & 1)) {
		if (ub(Q_FLG) & 4) {
			bclr(Q_FLG, 4);
			bset(Q_FLG, 2);
		} else if (ub(AT(Q_WIN, ub(Q_NOW))) == 2) {
			if (ub(Q_SKIP) != 0) {
				sb(Q_SKIP, (uint8_t)(ub(Q_SKIP) - 1u));
			} else if (bit != 0) {       /* 긴 창 다음에 센서 진단을 끼운다 */
				bset(Q_FLG, 4);
				*win = 6;
				if ((ub(M_FLAG) & 1) && !(ub(Q_FLG) & 1)) {
					bset(Q_FLG, 1);
					*type = 5;
				} else {
					if (ub(M_FLAG) & 1) {
						bclr(Q_FLG, 1);
						t = 6;
					} else {
						t = 5;
					}
					*type = t;
					sb(Q_SKIP, 0);
				}
				sb(Q_LAST, *type);
				return;
			}
		}
	}
	now = ub(Q_NOW);
	*type = now;
	uint8_t w = (uint8_t)(ub(Q_UNIT) * ub(AT(Q_WIN, now)));
	if (ub(Q_FLG) & 2) {
		bclr(Q_FLG, 2);
		w = w < 0xE ? 0 : (uint8_t)(w - 0xEu);
	}
	*win = (uint8_t)(w + ub(Q_BASE));
	if (!(ub(Q_HOLD) & bit) && !(ub(Q_FLG) & 0x10)) {
		uint8_t v = ub(AT(Q_WIN, now));
		sb(AT(Q_WIN, now), (uint8_t)(v + 1u));
		if (v >= 2) sb(AT(Q_WIN, now), 0);
	}
	sb(Q_LAST, *type);
}

void us_seq_step(void)
{
	us_seq_try();
	uint8_t now;
	switch (ub(Q_KIND)) {
	case 0:
		now = ub(Q_NOW);
		sb(Q_NOW, (uint8_t)(now - 1u));
		if (now == 0) sb(Q_NOW, ub(Q_MAX));
		return;
	case 1:
	case 2:
	case 3:
		if (ub(Q_CNT) == 1) {
			sb(Q_CNT, ub(Q_KIND));
			sb(Q_NOW, ub(Q_PAT));
			return;
		}
		sb(Q_CNT, (uint8_t)(ub(Q_CNT) - 1u));
		if (ub(Q_ALT) != 0) sb(Q_ALT, (uint8_t)(ub(Q_ALT) - 1u));
		else sb(Q_ALT, ub(Q_PAT) != ub(Q_MAX) ? ub(Q_MAX) : (uint8_t)(ub(Q_MAX) - 1u));
		sb(Q_NOW, ub(Q_ALT));
		return;
	default:
		spas_bgnd(0x7E6410u);
	}
}

/* 창 번호의 합으로 패턴 4 의 창 번호를 맞춘다 */
void us_seq_sum(void)
{
	uint8_t n;
	switch (ub(Q_KIND)) {
	case 0:
	case 1:
		return;
	case 2:
		n = (uint8_t)(ub(Q_WIN) + ub(AT(Q_WIN, 1)) + ub(AT(Q_WIN, 2)) + ub(AT(Q_WIN, 3)));
		if (n >= 3 && n <= 5) { sb(AT(Q_WIN, 4), (uint8_t)(n - 3u)); return; }
		break;
	case 3:
		n = (uint8_t)(ub(Q_WIN) + ub(AT(Q_WIN, 2)));
		if (n >= 1 && n <= 3) { sb(AT(Q_WIN, 4), (uint8_t)(n - 1u)); return; }
		break;
	default:
		break;
	}
	spas_bgnd(0x7E64A9u);
}

void us_seq_set(uint8_t i, uint8_t v)
{
	if (i < 5) sb(AT(Q_WIN, i), v);
	else if (i == 5) win_default();
	else spas_bgnd(0x7E64CDu);
}

void us_seq_try(void)
{
	if (!(ub(Q_FLG) & 8) || (ub(Q_FLG) & 4)) return;
	uint8_t go = 0, k1 = ub(Q_KIND) == 1, now = ub(Q_NOW);
	switch (ub(Q_RKND)) {
	case 0:
	case 2:
		go = k1 || now != ub(Q_PAT);
		break;
	case 1:
		go = 1;
		break;
	case 3:
		go = k1 || now == 0 || now == 2;
		break;
	default:
		spas_bgnd(0x7E650Du);
		return;
	}
	if (go) us_seq_apply();
}

void us_seq_apply(void)
{
	uint8_t v = ub(Q_RVAL);
	if (v <= 2) {
		us_seq_set(ub(Q_RPAT), v);
	} else if (v != 3) {
		spas_bgnd(0x7E654Eu);
	} else if (ub(Q_KIND) == 1) {
		us_seq_set(5, v);
		sb(Q_NOW, 0);
	}
	if (ub(Q_FLG) & 0x20) bset(Q_FLG, 0x10);
	else bclr(Q_FLG, 0x10);
	sb(Q_PAT, ub(Q_RPAT));
	sb(Q_KIND, ub(Q_RKND));
	sb(Q_ALT, ub(Q_NOW));
	sb(Q_CNT, 1);
	bclr(Q_FLG, 8);
	us_seq_sum();
}

/* p = 종류, 창 번호, 패턴, 창 고정 */
void us_seq_req(const uint8_t p[4])
{
	if (p[2] != 4) spas_bgnd(0x7E65AEu);
	if (p[0] > 3) spas_bgnd(0x7E65B6u);
	if (p[0] != 0 && ub(Q_MAX) != 4) spas_bgnd(0x7E65C2u);
	sb(Q_RKND, p[0]);
	sb(Q_RPAT, p[2]);
	sb(Q_RVAL, p[1]);
	if (p[3] == 1) bset(Q_FLG, 0x20);
	else bclr(Q_FLG, 0x20);
	bset(Q_FLG, 8);
}

void us_seq_get(uint8_t p[4])
{
	p[0] = ub(Q_KIND);
	p[2] = ub(Q_PAT);
	p[1] = ub(AT(Q_WIN, p[2]));
	p[3] = (ub(Q_FLG) & 0x10) != 0;
}

/* ------------------------------------------------------------ 상태 기계 (E5:8000) */

#define S_FLG 0x16E2u     /* b0 거리 기록을 처리함 → 구역 계산, b1 다음 호출에 한 번 더, b2 끝내기, b3 패턴 6 바꿔치기 */
#define S_REC 0x15F2u
#define S_RK  0x16DCu     /* 뒷줄(1–6)·앞줄 센서 구성 */
#define S_FK  0x16DBu
#define S_IDX 0x16E1u
#define IDX_ROW(n) AT(0x69F4u + 3u * ub(S_IDX), n)

void us_run(void)
{
	switch (ub(M_SEL)) {
	case 0:
		if (!(ub(M_READY) & 2)) break;
		us_spec_load();
		us_fault_init();
		us_drv_init(PAT(0), ub(S_RK) >= 5 || ub(S_FK) >= 5 ? 2 : 1, 0x6AA8, 0x6B28);
		us_seq_init(ub(IDX_ROW(0)));
		us_track_init(0x167E);
		us_zone_front_init();
		us_zone_rear_init();
		if (!(ub(M_ACT) & 0x1F) || !(ub(M_READY) & 1)) break;
		sb(M_SEL, (uint8_t)(ub(M_SEL) + 1u));
		/* fall through */
	case 1:
		if (us_cmd_all() != 1) break;
		us_level_fix();
		us_kind_set(ub(G_KIND), ub(G_DIST));
		sw(0x359A, REC(0));
		sb(M_SEL, (uint8_t)(ub(M_SEL) + 1u));
		break;
	case 2:
		if (uw(0x359A) != 0) break;
		bclr(S_FLG, 4);
		sb(S_REC, 0);
		for (uint8_t i = 0; i < 3; i++) us_rec_new(i);
		sb(M_SEL, (uint8_t)(ub(M_SEL) + 1u));
		break;
	case 3:
		if (!(ub(REC(ub(S_REC))) & 0xC0)) {
			sb(G_NOW, us_kind_now());
			us_rec_done(ub(S_REC), ub(G_NOW));
			if (ub(G_NOW) == 4 && ub(G_KIND) != 4) {
				us_track_init(0x167E);
				sw(0x16A6, 0);
			}
			us_rec_new(ub(S_REC));
			sb(S_REC, (uint8_t)(ub(S_REC) + 1u));
			if (ub(S_REC) >= 3) sb(S_REC, 0);
		}
		if (ub(S_FLG) & 1) {
			bclr(S_FLG, 1);
			us_zone_run(ub(G_NOW));
			bset(S_FLG, 2);
		} else if (ub(S_FLG) & 2) {
			us_zone_run(ub(G_NOW));
			bclr(S_FLG, 2);
		}
		if (!(ub(M_ACT) & 0x1F) || (ub(S_FLG) & 4)) sb(M_SEL, 0xFF);
		break;
	default:
		sb(M_SEL, 0);
	}
	us_zone_time(ub(0x2027));
	sb(0x2027, 0);
}

/* off = 쓰지 않을 센서 비트 (E4:86DE). 16A2 = 쏘아도 되는 비트, 16A4 = 들어도 되는 비트. 새로 켜진 센서가 있으면 16A6 16A7 을 다시 센다 */
void us_block(uint16_t off)
{
	uint16_t old = uw(0x16A2), v = (uint16_t)~off;
	if (v == old) return;
	if (v & ~old) sw(0x16A6, 0);
	sw(0x16A2, v);
	static const uint16_t map[12][2] = {     /* 구동 비트 → 듣기 비트 */
		{ 0x1000, 0x0100 }, { 0x0001, 0x0001 }, { 0x0004, 0x0004 }, { 0x0008, 0x0008 }, { 0x0002, 0x0002 }, { 0x2000, 0x0800 },
		{ 0x4000, 0x1000 }, { 0x0010, 0x0010 }, { 0x0040, 0x2000 }, { 0x0080, 0x4000 }, { 0x0020, 0x0020 }, { 0x8000, 0x8000 },
	};
	uint16_t s = uw(0x16A4);
	for (unsigned i = 0; i < 12; i++) s = off & map[i][0] ? s & (uint16_t)~map[i][1] : s | map[i][1];
	sw(0x16A4, s);
}

/* E5:8299 기록 하나를 비우고 다음 쏘기를 넣는다. 상태 바이트(80)는 맨 끝에 써서 인터럽트가 반쯤 찬 기록을 보지 않는다 */
void us_rec_new(uint8_t slot)
{
	uint16_t r = REC(slot), d = 0, s = 0;
	uint8_t win = 0, type = 0, gap = 8;
	fill(r, 0, 0x47);
	us_seq_next(&win, &type);
	uint8_t g = ub(AT(PAT(type), 0x11));
	if (g < 3) gap = ub(AT(0x16DE, g));
	if (ub(M_TEST) & 8) gap = 0x50;
	if (ub(M_ACT) & 5) { d |= 0x300F; s |= 0x090F; }
	if (ub(M_ACT) & 0xA) { d |= 0xC0F0; s |= 0xF030; }
	d &= uw(0x16A2);
	s &= uw(0x16A4);
	d &= uw(IDX_ROW(1));
	sb(AT(r, 1), win);
	sb(AT(r, 2), gap);
	sw(AT(r, 3), d);
	sw(AT(r, 5), s);
	if (ub(S_FLG) & 8) us_side_swap(type);
	sb(r, type | 0x80);
}

uint8_t us_running(void) { return ub(M_SEL) == 3; }

/* ------------------------------------------------------------ 사양 → 패턴 표 */

/* 줄 하나의 센서 구성 1–6. p +5 가운데 센서, +10 구석, +9 옆, +8 멀리(사양 거리, 0 = 없음). 0 = 그 줄이 없음 */
uint8_t us_spec_kind(uint16_t p)
{
	uint8_t a = ub(AT(p, 0xA)), b = ub(AT(p, 9)), c = ub(AT(p, 8));
	if (ub(AT(p, 5)) == 0) return 0;
	if (a == 0) {
		if (b != 0) return c != 0 ? 5 : 3;
		if (c != 0) spas_bgnd(0x79439Au);
		return 1;
	}
	if (b != 0) return c != 0 ? 6 : 4;
	if (c != 0) spas_bgnd(0x7943B4u);
	return 2;
}

/* E5:83DD 패턴 표에 줄 하나를 더한다. 진단 패턴 5·6 은 아래 표에서 따로 */
void us_pat_add(uint16_t tab, uint8_t rows, uint8_t kind, uint8_t side)
{
	if (tab == 0) return;
	for (uint8_t i = 0; i <= rows; i++, tab = AT(tab, 0xC)) {
		if ((kind == 3 || kind == 2) && i == 1) continue;
		uint16_t p = PAT(i);
		sw(p, uw(p) | uw(tab));
		sw(AT(p, 2), uw(AT(p, 2)) | uw(AT(tab, 2)));
		sw(AT(p, 6), uw(AT(p, 6)) | uw(AT(tab, 4)));
		sb(AT(p, 8), ub(AT(p, 8)) & ub(AT(tab, 6)));
		if (side > 1) { spas_bgnd(0x79445Bu); continue; }
		sb(AT(side ? 0x16D1 : 0x16D6, i), ub(AT(tab, 0xB)));
		cp(AT(p, side ? 0xD : 9), AT(tab, 7), 4);
	}
	if (side > 1) {
		spas_bgnd(0x7944C5u);
		spas_bgnd(0x7945D1u);
		return;
	}
	uint16_t p5 = PAT(5), p6 = PAT(6);
	sw(AT(p5, 4), uw(AT(p5, 4)) | uw(AT(side ? 0x6852 : 0x6844, 2u * kind)));
	sw(AT(p5, 6), uw(AT(p5, 6)) | uw(AT(side ? 0x686E : 0x6860, 2u * kind)));
	cp(AT(p5, side ? 0xD : 9), AT(side ? 0x6828 : 0x680E, 4u * kind), 4);
	sb(AT(p5, 8), ub(AT(p5, 8)) & ub(AT(side ? 0x6884 : 0x687D, kind)));
	if (kind <= 4) return;
	sw(AT(p6, 4), uw(AT(p6, 4)) | (side ? 0xC000 : 0x3000));
	sw(AT(p6, 6), uw(AT(p6, 6)) | (side ? 0x9000 : 0x0900));
	cp(AT(p6, side ? 0xD : 9), side ? 0x6844 : 0x682A, 2);
	sb(AT(p6, 8), ub(AT(p6, 8)) & (side ? 0x6F : 0xF6));
}

/* E5:85D7 패턴마다 측정 창이 긴 쪽 줄의 묶음 번호를 고른다 */
void us_pat_pick(void)
{
	for (uint8_t i = 0; i < 5; i++) {
		uint8_t r = ub(AT(0x16D6, i)), f = ub(AT(0x16D1, i)), v = f;
		if (r != 0xFF && (f == 0xFF || ub(AT(0x16DE, r)) > ub(AT(0x16DE, f)))) v = r;
		sb(AT(PAT(i), 0x11), v);
	}
}

void us_pat_clear(void)
{
	for (uint8_t i = 0; i < 7; i++) {
		fill(PAT(i), 0, 8);
		fill(AT(PAT(i), 8), 0xFF, 10);
	}
	fill(0x16D1, 0xFF, 10);
}

void us_ofs_load(void)
{
	cp(0x183A, 0x6A84, 0x24);
	uint8_t k = ub(S_RK);
	if (k == 2 || k == 3 || k == 5) sb(0x1845, 0x10);
	k = ub(S_FK);
	if (k == 2 || k == 3 || k == 5) sb(0x1855, 0x30);
}

void us_pat_load(void)
{
	static const uint8_t rows[6] = { 0, 2, 3, 3, 4, 4 };
	static const uint16_t tab[2][6] = { { 0x68C8, 0x688C, 0x68C8, 0x6904, 0x68C8, 0x6904 }, { 0x697C, 0x6940, 0x697C, 0x69B8, 0x697C, 0x69B8 } };
	uint8_t r = (uint8_t)(ub(S_RK) - 1u), f = (uint8_t)(ub(S_FK) - 1u);
	us_pat_add(r < 6 ? tab[0][r] : 0, r < 6 ? rows[r] : 7, ub(S_RK), 0);
	us_pat_add(f < 6 ? tab[1][f] : 0, f < 6 ? rows[f] : 7, ub(S_FK), 1);
}

void us_spec_load(void)
{
	cp(0x1658, 0x15C7, 0x26);            /* 앞줄 1658–166A, 뒷줄 166B–167D */
	sb(0x2023, ub(0x15C5));
	sw(0x185E, 0);
	sw(0x16A6, 0);
	sw(0x16A2, 0xF0FF);
	sw(0x16A4, 0xF93F);
	sb(S_RK, us_spec_kind(0x166B));
	sb(S_FK, us_spec_kind(0x1658));
	if (ub(S_RK) == 0 && ub(S_FK) == 0) {
		sb(S_RK, 1);
		spas_bgnd(0x794874u);
	}
	sb(S_IDX, (uint8_t)(7u * ub(S_FK) + ub(S_RK) - 1u));
	us_pat_clear();
	us_ofs_load();
	us_pat_load();
	if (ub(IDX_ROW(0)) == 4) bset(M_FLAG, 1);
	else bclr(M_FLAG, 1);
	us_pat_fix();
	us_tri_load(0x167E);
}

/* E5:88BD 센서 묶음 여섯(뒷줄·앞줄 × 구석·가운데·옆)의 설정 명령을 기록 자리에 편다. 0 = 사양이 아직 없음 */
uint8_t us_cmd_all(void)
{
	static const struct { uint16_t need; uint8_t bit; } grp[2][3] = {
		{ { 0x3000, 0x40 }, { 0x0003, 1 }, { 0x000C, 2 } }, { { 0xC000, 0x80 }, { 0x0030, 4 }, { 0x00C0, 8 } },
	};
	for (uint8_t i = 0; i < 3; i++) fill(REC(i), 0, 0x47);
	uint16_t have = uw(IDX_ROW(1));
	fill(0x16DE, 0x28, 3);
	sb(0x16DD, 0);
	for (uint8_t i = 0; i < 6; i++) {
		uint8_t s = i & 1, k = i >> 1;
		if (!(have & grp[s][k].need)) continue;
		uint16_t src = us_cmd_spec(s, k);
		if (src == 0) return 0;
		us_cmd_build(src, REC(0), grp[s][k].bit);
		uint8_t lv = us_cmd_level(src);
		if (lv != 3) bset(0x16DD, ub(AT(s ? 0x67ED : 0x67EA, k)));
		uint8_t w = ub(AT(0x6B74, lv));
		if (ub(AT(0x16DE, k)) < w) sb(AT(0x16DE, k), w);
	}
	return 1;
}

/* E5:913D 측정 종류 바꾸기 (kind 0–4 = 거리 묶음 15AA). 옆 센서까지 다 있는 구성(앞 6, 뒤 5 아님)만 0 이 아닌 종류를 쓴다 */
void us_kind_set(uint8_t kind, uint8_t dist)
{
	uint16_t g = AT(0x16DE, ub(AT(PAT(4), 0x11)));
	uint8_t p[4] = { 0, 3, 4, 0 };
	if (ub(S_FK) != 6 || ub(S_RK) == 5) kind = 0;
	switch (kind) {
	case 0:
		us_seq_req(p);
		sb(0x16DF, ub(0x16CE));
		sb(0x16DE, ub(0x16CD));
		break;
	case 1:
		us_seq_req(p);
		sb(0x16DF, ub(0x16CE));
		sb(0x16DE, ub(0x16CF));
		break;
	case 2:
	case 3:
		p[0] = kind == 2 ? 3 : 2;
		us_seq_req(p);
		sb(0x16DF, ub(0x16D0));
		sb(0x16DE, ub(0x16CF));
		break;
	case 4:
		if (dist > 0xC8) {
			dist = 0xC8;
			spas_bgnd(0x7951DFu);
		}
		sb(G_DIST, dist);
		p[0] = 1;
		p[1] = 0;
		p[3] = 1;
		if (dist < ub(0x16CF) + 2) {
			sb(g, ub(0x16CF));
		} else if (dist < ub(0x16CF) + 0x16) {
			sb(g, (uint8_t)(dist - 2u));
		} else {
			sb(g, (uint8_t)(dist - 0x16u));
			p[1] = 2;
		}
		us_seq_req(p);
		break;
	default:
		spas_bgnd(0x79516Du);
		return;
	}
	sb(G_KIND, kind);
}

/* E5:924E 지금 도는 차례가 어느 종류인지 */
uint8_t us_kind_now(void)
{
	uint8_t p[4];
	us_seq_get(p);
	if (p[0] >= 1 && p[0] <= 3) return (uint8_t)(5u - p[0]);
	if (p[0] != 0) {
		spas_bgnd(0x795266u);                /* 원본은 초기화하지 않은 스택 값을 돌려준다. 35BE 는 0–3 뿐이라 닿지 않는다 */
		return 0;
	}
	uint8_t k = ub(G_KIND);
	if (k <= 1) return k;
	if (k <= 4) return ub(G_NOW);
	spas_bgnd(0x79527Bu);                    /* 위와 같다: 1052 는 0–4 뿐 */
	return 0;
}

/* E5:92A1 앞줄 옆 센서 사양이 0 이면 앞 옆 센서(12, 1D)를 패턴에서 뺀다 */
void us_pat_fix(void)
{
	if (ub(S_FK) != 6 || ub(0x165B) != 0) return;
	sb(0x1660, 0);
	if (ub(0x1716) != 0x12) spas_bgnd(0x7952B7u);
	if (ub(0x1704) != 0x1D) spas_bgnd(0x7952C0u);
	bclr(0x1709, 0x40);
	sb(0x1716, 0xFF);
	bclr(0x16F7, 0x80);
	sb(0x1704, 0xFF);
}

/* E5:92D3 측정 창 묶음 셋을 서로 맞춘다. 앞뒤 모두 있고 창이 짧으면 패턴 6 을 바꿔치기(S_FLG b3)로 돌린다 */
void us_level_fix(void)
{
	bclr(S_FLG, 8);
	if (ub(0x16DF) < ub(0x16E0)) sb(0x16DF, ub(0x16E0));
	else sb(0x16E0, ub(0x16DF));
	uint8_t b = ub(0x16DF);
	if (b > ub(0x16DE)) sb(0x16DE, b);
	sb(0x16CE, b);
	sb(0x16CD, ub(0x16DE));
	sb(0x16D0, b);
	sb(0x16CF, ub(0x16DE));
	if (b < ub(0x16CF)) sb(0x16D0, ub(0x16CF));
	if (ub(0x165B) > 0xDE || ub(0x166E) > 0xDE || ub(S_FK) != 6 || ub(S_RK) == 5) {
		if (ub(0x16CE) < ub(0x16CD)) sb(0x16CE, ub(0x16CD));
	} else if (ub(0x16CE) == 0x28 && ub(0x16CD) > 0x28) {
		sb(0x16CD, 0x28);
		bset(S_FLG, 8);
	}
	sb(0x16DE, ub(0x16CD));
	sb(0x16DF, ub(0x16CE));
	us_pat_pick();
}

/* E5:9363 패턴 6 을 쏠 때마다 앞 패턴이 쏘지 않은 옆 센서로 내용을 바꾼다. [1056] = 고칠 패턴 */
void us_side_swap(uint8_t type)
{
	uint16_t p = uw(G_PAT);
	if (us_kind_now() > 1) {
		sb(G_LAST, 7);
		sw(AT(p, 4), 0xF000);
		sw(AT(p, 6), 0x9900);
		sb(AT(p, 9), 0xF);
		sb(AT(p, 0xA), 0);
		sb(AT(p, 0xD), 0x1F);
		sb(AT(p, 0xE), 0x10);
		return;
	}
	if (ub(G_LAST) != 7 && type == 6) {
		sb(AT(p, 0xD), 0xFF);
		sb(AT(p, 0xE), 0xFF);
		sb(AT(p, 9), 0xFF);
		sb(AT(p, 0xA), 0xFF);
		sw(AT(p, 4), 0);
		sw(AT(p, 6), 0);
		uint16_t q = PAT(ub(G_LAST));
		uint8_t on = ub(q) | ub(AT(q, 2));
		if (!(on & 0x40)) { bset(AT(p, 4), 0x40); bset(AT(p, 6), 0x10); sb(AT(p, 0xE), 0x10); }
		if (!(on & 0x80)) { bset(AT(p, 4), 0x80); bset(AT(p, 6), 0x80); sb(AT(p, 0xD), 0x1F); }
		if (!(on & 0x10)) { bset(AT(p, 4), 0x10); bset(AT(p, 6), 0x01); sb(AT(p, 0xA), 0); }
		if (!(on & 0x20)) { bset(AT(p, 4), 0x20); bset(AT(p, 6), 0x08); sb(AT(p, 9), 0xF); }
	}
	sb(G_LAST, type);
}

/* E5:9033 센서마다 견줄 이웃 둘 (1604 앞 16칸, 1624 뒤 16칸) */
uint16_t us_nbr_load(void)
{
	uint8_t k = ub(S_RK);
	cp(0x1604, k == 1 || k == 3 || k == 5 ? 0x6BBB : 0x6B7B, 0x20);
	k = ub(S_FK);
	cp(0x1624, k == 1 || k == 3 || k == 5 ? 0x6BDB : 0x6B9B, 0x20);
	return 0x1604;
}

/* E5:90AB 센서 셋씩의 표 */
void us_tri_load(uint16_t p)
{
	uint8_t k = ub(S_RK);
	cp(p, k == 1 || k == 3 || k == 5 ? 0x6C1F : 0x6BFB, 0x12);
	k = ub(S_FK);
	cp(AT(p, 0x12), AT(k == 1 || k == 3 || k == 5 ? 0x6C1F : 0x6BFB, 0x12), 0x12);
}
