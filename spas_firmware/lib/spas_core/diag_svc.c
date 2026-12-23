/* 진단 서비스 분배·세션: 원본 F5:B2D9–BDE8, F6:9C25–9C74, F6:A07F–A3CC. 함수 앞 주석이 원본 주소다. 설명은 diag_svc.h
 *
 * RAM (원본 주소, diag_mem.h)
 *   2CEA·2CEE  응답 이어 보내기 위치(BA13 이 0 으로)    2CEC  응답 머리 길이       2CF0  b0–3 머리 길이, b4 이어 보내기
 *   2CF1  b0–1 28·29 요청 값                             2CF2  NRC (FF = 빈 요청)
 *   2CF3  처리기 인자: +0 데이터, +2 남은 길이, +4 응답 쓸 곳, +6 응답 길이, +8 주소 비트(b0 물리 b1 기능, b2–3 응답할 주소)
 *   2CFC·2CFE  받은 채널 +0·+2      2D00  처리기 행      2D01  서비스 행      2D02  b0 28 로 송신을 끔
 *   2D03  b0–4 세션 마스크(01 기본, 02 85, 04 90, 08, 10 FA)  2D04  S3 다시 채울 값   2D06  S3 시간(2틱)
 *   2D08  78 보낼 때까지(2틱)     2D0A  1 = S3 다시 채움   2D0C  처리 중 채널     2D0E  서비스 상태(아래)
 *   2D0F  b0–1 응답 미룸(1 = 85), b2 채널 잡음      2D10  끝 코드     2D11  b2 처리기를 불렀음
 *   2D12–2D14  `7F SID 78`        2D15–2E13  요청·응답 버퍼     2E14  송신 중 채널
 *   2E16  채널: +2 종류 1, +4 1 = 기능 주소, +5 송신 종류(1 응답, 3 부정, 4·5 78), +6 FE = 7DF, +7 FF = 빔,
 *         +8 길이, +A 요청 버퍼, +C 송신할 곳
 *   서비스 상태 2D0E: 1 채널 받는 중, 2 요청 있음, 4 처리 중, 8 응답 만듦, 10 응답 보낼 것, 20 보내는 중, 40 끝
 */
#include "diag_svc.h"

#include "can_drv.h"
#include "can_net.h"
#include "diag_mem.h"
#include "diag_tp.h"
#include "spas_ext.h"

#define RSP_2CEA  0x2CEAu
#define RSP_HDR   0x2CECu
#define RSP_2CEE  0x2CEEu
#define RSP_FL    0x2CF0u
#define COMM_REQ  0x2CF1u
#define NRC       0x2CF2u
#define ARG       0x2CF3u
#define A_DATA    0x2CF3u
#define A_LEN     0x2CF5u
#define A_RSP     0x2CF7u
#define A_RLEN    0x2CF9u
#define A_FL      0x2CFBu
#define LAST_HDR  0x2CFCu
#define ROW_IDX   0x2D00u
#define SVC_IDX   0x2D01u
#define COMM_OFF  0x2D02u
#define SESS      0x2D03u
#define S3_RELOAD 0x2D04u
#define S3_TMR    0x2D06u
#define PEND_TMR  0x2D08u
#define S3_START  0x2D0Au
#define CH_PTR    0x2D0Cu
#define SVC_ST    0x2D0Eu
#define CH_FL     0x2D0Fu
#define END_CODE  0x2D10u
#define DISP_FL   0x2D11u
#define PEND_RSP  0x2D12u
#define REQ_SID   0x2D13u
#define REQ_BUF   0x2D15u
#define TX_CH     0x2E14u
#define CH        0x2E16u
#define FUNC_REQ  0x2E7Bu
#define BOOT_ST   0x2E7Cu

#define T_TRANS   0x70F4u   /* 세션 전환 2바이트 × 6 */
#define T_SID     0x7100u   /* SID → 서비스 행 (FF 없음) */
#define T_SVC     0x713Fu   /* 서비스 행 7바이트 */
#define T_HDL     0x71E5u   /* 처리기 행 10바이트 */
#define T_SUB     0x72DFu   /* 하위 기능 바이트 */

