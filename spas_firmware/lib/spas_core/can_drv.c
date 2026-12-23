/* CAN 드라이버 (원본 FD:4445–4A43). 설명은 can_drv.h, notes/can_map.md 1절 */
#include <string.h>

#include "can_drv.h"
#include "can_comm.h"
#include "can_net.h"
#include "diag_tp.h"
#include "spas_ext.h"

can_drv_state can_drv;
uint8_t can_buf[CAN_BUF_END - CAN_BUF_BASE];

#define HW_BUF 1u   /* 원본은 송신 하드웨어 버퍼 1번만 쓴다 (FD:454F) */

const can_rx_entry can_rx_tab[CAN_RX_N] = {
	{ 0x7DF, 8, 0,      diag_pre_7df, NULL,       0, 0x00 },
	{ 0x7B1, 8, 0,      diag_pre_7b1, NULL,       0, 0x00 },
	{ 0x690, 6, 0x36AD, NULL,         can_rx_690, 0, 0x01 },
	{ 0x580, 1, 0x36BB, NULL,         can_rx_580, 0, 0x02 },
	{ 0x4F1, 4, 0x3676, NULL,         can_rx_4f1, 0, 0x04 },
	{ 0x4B1, 8, 0x36B3, NULL,         can_rx_4b1, 0, 0x08 },
	{ 0x47F, 1, 0x367A, NULL,         can_rx_47f, 0, 0x10 },
	{ 0x43F, 2, 0x36AB, NULL,         can_rx_43f, 0, 0x20 },
	{ 0x428, 8, 0x3683, NULL,         can_rx_428, 0, 0x40 },
	{ 0x392, 8, 0x36CC, NULL,         can_rx_392, 0, 0x80 },
	{ 0x350, 8, 0x36BC, NULL,         can_rx_350, 1, 0x01 },
	{ 0x220, 8, 0x36C4, NULL,         can_rx_220, 1, 0x02 },
	{ 0x1F1, 8, 0x367B, NULL,         can_rx_1f1, 1, 0x04 },
	{ 0x153, 8, 0x3693, NULL,         can_rx_153, 1, 0x08 },
};

const can_tx_entry can_tx_tab[CAN_TX_N] = {
	{ 0x7B9, 8, 0x36A3, diag_tx_7b9_done,  4, 0, 0x00 },
	{ 0x68D, 8, 0x370C, can_net_tx_done,   1, 0, 0x01 },
	{ 0x68C, 8, 0x3704, can_net_tx_done,   1, 0, 0x02 },
	{ 0x68B, 8, 0x36FC, can_net_tx_done,   1, 0, 0x04 },
	{ 0x68A, 8, 0x369B, can_net_tx_done,   1, 0, 0x08 },
	{ 0x65F, 8, 0x36F4, can_net_tx_done,   1, 0, 0x10 },
	{ 0x65E, 8, 0x36EC, can_net_tx_done,   1, 0, 0x20 },
	{ 0x65D, 8, 0x36E4, can_net_tx_done,   1, 0, 0x40 },
	{ 0x65C, 8, 0x36DC, can_net_tx_done,   1, 0, 0x80 },
	{ 0x505, 8, 0x368B, can_net_tx_done,   1, 1, 0x01 },
	{ 0x390, 8, 0x36D4, can_net_tx_done,   1, 1, 0x02 },
};

const uint8_t can_tx_prio[16] = { 0xFF, 0, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 3, 3, 3, 3 };

void can_drv_init(void)
{
	memset(can_drv.rx_flag, 0, sizeof can_drv.rx_flag);
	memset(can_drv.tx_flag, 0, sizeof can_drv.tx_flag);
	can_drv.mode = 0;
	can_drv.ctl = 0;
	can_drv.irq_lock = 0;
	can_drv.block = 0;
	can_drv.pending = 0;       /* FD:449B */
	can_drv_hw_init(0);
	can_drv.ctl |= 0x05;
}

/* FD:422C: 비트 타이밍·필터 설정은 hal_init 이 한다. 원본 재초기화는 오류 계수를 지워 버스 오프에서 나온다 */
void can_drv_hw_init(uint16_t arg)
{
	can_drv.init_arg = arg;
	can_drv.tx_busy = CAN_NONE;
	if (can_drv.mode == 1) can_drv.irq_save[0] = 0xC5;   /* FD:4422: 수신·오류 인터럽트 켬, 잠겨 있으면 풀 때 켠다 */
	else can_drv.rier = 0xC5;
	if (hal_can_status(NULL) == HAL_CAN_BUS_OFF) hal_can_recover();
}

