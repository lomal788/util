/* 프로그램 ROM 자기 검사 (rom_check.h). 논리는 원본 그대로, 읽는 대상만 hal_rom_* 다.
 * RAM: 3559 표 자리, 355A 구역 안 조각 번호(FF = 한 바퀴 끝), 355B 합(끝나면 기대값과의 차이) */
#include <string.h>

#include "hal.h"
#include "rom_check.h"
#include "sched.h"

#define POS   sched_ram[0x3559 - 0x354C]
#define CHUNK sched_ram[0x355A - 0x354C]
#define SUM   sched_ram[0x355B - 0x354C]

static uint16_t t16(uint16_t o) { return (uint16_t)(hal_rom_table(o) << 8 | hal_rom_table((uint16_t)(o + 1u))); }
static uint8_t rol(uint8_t v, unsigned n) { n &= 7u; return (uint8_t)(v << n | v >> (8u - n)); }

/* 한 바이트마다 1비트씩 돌리므로 8바이트마다 제자리다. 자리(번호 mod 8)별로 XOR 해 두고 끝에 돌려도 같다.
 * 원본처럼 한 바이트씩 하면 ESP32 가 이 검사에 CPU 를 많이 쓴다 */
void rom_check_sum(uint8_t *sum, const uint8_t *p, uint16_t n)
{
	uint32_t w[2] = { 0, 0 };
	uint8_t c[8], s = rol(*sum, n);
	uint16_t i = 0;
	for (; (uint16_t)(n - i) >= 8; i = (uint16_t)(i + 8)) {
		uint32_t v[2];
		memcpy(v, p + i, 8);
		w[0] ^= v[0];
		w[1] ^= v[1];
	}
	memcpy(c, w, 8);
	for (unsigned k = 0; i < n; k++) c[k] ^= p[i++];
	for (unsigned k = 0; k < 8; k++) s ^= rol(c[k], n - 1u - k);
	*sum = s;
}

uint8_t rom_check_step(void)
{
	static uint8_t buf[ROM_CHUNK];
	uint8_t page = 0x3D;
	uint16_t start, end;
	if (CHUNK == 0xFF) return 1;
	uint8_t type = hal_rom_table(POS);
	if (type == 0x01) {                    /* 쪽 없는 항목 5바이트. 이 ROM 의 표에는 없다 */
		start = t16((uint16_t)(POS + 1u));
		end = t16((uint16_t)(POS + 3u));
	} else if (type == 0x81) {
		page = hal_rom_table((uint16_t)(POS + 2u));
		start = t16((uint16_t)(POS + 3u));
		end = t16((uint16_t)(POS + 5u));
	} else {                               /* 표가 깨졌다 */
		CHUNK = 0xFF;
		SUM = 1;
		return 1;
	}
	start = (uint16_t)(start + (CHUNK & 0x7Fu) * ROM_CHUNK);
	if ((uint16_t)(end - start) > ROM_CHUNK) {
		end = (uint16_t)(start + ROM_CHUNK);
		CHUNK++;
	} else {                               /* 구역의 마지막 조각: 다음 항목으로 */
		POS = (uint8_t)(POS + (type == 0x01 ? 5u : 7u));
		CHUNK = hal_rom_table(POS) == 0 ? 0xFF : 0;
	}
	uint16_t n = (uint16_t)(end - start);
	if (!hal_rom_read(page, start, buf, n)) {   /* 원본에 없는 길: 읽지 못하면 표가 깨진 때와 같이 끝낸다 */
		CHUNK = 0xFF;
		SUM = 1;
		return 1;
	}
	rom_check_sum(&SUM, buf, n);
	if (CHUNK != 0xFF) return 0;
	SUM ^= hal_rom_table((uint16_t)(POS + 1u));
	return 1;
}