const uint8_t diag_rom[DIAG_ROM_END - DIAG_ROM_BASE] = {
	/* 70F4 */ 0x1F, 0x08, 0x1F, 0x01, 0x1F, 0x02, 0x1F, 0x04, 0x1F, 0x10, 0x17, 0x01, 0xFF, 0xFF, 0xFF, 0xFF,
	/* 7104 */ 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x00, 0x01, 0xFF, 0xFF,
	/* 7114 */ 0x02, 0xFF, 0xFF, 0x03, 0x04, 0xFF, 0x05, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x06, 0x07, 0x08, 0xFF,
	/* 7124 */ 0xFF, 0xFF, 0xFF, 0x09, 0x0A, 0x0B, 0xFF, 0xFF, 0x0C, 0xFF, 0x0D, 0xFF, 0x0E, 0x0F, 0xFF, 0xFF,
	/* 7134 */ 0x10, 0xFF, 0x11, 0x12, 0xFF, 0xFF, 0xFF, 0x13, 0xFF, 0xFF, 0x14, 0x01, 0x11, 0xEF, 0x1F, 0x00,
	/* 7144 */ 0x00, 0x00, 0x01, 0x00, 0x2F, 0x0E, 0x00, 0x05, 0x05, 0x01, 0x00, 0x25, 0x15, 0x00, 0x06, 0x05,
	/* 7154 */ 0x01, 0x00, 0x25, 0x15, 0x00, 0x07, 0x05, 0x01, 0x00, 0x25, 0x15, 0x00, 0x08, 0x05, 0x01, 0x00,
	/* 7164 */ 0x25, 0x17, 0x00, 0x09, 0x05, 0x01, 0x00, 0x2F, 0x17, 0x00, 0x0A, 0x05, 0x01, 0x00, 0x25, 0x17,
	/* 7174 */ 0x00, 0x0B, 0x05, 0x01, 0x00, 0x25, 0x08, 0x00, 0x0C, 0x05, 0x01, 0x00, 0x25, 0x0E, 0x00, 0x0D,
	/* 7184 */ 0x05, 0x01, 0x00, 0x2F, 0x06, 0x00, 0x0E, 0x05, 0x01, 0x00, 0x2F, 0x06, 0x00, 0x0F, 0x05, 0x01,
	/* 7194 */ 0x00, 0x25, 0x05, 0x00, 0x10, 0x05, 0x01, 0x00, 0x25, 0x08, 0x00, 0x11, 0x05, 0x01, 0x00, 0x25,
	/* 71A4 */ 0x14, 0x00, 0x12, 0x05, 0x01, 0x00, 0x25, 0x03, 0x00, 0x13, 0x05, 0x01, 0x00, 0x25, 0x02, 0x00,
	/* 71B4 */ 0x14, 0x05, 0x01, 0x00, 0x25, 0x02, 0x00, 0x15, 0x05, 0x01, 0x00, 0x25, 0x02, 0x00, 0x16, 0x05,
	/* 71C4 */ 0x01, 0x00, 0x25, 0x16, 0x00, 0x17, 0x05, 0x01, 0x10, 0x0F, 0x1E, 0x00, 0x18, 0x05, 0x00, 0x00,
	/* 71D4 */ 0x20, 0x00, 0x00, 0x19, 0x06, 0xBC, 0xF5, 0xF5, 0x00, 0xA2, 0xDD, 0xF6, 0x00, 0xBD, 0x94, 0xF5,
	/* 71E4 */ 0x00, 0x00, 0x02, 0x07, 0x1F, 0x00, 0x00, 0xBC, 0xAF, 0xF5, 0x00, 0x00, 0x02, 0x0F, 0x1F, 0x01,
	/* 71F4 */ 0x00, 0xBC, 0xBD, 0xF5, 0x00, 0x00, 0x02, 0x0F, 0x1F, 0x02, 0x00, 0xBC, 0xCB, 0xF5, 0x00, 0x00,
	/* 7204 */ 0x02, 0x0F, 0x1F, 0x03, 0x00, 0xBC, 0xD9, 0xF5, 0x00, 0x00, 0x02, 0x0F, 0x1F, 0x04, 0x00, 0xBC,
	/* 7214 */ 0xE7, 0xF5, 0x00, 0x00, 0x00, 0x0F, 0x0E, 0x06, 0x01, 0x9C, 0x74, 0xF6, 0x00, 0x00, 0x00, 0x05,
	/* 7224 */ 0x15, 0x06, 0x00, 0x9C, 0xA0, 0xF6, 0x00, 0x00, 0x00, 0x05, 0x15, 0x06, 0x00, 0x9D, 0x89, 0xF6,
	/* 7234 */ 0x00, 0x00, 0x00, 0x05, 0x15, 0x06, 0x00, 0x9F, 0x1D, 0xF6, 0x00, 0x00, 0x00, 0x05, 0x17, 0x06,
	/* 7244 */ 0x00, 0x85, 0xB5, 0xF9, 0x00, 0x00, 0x00, 0x0F, 0x17, 0x05, 0x00, 0xBD, 0x09, 0xF5, 0x00, 0x00,
	/* 7254 */ 0x00, 0x05, 0x17, 0x06, 0x00, 0xB7, 0x4D, 0xF7, 0x00, 0x00, 0x00, 0x05, 0x08, 0x06, 0x00, 0xA0,
	/* 7264 */ 0x7F, 0xF6, 0x00, 0x00, 0x00, 0x05, 0x0E, 0x06, 0x00, 0xA0, 0x8A, 0xF6, 0x00, 0x00, 0x00, 0x0F,
	/* 7274 */ 0x06, 0x06, 0x02, 0xBD, 0xA7, 0xF5, 0x00, 0x00, 0x00, 0x0F, 0x06, 0x06, 0x02, 0xBD, 0xB1, 0xF5,
	/* 7284 */ 0x00, 0x00, 0x00, 0x05, 0x05, 0x06, 0x00, 0xA1, 0xA2, 0xF6, 0x00, 0x00, 0x00, 0x05, 0x08, 0x06,
	/* 7294 */ 0x00, 0xA1, 0xAD, 0xF6, 0x00, 0x00, 0x00, 0x05, 0x14, 0x06, 0x00, 0xA1, 0xB8, 0xF6, 0x00, 0x00,
	/* 72A4 */ 0x00, 0x05, 0x03, 0x06, 0x00, 0xA2, 0xB1, 0xF6, 0x00, 0x00, 0x00, 0x05, 0x02, 0x06, 0x00, 0xA2,
	/* 72B4 */ 0xBC, 0xF6, 0x00, 0x00, 0x00, 0x05, 0x02, 0x06, 0x00, 0xA2, 0xC7, 0xF6, 0x00, 0x00, 0x00, 0x05,
	/* 72C4 */ 0x02, 0x06, 0x00, 0xA2, 0xD2, 0xF6, 0x00, 0x00, 0x00, 0x05, 0x16, 0x06, 0x00, 0x88, 0x94, 0xF6,
	/* 72D4 */ 0x00, 0x00, 0x00, 0x0F, 0x1E, 0x06, 0x00, 0xBD, 0x1F, 0xF5, 0x00, 0x04, 0x81, 0x85, 0x90, 0xFA,
	/* 72E4 */ 0x00,};