uint8_t can_drv_stop(void)
{
	if (can_drv.ctl & 1) comm_error(0x13);
	can_drv.ctl |= 2;          /* INITAK 를 확인한 뒤 */
	return 1;
}

uint8_t can_drv_restart(void)
{
	can_drv_hw_init(can_drv.init_arg);
	can_drv.ctl &= (uint8_t)~2u;
	return 1;
}

static hal_can_state last_state = HAL_CAN_ACTIVE;

void can_drv_error_isr(void)
{
	can_comm_bus_off();        /* F9:881F (원본: CANRFLG TSTAT = 버스 오프이고 CSCIF) */
}

/* FD:4798: 0 이면 버림 */
static uint8_t rx_accept(const hal_can_frame *f, uint16_t idx)
{
	const can_rx_entry *e = &can_rx_tab[idx];
	uint8_t dlc = f->dlc & 0x0F;
	if (e->min_len > dlc) return 0;
	if (can_net_rx_check(idx, dlc) != 1) return 0;   /* F4:A3D2 */
	if (e->pre) {
		can_drv.pre_idx = idx;
		if (!e->pre(f->data, dlc)) return 0;
	}
	if (e->buf) memcpy(CAN_BUF(e->buf), f->data, e->min_len);
	return 1;
}

static uint16_t rx_tcnt;
uint16_t can_drv_rx_tcnt(void) { return rx_tcnt; }

void can_drv_rx(const hal_can_frame *f)
{
	rx_tcnt = f->tcnt;
	/* FD:4711 은 IDR1 b4 를 먼저 본다. 표준 프레임에서는 RTR, 확장 프레임에서는 SRR(늘 1)이라
	 * 원격 프레임과 확장 프레임은 모두 [3720] 을 쓰기 전에 버려진다. 다음 IDR1 & 18h(IDE) 확인은
	 * 표준 데이터 프레임만 오므로 늘 통과한다. */
	if (f->rtr || f->ext) return;
	can_drv.rx_idx = CAN_NONE;
	if (!comm_rx_accept()) return;         /* F9:911B */
	uint16_t i;
	for (i = 0; i < CAN_RX_N; i++)
		if (can_rx_tab[i].id == (f->id & 0x7FF)) break;
	if (i == CAN_RX_N) { comm_rx_unknown(); return; }
	can_drv.rx_idx = i;
	if (rx_accept(f, i) != 1) return;
	/* FD:482D */
	can_drv.rx_flag[can_rx_tab[i].flag_byte] |= can_rx_tab[i].flag_mask;
	if (can_rx_tab[i].handler) can_rx_tab[i].handler();
}

/* FD:45E7: 하드웨어 버퍼에 싣고 보낸다. 1 = 실음 */
static uint8_t tx_load(uint8_t hw, uint16_t idx)
{
	if (idx >= CAN_TX_N) comm_error(0xC1);
	if (hw >= 2) comm_error(0xC3);
	const can_tx_entry *e = &can_tx_tab[idx < CAN_TX_N ? idx : 0];
	hal_can_frame f = { .id = e->id, .ext = false, .dlc = e->dlc };
	if (e->buf) memcpy(f.data, CAN_BUF(e->buf), 8);
	if (can_drv.tx_busy == idx && (can_drv.ctl & 1) && hal_can_send(&f)) {
		/* 원본: CANTFLG 로 송신 시작, CANTIER 켬(잠겨 있으면 [3725] 에), F9:8850(빈 함수) */
		if (can_drv.mode == 1) can_drv.irq_save[1] |= (uint8_t)(1u << hw);
		else can_drv.tier |= (uint8_t)(1u << hw);
		return 1;
	}
	if (can_drv.tx_busy != idx && can_drv.tx_busy != CAN_NONE) comm_error(0xC0);
	can_drv.tx_busy = CAN_NONE;
	return 0;
}

static bool hw_free(void)
{
	hal_can_status_t st;
	hal_can_status(&st);
	return st.tx_pending == 0;
}

uint8_t can_drv_tx_request(uint16_t idx)
{
	if (idx >= CAN_TX_N) { comm_error(0x02); return 0; }  /* 원본은 오류 보고 뒤 표 밖을 읽으며 계속한다 */
	if (!(can_drv.ctl & 1)) return 0;
	if (can_tx_tab[idx].block & can_drv.block) return 2;
	/* FD:4539: CANCTL1 상태(초기화·듣기 모드) 오류 보고는 하드웨어 상태라 뺐다 */
	if (!(can_drv.ctl & 1)) return 0;
	if (can_drv.tx_busy != CAN_NONE) {
		can_drv.pending |= (uint16_t)(1u << (idx & 0x0F));
		return 1;
	}
	if (!hw_free()) return 0;
	can_drv.tx_busy = idx;
	return tx_load(HW_BUF, idx);
}

