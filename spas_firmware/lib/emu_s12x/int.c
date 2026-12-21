/* 인터럽트: 요청원, 우선순위(INT_CFADDR/INT_CFDATA), I/X 마스크.
 *
 * 벡터 오프셋은 IVBR:off 의 하위 바이트(S12XE 표). 펌웨어 벡터 표에서 실제로 쓰는 것은
 * XIRQ(F4), ECT 0–7(EE–E0), PLL 잠금(C6), CAN0 깨움·오류·수신·송신(B6–B0) 이다.
 * 같은 우선순위끼리는 벡터 주소가 높은 쪽이 먼저다. XGATE 는 쓰지 않으므로 RQST 는 저장만 한다.
 */
#include "emu_int.h"

void int_reset(emu_t *e)
{
	for (int i = 0; i < 128; i++) e->int_prio[i] = 1;
	e->regs[R_IVBR] = 0xFF;
	e->xirq_low = false;
}

bool int_reg_read(emu_t *e, uint16_t a, uint8_t *v)
{
	if (a >= 0x128 && a <= 0x12F) {
		unsigned vec = (e->regs[0x127] & 0xF0) + (unsigned)(a - 0x128) * 2;
		*v = e->int_prio[vec >> 1] & 7;
		return true;
	}
	if (a == 0x121 || a == 0x126 || a == 0x127) { *v = e->regs[a]; return true; }
	return false;
}

bool int_reg_write(emu_t *e, uint16_t a, uint8_t v)
{
	if (a >= 0x128 && a <= 0x12F) {
		unsigned vec = (e->regs[0x127] & 0xF0) + (unsigned)(a - 0x128) * 2;
		if (v & 0x80) emu_halt(e, "XGATE request bit set for vector %02X at %06X", vec, e->gpc);
		e->int_prio[vec >> 1] = v & 7;
		return true;
	}
	if (a == 0x121 || a == 0x126 || a == 0x127) { e->regs[a] = v; return true; }
	return false;
}

static void consider(emu_t *e, uint8_t vec, uint8_t *best, uint8_t *bestp)
{
	uint8_t p = e->int_prio[vec >> 1];
	if (p == 0) return;
	if (p > *bestp || (p == *bestp && vec > *best)) { *best = vec; *bestp = p; }
}

uint8_t int_pending(emu_t *e, uint8_t *prio)
{
	const uint8_t *r = e->regs;

	if ((e->xirq_low || e->us.xirq_pulse) && !(e->ccr & F_X)) { *prio = 7; return 0xF4; }
	if (e->ccr & F_I) return 0;

	uint8_t best = 0, bestp = 0;

	/* IRQ: PE1, IRQCR(001E) IRQEN */
	if ((r[0x1E] & 0x40) && !(e->port.value[0x08] & 0x02)) consider(e, 0xF2, &best, &bestp);
	/* CRG: RTI, PLL 잠금, SCM */
	if ((r[0x38] & 0x80) && (r[0x37] & 0x80)) consider(e, 0xF0, &best, &bestp);
	if ((r[0x38] & 0x10) && (r[0x37] & 0x10)) consider(e, 0xC6, &best, &bestp);
	if ((r[0x38] & 0x02) && (r[0x37] & 0x02)) consider(e, 0xC4, &best, &bestp);
	/* ECT 채널, 오버플로 */
	uint8_t t = r[0x4E] & r[0x4C];
	for (int ch = 0; t && ch < 8; ch++)
		if (t & (1u << ch)) consider(e, (uint8_t)(0xEE - 2 * ch), &best, &bestp);
	if ((r[0x4D] & 0x80) && (r[0x4F] & 0x80)) consider(e, 0xDE, &best, &bestp);
	/* ATD0 시퀀스 완료 */
	if ((r[0x2C2] & 0x02) && (r[0x2C6] & 0x80)) consider(e, 0xD2, &best, &bestp);
	/* CAN0: 깨움, 오류(상태 변화·오버런), 수신, 송신 */
	uint8_t rf = r[0x144] & r[0x145];
	if (rf & 0x80) consider(e, 0xB6, &best, &bestp);
	if (rf & 0x42) consider(e, 0xB4, &best, &bestp);
	if (rf & 0x01) consider(e, 0xB2, &best, &bestp);
	if (r[0x146] & r[0x147] & 0x07) consider(e, 0xB0, &best, &bestp);
	/* PIT 0–7 */
	uint8_t pt = r[0x345] & r[0x344];
	for (int ch = 0; pt && ch < 8; ch++)
		if (pt & (1u << ch)) consider(e, (uint8_t)(ch < 4 ? 0x7A - 2 * ch : 0x5E - 2 * (ch - 4)), &best, &bestp);

	if (!best) return 0;
	if (bestp <= ((e->ccr >> 8) & 7)) return 0;
	*prio = bestp;
	return best;
}
