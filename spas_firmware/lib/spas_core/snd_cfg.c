/* 소리가 읽는 사양 값 (원본 E0:8809–8890, A8F9–ACDC). 원본은 FD:6691 의 함수 표(27칸)로 부른다
 *
 * NV 영상의 자리(+xxx)와 준비되지 않았을 때의 값. 값 × 5 는 2틱(10 ms) 단위이고 255 를 넘으면 255 다.
 */
#include "cfg.h"
#include "diag_id.h"
#include "nv.h"
#include "nv_mem.h"
#include "snd.h"
#include "spas_ext.h"

static uint8_t nvb(uint16_t o) { return n8((uint16_t)(nv_base() + o)); }
static uint16_t nvw(uint16_t o) { return (uint16_t)(nvb(o) << 8 | nvb((uint16_t)(o + 1u))); }
static uint8_t times5(uint8_t v) { return v > 0x33 ? 0xFF : (uint8_t)(5u * v); }
static uint8_t vol_rom(uint8_t v) { return cfg_vol_rom[v < 10 ? v : 9]; }                 /* E0:87E8 */
static void must_ready(uint32_t bg) { if (cfg_92d4() == 0) spas_bgnd(bg); }               /* 준비 전이어도 영상을 읽는다 */

/* E0:8809  크기 단계 1–9 → 5 + (단계 - 1) × 5 꼴 (+2E5 곱, +2E4 더함). 5–3F 로 자른다. E0:813C 가 늘 0 이라 +2E6 +2E7 은 쓰지 않는다 */
uint8_t cfg_snd_level(uint8_t v)
{
	uint8_t rdy = cfg_92d4();
	uint16_t k = (uint16_t)((rdy ? nvb(0x2E5) : 5) * (v - 1));
	if (k > 0x3F) return 0x3F;
	k = (uint16_t)(k + (rdy ? nvb(0x2E4) : 5));
	return k > 0x3F ? 0x3F : k < 5 ? 5 : (uint8_t)k;
}

/* 지금 줄의 크기 단계에 사양의 더하기(부호 있음)를 하고 1–9 로 자른다 */
static uint8_t level_plus(int8_t d)
{
	int v = cfg_sel(0, 0) + d;
	return cfg_snd_level((uint8_t)(v < 1 ? 1 : v > 9 ? 9 : v));
}

uint8_t cfg_snd_vol(uint8_t w) { return cfg_snd_level(cfg_sel(w, 0)); }

uint8_t cfg_fault_vol(void) { return level_plus(cfg_92d4() ? (int8_t)nvb(0x2E8) : 0); }
uint8_t cfg_fault_pitch(void) { return vol_rom(cfg_92d4() ? nvb(0x2E9) : 8); }
uint8_t cfg_fault_on(uint8_t i)
{
	if (i >= 6) { spas_bgnd(0x782952u); i = 0; }
	return times5(cfg_92d4() ? nvb((uint16_t)(0x2EA + i)) : 0x3C);
}
uint8_t cfg_fault_off(uint8_t i)
{
	must_ready(0x782983u);
	if (i >= 6) { spas_bgnd(0x78298Bu); i = 0; }
	return times5(nvb((uint16_t)(0x2F0 + i)));
}

uint8_t cfg_say_vol(uint8_t n)
{
	must_ready(0x7829AEu);
	if (n >= 10) { spas_bgnd(0x7829B6u); n = 0; }
	return level_plus((int8_t)nvb((uint16_t)(0x2F6 + n)));
}
uint8_t cfg_say_pitch(uint8_t n)
{
	must_ready(0x7829F5u);
	if (n >= 10) { spas_bgnd(0x7829FDu); n = 0; }
	return vol_rom(nvb((uint16_t)(0x300 + n)));
}
uint8_t cfg_say_on(uint8_t n)
{
	must_ready(0x782A1Fu);
	if (n >= 10) { spas_bgnd(0x782A27u); n = 0; }
	return times5(nvb((uint16_t)(0x30A + n)));
}
uint8_t cfg_say_off(uint8_t n)
{
	must_ready(0x782A49u);
	if (n >= 10) { spas_bgnd(0x782A51u); n = 0; }
	return times5(nvb((uint16_t)(0x314 + n)));
}
uint8_t cfg_say_delay(void)                   /* +202 × 10 */
{
	uint8_t v = cfg_a049() != 0 && cfg_92d4() != 0 ? nvb(0x202) : 0;
	return v > 0x19 ? 0xFF : (uint8_t)(10u * v);
}

uint8_t cfg_side_on(void) { must_ready(0x782A79u); return times5(nvb(0x31F)); }
uint8_t cfg_side_off(void) { must_ready(0x782A94u); return times5(nvb(0x320)); }

static uint16_t words5(uint16_t v) { return (uint16_t)(5u * (v > 0x3332 ? 0x3332 : v)); }
uint16_t cfg_ramp_from(void) { return words5(cfg_92d4() ? nvw(0x321) : 0x28); }
uint16_t cfg_ramp_len(void) { return words5(cfg_92d4() ? nvw(0x323) : 0x1E); }
uint8_t cfg_ramp_vol(uint8_t w)
{
	if (w > 1) spas_bgnd(0x782CA1u);          /* 그대로 w = 0 으로 간다 */
	return cfg_snd_level(cfg_92d4() ? nvb((uint16_t)(0x325 + (w == 1))) : 2);
}
