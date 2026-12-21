/* MSCAN0 (0140–017F): 수신 FIFO 의 앞 버퍼, 송신 버퍼 3개, 수락 필터, 플래그.
 *
 * - 비트 타이밍은 보지 않는다. 송신은 다음 갱신에서 바로 끝나고 txq 에 쌓인다(TBPR, 버퍼 번호 순).
 * - 수신은 emu_can_push() 대기열에서 RXF 가 비어 있을 때 하나씩 앞 버퍼(0160–016F)에 올린다.
 *   수락 필터(CANIDAC/IDAR/IDMR)를 통과하지 못한 프레임은 버린다.
 * - 초기화 모드(INITRQ)·수면 모드 요청은 바로 인정한다(INITAK, SLPAK).
 */
#include <string.h>

#include "../emu_int.h"

#define CTL0  0x140
#define CTL1  0x141
#define RFLG  0x144
#define RIER  0x145
#define TFLG  0x146
#define TIER  0x147
#define TARQ  0x148
#define TAAK  0x149
#define TBSEL 0x14A
#define IDAC  0x14B
#define RXBUF 0x160
#define TXBUF 0x170

void mscan_reset(emu_t *e)
{
	memset(&e->can.tx, 0, sizeof e->can.tx);
	e->can.tbsel = 0;
	e->can.rx_head = e->can.rx_n = 0;
	e->can.rx_accepted = e->can.rx_filtered = e->can.rx_dropped = 0;
	e->can.tx_head = e->can.tx_n = 0;
	e->can.tx_pending = 0;
	e->regs[CTL0] = 0x01;
	e->regs[CTL1] = 0x11;
	e->regs[TFLG] = 0x07;
}

static bool running(emu_t *e) { return (e->regs[CTL1] & 0x80) && !(e->regs[CTL0] & 0x03); }

/* 프레임 → IDR0–3 */
static void encode_id(const emu_can_frame *f, uint8_t idr[4])
{
	if (f->ext) {
		uint32_t id = f->id & 0x1FFFFFFF;
		idr[0] = (uint8_t)(id >> 21);
		idr[1] = (uint8_t)(((id >> 18) & 7) << 5 | 0x18 | ((id >> 15) & 7));
		idr[2] = (uint8_t)(id >> 7);
		idr[3] = (uint8_t)((id & 0x7F) << 1 | (f->rtr ? 1 : 0));
	} else {
		uint32_t id = f->id & 0x7FF;
		idr[0] = (uint8_t)(id >> 3);
		idr[1] = (uint8_t)((id & 7) << 5 | (f->rtr ? 0x10 : 0));
		idr[2] = idr[3] = 0;
	}
}

static void decode(const uint8_t *buf, emu_can_frame *f)
{
	memset(f, 0, sizeof *f);
	if (buf[1] & 0x08) {
		f->ext = 1;
		f->id = (uint32_t)buf[0] << 21 | (uint32_t)(buf[1] >> 5) << 18 | (uint32_t)(buf[1] & 7) << 15 |
		        (uint32_t)buf[2] << 7 | (uint32_t)(buf[3] >> 1);
		f->rtr = buf[3] & 1;
	} else {
		f->id = (uint32_t)buf[0] << 3 | (buf[1] >> 5);
		f->rtr = (buf[1] >> 4) & 1;
	}
	f->dlc = buf[12] & 0x0F;
	memcpy(f->data, buf + 4, 8);
}

static bool hit(emu_t *e, const uint8_t idr[4], int n, int acc, int msk)
{
	for (int i = 0; i < n; i++) {
		uint8_t m = (uint8_t)~e->regs[0x150 + msk + i];
		if ((idr[i] & m) != (e->regs[0x150 + acc + i] & m)) return false;
	}
	return true;
}

static bool accept(emu_t *e, const uint8_t idr[4])
{
	switch ((e->regs[IDAC] >> 4) & 3) {
	case 0: /* 32비트 2개 */
		return hit(e, idr, 4, 0, 4) || hit(e, idr, 4, 8, 12);
	case 1: /* 16비트 4개: IDAR0–1/IDMR0–1, IDAR2–3/IDMR2–3, IDAR4–5, IDAR6–7 */
		return hit(e, idr, 2, 0, 4) || hit(e, idr, 2, 2, 6) || hit(e, idr, 2, 8, 12) || hit(e, idr, 2, 10, 14);
	case 2: /* 8비트 8개 */
		for (int k = 0; k < 4; k++)
			if (hit(e, idr, 1, k, 4 + k) || hit(e, idr, 1, 8 + k, 12 + k)) return true;
		return false;
	default:
		return false;
	}
}