static uint8_t rom(uint16_t a)
{
	if (a < DIAG_ROM_BASE || a >= DIAG_ROM_END) { spas_bgnd(0xD1A70000u | a); return 0xFF; }   /* 옮긴 코드의 잘못 */
	return diag_rom[a - DIAG_ROM_BASE];
}
static uint16_t romw(uint16_t a) { return (uint16_t)(rom(a) << 8 | rom((uint16_t)(a + 1u))); }

/* F6:9C1F: 확인 실패. B = 코드, 스택 = 줄 번호. F6:9C23 에서 제자리 루프 */
static void diag_assert(uint8_t code, uint16_t line) { spas_hang_info(0x7D9C23u, (uint32_t)code << 16 | line); }

void diag_respond(void);
static void svc_end(uint8_t code);
static void sess_set(uint8_t t);

/* ------------------------------------------------------------ 채널 (F5:B38E–B63F) */

/* F5:B38E */
static void ch_reset(void)
{
	w16(TX_CH, 0);
	w8(CH + 7, 0xFF);
	w16(CH + 0xA, REQ_BUF);
	w16(CH + 0xC, REQ_BUF);
	w8(CH + 5, 0);
}

/* F5:B4E6 */
static void ch_release(uint16_t p)
{
	if (m8(p + 2) != 1) diag_assert(0x42, 0x8F0);
	w8(p + 7, 0xFF);
}

/* F5:B58B */
static void svc_abort(void)
{
	w16(S3_START, 1);
	mclr(CH_FL, 4);
	ch_release(m16(CH_PTR));
}

/* F5:B5AB: 채널을 서비스에 건다. 0 = 걸었음 */
static uint8_t ch_claim(uint16_t p)
{
	if (m8(CH_FL) & 4) return 1;
	mset(CH_FL, 4);
	mset(SVC_ST, 1);
	w16(CH_PTR, p);
	return 0;
}

/* F5:B5C7: 받기 끝. code 0 이고 건 채널이면 요청 있음(2), 아니면 버림 */
static void ch_done(uint16_t p, uint8_t code)
{
	mclr(SVC_ST, 1);
	if (code == 0 && p == m16(CH_PTR)) {
		w16(LAST_HDR, m16(p));
		w16(LAST_HDR + 2, m16(p + 2));
		/* F5:B41C 빈 함수 */
		mset(SVC_ST, 2);
	} else {
		svc_abort();
	}
}

/* F6:9C25: 85 의 78 이 나간 뒤 */
static void boot_78_sent(uint8_t err)
{
	if (err) return;
	if (m8(BOOT_ST) != 1) return;
	w8(BOOT_ST, 2);
	diag_respond();
}

/* F5:B5F5: 송신 끝을 서비스에 알린다 */
static void ch_end(uint16_t p, uint8_t code)
{
	uint8_t t = m8(p + 5);
	if (t >= 1 && t <= 3) svc_end(code);
	else if (t == 5) boot_78_sent(code != 0);
	w8(p + 5, 0);
}

uint16_t diag_ch_rx_start(uint16_t len)
{
	if (m8(CH + 7) != 0xFF) return 0;
	if (len > 0xFF) { diag_tp_rx_err(3); return 0; }
	w8(CH + 2, 1);
	w8(CH + 4, 0);
	w16(CH + 8, len);
	w8(CH + 7, 0);
	if (ch_claim(CH) == 0) return m16(CH + 0xA);
	w8(CH + 7, 0xFF);
	return 0;
}

void diag_ch_rx_done(void)
{
	ch_done(CH, 0);
	diag_tp_rx_release();                      /* F6:9A4B */
}

void diag_ch_rx_error(void) { ch_done(CH, 3); }

void diag_ch_tx_finish(uint8_t code)
{
	if (code) code = 3;
	ch_end(m16(TX_CH), code);
	w16(TX_CH, 0);
}

uint8_t diag_ch_tx_end(uint8_t code)
{
	diag_ch_tx_finish(code);
	return 0;
}

/* F5:B41D: 채널 +C 에서 +8 바이트를 보낸다 */
static void ch_tx(uint16_t p)
{
	if (m8(p + 2) != 1) diag_assert(0x42, 0x7D7);
	if (m16(TX_CH) != 0) {                     /* 이미 보내는 중: 이 채널을 실패로 끝낸다 */
		uint16_t old = m16(TX_CH);
		w16(TX_CH, p);
		diag_ch_tx_finish(3);
		w16(TX_CH, old);
		return;
	}
	w16(TX_CH, p);
	uint8_t r = diag_tp_tx_start(m16(p + 8), m16(p + 0xC));
	if (r) diag_ch_tx_finish(r);
}

/* F5:BF3C: 채널 +A 의 고리 버퍼(FF 바이트)에서 n 바이트를 꺼내 dst 에 놓는다. 읽는 자리 [2CEA], 쓰는 자리 [2CEC].
 * 모자라면 2. 응답을 만들면서 보내는 방식(채널 +5 = 2, F5:BF00)의 짝이고 이 펌웨어에는 그 방식을 켜는 곳이 없다 */
