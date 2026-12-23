/* 부트로더 보안 접근(27) 시드·키 계산 — 원본 FE:8244/8170(시드), FE:81AB/EF03(키).
 *
 * 시드는 보안 타이머 PITCNT0(0x34A, 아래 하위 바이트만 쓴다)에서 만든다. 난수기·D-Flash 가 아니다.
 * 키는 저장한 시드 32비트를 50435(상수 FE:A587 = 00 00 C5 03)로 나눈 나머지다.
 * 앱의 27(lib/spas_core/diag_sec.c, 같은 mod 50435, 절반 뒤집기)과 알고리즘·상수가 같다.
 */
#include "boot.h"

#define BOOT_KEY_DIV 50435u    /* FE:A587 = 0x0000C503 */

/* FE:81EF 의 32비트 곱 가운데 이 펌웨어가 쓰는 경로: operandA(a_hi:a_lo) 와 상수 (0x5E0D, 0x01DF).
*/
static uint32_t mul_81ef(uint16_t a_hi, uint16_t a_lo)
{
	/* 상위 워드 = (a_hi*0x5E0D + 0x01DF*a_lo) 의 하위 16비트, 하위 워드 = (a_lo*0x5E0D) 의 하위 16비트.
	 * 두 값은 더하지 않고 각자 워드에 들어간다(원본 6,SP=상위, 8,SP=하위; EMUL 의 상위 곱은 버린다). */
	uint16_t hi = (uint16_t)((uint16_t)(a_hi * 0x5E0Du) + (uint16_t)(0x01DFu * a_lo));
	uint16_t lo = (uint16_t)((uint32_t)a_lo * 0x5E0Du);
	return ((uint32_t)hi << 16) | lo;
}

/* FE:8244 → 8170: 시드 32비트. t = 그때의 PITCNT0(0x34A:0x34B). 하위 바이트(0x34B)만 쓴다. */
uint32_t boot_seed(uint16_t pitcnt0)
{
	uint16_t a_lo = (uint16_t)((pitcnt0 & 0xFFu) << 8);   /* LDD 34a | TFR B,A | CLRB */
	return mul_81ef(0, a_lo) + 1u;                        /* ADDD #1 */
}

/* FE:81AB: 저장된 시드(응답으로 내보낸 32비트, 상위 워드 seed_hi · 하위 워드 seed_lo)로 기대 키를 만든다.
 * 피제수 = seed_hi<<16 | seed_lo, 키 = 피제수 mod 50435. 나머지가 50435 미만이라 상위 워드는 늘 0. */
uint32_t boot_key(uint16_t seed_hi, uint16_t seed_lo)
{
	uint32_t dividend = ((uint32_t)seed_hi << 16) | seed_lo;
	return dividend % BOOT_KEY_DIV;
}

/* 받은 키 4바이트가 맞나(원본 81AB 의 비교: 앞 2바이트 = 나머지 상위, 뒤 2바이트 = 나머지 하위). */
bool boot_key_ok(uint16_t seed_hi, uint16_t seed_lo, const uint8_t key[4])
{
	uint32_t rem = boot_key(seed_hi, seed_lo);
	uint16_t kx = (uint16_t)(key[0] << 8 | key[1]);
	uint16_t kd = (uint16_t)(key[2] << 8 | key[3]);
	return kx == (uint16_t)(rem >> 16) && kd == (uint16_t)rem;
}

/* ---- RAM 16비트 접근(원본 LDD/STD 는 상위 바이트 먼저) ---- */
static uint16_t r16(const uint8_t *r, uint16_t a) { return (uint16_t)(r[a] << 8 | r[a + 1]); }
static void w16(uint8_t *r, uint16_t a, uint16_t v) { r[a] = (uint8_t)(v >> 8); r[a + 1] = (uint8_t)v; }

/* 부정 응답(FE:8DE4): NRC 를 2042 에, 2041=1. 긍정은 2042 를 건드리지 않는다(디스패처가 미리 0). */
static void nrc(uint8_t *r, uint8_t code) { r[0x2042] = code; r[0x2041] = 1; }
/* 긍정 응답(FE:8DF4): 길이를 203E 에, 2041=1. */
static void positive(uint8_t *r, uint16_t len) { w16(r, 0x203E, len); r[0x2041] = 1; }

