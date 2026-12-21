/* ISO-TP: 원본 F6:922E–9C1E. 함수 앞 주석이 원본 주소다. 상태 값은 원본 그대로다.
 *   수신 [2E62]: 0 빔, 1 끝냄(곧 0), 2 첫 프레임 처리 중, 3 연속 프레임 기다림, 5 흐름 제어 보냄(CTS), 6 흐름 제어 보냄(넘침), 7 취소 중
 *   송신 [2E67]: 0 빔, 2 흐름 제어 기다림, 3 연속 프레임 간격, 5 단일, 6 첫, 7 연속, 8 마지막 연속, 9 취소 중
 *   [2E5D] 7B9 하드웨어: FF 비었음, 00 자기 프레임(단일·첫·연속) 실림, 80 흐름 제어 실림
 */
#include "diag_tp.h"

#include "can_drv.h"
#include "diag_mem.h"
#include "diag_svc.h"
#include "spas_ext.h"

#define DF_BUF   0x2E58u   /* u16 7DF 요청 버퍼 */
#define DF_LEN   0x2E5Au   /* u16 */
#define DF_BUSY  0x2E5Cu
#define TX_HW    0x2E5Du
#define TP_LOCK  0x2E5Eu   /* 송신 함수 재진입 막기 */
#define RX_TMR   0x2E5Fu   /* u16 */
#define RX_BSC   0x2E61u   /* 받을 연속 프레임 수(블록) */
#define RX_ST    0x2E62u
#define RX_FL    0x2E63u   /* b0 흐름 제어 보낼 것, b1 요청 다시 */
#define TX_TMR   0x2E64u   /* u16 */
#define TX_BSC   0x2E66u
#define TX_ST    0x2E67u
#define TX_FL    0x2E68u   /* b0 보낼 프레임 있음, b1, b2 요청 다시, b3 첫 흐름 제어 받음 */
#define TX_BUF   0x2E69u   /* u16 */
#define TX_POS   0x2E6Bu   /* u16 */
#define TX_LEN   0x2E6Du   /* u16 */
#define TX_BS    0x2E6Fu
#define TX_STMIN 0x2E70u
#define TX_SN    0x2E71u
#define RX_BUF   0x2E72u   /* u16 */
#define RX_POS   0x2E74u   /* u16 */
#define RX_LEN   0x2E76u   /* u16 */
#define RX_SN    0x2E78u
#define RX_ERR   0x2E79u
#define FUNC_REQ 0x2E7Bu

#define TXB 0x36A3u        /* 7B9 송신 버퍼 */

/* F4:AC99: ISO-TP 상태 모순. B = 원인 코드. 제자리 루프 → 워치독 리셋 */
#define HANG(code) spas_hang_info(0x7D2C99u, (code))

static void tp_tx_abort(uint8_t code);
static void tp_rx_abort(uint8_t code);
static void tp_tx_kick(void);
static void tp_fc_kick(void);

/* F6:9A70 = F6:9ACD */
void diag_tp_df_release(void) { w8(DF_BUSY, 0); }

/* F6:923E */
static void tp_reset(void)
{
	w8(TP_LOCK, 0);
	tp_rx_abort(8);
	tp_tx_abort(0x28);
	diag_tp_df_release();
}

/* F6:922E */
void diag_isotp_init(void)
{
	w8(RX_ST, 0);
	w8(TX_ST, 0);
	w8(TX_HW, 0xFF);
	tp_reset();
}

/* F6:9252 송신 취소 */
static void tp_tx_abort(uint8_t code)
{
	uint8_t r = 1;
	uint8_t st = m8(TX_ST);
	if (st > 1 && st != 9) {
		w8(TX_ST, 9);
		r = diag_ch_tx_end(code);              /* F5:B4E0 */
		if (r == 0) w8(TX_ST, 0);
	}
	w16(TX_TMR, 0);
	mclr(TX_FL, 0x05);
	if (r) {
		w8(TX_ST, 0);
		mclr(TX_FL, 0x02);
		w8(TX_BS, 0);
		mclr(TX_SN, 0x0F);
	}
	if (m8(TX_HW) == 0) {
		can_drv_tx_cancel(0);                  /* FD:44B3 */
		w8(TX_HW, 0xFF);
	}
}