uint8_t diag_stream_copy(uint16_t ch, uint16_t dst, uint8_t n)
{
	uint16_t rd = m16(RSP_2CEA), wr = m16(RSP_HDR), buf = m16((uint16_t)(ch + 0xAu)), left = n;
	uint16_t room = rd > wr ? (uint16_t)(rd - wr - 1u) : (uint16_t)(0xFEu - (uint16_t)(wr - rd));      /* F5:BDF1 */
	if (n > (uint16_t)(0xFEu - room)) return 2;
	if ((uint16_t)(rd + n) >= 0xFF) {          /* 끝까지 꺼내고 앞에서 이어 꺼낸다 */
		uint16_t k = (uint16_t)(0xFFu - rd);
		left = (uint16_t)(n - k);
		for (uint16_t i = 0; i < k; i++) w8(dst++, m8((uint16_t)(buf + rd + i)));
		rd = 0;
		w16(RSP_2CEA, 0);
	}
	for (uint16_t i = 0; i < left; i++) w8(dst++, m8((uint16_t)(buf + rd + i)));
	w16(RSP_2CEA, (uint16_t)(rd + left));
	return 0;
}

uint8_t diag_ch_copy(uint16_t dst, uint16_t src, uint16_t n)
{
	uint16_t ch = m16(TX_CH);
	if (m8((uint16_t)(ch + 5u)) == 2)          /* 만들면서 보내기: 이 펌웨어에서 +5 = 2 를 만드는 곳(F5:BF00)을 부르는 곳이 없다 */
		return diag_stream_copy(ch, dst, (uint8_t)n) ? 1 : 0;
	while (n--) w8(dst++, m8(src++));
	return 0;
}

uint16_t diag_ch_df_start(uint16_t len)
{
	if (m8(CH + 7) != 0xFF) return 0;
	w16(CH + 0xA, REQ_BUF);
	w8(CH + 7, 0);
	w8(CH + 2, 1);
	w8(CH + 6, 0xFE);
	w8(CH + 4, 1);
	w8(CH + 5, 0);
	w16(CH + 0xC, m16(CH + 0xA));
	w16(CH + 8, len);
	if (ch_claim(CH) == 0) return m16(CH + 0xA);
	ch_release(CH);
	return 0;
}

void diag_ch_df_done(void)
{
	if (m8(CH + 6) != 0xFE) return;
	ch_done(CH, 0);
	diag_tp_df_release();                      /* F6:9ACD */
}

/* F5:B625: `7F SID 78` 보내기 */
static void pend_send(void)
{
	uint16_t ch = m16(CH_PTR);
	w16(ch + 0xC, PEND_RSP);
	w16(ch + 8, 3);
	ch_tx(ch);
	w16(PEND_TMR, 0x18F);
}

/* F5:B651: 응답을 미룬다(85) */
void diag_pending(void)
{
	if (!((m8(A_FL) & 3) & ((m8(A_FL) & 0x0C) >> 2))) diag_assert(0x24, 0xC09);
	w8(CH_FL, (uint8_t)((m8(CH_FL) & ~3u) | 1u));
}

/* ------------------------------------------------------------ 세션 (F5:B67B–B76C, F6:9C38) */

static uint8_t sess(void) { return m8(SESS) & 0x1F; }   /* F5:B689 */

/* F5:BDBB: 28 로 끈 송신을 다시 켠다 */
static void comm_on(void)
{
	if (!(m8(COMM_OFF) & 1)) return;
	mclr(COMM_OFF, 1);
	can_drv_block_and(0xFE);
	can_net_aca1();                            /* F6:A33C */
	dem_mask_set(0x40000000u);
}

/* F5:BDCF */
static void comm_off(void)
{
	if (m8(COMM_OFF) & 1) return;
	mset(COMM_OFF, 1);
	can_drv_block_set(1);
	can_net_ac9d();                            /* F6:A32E */
	dem_mask_clear(0x40000000u);
}

/* F5:B731: S3 시간 */
static void s3_set(uint8_t t, uint8_t cur)
{
	w16(S3_RELOAD, t == 2 ? 0x1770 : 0x1F4);
	if (cur == 1) {
		if (t == 1) comm_on();
		else w16(S3_TMR, m16(S3_RELOAD));
	} else if (t == 1) {
		comm_on();
		w16(S3_TMR, 0);
	}
}

/* F6:9C38: 세션이 바뀔 때 */
static void sess_changed(uint8_t t, uint8_t cur)
{
	(void)cur;
	diag_io_stop();                            /* F6:9BF2 */
	up_a697(0);
	switch (t) {
	case 4:
		diag_sec_reset();                      /* F6:9B50 */
		/* fall through */
	case 0x10:
		e1_82de(0);
		e1_82de(1);
		break;
	default:
		e1_82fa(0);
		e1_82fa(1);
		break;
	}
}

/* F5:B690 */
static void sess_set(uint8_t t)
{
	if (t == 0) diag_assert(0x13, 0xC2C);
	s3_set(t, sess());
	sess_changed(t, sess());
	w8(SESS, (uint8_t)((m8(SESS) & ~0x1Fu) | (t & 0x1Fu)));
}

/* F5:B6E8: 처리기 행 +4 로 세션 전환 */
static void sess_trans(uint8_t row)
{
	uint8_t t = rom((uint16_t)(T_HDL + 4u + 10u * row));
	if (t == 6) return;
	uint16_t p = (uint16_t)(T_TRANS + 2u * t);
	if ((rom(p) & 0x1F) & sess()) sess_set(rom((uint16_t)(p + 1u)) & 0x1F);
}

/* F5:B76C */
void diag_nrc_set(uint8_t b)
{
	if (m8(NRC) == 0) w8(NRC, b);
}

/* ------------------------------------------------------------ 분배 (F5:B775–BA13) */

