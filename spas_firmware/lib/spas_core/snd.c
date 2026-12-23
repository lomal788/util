/* 소리: 무엇을 울릴지 정한다 (원본 F3:8000–8E85)
 *
 *   26D0–26D5  출력 고장: 세기 두 개, 번갈아 울려 볼 쪽, 남은 틱, 표시(b0 뒤 합선 확정 b1 b2 뒤 끊김 b3 뒤 합선, b4–b7 앞도 같다)
 *   26D6       안내·고장 소리: 0 없음 1 안내 2 고장
 *   26D7–26E1  그 소리의 되풀이 (아래 PT_)
 *   26E2 26E3  한 음만 낼 때의 음높이 (원본에 쓰는 곳이 없다)
 *   26E4 26E5  거리 소리의 뒤·앞 거리
 *   26E6       거리 소리: 0 없음 1 2 한 음만(부르는 곳이 없다) 3 거리 6 앞이나 뒤가 켜졌다는 소리(부르는 곳이 없다)
 *   26E7       26E6 = 3 일 때 크기 바꾸기를 켬 (늘 0)
 *   26E8–26F2  26E6 = 6 의 되풀이
 *   26F3       1 = 진단 30 이 부저를 쥐었다
 *   1130 안내 번호, 1131 고장 소리의 몇 번째 울림, 1132 그 끝, 1133 1134 앞서 정한 음높이, 1135 초기화함, 1136–1138 쓰는 곳 없음
 */
#include "cfg.h"
#include "dem.h"
#include "diag_id.h"
#include "park_mem.h"
#include "pas.h"
#include "pas_mem.h"
#include "snd.h"
#include "spas_ext.h"

#define FAULT   0x26D5u
#define WHICH   0x26D6u
#define DIST    0x26E6u
#define VOL_F   0x2FC5u      /* 앞 소리 크기, b7 은 그대로 둔다 */
#define VOL_R   0x2FC6u
#define DRV     0x2FCDu      /* b1 b2 크기를 바꿔 간다, b3 새로 시작 */

enum { SRC_ANY = 0, SRC_DIST = 1, SRC_LINE = 2, SRC_SAY = 3, SRC_TEST = 4 };

/* 되풀이 한 벌 */
enum { PT_ST = 0, PT_SIDE = 1, PT_OUT = 2, PT_CNT = 3, PT_SIDE0 = 4, PT_SWAP = 5, PT_WAIT = 6, PT_ON = 7, PT_OFF = 8, PT_VOL = 9, PT_PITCH = 10 };

static void dist_ev(uint8_t ev);
static void line_beep(void);

/* F3:8000  이 갈래가 지금 부저를 써도 되나 */
static uint8_t may(uint8_t src)
{
	uint8_t test = kb(0x26F3), say = kb(WHICH), line = kb(FAULT) & 0x11;
	switch (src) {
	case SRC_ANY:  return !test && !say && !line && !kb(DIST);
	case SRC_DIST: return !test && !say && !line;
	case SRC_LINE: return !test && !say;
	case SRC_SAY:  return !test;
	case SRC_TEST: return 1;
	default: spas_bgnd(0x7CC011u); return 0;
	}
}

/* ------------------------------------------------------------ 구동부로 넘기는 문 (F3:8099–81DA) */

static void go_restart(uint8_t src) { if (may(src)) kset(DRV, 8); }             /* 81C9 */
static void go_ramp1(uint8_t src, uint8_t on) { if (may(src)) kput(DRV, 2, on != 0); }   /* 819F */
static void go_ramp2(uint8_t src, uint8_t on) { if (may(src)) kput(DRV, 4, on != 0); }   /* 81B4 */
static void go_quiet(uint8_t src) { if (may(src)) drv_clear(); }                 /* 8156 */
static void go_one(uint8_t src, uint8_t side, uint8_t pitch) { if (may(src)) drv_one(side, pitch); }     /* 813A 8148 */

/* 8099 뒤, 80CA 앞: 크기 */
static void go_vol(uint8_t src, uint8_t side, uint8_t v)
{
	uint16_t a = side ? VOL_F : VOL_R;
	if (!may(src)) return;
	if (v > 0x3F) v = 0x3F;
	uint8_t old = kb(a);
	if ((old & 0x3F) != v) go_restart(src);
	ksb(a, (uint8_t)((old & 0x80) | v));
}

