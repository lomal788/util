/* D-Flash 명령 드라이버의 논리 부분 (원본 E2:8000–826F)
 *
 * 시간 재기(138A/138C), 상태 번호, 앞뒤 FFFF 줄이기는 여기, 레지스터 다루기는 hal_nv 가 한다 (notes/nv_map.md 6절).
 */
#include "hal.h"
#include "nv_mem.h"
#include "spas_ext.h"

uint16_t nvf_now(void) { return (uint16_t)(nv_clock() / 250u); }

uint16_t nvf_word(uint16_t addr)
{
	uint8_t b[2] = { 0xFF, 0xFF };
	hal_nv_read(addr, b, 2);
	return (uint16_t)(b[0] << 8 | b[1]);
}

void nvf_timer(uint16_t limit)
{
	nv_cpu(C_TIMER, 1);
	nw16(NV_T0, nvf_now());
	nw16(NV_TLIM, limit);
}

uint8_t nvf_status(uint16_t limit)
{
	if (limit == 0) limit = n16(NV_TLIM);
	nv_cpu(C_STATUS, 1);
	uint16_t now = nvf_now();
	hal_nv_state s = hal_nv_poll();
	if (s == HAL_NV_BUSY) {
		if ((uint16_t)(now - n16(NV_T0)) < limit) return 4;
		if (now < n16(NV_T0)) return 4;           /* TCNT/250 이 0 으로 돌아간 뒤에는 시간 초과를 보지 않는다 (원본 그대로) */
		return 7;
	}
	return s == HAL_NV_ERR ? 8 : 0;
}

uint8_t nvf_wait(void)
{
	uint8_t s;
	do s = nvf_status(0); while (s == 4);
	return s;
}

uint8_t nvf_init(void)
{
	uint8_t s, r = 0;
	hal_nv_init();
	nvf_timer(5);
	do s = nvf_status(0); while (s == 4);
	if (s != 0) r = 9;
	hal_nv_eee_off();
	nvf_timer(5);
	do s = nvf_status(0); while (s == 4);   /* 결과는 보지 않는다 */
	return r;
}

void nvf_erase(uint16_t addr)
{
	nv_cpu(C_ERASE, 1);
	hal_nv_erase(addr);
	nw16(NV_T0, nvf_now());
	nw16(NV_TLIM, 0x37);
}

static uint8_t blank(const uint8_t *p) { return p[0] == 0xFF && p[1] == 0xFF; }

/* 뒤쪽 FFFF 를 먼저, 다음에 앞쪽 FFFF 를 뺀다. 남는 것이 없으면 명령을 보내지 않고 제한 0 */
void nvf_program(uint16_t addr, const uint8_t *src, uint8_t words)
{
	uint8_t n = words, first = 0;
	while (n != 0 && blank(src + 2 * (n - 1))) n--;
	if (nv_is_gmem(src)) nv_cpu(C_PROG_G, 1);
	nv_cpu(C_PROG_TB, (uint16_t)(words - n));
	if (n != 0) nv_cpu(C_PROG_TS, 1);
	if (n != 0 && nv_is_gmem(src)) nv_cpu(C_PROG_GS, 1);
	uint8_t lim = n;
	for (uint8_t i = 0; i < lim && blank(src + 2 * i); i++) { addr = (uint16_t)(addr + 2u); first++; n--; }
	nv_cpu(C_PROG_LB, first);
	nv_cpu(C_PROG_W, n);
	if (n == 0) {
		nw16(NV_TLIM, 0);
	} else {
		hal_nv_write(addr, src + 2 * first, (uint16_t)(2u * n));
		nw16(NV_TLIM, 5);
	}
	nw16(NV_T0, nvf_now());
}