/* F6:92A8 수신 취소 */
static void tp_rx_abort(uint8_t code)
{
	(void)code;                                /* F5:B40F 는 받은 값을 쓰지 않는다 */
	uint8_t st = m8(RX_ST);
	if (st > 1 && st != 7) {
		w8(RX_ST, 7);
		diag_ch_rx_error();                    /* F5:B40F */
	}
	w16(RX_TMR, 0);
	w8(RX_ST, 0);
	mclr(RX_FL, 0x03);
	mclr(RX_SN, 0x0F);
	mclr(RX_ERR, 0x03);
	if (m8(TX_HW) == 0x80) {
		can_drv_tx_cancel(0);
		w8(TX_HW, 0xFF);
	}
}

/* F6:9A4B */
void diag_tp_rx_release(void) { tp_rx_abort(7); }

/* F6:9A56 */
void diag_tp_rx_err(uint8_t e) { w8(RX_ERR, (uint8_t)((m8(RX_ERR) & ~3u) | (e & 3u))); }

/* F6:9C09: 물리 요청 다 받음 */
static void tp_rx_complete(void)
{
	w8(FUNC_REQ, 0);
	diag_ch_rx_done();                         /* F5:B3FF */
}

/* 받은 바이트를 요청 버퍼로: 원본은 끝에서 앞으로 한 바이트씩 옮긴다(결과는 같다) */
static void copy_in(uint16_t dst, const uint8_t *src, uint16_t n)
{
	for (int32_t i = (int32_t)n - 1; i >= 0; i--) w8((uint16_t)(dst + (uint16_t)i), src[i]);
}