/* 80FB  거리 소리의 음높이 */
static void go_pitch(uint8_t src, uint8_t rear, uint8_t front)
{
	if (!may(src)) return;
	if (kb(0x1133) == rear && kb(0x1134) == front) return;
	ksb(0x2FC2, rear);
	ksb(0x2FC3, front);
	ksb(0x1133, rear);
	ksb(0x1134, front);
}

/* 8162  크기를 바꿔 가는 길 [2FCE]: 언제부터, 얼마 동안, 끝 크기, 묶는 폭 */
static void go_ramp(uint8_t src, uint8_t i, uint16_t from, uint16_t len, uint8_t vol, uint8_t band)
{
	if (!may(src)) return;
	if (i > 1) { spas_bgnd(0x7CC172u); return; }
	uint8_t *r = km(0x2FCE) + 6 * i;
	b16s(r, from);
	b16s(r + 2, len);
	r[4] = vol;
	r[5] = band;
}

static void set_ramps(void)
{
	for (uint8_t i = 0; i < 2; i++) go_ramp(SRC_DIST, i, cfg_ramp_from(), cfg_ramp_len(), cfg_ramp_vol(i), 5);     /* 5 = E0:ACD7 */
}

/* F3:81D5  어느 쪽이 가까운가: 0 둘 다 없음 1 뒤 2 앞. 3 cm 안으로 비슷하면 지금 쪽을 지킨다. 둘 다 0 이면 번갈아 */
static uint8_t near_side(uint8_t rear, uint8_t front)
{
	uint8_t f = kb(0x2FCC), d = 3;
	if (rear == 0xFF && front == 0xFF) return 0;
	if (rear == 0 && front == 0) return ((f & 1) != 0) != ((f & 0x10) != 0) ? 2 : 1;
	if (rear == 0) return 1;
	if (front == 0) return 2;
	if (rear == 0xFF || front == 0xFF) d = 0;
	if (rear >= front) return rear - front <= d ? (f & 1 ? 2 : 1) : 2;
	return front - rear <= d ? (f & 1 ? 2 : 1) : 1;
}

/* ------------------------------------------------------------ 가운데가 비었을 때 다음 것 (F3:8061) */

static void idle_say(void)                    /* 83D2 */
{
	go_ramp1(SRC_SAY, 0);
	go_ramp2(SRC_SAY, 0);
	go_restart(SRC_SAY);
}
static void dist_setup(void)                  /* 8835 */
{
	set_ramps();
	go_ramp1(SRC_DIST, kb(0x26E7) & 1);
	go_ramp2(SRC_DIST, kb(0x26E7) & 2);
}
static void dist_again(void)                  /* 88BA */
{
	dist_setup();
	go_restart(SRC_DIST);
	dist_ev(kb(DIST));
}
static void next_sound(void)                  /* 8061 */
{
	if (may(SRC_ANY)) go_quiet(SRC_ANY);
	else if (may(SRC_DIST)) dist_again();
	else if (may(SRC_LINE)) line_beep();
	else if (may(SRC_SAY)) idle_say();
}

/* ------------------------------------------------------------ 출력이 고장 났을 때 살아 있는 쪽으로 (F3:8435 84F5) */

#define LINE_VOL   9
#define LINE_PITCH 0x4B
#define LINE_TICKS 0x32

static void line_side(uint8_t side) { go_vol(SRC_LINE, side, LINE_VOL); go_one(SRC_LINE, side, LINE_PITCH); }

static void line_start(void)
{
	go_ramp1(SRC_LINE, 0);
	go_ramp2(SRC_LINE, 0);
	go_restart(SRC_LINE);
}