/* FE:9A70: 시도 소진 시 — 풀림·시드발급 플래그 지우고 시도 수 2 로(81E6 은 빈 스텁). */
static void sec_lockout(uint8_t *r)
{
	r[0x2155] &= (uint8_t)~0x02;
	r[0x2155] &= (uint8_t)~0x20;
	w16(r, 0x2027, 2);
}

/* 보안 접근 27 처리기 — 원본 FE:9158.
 * ram: 지역주소 색인(0xFC000 기준). msg: 서브기능 바이트가 [0] 인 메시지 지역주소. len: 요청 길이.
 * 2000/2002 는 유휴 루프가 채워 둔 현재 타이머 시드여야 한다(원본도 여기서 8244 를 부르지 않는다). */
void boot_sec_27(uint8_t *ram, uint16_t msg, uint16_t len)
{
	uint8_t sub = ram[msg + 0];

	if (sub & 1) {                                  /* --- 시드 요청(홀수 서브) --- */
		ram[0x2155] &= (uint8_t)~0x20;              /* 9162: 시드발급 플래그 지움 */
		if (len != 1)                   { nrc(ram, 0x79); return; }
		if (r16(ram, 0x2029) != 0)      { nrc(ram, 0x37); return; }   /* 잠금 지연 중 */
		if (!(sub == 0x01 || sub == 0xFD)) { nrc(ram, 0x22); return; } /* 817E */
		if (ram[0x2155] & 0x02) {                   /* 이미 풀림: 시드 0, 길이 3 */
			ram[msg + 2] = 0;
			ram[msg + 1] = 0;
			positive(ram, 3);
			return;
		}
		/* 818F: 현재 시드를 응답(msg[1..4])에 쓰고 2004/2006 에 저장 */
		w16(ram, msg + 3, r16(ram, 0x2002));
		w16(ram, msg + 1, r16(ram, 0x2000));
		w16(ram, 0x2006, r16(ram, 0x2002));
		w16(ram, 0x2004, r16(ram, 0x2000));
		ram[0x2014] = sub;                          /* 91BD: 시드 요청 서브 저장 */
		ram[0x2155] |= 0x20;                        /* 시드발급 */
		positive(ram, 5);
		return;
	}

	/* --- 키 전달(짝수 서브). 모든 출구에서 시드발급 플래그를 지운다(9270) --- */
	if (r16(ram, 0x2029) != 0)          { nrc(ram, 0x37); ram[0x2155] &= (uint8_t)~0x20; return; }
	if (len != 5)                       { nrc(ram, 0x79); ram[0x2155] &= (uint8_t)~0x20; return; }
	/* 817C 는 늘 0 → 아래 분기는 죽은 코드, 바로 정상 키 경로 */
	if (!(ram[0x2155] & 0x20))          { nrc(ram, 0x22); ram[0x2155] &= (uint8_t)~0x20; return; } /* 시드 먼저 */
	if ((uint16_t)ram[msg + 0] != (uint16_t)(ram[0x2014] + 1)) {   /* 서브 = 시드서브+1 */
		nrc(ram, 0x33); ram[0x2155] &= (uint8_t)~0x20; return;
	}
	if (boot_key_ok(r16(ram, 0x2006), r16(ram, 0x2004), &ram[msg + 1])) {   /* 81AB: 맞음 */
		ram[msg + 1] = 0x34;
		ram[0x2155] |= 0x02;                        /* 풀림 */
		positive(ram, 2);
	} else {                                        /* 틀림: 시도 감소, 0 이면 잠금 */
		uint16_t c = (uint16_t)(r16(ram, 0x2027) - 1);
		w16(ram, 0x2027, c);
		if (c == 0) { w16(ram, 0x2029, 0x2710); sec_lockout(ram); }
		nrc(ram, 0x35);
	}
	ram[0x2155] &= (uint8_t)~0x20;                  /* 9270 */
}