/* F6:92EF 7B1 수신 */
uint8_t diag_pre_7b1(const uint8_t *d, uint8_t dlc)
{
	(void)dlc;                                 /* 원본은 DLC 를 보지 않는다 */
	/* 원본은 버퍼를 잡기 전에 [2E72] 에 받은 프레임 주소를 잠깐 넣는데, 바로 잡은 버퍼 주소(또는 0)로 덮어써서 뺐다 */
	uint8_t pci = d[0] & 0xF0;
	if (pci == 0x00 || pci == 0x10) {
		uint8_t st = m8(RX_ST);
		if (st != 0) {
			if (st == 1) return 0;
			tp_rx_abort(6);
		}
		w8(RX_ST, 2);
		w16(RX_POS, 0);
		if (pci == 0x10) {                     /* 첫 프레임 F6:9345 */
			uint16_t len = (uint16_t)((d[0] & 0x0F) << 8 | d[1]);
			w16(RX_LEN, len);
			if (len <= 7) {
				w8(RX_ST, 1);
				diag_tp_rx_release();
				return 0;
			}
			mclr(RX_ERR, 3);
			w16(RX_BUF, diag_ch_rx_start(len));   /* F5:B3B8 */
			uint8_t e = m8(RX_ERR) & 3;
			if (e == 2) { w8(RX_ST, 0); return 0; }
			if (e == 3) {                      /* 버퍼보다 김: 흐름 제어 넘침(32) */
				w16(RX_TMR, 0x0B);
				w8(RX_ST, 6);
				mset(RX_FL, 1);
				tp_fc_kick();
				return 0;
			}
			uint16_t buf = m16(RX_BUF);
			if (buf == 0) { w8(RX_ST, 0); return 0; }
			for (uint8_t i = 0; i < 6; i++) w8((uint16_t)(buf + i), d[2 + i]);
			w16(RX_POS, 6);
			w8(RX_SN, (uint8_t)((m8(RX_SN) & ~0x0Fu) | 1u));
			w16(RX_TMR, 0x0B);
			w8(RX_ST, 5);
			mset(RX_FL, 1);
			tp_fc_kick();
			return 0;
		}
		/* 단일 프레임 F6:93E5 */
		uint16_t len = d[0];
		w16(RX_LEN, len);
		if (len > 7 || len == 0) {
			w8(RX_ST, 1);
			diag_tp_rx_release();
			return 0;
		}
		mclr(RX_ERR, 3);
		w16(RX_BUF, diag_ch_rx_start(len));
		uint8_t e = m8(RX_ERR) & 3;
		if (e != 0 && e != 2) { HANG(0x2E); return 0; }
		if (m16(RX_BUF) == 0 || (m8(RX_ERR) & 3)) {
			w8(RX_ST, 1);
			diag_tp_rx_release();
			return 0;
		}
		copy_in(m16(RX_BUF), d + 1, len);
		w8(RX_ST, 1);
		tp_rx_complete();
		return 0;
	}
	if (pci == 0x20) {                         /* 연속 프레임 F6:945D */
		uint8_t st = m8(RX_ST);
		if (st != 3 && st != 5) return 0;
		if (st == 5) {
			if (m8(RX_FL) & 1) return 0;       /* 흐름 제어를 아직 못 보냄 */
			can_drv_tx_cancel(0);
			diag_tx_7b9_done();                /* 흐름 제어가 나간 것으로 친다 */
			if (m8(RX_ST) != 3) { HANG(0x2A); return 0; }
		}
		uint8_t sn = m8(RX_SN) & 0x0F;
		uint16_t pos = m16(RX_POS);
		if ((uint16_t)(pos + 7u) >= m16(RX_LEN)) {   /* 마지막 */
			if ((d[0] & 0x0F) != sn) { tp_rx_abort(1); return 0; }
			copy_in((uint16_t)(m16(RX_BUF) + pos), d + 1, (uint16_t)(m16(RX_LEN) - (uint16_t)(pos + 1u) + 1u));
			w8(RX_ST, 1);
			w16(RX_TMR, 0);
			tp_rx_complete();
			return 0;
		}
		if ((d[0] & 0x0F) != sn) { tp_rx_abort(1); return 0; }
		for (uint8_t i = 0; i < 7; i++) w8((uint16_t)(m16(RX_BUF) + pos + i), d[1 + i]);
		w16(RX_POS, (uint16_t)(pos + 7u));
		w8(RX_SN, (uint8_t)((m8(RX_SN) & 0xF0) | ((sn + 1u) & 0x0F)));
		if (m8(RX_BSC) != 0) {
			w8(RX_BSC, (uint8_t)(m8(RX_BSC) - 1));
			if (m8(RX_BSC) == 0) {             /* 블록 끝: 흐름 제어 다시 */
				w8(RX_ST, 5);
				w16(RX_TMR, 0x0B);
				mset(RX_FL, 1);
				tp_fc_kick();
				return 0;
			}
		}
		w16(RX_TMR, 0x10);
		w8(RX_ST, 3);
		return 0;
	}
	if (pci == 0x30) {                         /* 흐름 제어 F6:9571 */
		uint8_t st = m8(TX_ST);
		if (st != 2 && st != 6 && st != 7) return 0;
		if (m8(TX_FL) & 1) return 0;
		if (st == 6 || (st == 7 && m8(TX_BSC) == 1)) {
			can_drv_tx_cancel(0);
			diag_tx_7b9_done();                /* 보낸 프레임이 나간 것으로 친다 */
			if (m8(TX_ST) != 2) { HANG(0x1C); return 0; }
		}
		if (m8(TX_ST) != 2) return 0;
		switch (d[0]) {
		case 0x30:                             /* 보내도 됨 */
			if (!(m8(TX_FL) & 8)) {
				mset(TX_FL, 8);
				w8(TX_BS, d[1]);
				uint8_t s = d[2], t;
				if (s < 0x0A) t = 1;
				else if (!(s & 0x80)) t = (uint8_t)((s + 9u) / 10u + 1u);
				else if (s <= 0xF0 || s > 0xF9) t = 0x0E;
				else t = 1;
				w8(TX_STMIN, t);
			}
			w8(TX_BSC, m8(TX_BS));
			w16(TX_TMR, m8(TX_STMIN));
			w8(TX_ST, 3);
			break;
		case 0x31: w16(TX_TMR, 0x10); break;   /* 기다림 */
		case 0x32: tp_tx_abort(0x32); break;   /* 넘침 */
		default: tp_tx_abort(0x26); break;
		}
		return 0;
	}
	return 0;
}

/* F6:9635 */
uint8_t diag_tp_tx_start(uint16_t len, uint16_t ptr)
{
	if (len > 0x0FFF || len == 0) return 1;
	if (m8(TX_ST) != 0) return 3;
	w8(TX_ST, len <= 7 ? 5 : 6);
	w16(TX_TMR, 0x0B);
	w16(TX_BUF, ptr);
	w16(TX_POS, 0);
	w16(TX_LEN, len);
	mset(TX_FL, 1);
	return 0;
}