/* F5:B775: 하위 기능 표 한 칸의 너비 */
static uint16_t sub_width(uint16_t row)
{
	if (rom((uint16_t)(row + 2u)) & 0x20) return rom((uint16_t)(row + 1u)) & 0x0F;
	return (uint16_t)((rom((uint16_t)(row + 1u)) & 0x0F) + (rom((uint16_t)(row + 1u)) >> 4));
}

/* F5:B7BB */
static uint16_t sub_addr(uint16_t row, uint16_t idx)
{
	uint16_t k = (uint16_t)(idx - rom((uint16_t)(row + 5u)));
	return (uint16_t)(k * sub_width(row) + rom((uint16_t)(row + 6u)) + T_SUB);
}

/* F5:B799: 긍정 응답에 붙일 바이트 */
static uint16_t echo_src(uint16_t row, uint16_t idx)
{
	uint16_t skip = (rom((uint16_t)(row + 2u)) & 0x20) ? 0 : (rom((uint16_t)(row + 1u)) & 0x0F);
	return (uint16_t)(sub_addr(row, idx) + skip);
}

/* F5:B7DD: 하위 기능 찾기. 처리기 행 번호, 못 찾으면 19h. *depth 는 원본 스택 칸(쓰는 곳 없음) */
static uint8_t sub_match(uint16_t data, uint16_t row, uint16_t *depth)
{
	uint16_t w = sub_width(row), res = 0x19, i = 0, off = rom((uint16_t)(row + 6u));
	uint16_t cnt = rom((uint16_t)(row + 1u)) & 0x0F;
	*depth = 0;
	while (rom((uint16_t)(row + 0x0Du)) > off) {
		uint16_t j = 0;
		int match;
		do {
			match = m8((uint16_t)(data + j)) == rom((uint16_t)(T_SUB + off + j));
			j++;
		} while (j < cnt && match);
		if (match) { res = (uint16_t)(rom((uint16_t)(row + 5u)) + i); break; }
		j--;
		if (j > *depth) *depth = j;
		if (m8((uint16_t)(data + j)) < rom((uint16_t)(T_SUB + off + j))) break;   /* 표는 커지는 순서 */
		i++;
		off = (uint16_t)(off + w);
	}
	uint16_t d = 2;
	for (uint16_t y = *depth; y; y--) d = (uint16_t)(d << 1);
	*depth = d & 0xFF;
	return (uint8_t)res;
}

/* F5:B889: SID → 서비스 행. 16h = 없음 */
static uint8_t sid_index(uint8_t sid)
{
	if (sid & 0x40) return 0x16;
	if (sid > 0x3E) return 0x16;
	uint16_t k = sid;
	if (sid & 0x80) k = (uint16_t)(k - 0x40);  /* 3E 를 넘으면 여기 오지 않는다(원본 그대로) */
	return rom((uint16_t)(T_SID + k));
}

/* F5:B6CD: 세션 마스크 확인. 0 = 허용, 80 = 이 세션에서 안 됨 */
static uint8_t sess_check(uint8_t mask) { return (mask & 0x1F & sess()) ? 0 : 0x80; }

/* F5:B8C0 */
static void dispatch(void)
{
	uint16_t data = m16((uint16_t)(m16(CH_PTR) + 0xAu));
	uint8_t nrc;
	mclr(DISP_FL, 4);
	mclr(A_FL, 0x0C);
	mset(A_FL, 0x04);
	if (m16(A_LEN) == 0) {
		w8(NRC, 0xFF);
		mclr(A_FL, 0x0C);
		diag_respond();
		return;
	}
	uint8_t si = sid_index(m8(data));
	w8(SVC_IDX, si);
	if (si >= 0x16) { nrc = 0x11; goto neg; }
	uint16_t row = (uint16_t)(T_SVC + 7u * si);
	w8(A_FL, (uint8_t)((m8(A_FL) & ~0x0Cu) | (rom((uint16_t)(row + 2u)) & 0x0Cu)));
	if (!((rom((uint16_t)(row + 2u)) & 3) & (m8(A_FL) & 3))) { nrc = 0x22; goto neg; }
	if (!((rom((uint16_t)(row + 3u)) & 0x1F) & sess())) { nrc = 0x80; goto neg; }
	uint8_t sub = rom((uint16_t)(row + 1u)) & 0x0F;
	if ((uint16_t)(sub + 1u) > m16(A_LEN)) { nrc = 0x79; goto neg; }
	uint16_t depth = 0;
	data++;
	uint8_t hr = sub ? sub_match(data, row, &depth) : rom((uint16_t)(row + 5u));
	w8(ROW_IDX, hr);
	if (hr >= 0x19) { nrc = 0x12; goto neg; }
	uint16_t h = (uint16_t)(T_HDL + 10u * hr);
	w8(A_FL, (uint8_t)((m8(A_FL) & ~0x0Cu) | (rom((uint16_t)(h + 2u)) & 0x0Cu)));
	if (!((rom((uint16_t)(h + 2u)) & 3) & (m8(A_FL) & 3))) { nrc = 0x22; goto neg; }
	if (romw(h) != 0 && romw(h) != m16(A_LEN)) { nrc = 0x79; goto neg; }
	w8(NRC, sess_check(rom((uint16_t)(h + 3u))));
	if (m8(NRC)) { diag_respond(); return; }
	mset(DISP_FL, 4);
	w16(A_DATA, (uint16_t)(sub + data));
	w16(A_RSP, (uint16_t)((rom((uint16_t)(row + 1u)) >> 4) + data));
	w16(A_LEN, (uint16_t)(m16(A_LEN) - (sub + 1u)));
	w16(A_RLEN, 0);
	if ((m8(A_FL) & 3) & ((m8(A_FL) & 0x0C) >> 2)) w16(PEND_TMR, 0x1D);
	diag_handlers[hr](ARG);
	return;
neg:
	w8(NRC, nrc);
	diag_respond();
}