static void line_beep(void)
{
	uint8_t f = kb(FAULT), rear = f & 1, front = f & 0x10;
	if (!rear && !front) {
		go_quiet(SRC_LINE);
		next_sound();
		return;
	}
	line_start();
	if (rear && front) {
		go_vol(SRC_LINE, 0, LINE_VOL);
		go_vol(SRC_LINE, 1, LINE_VOL);
		go_one(SRC_LINE, 0, LINE_PITCH);
		ksb(0x26D3, 0);
		ksb(0x26D4, LINE_TICKS);
	} else {
		line_side(rear ? 0 : 1);
	}
}

static void line_step(void)
{
	if (kb(FAULT) & 0x08) { if (kb(0x26D1) < 3) ksb(0x26D1, (uint8_t)(kb(0x26D1) + 1)); else kset(FAULT, 0x01); }
	if (kb(FAULT) & 0x80) { if (kb(0x26D0) < 3) ksb(0x26D0, (uint8_t)(kb(0x26D0) + 1)); else kset(FAULT, 0x10); }
	uint8_t rear = kb(FAULT) & 0x01, front = kb(FAULT) & 0x10, side = kb(0x26D3);
	if (!rear && !front) return;
	if (rear && front && kb(0x26D4) != 0) ksb(0x26D4, (uint8_t)(kb(0x26D4) - 1));
	if (kb(0x26D4) != 0) {                    /* 차례가 끝나기 전에는 울리던 쪽의 고장이 풀렸을 때만 바꾼다 */
		if (side == 0 && rear) return;
		if (side == 1 && front) return;
		if (side > 1) return;
	}
	if (side == 0 && front) ksb(0x26D3, 1);
	else if (side == 1 && rear) ksb(0x26D3, 0);
	line_start();
	line_side(kb(0x26D3) != 0);
	ksb(0x26D4, LINE_TICKS);
}

/* ------------------------------------------------------------ 거리 소리 (F3:85D4) */

static void side_done(uint8_t on) { psb(0x2CC8, on); }       /* F5:B27E B284 */

static void dist_state(void)                  /* 85D4 의 뒷부분: 상태에 맞게 낸다 */
{
	switch (kb(DIST)) {
	case 0:
		go_quiet(SRC_DIST);
		next_sound();
		return;
	case 1:
		go_vol(SRC_DIST, 0, cfg_snd_vol(0));
		go_one(SRC_DIST, 0, kb(0x26E2));
		return;
	case 2:
		go_vol(SRC_DIST, 1, cfg_snd_vol(1));
		go_one(SRC_DIST, 1, kb(0x26E3));
		return;
	case 3:
		go_pitch(SRC_DIST, cfg_ac48(0), cfg_ac48(1));
		set_ramps();
		go_vol(SRC_DIST, 0, cfg_snd_vol(0));
		go_vol(SRC_DIST, 1, cfg_snd_vol(1));
		if (may(SRC_DIST)) drv_dist(kb(0x26E4), kb(0x26E5));
		return;
	case 6:
		return;
	default:
		spas_bgnd(0x7CC6CCu);
		ksb(DIST, 0);
		go_quiet(SRC_DIST);
		next_sound();
		return;
	}
}

/* 0 멈춤, 1 2 한 음, 3 거리가 바뀜, 4 [26EC] 쪽이 켜졌다는 소리, 5 그 소리가 끝남, 6 그대로 */
static void dist_ev(uint8_t ev)
{
	uint8_t near;
	if (ev != 0 && kb(DIST) == 0) dist_again();
	switch (ev) {
	case 0: case 1: case 2:
		ksb(DIST, ev);
		break;
	case 3:
		if (kb(DIST) == 6) break;
		ksb(DIST, near_side(kb(0x26E4), kb(0x26E5)) ? 3 : 0);
		break;
	case 4: {
		uint8_t s = kb(DIST), start = 1;
		if (s == 3 || (s == 6 && kb(0x26E9) != kb(0x26EC))) {
			near = kb(0x26E4) == 0 && kb(0x26E5) == 0 ? 0 : near_side(kb(0x26E4), kb(0x26E5));
			if ((near == 1 && kb(0x26EC) != 1) || (near == 2 && kb(0x26EC) != 0)) {      /* 가까운 쪽이 이미 울린다 */
				ksb(DIST, 3);
				go_restart(SRC_DIST);
				start = 0;
			}
		}
		if (start) ksb(DIST, 6);
		if (kb(DIST) != 6) break;
		ksb(0x26E8, 0);
		side_done(1);
		break;
	}
	case 5:
		dist_setup();
		go_restart(SRC_DIST);
		ksb(DIST, near_side(kb(0x26E4), kb(0x26E5)) ? 3 : 0);
		break;
	case 6:
		break;
	default:
		spas_bgnd(0x7CC5F9u);
		break;
	}
	dist_state();
}