void mscan_update(emu_t *e)
{
	if (!running(e)) return;

	/* 송신: 대기 중인 버퍼 하나를 끝낸다 */
	if (e->can.tx_pending) {
		int best = -1;
		for (int i = 0; i < 3; i++) {
			if (!(e->can.tx_pending & (1u << i))) continue;
			if (best < 0 || e->can.tx[i][13] < e->can.tx[best][13]) best = i;
		}
		uint8_t bit = (uint8_t)(1u << best);
		if (e->regs[TARQ] & bit) { /* 취소 요청 */
			e->regs[TAAK] |= bit;
			e->regs[TARQ] &= (uint8_t)~bit;
		} else if (e->can.tx_n < CAN_TXQ) {
			int slot = (e->can.tx_head + e->can.tx_n++) % CAN_TXQ;
			decode(e->can.tx[best], &e->can.txq[slot]);
			e->can.txq_cycle[slot] = e->cycles;
		}
		e->can.tx_pending &= (uint8_t)~bit;
		e->regs[TFLG] |= bit;
	}

	/* 수신 */
	while (e->can.rx_n && !(e->regs[RFLG] & 0x01)) {
		emu_can_frame *f = &e->can.rxq[e->can.rx_head];
		e->can.rx_head = (e->can.rx_head + 1) % CAN_RXQ;
		e->can.rx_n--;
		uint8_t idr[4];
		encode_id(f, idr);
		if (!accept(e, idr)) { e->can.rx_filtered++; continue; }
		e->can.rx_accepted++;
		uint8_t *b = &e->regs[RXBUF];
		memcpy(b, idr, 4);
		memcpy(b + 4, f->data, 8);
		b[12] = f->dlc & 0x0F;
		b[13] = 0;
		b[14] = b[15] = 0;
		e->regs[RFLG] |= 0x01;
	}
}

bool emu_can_push(emu_t *e, const emu_can_frame *f)
{
	if (e->can.rx_n >= CAN_RXQ) { e->can.rx_dropped++; return false; }
	e->can.rxq[(e->can.rx_head + e->can.rx_n++) % CAN_RXQ] = *f;
	return true;
}

bool emu_can_pop_tx(emu_t *e, emu_can_frame *f, uint64_t *cycle)
{
	if (!e->can.tx_n) return false;
	*f = e->can.txq[e->can.tx_head];
	if (cycle) *cycle = e->can.txq_cycle[e->can.tx_head];
	e->can.tx_head = (e->can.tx_head + 1) % CAN_TXQ;
	e->can.tx_n--;
	return true;
}

bool mscan_read(emu_t *e, uint16_t a, uint8_t *v)
{
	if (a >= TXBUF) {
		*v = e->can.tbsel < 3 ? e->can.tx[e->can.tbsel][a - TXBUF] : 0;
		return true;
	}
	switch (a) {
	case CTL0: {
		uint8_t s = e->regs[a] & (uint8_t)~0x10;
		if (running(e)) s |= 0x10; /* SYNCH */
		*v = s;
		return true;
	}
	case TBSEL:
		*v = e->can.tbsel < 3 ? (uint8_t)(1u << e->can.tbsel) : 0;
		return true;
	}
	*v = e->regs[a];
	return true;
}

bool mscan_write(emu_t *e, uint16_t a, uint8_t v)
{
	if (a >= TXBUF) {
		if (e->can.tbsel < 3 && a != 0x17E && a != 0x17F) e->can.tx[e->can.tbsel][a - TXBUF] = v;
		return true;
	}
	if (a >= RXBUF) return true; /* 수신 버퍼는 읽기 전용 */
	switch (a) {
	case CTL0:
		/* RXFRM(비트7)은 1 쓰면 지움, INITRQ/SLPRQ 는 CTL1 의 INITAK/SLPAK 로 즉시 인정 */
		e->regs[a] = (uint8_t)((e->regs[a] & 0x80 & ~v) | (v & 0x6F));
		e->regs[CTL1] = (uint8_t)((e->regs[CTL1] & ~0x03) | (v & 0x03));
		return true;
	case CTL1:
		e->regs[a] = (uint8_t)((v & 0xFC) | (e->regs[a] & 0x03));
		return true;
	case RFLG:
		e->regs[a] &= (uint8_t)~(v & 0xC3); /* WUPIF CSCIF OVRIF RXF */
		return true;
	case TFLG: {
		/* 1 을 쓰면 TXE 를 지워 그 버퍼의 송신을 요청한다 */
		uint8_t req = (uint8_t)(v & e->regs[a] & 0x07);
		e->regs[a] &= (uint8_t)~req;
		e->can.tx_pending |= req;
		if (e->can.tbsel < 3 && (req & (1u << e->can.tbsel))) e->can.tbsel = 0xFF;
		return true;
	}
	case TAAK:
		return true;
	case TBSEL: {
		uint8_t avail = (uint8_t)(v & e->regs[TFLG] & 0x07);
		e->can.tbsel = 0xFF;
		for (int i = 0; i < 3; i++) if (avail & (1u << i)) { e->can.tbsel = (uint8_t)i; break; }
		return true;
	}
	}
	e->regs[a] = v;
	return true;
}

void emu_can_rx_stats(const emu_t *e, uint32_t *accepted, uint32_t *filtered, uint32_t *dropped)
{
	if (accepted) *accepted = e->can.rx_accepted;
	if (filtered) *filtered = e->can.rx_filtered;
	if (dropped) *dropped = e->can.rx_dropped;
}
