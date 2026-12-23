/* 부트로더 진단 분배 백본 — 조립된 UDS 요청 하나를 분배·처리해 응답을 만든다.
 *
 * 원본 상주 루프: RX(9CE6/9F4F ISO-TP 조립) → 9C71(준비) → 9B9E(분배) → 핸들러 → 8E1D(응답 틀) → 9E3F(ISO-TP 송신).
 * 여기서는 그 가운데 9B9E 분배 + 8E1D 틀 짓기(단일프레임)를 옮긴다. ISO-TP 조립·CAN 드라이버(e0a4)는
 * 시험에서 에뮬레이터로 확인하거나 상위(HAL)가 맡는다.
 *
 * ram 은 지역주소 색인(0xFC000 기준). req 는 조립된 UDS 바이트(SID 가 [0]), reqlen 은 길이.
 * 응답 UDS 바이트를 resp 에 쓰고 길이를 돌려준다(0 = 응답 없음).
 */
#include "boot.h"

#define MSGBUF 0x2100u            /* 시험용 고정 메시지 버퍼(원본은 회전 216C) */

static uint16_t r16(const uint8_t *r, uint16_t a) { return (uint16_t)(r[a] << 8 | r[a + 1]); }
static void w16(uint8_t *r, uint16_t a, uint16_t v) { r[a] = (uint8_t)(v >> 8); r[a + 1] = (uint8_t)v; }

/* FE:92CE 3E(TesterPresent): sub 0x80=응답 없음, 0=긍정, 그 외=8280(여기선 공유 경로 간략) */
static void h_3e(uint8_t *ram, uint16_t msg)
{
	uint8_t sub = ram[msg];
	if (sub == 0x80)      { ram[0x2041] = 0; }                       /* 8DF0 */
	else if (sub == 0x00) { w16(ram, 0x203E, 1); ram[0x2041] = 1; }  /* 8DF4 len1 */
	else                  { ram[0x2042] = 0x12; ram[0x2041] = 1; }   /* 8280 간략(미세분기 추후) */
}

/* FE:9278 11(ECUReset): 프로그래밍 세션(2146==4)에 미해제면 NRC 0x33.
 * sub==1 이면 리셋(9A01 이 내부에서 응답 [51] 송신 후 재부팅) — 리셋 본체는 아직 보류. */
static void h_11(uint8_t *ram, uint16_t msg)
{
	if (ram[0x2146] == 4 && !(ram[0x2155] & 0x02)) { ram[0x2042] = 0x33; ram[0x2041] = 1; return; }
	uint8_t sub = ram[msg];
	if (sub == 0x01) { ram[0x2042] = 0x11; ram[0x2041] = 1; }   /* TODO: 9A01 리셋 사슬 */
	else             { ram[0x2042] = 0x12; ram[0x2041] = 1; }   /* 8280 간략 */
}

/* 조립된 요청 하나를 분배·처리. 응답 길이 반환(0=없음). */
uint8_t boot_diag_request(const uint8_t *prog, uint8_t *ram, const uint8_t *req, uint8_t reqlen, uint8_t *resp)
{
	uint8_t sid = req[0];
	for (uint8_t i = 0; i < reqlen; i++) ram[MSGBUF + i] = req[i];
	w16(ram, 0x216A, (uint16_t)(reqlen - 1));
	ram[0x2041] = 3;
	ram[0x2042] = 0;

	int idx = boot_service_row(prog, sid);
	const uint8_t *row = prog + 0x50000u + 0xA58Du + (unsigned)idx * 0x16u;

	if (row[0] != sid) {                     /* 표에 없음 → FF 행(905F→8279) NRC 0x11 */
		ram[0x2042] = 0x11; ram[0x2041] = 1;
	} else if (!boot_prevalidate(prog, ram, idx)) {
		/* 사전검사 9044/9046 은 둘 다 no-op(82DB 스텁). 본체 핸들러 호출(sub 가 [0] 인 msg, 길이=reqlen-1) */
		uint16_t msg = MSGBUF + 1;
		uint16_t hlen = (uint16_t)(reqlen - 1);
		switch (sid) {
		case 0x27: boot_sec_27(ram, msg, hlen); break;
		case 0x3E: h_3e(ram, msg); break;
		case 0x11: h_11(ram, msg); break;
		default:   ram[0x2042] = 0x11; ram[0x2041] = 1; break;   /* 아직 안 옮긴 핸들러 */
		}
		/* 성공(2041!=2, 2042==0)이면 2154 에 행[8] 비트 세움 */
		if (ram[0x2041] != 2 && ram[0x2042] == 0) {
			ram[0x2154] |= row[8];
			ram[0x2155] |= row[9];
		}
	}

	/* FE:8E1D 응답 틀(단일프레임) */
	if (ram[0x2042] != 0) {                  /* 부정: 7F SID NRC */
		resp[0] = 0x7F; resp[1] = sid; resp[2] = ram[0x2042];
		return 3;
	}
	if (ram[0x2041] == 1) {                   /* 긍정: SID+0x40 + 데이터(203E) */
		uint16_t dlen = r16(ram, 0x203E);
		ram[MSGBUF] = (uint8_t)(ram[MSGBUF] + 0x40);
		uint8_t rlen = (uint8_t)(dlen + 1);
		for (uint8_t i = 0; i < rlen; i++) resp[i] = ram[MSGBUF + i];
		return rlen;
	}
	return 0;                                 /* 응답 없음 */
}