/* ------------------------------------------------------------ 되풀이 (F3:8911) */

/* 지금 울릴 쪽. FF 는 조용히 */
static uint8_t pt_side(uint8_t *p)
{
	uint8_t f = kb(FAULT);
	if (p[PT_SWAP]) {                         /* 고장 난 쪽이면 다른 쪽으로 */
		if (p[PT_SIDE] == 0) { if (f & 0x0F) p[PT_SIDE] = 1; }
		else if (p[PT_SIDE] == 1 && (f & 0xF0)) p[PT_SIDE] = 0;
	}
	if (!(f & 0x0F) && p[PT_SIDE] == 0) return 0;
	if ((f & 0xF0) || p[PT_SIDE] != 1) return 0xFF;
	return 1;
}

/* 상태 0 시작 1 기다림 2 울림 3 쉼. 부르는 것은 2틱마다 */
static void pattern(uint8_t src, uint8_t *p)
{
	uint8_t wait = kb(0x26D2) != 0;           /* 8A83 */
	switch (p[PT_ST]) {
	case 0:
		ksb(0x1131, 0);
		p[PT_SIDE] = p[PT_SIDE0];
		p[PT_OUT] = p[PT_CNT] = 0;
		p[PT_ST] = 1;
		if (!wait || p[PT_WAIT] == 0) p[PT_ST] = p[PT_ON] != 0 ? 2 : 0;
		break;
	case 1:
		p[PT_CNT]++;
		if (wait && p[PT_CNT] < p[PT_WAIT]) break;
		p[PT_ST] = 2;
		p[PT_CNT] = 0;
		break;
	case 2:
		p[PT_CNT]++;
		if (p[PT_CNT] < p[PT_ON]) break;
		p[PT_ST] = 3;
		p[PT_CNT] = 0;
		break;
	case 3:
		p[PT_CNT]++;
		if (p[PT_CNT] < p[PT_OFF]) break;
		p[PT_CNT] = 0;
		ksb(0x1131, (uint8_t)(kb(0x1131) + 1));
		p[PT_ST] = kb(0x1132) <= kb(0x1131) ? 0 : 2;
		break;
	default:
		spas_bgnd(0x7CC921u);
		p[PT_ST] = p[PT_CNT] = 0;
		break;
	}
	uint8_t side = 0xFF;
	if (p[PT_ST] == 2) side = pt_side(p);
	if (side > 1) {
		go_quiet(src);
		p[PT_OUT] = 0;
		return;
	}
	go_vol(src, side, p[PT_VOL]);
	go_one(src, side, p[PT_PITCH]);
	p[PT_OUT] = (uint8_t)(side + 1);
}

/* ------------------------------------------------------------ 안내·고장 소리 (F3:8258 8345 8383) */

/* 8345  지금 울리는 것이 더 세면 새 부탁을 버린다. 3 고장 소리 멈춤, 4 안내 소리 멈춤 */
static uint8_t rank(uint8_t what)
{
	switch (what) {
	case 0: return 1;
	case 1: return 2;
	case 2: return 4;
	case 3: return kb(WHICH) == 2 ? 5 : 0;
	case 4: return kb(WHICH) == 1 ? 3 : 0;
	default: spas_bgnd(0x7CC357u); return 1;
	}
}

static void say(uint8_t what)
{
	uint8_t r = rank(what);
	if (rank(kb(WHICH)) > r) return;
	if (what != 0 && kb(WHICH) == 0) idle_say();
	ksb(WHICH, what);
	ksb(0x26D7, 0);
	if (what == 1 || what == 2) return;
	if (what > 4) spas_bgnd(0x7CC3B6u);
	ksb(0x26D9, 0);
	ksb(WHICH, 0);
	go_quiet(SRC_SAY);
	next_sound();
}