/* F5:BA13: 응답 만들기(요청 버퍼 자리에 덮어쓴다). 응답할 주소가 아니면 응답 없이 끝 */
void diag_respond(void)
{
	if (m8(SVC_ST) != 4) diag_assert(0x0E, 0xF50);
	if (m8(SVC_ST) != 4) return;
	if (!((m8(A_FL) & 3) & ((m8(A_FL) & 0x0C) >> 2))) { svc_end(0); return; }
	uint16_t p = m16((uint16_t)(m16(CH_PTR) + 0xAu));
	uint8_t nrc = m8(NRC);
	if (nrc) {
		if ((m8(A_FL) & 2) && nrc == 0x11) { svc_end(0); return; }   /* 기능 주소의 11 은 말하지 않는다 */
		w8((uint16_t)(p + 1u), m8(p));
		w8(p, 0x7F);
		w8((uint16_t)(p + 2u), nrc);
		w16(A_RLEN, 3);
	} else {
		w8(p, (uint8_t)(m8(p) + 0x40));
		p++;
		if (m8(SVC_IDX) >= 0x16) diag_assert(0x09, 0xFC2);
		uint16_t row = (uint16_t)(T_SVC + 7u * m8(SVC_IDX));
		uint16_t n = rom((uint16_t)(row + 1u)) >> 4;
		uint16_t src = echo_src(row, m8(ROW_IDX));
		for (uint16_t k = 0; k < n; k++) w8((uint16_t)(p + k), rom((uint16_t)(src + k)));
		n++;
		w16(A_RLEN, (uint16_t)(m16(A_RLEN) + n));
		w16(RSP_HDR, n);
		w8(RSP_FL, (uint8_t)((m8(RSP_FL) & 0xF0) | (n & 0x0F)));
	}
	w16(RSP_2CEA, 0);
	w16(RSP_2CEE, 0);
	w8(SVC_ST, 8);
	if (!(m8(RSP_FL) & 0x10)) w8(SVC_ST, 0x10);
}

/* F5:BB0A */
static void svc_end(uint8_t code)
{
	w16(PEND_TMR, 0);
	w8(END_CODE, code);
	w8(SVC_ST, 0x40);
	svc_abort();
}

/* ------------------------------------------------------------ 감시 (F5:BB1B–BBD5) */

/* F5:B2D9: 표 확인 */
static void tables_check(void)
{
	uint8_t n = 0;
	for (uint16_t i = 0; i < 0x3F; i++) {
		uint8_t b = rom((uint16_t)(T_SID + i));
		if (b == 0xFF) continue;
		n++;
		if (b >= 0x15) diag_assert(0x02, 0x58B);
	}
	if (n != 0x15) diag_assert(0x03, 0x590);
	uint16_t i;
	for (i = 0; i < 0x15; i++)
		if (rom((uint16_t)(T_SVC + 5u + 7u * i)) >= 0x19) diag_assert(0x04, 0x598);
	if (rom((uint16_t)(T_SVC + 5u + 7u * i)) != 0x19) diag_assert(0x04, 0x5A3);
	for (i = 0; i < 0x19; i++)
		if (romw((uint16_t)(T_HDL + 6u + 10u * i)) == 0 && romw((uint16_t)(T_HDL + 8u + 10u * i)) == 0) diag_assert(0x06, 0x5AA);
}

/* F5:BB2D */
static void svc_reset(uint8_t b)
{
	(void)b;                                   /* F5:BCA4 는 받은 값을 쓰지 않는다 */
	ch_reset();                                /* B569 → B5A2 → B38E */
	w16(S3_START, 0);                          /* B643 */
	w16(S3_TMR, 0);
	w8(SESS, (uint8_t)((m8(SESS) & ~0x1Fu) | 1u));   /* B680 */
	/* B388 빈 함수 */
	w8(END_CODE, 0);                           /* B56E */
	mclr(DISP_FL, 7);
	w8(SVC_ST, 0);
	mclr(CH_FL, 7);
	w8(PEND_RSP, 0x7F);
	w8(PEND_RSP + 2, 0x78);
	mclr(RSP_FL, 0x70);                        /* BDE3 → BDE8 */
	w16(PEND_TMR, 0);                          /* B64C */
	mclr(A_FL, 0x10);                          /* B8B8 */
	w8(NRC, 0);
	mclr(COMM_OFF, 1);                         /* BCA4 */
	w16(S3_RELOAD, 0x1F4);
}

void diag_srv_init(uint8_t b)
{
	tables_check();
	ch_reset();                                /* B59D → B389 → B38E */
	svc_reset(b);
}

