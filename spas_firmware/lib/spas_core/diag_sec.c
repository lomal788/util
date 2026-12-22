/* 진단 27 securityAccess (diag_sec.h) */
#include "diag_sec.h"

#include "diag_mem.h"
#include "diag_svc.h"
#include "spas_ext.h"

#define SEED_HI 0x11ABu      /* 앞 16비트: (t+1)^2 의 가운데 */
#define SEED_LO 0x11ADu      /* 뒤 16비트: t */
#define SEC_FL  0x11B0u      /* b1 풀림, b5 시드를 내줬음 */
#define TRIES   0x11B1u      /* 남은 횟수 */
#define DELAY   0x11B3u      /* 지연 (diag_periodic 이 줄인다) */
#define SEED_ID 0x2E7Au      /* 시드를 달라고 한 하위 기능 */

const uint8_t diag_sec_rom[4] = { 0x00, 0x00, 0xC5, 0x03 };

/* F6:9AD5: 받는 시드 하위 기능 */
static uint8_t seed_id_ok(uint8_t b) { return b == 1; }
/* F6:9B12: 받는 키 하위 기능. 원본은 무엇이든 1 이다 */
static uint8_t key_id_ok(uint8_t b) { (void)b; return 1; }

uint8_t diag_sec_seed(uint16_t dst)
{
	uint16_t t = spas_tcnt();
	uint16_t a = (uint16_t)(t + 1u), b = (uint16_t)(t + 1u);
	uint32_t p = (uint32_t)a * b;                  /* EMUL */
	w16(SEED_HI, (uint16_t)(p >> 8));
	uint16_t hi = m16(SEED_HI), lo = t;            /* 0:t | [11AB]:0 */
	w16(SEED_LO, lo);
	w16(SEED_HI, hi);
	w16((uint16_t)(dst + 2u), lo);
	w16(dst, hi);
	return 1;
}

/* FD:4ECD → 4F17: 32비트를 *[744C] 로 나눈 나머지. 나누는 수의 위 16비트가 0 인 갈래(4F1B–4F3C)만 옮겼다 */
static uint32_t rem32(uint16_t hi, uint16_t lo)
{
	uint16_t x = (uint16_t)(diag_sec_rom[2] << 8 | diag_sec_rom[3]);
	if (hi == 0) return lo % x;                    /* IDIV */
	uint16_t r = hi % x;                           /* EDIV 0:hi */
	return (((uint32_t)r << 16) | lo) % x;         /* EDIV r:lo */
}

uint8_t diag_sec_key_ok(uint16_t src)
{
	uint32_t k = rem32(m16(SEED_LO), m16(SEED_HI));   /* 두 16비트를 바꿔 붙인다 */
	if (m16(src) != (uint16_t)(k >> 16)) return 0;
	if (m16((uint16_t)(src + 2u)) != (uint16_t)k) return 0;
	return 1;
}

void diag_sec_reset(void)
{
	mclr(SEC_FL, 0x22);
	w16(TRIES, 2);
}

static void seed_request(uint16_t arg)
{
	uint16_t req = m16(arg), rsp = m16((uint16_t)(arg + 4u));
	mclr(SEC_FL, 0x20);
	if (m16((uint16_t)(arg + 2u)) != 1) {
		diag_nrc_set(0x13);
	} else if (m16(DELAY) != 0) {
		diag_nrc_set(0x37);
	} else if (seed_id_ok(m8(req)) != 1) {
		diag_nrc_set(0x22);
	} else if (m8(SEC_FL) & 0x02) {                /* 이미 풀림: 0 네 개 */
		w16((uint16_t)(rsp + 1u), 0);
		w16((uint16_t)(rsp + 3u), 0);
	} else if (diag_sec_seed((uint16_t)(rsp + 1u)) == 1) {
		w8(SEED_ID, m8(req));
		mset(SEC_FL, 0x20);
	}
	w8(rsp, m8(req));
	w16((uint16_t)(arg + 6u), 5);
	diag_respond();
}

/* 키 확인의 NRC. 0 = 풀림 */
static uint8_t key_check(uint16_t arg)
{
	uint16_t req = m16(arg);
	if (m16(DELAY) != 0) return 0x37;
	if (m16((uint16_t)(arg + 2u)) != 5) return 0x79;
	if (key_id_ok(m8(req)) == 1) {
		if (!(m8(SEC_FL) & 0x20)) return 0x22;
		if (m8(req) != (uint16_t)(m8(SEED_ID) + 1u)) return 0x33;
		if (diag_sec_key_ok((uint16_t)(req + 1u)) != 1) {
			uint16_t n = (uint16_t)(m16(TRIES) - 1u);
			w16(TRIES, n);
			if (n == 0) {
				w16(DELAY, 1000);
				diag_sec_reset();
			}
			return 0x35;
		}
	}
	return 0;
}

void diag_h_27(uint16_t arg)
{
	uint8_t sub = m8(m16(arg));
	if (sub & 1) { seed_request(arg); return; }
	if (!(sub & 2)) return;                        /* 00 04 08 …: 응답 없이 끝 (원본 그대로) */
	uint16_t rsp = m16((uint16_t)(arg + 4u));
	uint8_t nrc = key_check(arg);
	if (nrc) {
		diag_nrc_set(nrc);
	} else {
		w8((uint16_t)(rsp + 1u), 0x34);
		mset(SEC_FL, 0x02);
	}
	mclr(SEC_FL, 0x20);
	w8(rsp, m8(m16(arg)));
	w16((uint16_t)(arg + 6u), 2);
	diag_respond();
}