static void say_step(void)                    /* 8258 */
{
	uint8_t *p = km(0x26D7), n = kb(0x1130);
	switch (kb(WHICH)) {
	case 0:
		ksb(0x1132, 0);
		ksb(0x1131, 0);
		return;
	case 1:
		p[PT_VOL] = cfg_say_vol(n);
		p[PT_PITCH] = cfg_say_pitch(n);
		p[PT_WAIT] = cfg_say_delay();
		p[PT_ON] = cfg_say_on(n);
		p[PT_OFF] = cfg_say_off(n);
		p[PT_SIDE0] = 0;                      /* E0:ACDC */
		p[PT_SWAP] = 1;
		ksb(0x1132, 0);
		break;
	case 2:
		p[PT_VOL] = cfg_fault_vol();
		p[PT_PITCH] = cfg_fault_pitch();
		p[PT_WAIT] = 0;                       /* E0:86A4 */
		p[PT_ON] = cfg_fault_on(kb(0x1131));
		p[PT_OFF] = cfg_fault_off(kb(0x1131));
		p[PT_SIDE0] = 0;                      /* E0:ACDA */
		p[PT_SWAP] = 1;
		ksb(0x1132, 6);
		break;
	default:
		spas_bgnd(0x7CC263u);
		ksb(WHICH, 0);
		p[PT_ST] = 0;
		p[PT_OUT] = 0;
		go_quiet(SRC_SAY);
		next_sound();
		break;
	}
	if (kb(WHICH) == 0) return;
	pattern(SRC_SAY, p);
	if (p[PT_ST] != 0) return;
	ksb(WHICH, 0);
	next_sound();
}

static void side_step(void)                   /* 87D7 */
{
	uint8_t *p = km(0x26E8);
	if (kb(DIST) != 6) return;
	p[PT_VOL] = cfg_snd_vol(p[PT_SIDE0]);
	p[PT_PITCH] = cfg_ac48(p[PT_SIDE0]);
	p[PT_WAIT] = cfg_say_delay();
	p[PT_ON] = cfg_side_on();
	p[PT_OFF] = cfg_side_off();
	p[PT_SWAP] = 0;
	pattern(SRC_DIST, p);
	if (p[PT_ST] != 0) return;
	dist_ev(5);
	side_done(0);
}

/* 8B96  그쪽이 고장이 아니고 부저를 쓸 수 있으면 앞이나 뒤가 켜졌다는 소리 */
static uint8_t side_ask(uint8_t side)
{
	uint8_t f = kb(FAULT), ok = 0;
	if (side == 0) ok = (f & 0x0F) == 0;
	else if (side == 1) ok = (f & 0xF0) == 0;
	if (ok) ok = may(SRC_DIST);
	if (!ok) return 0;
	ksb(0x26EC, side);
	dist_ev(4);
	return 1;
}

/* ------------------------------------------------------------ 밖에서 부르는 것 */

void snd_init(uint8_t rear, uint8_t front)
{
	static const uint8_t row[4] = { 0x31, 0x30, 0x33, 0x32 }, bit[4] = { 0x01, 0x06, 0x10, 0x60 };
	if (kb(0x1135) != 0) { dist_ev(kb(DIST)); return; }
	ksb(WHICH, 0); ksb(0x26D9, 0); ksb(0x26D7, 0);           /* 824E */
	ksb(0x26E4, 0xFF); ksb(0x26E5, 0xFF);                    /* 85C3 */
	ksb(DIST, 0); ksb(0x26E7, 0); ksb(0x26E8, 0);
	for (uint16_t a = 0x26D0; a <= FAULT; a++) if (a != 0x26D2) ksb(a, 0);                 /* 83ED  저장된 DTC 가 고장이면 이어 간다 */
	for (int i = 0; i < 4; i++) if (dem_state(row[i]) == 2) kset(FAULT, bit[i]);
	drv_init();
	ksb(0x2FC2, rear);
	ksb(0x2FC3, front);
	go_vol(SRC_ANY, 0, cfg_snd_vol(0));
	go_vol(SRC_ANY, 1, cfg_snd_vol(1));
	go_pitch(SRC_ANY, 0xFF, 0xFF);
	go_restart(SRC_ANY);
	go_ramp1(SRC_ANY, 0);
	go_ramp2(SRC_ANY, 0);
	go_quiet(SRC_ANY);
	ksb(0x1135, 1);
	ksb(0x26D2, (uint8_t)(cfg_say_delay() << 1));
}