/* F5:BB5C: S3 시간 초과와 78 */
static void svc_timeout(void)
{
	if (m16(S3_TMR) != 0) {
		if (m16(S3_START) == 1) {
			w16(S3_START, 0);
			w16(S3_TMR, m16(S3_RELOAD));
		}
		if (m8(SVC_ST) == 0) {
			w16(S3_TMR, (uint16_t)(m16(S3_TMR) - 1u));
			if (m16(S3_TMR) == 0) {
				w16(S3_TMR, 0);
				sess_trans(1);                 /* 기본 세션으로 */
			}
		}
	}
	if (!(m8(SVC_ST) & 0x0C)) return;
	if (m16(PEND_TMR) == 0) return;
	uint16_t ch = m16(CH_PTR);
	if ((m8(CH_FL) & 3) == 1) {                /* 85: 바로 78 */
		if (m8((uint16_t)(ch + 5u)) != 0) { w16(PEND_TMR, 1); return; }
		w8((uint16_t)(ch + 5u), 5);
		mclr(CH_FL, 3);
		pend_send();
		return;
	}
	w16(PEND_TMR, (uint16_t)(m16(PEND_TMR) - 1u));
	if (m16(PEND_TMR) != 0) return;
	if (m8((uint16_t)(ch + 5u)) != 0) { w16(PEND_TMR, 1); return; }
	w8((uint16_t)(ch + 5u), 4);
	pend_send();
}

/* F5:BBD5 */
static void svc_run(void)
{
	if (m8(SVC_ST) & 0x40) {                   /* 응답을 다 보냄: 콜백, 세션 전환 */
		mclr(SVC_ST, 0x40);
		mclr(RSP_FL, 0x70);                    /* BDE8 */
		uint8_t code = m8(END_CODE) ? 4 : 1;
		if (m8(NRC)) code = (uint8_t)((code & ~1u) | 2u);
		if (m8(DISP_FL) & 4) {
			uint8_t cb = rom((uint16_t)(T_HDL + 5u + 10u * m8(ROW_IDX)));
			if (cb < 3) diag_callbacks[cb](code);
			else spas_bgnd(0xD1A80000u | cb);  /* 표에 없는 번호: 원본 표 밖 호출 */
		}
		if (code & 1) sess_trans(m8(ROW_IDX));
	}
	if (m8(SVC_ST) == 2) {                     /* 새 요청 */
		w8(SVC_ST, 4);
		uint16_t ch = m16(CH_PTR);
		w8(A_FL, (uint8_t)((m8(A_FL) & ~3u) | (m8((uint16_t)(ch + 4u)) == 1 ? 2u : 1u)));
		w8(REQ_SID, m8(m16((uint16_t)(ch + 0xAu))));
		w16(A_LEN, m16((uint16_t)(ch + 8u)));
		w8(NRC, 0);
		dispatch();
	}
	if (m8(SVC_ST) == 0x10) {                  /* 응답 보내기 (78 이 나가는 중이면 기다림) */
		uint16_t ch = m16(CH_PTR);
		if (m8((uint16_t)(ch + 5u)) != 0) return;
		w16(PEND_TMR, 0);
		w8(SVC_ST, 0x20);
		w16((uint16_t)(ch + 8u), m16(A_RLEN));
		w8((uint16_t)(ch + 5u), (m8(RSP_FL) & 0x10) ? 2 : (m8(NRC) ? 3 : 1));
		w16((uint16_t)(ch + 0xCu), m16((uint16_t)(ch + 0xAu)));
		ch_tx(m16(CH_PTR));
	}
}

void diag_service(void)
{
	if (m8(SVC_ST)) svc_run();                 /* F5:BBC7 */
	/* F5:B3B7 빈 함수 */
	svc_timeout();
}

/* ------------------------------------------------------------ 처리기 */

/* F6:A35A: 세션 d 하위 바이트에 들어 있는지(12), 보안(상위 바이트, 33) */
uint8_t diag_sec_check(uint16_t d)
{
	uint16_t cur = sess();                     /* F6:A353 → B689 */
	if (!((d & 0xFF) & (cur & 0xFF))) return 0x12;
	if (((cur >> 8) & (d >> 8)) != (d >> 8)) return 0x33;
	return 0;
}

/* F6:A2E8: 10 xx, 20 */
static void sess_req(uint16_t t, uint8_t cur)
{
	(void)cur;
	if (t == 1 || t == 4 || t == 0x10) { diag_respond(); return; }
	if (t == 2) {                              /* 85: 부트로더로 */
		if (m8(BOOT_ST) != 0) { spas_bgnd(0x7DA323u); return; }   /* BGND 뒤 응답 없이 끝 */
		w8(BOOT_ST, 1);
		if (m8(FUNC_REQ) == 0) { diag_pending(); return; }         /* 물리: 78 먼저 */
		w8(BOOT_ST, 2);
		diag_respond();
		return;
	}
	diag_respond();                            /* 08 등: 긍정 응답을 만든 뒤 12 로 전환을 막는다 */
	diag_nrc_set(0x12);
}

static void h_sess_08(uint16_t a) { (void)a; sess_req(0x08, sess()); }   /* F5:BCAF → BCF6 */
static void h_sess_81(uint16_t a) { (void)a; sess_req(0x01, sess()); }   /* F5:BCBD */
static void h_sess_85(uint16_t a) { (void)a; sess_req(0x02, sess()); }   /* F5:BCCB */
static void h_sess_90(uint16_t a) { (void)a; sess_req(0x04, sess()); }   /* F5:BCD9 */
static void h_sess_fa(uint16_t a) { (void)a; sess_req(0x10, sess()); }   /* F5:BCE7 */

/* F6:9C74: 11 ecuReset */
static void h_11(uint16_t a)
{
	uint8_t r = diag_sec_check(4);
	if (r == 0) {
		if (m16((uint16_t)(a + 2u)) != 1) r = 0x79;
		else if (m8(m16((uint16_t)(a + 4u))) != 1) r = 0x12;
		else { diag_respond(); return; }
	}
	diag_nrc_set(r);
	diag_respond();
}