/* F6:97E6 송신 프레임 만들기. 0 = 실을 것 있음 */
static uint8_t tp_build(void)
{
	uint16_t src = (uint16_t)(m16(TX_BUF) + m16(TX_POS));
	uint8_t pci_len;
	uint16_t dst, n;
	switch (m8(TX_ST)) {
	case 5:
		w8(TXB, m8(TX_LEN + 1));
		pci_len = 1; dst = TXB + 1; n = m16(TX_LEN);
		break;
	case 6:
		w8(TXB, 0x10);
		w8(TXB, (uint8_t)((m8(TX_LEN) & 0x0F) | m8(TXB)));
		w8(TXB + 1, m8(TX_LEN + 1));
		pci_len = 2; dst = TXB + 2; n = 6;
		w16(TX_POS, 6);
		mclr(TX_SN, 0x0F);
		w8(TX_BSC, 0);
		break;
	case 7:
	case 8:
		w8(TXB, 0x20);
		w8(TXB, (uint8_t)((m8(TX_SN) & 0x0F) | m8(TXB)));
		pci_len = 1; dst = TXB + 1;
		n = m8(TX_ST) == 8 ? (uint16_t)(m16(TX_LEN) - m16(TX_POS)) : 7u;
		w16(TX_POS, (uint16_t)(m16(TX_POS) + 7u));
		break;
	default:
		HANG(0x13);
		return 1;
	}
	uint8_t r = diag_ch_copy(dst, src, n);     /* F5:B487 */
	for (uint16_t y = (uint16_t)(n + pci_len); y < 8; y++) w8((uint16_t)(TXB + y), 0);
	return r;
}

/* F6:9691 자기 프레임 보내기 */
static void tp_tx_kick(void)
{
	if (m8(TP_LOCK) != 0) return;
	w8(TP_LOCK, 1);
	if (m8(TX_FL) & 4) {
		mclr(TX_FL, 4);
		if (can_drv_tx_request(0) != 1) mset(TX_FL, 4);
	} else if (m8(TX_FL) & 1) {
		can_drv_irq_lock();                    /* FD:4B44 */
		if ((m8(TX_FL) & 1) && m8(TX_HW) == 0xFF) {
			w8(TX_HW, 0);
			mclr(TX_FL, 1);
			if (tp_build() == 0) {
				uint8_t s = can_drv_tx_request(0);
				can_drv_irq_unlock();          /* FD:4B7D */
				if (s != 1) mset(TX_FL, 4);
				w8(TP_LOCK, 0);
				return;
			}
			uint8_t st = m8(TX_ST);
			if (st == 7 || st == 8 || st == 6) {
				if (st == 6) w16(TX_POS, 0);
				else w16(TX_POS, (uint16_t)(m16(TX_POS) - 7u));
			}
			w8(TX_HW, 0xFF);
			mset(TX_FL, 1);
		}
		can_drv_irq_unlock();
	}
	w8(TP_LOCK, 0);
}

/* F6:9736 흐름 제어 보내기 */
static void tp_fc_kick(void)
{
	if (m8(TP_LOCK) != 0) return;
	w8(TP_LOCK, 1);
	if (m8(RX_FL) & 2) {
		mclr(RX_FL, 2);
		if (can_drv_tx_request(0) != 1) mset(RX_FL, 2);
	} else if (m8(RX_FL) & 1) {
		can_drv_irq_lock();
		if (m8(RX_FL) & 1) {
			uint8_t st = m8(RX_ST);
			if (st != 5 && st != 6) { HANG(0x03); return; }
			if (m8(TX_HW) == 0xFF) {
				w8(TX_HW, 0x80);
				mclr(RX_FL, 1);
				w16(TXB + 3, 0);
				w16(TXB + 5, 0);
				w8(TXB + 7, 0);
				w8(TXB, st == 6 ? 0x32 : 0x30);
				w8(TXB + 1, 0x08);
				w8(TXB + 2, 0x14);
				w8(RX_BSC, 8);
				if (can_drv_tx_request(0) != 1) mset(RX_FL, 2);
			}
		}
		can_drv_irq_unlock();
	}
	w8(TP_LOCK, 0);
}