void snd_tick(void) { drv_tick(); }
void snd_slot02(void) { say_step(); side_step(); }

void snd_slot3(void)
{
	if (st_83e0() == 0) ksb(0x26D2, (uint8_t)(cfg_say_delay() << 1));     /* PAS 가 [350A] 를 켜기 전에는 기다림을 다시 채운다 */
	line_step();
	go_quiet(SRC_ANY);
	if (kb(0x26D2) != 0) ksb(0x26D2, (uint8_t)(kb(0x26D2) - 1));
	drv_check();
	if (kb(0x1136) != 0) {
		ksb(0x1137, side_ask(kb(0x1138)));
		ksb(0x1136, 0);
	}
}

void snd_power(uint8_t on) { ksb(0x2FDA, on == 1); }

void snd_dist(uint8_t rear, uint8_t front)
{
	ksb(0x26E4, rear);
	ksb(0x26E5, front);
	dist_ev(3);
}
void snd_dist_stop(void)
{
	ksb(0x26E4, 0xFF);
	ksb(0x26E5, 0xFF);
	dist_ev(0);
}

void snd_say(uint8_t n)
{
	if (n > 9) { spas_bgnd(0x7CCBDAu); n = 9; }
	ksb(0x1130, n);
	say(1);
}
void snd_say_stop(void) { say(4); }
void snd_fault(void) { say(2); }
void snd_fault_stop(void) { say(3); }
uint8_t snd_say_busy(void) { return kb(WHICH) == 1 && kb(0x26D7) != 0; }
uint8_t snd_fault_busy(void) { return kb(WHICH) == 2 && kb(0x26D7) != 0; }

void snd_test_on(uint8_t pitch)
{
	ksb(0x26F3, 1);
	go_one(SRC_TEST, 0, pitch);
}
void snd_test_off(void)
{
	ksb(0x26F3, 1);
	go_quiet(SRC_TEST);
}
void snd_test_end(void)
{
	if (kb(0x26F3) == 0) return;
	ksb(0x26F3, 0);
	next_sound();
}

/* F3:8D6B  st: 0 정상 1 끊김 2 합선. 뒤는 이벤트 31(합선) 30(끊김), 앞은 33 32. 이 차는 부저가 하나라 30 31 만 온다 */
void snd_line(uint8_t ev, uint8_t st)
{
	uint8_t was = kb(FAULT) & 0x11, on;
	switch (ev) {
	case 0x31:
		on = st == 2;
		if (on) {
			kset(FAULT, kb(FAULT) & 0x08 ? 0x01 : 0x08);
		} else {
			kclr(FAULT, 0x08);
			ksb(0x26D1, 0);
			kclr(FAULT, 0x01);
		}
		dem_report(0x31, on);
		/* fallthrough */
	case 0x30:
		on = st == 1;
		kput(FAULT, 0x06, on);
		dem_report(0x30, on);
		if (drv_side() != 1 && !(kb(FAULT) & 0x09)) dem_report(0x31, 0);
		break;
	case 0x33:
		on = st == 2;
		if (on) {
			kset(FAULT, kb(FAULT) & 0x80 ? 0x10 : 0x80);
		} else {
			kclr(FAULT, 0x80);
			ksb(0x26D0, 0);
			kclr(FAULT, 0x10);
		}
		dem_report(0x33, on);
		/* fallthrough */
	case 0x32:
		on = st == 1;
		kput(FAULT, 0x60, on);
		dem_report(0x32, on);
		if (drv_side() != 2 && !(kb(FAULT) & 0x90)) dem_report(0x33, 0);
		break;
	default:
		spas_bgnd(0x7CCD8Bu);
		break;
	}
	if ((kb(FAULT) & 0x11) != was) line_beep();
}