/* F5:BD09: 20 stopDiagnosticSession */
static void h_20(uint16_t a)
{
	w16((uint16_t)(a + 6u), m16((uint16_t)(a + 2u)));
	sess_req(1, sess());
}

/* F5:BD1F: 3E testerPresent */
static void h_3e(uint16_t a)
{
	if (m16((uint16_t)(a + 2u)) != 1) {
		w8(NRC, 0x79);
	} else {
		uint8_t b = m8(m16(a));
		if (b == 0x80) mclr((uint16_t)(a + 8u), 0x0C);   /* 응답하지 않음 */
		else if (b != 0) w8(NRC, 0x12);
	}
	diag_respond();
}

/* F5:BD47: 28·29 하위 기능 확인 (01 응답, 02 응답 없음) */
static uint8_t comm_check(uint16_t a)
{
	if (m16((uint16_t)(a + 2u)) == 1) {
		uint8_t b = m8(m16(a));
		if (b == 1) return 1;
		if (b == 2) { mclr((uint16_t)(a + 8u), 0x0C); return 1; }
	}
	w8(NRC, 0x22);
	diag_respond();
	return 0;
}

/* F5:BD72 */
static void comm_req(uint8_t v, uint16_t a)
{
	if (!comm_check(a)) return;
	w8(COMM_REQ, (uint8_t)((m8(COMM_REQ) & ~3u) | (v & 3u)));
	diag_respond();                            /* F6:A34A */
}

static void h_28(uint16_t a) { comm_req(2, a); }   /* F5:BDA7 */
static void h_29(uint16_t a) { comm_req(1, a); }   /* F5:BDB1 */

/* NRC 만 남기는 처리기 */
static void h_nrc11(uint16_t a) { (void)a; diag_nrc_set(0x11); diag_respond(); }   /* F6:A07F(22), A1A2(2C), A1AD(2E) */
static void h_nrc80(uint16_t a) { (void)a; diag_nrc_set(0x80); diag_respond(); }   /* F6:A2B1(31), A2BC(34), A2C7(36), A2D2(37) */

const diag_handler diag_handlers[25] = {
	h_sess_08, h_sess_81, h_sess_85, h_sess_90, h_sess_fa,   /* 10 04 81 85 90 FA */
	h_11, diag_h_14, diag_h_17, diag_h_18, diag_h_1a, h_20, diag_h_21,
	h_nrc11,                                               /* 22 */
	diag_h_27, h_28, h_29,
	h_nrc11, h_nrc11,                                      /* 2C 2E */
	diag_h_30,
	h_nrc80, h_nrc80, h_nrc80, h_nrc80,                    /* 31 34 36 37 */
	diag_h_3b, h_3e,
};

/* 콜백: 응답을 다 보낸 뒤. code b0 긍정 응답, b1 부정, b2 끝 코드 있음 */
static void cb_none(uint8_t code) { (void)code; }                /* F5:BCF5 */
static void cb_reset(uint8_t code)                               /* F6:A2DD: 11 01 */
{
	if (code != 1) return;
	w16(0x100A, 0);
	spas_hang(0x7DA2E5u);                      /* 제자리 루프 → 워치독 리셋 */
}
static void cb_comm(uint8_t code)                                /* F5:BD94: 28·29 */
{
	if (!(code & 1)) return;
	if (m8(COMM_REQ) & 1) comm_on();
	else comm_off();
}
const diag_callback diag_callbacks[3] = { cb_none, cb_reset, cb_comm };

/* 위 두 표가 옮긴 원본 함수(글로벌 주소). 시험이 FD:71D9·71EB 와 대조한다 */
const uint32_t diag_handler_orig[25] = {
	0x7D7CAF, 0x7D7CBD, 0x7D7CCB, 0x7D7CD9, 0x7D7CE7, 0x7D9C74, 0x7D9CA0, 0x7D9D89, 0x7D9F1D, 0x7E45B5, 0x7D7D09, 0x7DF74D,
	0x7DA07F, 0x7DA08A, 0x7D7DA7, 0x7D7DB1, 0x7DA1A2, 0x7DA1AD, 0x7DA1B8, 0x7DA2B1, 0x7DA2BC, 0x7DA2C7, 0x7DA2D2, 0x7D8894, 0x7D7D1F,
};
const uint32_t diag_callback_orig[3] = { 0x7D7CF5, 0x7DA2DD, 0x7D7D94 };

/* ------------------------------------------------------------ 앱 쪽 주기 (F6:A382, A38D, 895E) */

void diag_app_init(void)
{
	diag_sec_reset();                          /* F6:9B50 */
	w16(0x11B3, 1000);
}

void diag_periodic(void)
{
	if (m16(0x11B3)) w16(0x11B3, (uint16_t)(m16(0x11B3) - 1u));
	/* F6:895E: 3B 뒤처리 */
	if (m8(0x11A3)) diag_job_8506();
	if (m8(0x11A4)) diag_job_829c();
	if (m8(0x11A5)) diag_job_87e6();
	if (m8(0x11A6)) diag_job_8433();
	if (m8(0x11A7)) diag_job_8349();
	switch (m8(BOOT_ST)) {
	case 0:
	case 3:
		return;
	case 1:
		if (boot_req_80cf()) w8(BOOT_ST, 2);
		return;
	case 2:
		if (!boot_req_80d4()) return;
		w8(BOOT_ST, 3);
		w16(0x1000, 0xA5A5);                   /* 부트로더에 남기는 표시 */
		spas_hang(0x7DA3CAu);                  /* 제자리 루프 → 워치독 리셋 → 부트로더 */
		return;
	default:
		spas_bgnd(0x7DA3A8u);
		return;
	}
}