/* F6:98B3 7B9 송신 완료 */
void diag_tx_7b9_done(void)
{
	uint8_t hw = m8(TX_HW);
	if (hw == 0) {                             /* F6:98CD */
		switch (m8(TX_ST)) {
		case 5:
		case 8:
			if (m8(TX_FL) & 1) { HANG(0x1D); return; }
			if (m8(TX_FL) & 4) { HANG(0x1D); return; }
			diag_ch_tx_finish(0);              /* F5:B4C8 */
			w16(TX_TMR, 0);
			w8(TX_ST, 0);
			break;
		case 6:
			w16(TX_TMR, 0x10);
			w8(TX_ST, 2);
			mclr(TX_FL, 8);
			break;
		case 7:
			if (m8(TX_BSC) != 0) {
				w8(TX_BSC, (uint8_t)(m8(TX_BSC) - 1));
				if (m8(TX_BSC) == 0) { w16(TX_TMR, 0x10); w8(TX_ST, 2); break; }
			}
			w16(TX_TMR, m8(TX_STMIN));
			w8(TX_ST, 3);
			break;
		default:
			return;
		}
		w8(TX_HW, 0xFF);
	} else if (hw == 0x80) {                   /* F6:993B */
		switch (m8(RX_ST)) {
		case 5: w16(RX_TMR, 0x10); w8(RX_ST, 3); break;
		case 6: w16(RX_TMR, 0); w8(RX_ST, 0); break;
		default: return;
		}
		w8(TX_HW, 0xFF);
	} else {
		HANG(0x2C);
	}
}

/* F6:9960 다음 연속 프레임 */
static void tp_next_cf(void)
{
	w8(TX_SN, (uint8_t)((m8(TX_SN) & 0xF0) | ((m8(TX_SN) + 1u) & 0x0F)));
	w8(TX_ST, (uint16_t)(m16(TX_POS) + 7u) < m16(TX_LEN) ? 7 : 8);
	w16(TX_TMR, 0x0B);
	mset(TX_FL, 1);
}

/* F6:9990 송신 타이머 */
static void tp_tx_timer(void)
{
	if (m16(TX_TMR) == 0) return;
	w16(TX_TMR, (uint16_t)(m16(TX_TMR) - 1u));
	if (m16(TX_TMR) != 0) { tp_tx_kick(); return; }
	switch (m8(TX_ST)) {
	case 2: tp_tx_abort(0x23); break;          /* 흐름 제어 안 옴 */
	case 3: tp_next_cf(); tp_tx_kick(); break;
	case 5: case 6: case 7: case 8: tp_tx_abort(0x22); break;   /* 실은 프레임이 안 나감 */
	default: HANG(0x1B); break;
	}
}

/* F6:99F7 수신 타이머 */
static void tp_rx_timer(void)
{
	if (m16(RX_TMR) == 0) return;
	w16(RX_TMR, (uint16_t)(m16(RX_TMR) - 1u));
	if (m16(RX_TMR) != 0) { tp_fc_kick(); return; }
	switch (m8(RX_ST)) {
	case 3: tp_rx_abort(3); break;
	case 5: case 6: tp_rx_abort(4); break;
	default: HANG(0x29); break;
	}
}

/* F6:9688 */
void diag_isotp_timers(void)
{
	tp_rx_timer();
	tp_tx_timer();
}

/* F6:9A74 7DF 수신: 단일 프레임만 */
uint8_t diag_pre_7df(const uint8_t *d, uint8_t dlc)
{
	(void)dlc;
	if (m8(DF_BUSY) != 0) return 0;
	if (d[0] & 0xF0) return 0;
	uint16_t len = d[0];
	w16(DF_LEN, len);
	if (len == 0 || len > 7) return 0;
	w16(DF_BUF, diag_ch_df_start(len));        /* F5:B502 (원본은 그 전에 프레임 주소를 잠깐 넣었다가 덮어쓴다) */
	if (m16(DF_BUF) == 0) return 0;
	copy_in(m16(DF_BUF), d + 1, len);
	w8(DF_BUSY, 1);
	w8(FUNC_REQ, 1);                           /* F6:9C11 */
	diag_ch_df_done();                         /* F5:B552 */
	return 0;
}