void can_drv_tx_cancel(uint16_t idx)
{
	if (idx >= CAN_TX_N) return;
	can_drv.pending &= (uint16_t)~(1u << (idx & 0x0F));
	if (can_drv.tx_busy == idx) can_drv.tx_busy = 0xFFFE;
}

void can_drv_tx_done(uint8_t hw)
{
	if (hw == 0xFF) return;
	can_drv.tier &= (uint8_t)~(1u << hw);                /* FD:488A */
	uint16_t idx = can_drv.tx_busy;
	if (idx == CAN_NONE) { comm_error(0xC0); return; }
	can_comm_tx_confirm((uint8_t)(hw - 1));         /* F9:8851 */
	if (idx != 0xFFFE) {
		can_drv.tx_flag[can_tx_tab[idx].flag_byte] |= can_tx_tab[idx].flag_mask;
		if (can_tx_tab[idx].done) can_tx_tab[idx].done();
	}
	uint16_t p = can_drv.pending;
	if (p) {
		/* FD:4922: 가장 높은 비트 */
		uint8_t n;
		if (p & 0xFF00) n = (p & 0xF000) ? (uint8_t)(can_tx_prio[p >> 12] + 12) : (uint8_t)(can_tx_prio[(p >> 8) & 0xF] + 8);
		else n = (p & 0x00F0) ? (uint8_t)(can_tx_prio[(p >> 4) & 0xF] + 4) : can_tx_prio[p & 0xF];
		if (can_drv.pending & (1u << n)) {
			can_drv.pending &= (uint16_t)~(1u << n);
			can_drv.tx_busy = n;
			tx_load(hw, n);
			return;
		}
	}
	can_drv.tx_busy = CAN_NONE;
}

void can_drv_tx_enable(void) { can_drv.ctl |= 1; }
void can_drv_tx_disable(void) { can_drv.ctl &= (uint8_t)~1u; can_drv.pending = 0; }
void can_drv_block_set(uint8_t m) { can_drv.block |= m; }
void can_drv_block_and(uint8_t m) { can_drv.block &= m; }
uint8_t can_drv_block_get(void) { return can_drv.block; }

/* FD:4B44: 처음 잠글 때 CANRIER·CANTIER 를 [3724] 에 두고 끈다(FD:41AA). 저전력 확인(CANCTL1 SLPAK → 오류 12h)은 하드웨어 상태라 뺐다 */
void can_drv_irq_lock(void)
{
	if ((int16_t)can_drv.irq_lock >= 0x7F) comm_error(0x04);
	if (can_drv.irq_lock == 0) {
		can_drv.irq_save[0] = can_drv.rier;
		can_drv.irq_save[1] = can_drv.tier;
		can_drv.rier = 0;
		can_drv.tier = 0;
		can_drv.mode = 1;
	}
	can_drv.irq_lock++;
}

/* FD:4B7D: 마지막으로 풀 때 되돌린다(FD:41D7) */
void can_drv_irq_unlock(void)
{
	if ((int16_t)can_drv.irq_lock <= 0) comm_error(0x03);
	if (--can_drv.irq_lock == 0) {
		can_drv.rier = can_drv.irq_save[0];
		can_drv.tier = can_drv.irq_save[1];
		can_drv.mode = 0;
	}
}

void can_drv_poll(void)
{
	hal_can_state st = hal_can_status(NULL);
	if (st == HAL_CAN_BUS_OFF && last_state != HAL_CAN_BUS_OFF) can_drv_error_isr();
	/* 원본 CANCTL1 = 84h (FD:422C, 표 FD:7EAD | 80h): BORM = 0 이라 MSCAN 이 버스 오프에서 스스로 복구한다.
	 * 통신 감시가 동작(3)이 아니어서 F9:881F 가 재초기화하지 않은 경우도 같은 결과가 되게 복구를 시작한다. */
	if (hal_can_status(NULL) == HAL_CAN_BUS_OFF) hal_can_recover();
	last_state = hal_can_status(NULL);
	hal_can_frame f;
	while (hal_can_recv(&f))
		if (!(can_drv.ctl & 2)) can_drv_rx(&f);   /* init 모드면 MSCAN 이 받지 않는다 */
	while (can_drv.tx_busy != CAN_NONE && hw_free()) can_drv_tx_done(HW_BUF);      /* 다음 것을 실으면 버퍼가 다시 찬다. 빈 버스(hal_pc)에서는 밀린 것이 여기서 다 나간다 */
}
