/* 앱 이미지 → 원본 형식의 ROM 검사 표 (hal_rom_table 을 만드는 구현들이 같이 쓴다)
 *
 * 원본은 ROM 을 쪽(PPAGE)과 16비트 주소로 읽는다. 여기서는 이미지를 HAL_ROM_PAGE 바이트씩 잘라 0번부터 쪽 번호를 붙인다.
 * 자른 크기가 1024 의 배수라 마지막 조각만 짧다. 기대값은 빌드 때 scripts/rom_sum.py 가 이미지 바로 뒤에 붙인 꼬리표에 있다.
 * 꼬리표 16바이트: "SPAS" 길이(4, 작은 끝) 합 ~합 0×6
 */
#ifndef HAL_ROM_IMG_H
#define HAL_ROM_IMG_H

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#define HAL_ROM_PAGE 0xFC00u
#define HAL_ROM_TAIL 16u
#define HAL_ROM_TAB  264u              /* 자리 0–255 와 마지막 항목의 뒷부분 */

/* 꼬리표에서 기대값을 꺼낸다. 없거나 길이가 다르면 false */
static inline bool hal_rom_tail(const uint8_t t[HAL_ROM_TAIL], uint32_t len, uint8_t *want)
{
	uint32_t n = (uint32_t)t[4] | (uint32_t)t[5] << 8 | (uint32_t)t[6] << 16 | (uint32_t)t[7] << 24;
	if (memcmp(t, "SPAS", 4) != 0 || n != len || (t[8] ^ t[9]) != 0xFF) return false;
	*want = t[8];
	return true;
}

/* 표를 만든다. 만들 수 없으면 첫 항목이 모르는 종류(FF)인 표가 된다: 원본처럼 검사가 고장으로 끝난다 */
static inline bool hal_rom_tab(uint8_t tab[HAL_ROM_TAB], uint32_t len, bool have, uint8_t want)
{
	uint32_t pages = (len + HAL_ROM_PAGE - 1u) / HAL_ROM_PAGE;
	memset(tab, 0, HAL_ROM_TAB);
	if (!have || len == 0 || pages * 7u + 1u > 0xFFu) { tab[0] = 0xFF; return false; }
	for (uint32_t i = 0; i < pages; i++) {
		uint32_t end = i + 1u < pages ? HAL_ROM_PAGE : len - i * HAL_ROM_PAGE;
		uint8_t *e = tab + 7u * i;
		e[0] = 0x81;
		e[1] = 0x01;
		e[2] = (uint8_t)i;
		e[5] = (uint8_t)(end >> 8);        /* 시작 e[3–4] = 0000 */
		e[6] = (uint8_t)end;
	}
	tab[7u * pages + 1u] = want;           /* 끝 표시 00 다음 */
	return true;
}

#endif
