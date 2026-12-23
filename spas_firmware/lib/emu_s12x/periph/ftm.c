/* Flash 모듈(FTM): 명령은 즉시 끝난다(CCIF 가 곧바로 1).
 *
 * 레지스터: FCLKDIV 100, FSEC 101, FCCOBIX 102, ECCRIX 103, FCNFG 104, FERCNFG 105, FSTAT 106,
 *          FERSTAT 107, FPROT 108, EPROT 109, FCCOBHI 10A, FCCOBLO 10B.
 * 이 펌웨어는 EEE 를 끄고(E2:8000 의 명령 14) D-Flash 를 명령으로 직접 쓴다.
 * 구현한 명령: 06 P-Flash 쓰기(phrase 8B), 0A P-Flash 섹터(1KB) 지움,
 *             10 D-Flash 지움 확인, 11 D-Flash 쓰기, 12 D-Flash 섹터(256B) 지움,
 *             13/14 EEE 켜기·끄기(상태만), 15 EEE 조회(0 응답). 나머지는 ACCERR 로 끝내고 기록한다.
 * 모든 명령은 nv 기록에 남긴다.
 */
#include <string.h>

#include "../emu_int.h"

#define FCLKDIV 0x100
#define FCCOBIX 0x102
#define FSTAT   0x106
#define FERSTAT 0x107

void ftm_reset(emu_t *e)
{
	memset(e->fccob, 0, sizeof e->fccob);
	e->regs[FSTAT] = 0x80;
	e->regs[0x101] = 0xFE; /* FSEC: 보안 해제 */
}

static void run(emu_t *e)
{
	uint8_t cmd = (uint8_t)(e->fccob[0] >> 8);
	uint32_t g = (uint32_t)(e->fccob[0] & 0x7F) << 16 | e->fccob[1];
	uint8_t st = 0;
	int ix = e->regs[FCCOBIX] & 7;
	emu_nv_event ev;
	memset(&ev, 0, sizeof ev);
	ev.cycle = e->cycles;
	ev.cmd = cmd;
	ev.addr = g;

	bool in_d = g >= G_DFLASH && g < G_DFLASH + EMU_DFLASH_SIZE;
	uint32_t o = g - G_DFLASH;

	switch (cmd) {
	case 0x10: { /* 지움 확인: 주소, 워드 수 */
		if (!in_d || ix != 2) { st = 0x20; break; }
		uint32_t n = (uint32_t)e->fccob[2] * 2;
		ev.nwords = 1;
		ev.data[0] = e->fccob[2];
		if (o + n > EMU_DFLASH_SIZE) { st = 0x20; break; }
		for (uint32_t i = 0; i < n; i++) if (e->dflash[o + i] != 0xFF) { st = 0x03; break; }
		break;
	}
	case 0x11: { /* 쓰기: 1–4 워드 */
		int nw = ix - 1;
		if (!in_d || (g & 1) || nw < 1 || nw > 4 || o + (uint32_t)nw * 2 > EMU_DFLASH_SIZE) { st = 0x20; break; }
		ev.nwords = (uint8_t)nw;
		for (int i = 0; i < nw; i++) {
			uint16_t w = e->fccob[2 + i];
			ev.data[i] = w;
			uint8_t *p = &e->dflash[o + 2 * i];
			if (p[0] != 0xFF || p[1] != 0xFF) st |= 0x01; /* 지우지 않은 곳에 쓰기: 기록만 */
			p[0] &= (uint8_t)(w >> 8);
			p[1] &= (uint8_t)w;
		}
		if (st & 0x01) st = 0; /* 실제 장치는 오류를 내지 않는다(ECC 는 다음 읽기에서). 상태는 그대로 성공 */
		break;
	}
	case 0x12: /* 섹터 지움 */
		if (!in_d || ix != 1) { st = 0x20; break; }
		memset(&e->dflash[o & ~0xFFu], 0xFF, 0x100);
		ev.addr = G_DFLASH + (o & ~0xFFu);
		break;
	case 0x06: { /* P-Flash 프로그램: 1 phrase = 4 워드(8바이트), phrase(8바이트) 정렬 */
		int nw = ix - 1;
		int po = pflash_offset(g);
		if (po < 0 || (g & 7) || nw != 4 || (uint32_t)po + 8 > EMU_PFLASH_SIZE) { st = 0x20; break; }
		ev.nwords = 4;
		for (int i = 0; i < 4; i++) {
			uint16_t w = e->fccob[2 + i];
			ev.data[i] = w;
			uint8_t *p = &e->pflash[po + 2 * i];
			if (p[0] != 0xFF || p[1] != 0xFF) st |= 0x01; /* 지우지 않은 곳: 기록만 */
			p[0] &= (uint8_t)(w >> 8);
			p[1] &= (uint8_t)w;
		}
		if (st & 0x01) st = 0; /* 실제 장치는 오류를 내지 않는다(ECC 는 다음 읽기에서) */
		break;
	}
	case 0x0A: { /* P-Flash 섹터 지움: 1024바이트 */
		int po = pflash_offset(g);
		if (po < 0 || ix != 1) { st = 0x20; break; }
		uint32_t base = (uint32_t)po & ~0x3FFu;
		if (base + 0x400 > EMU_PFLASH_SIZE) { st = 0x20; break; }
		memset(&e->pflash[base], 0xFF, 0x400);
		ev.addr = g & ~0x3FFu;
		break;
	}
	case 0x13: case 0x14:
		break;
	case 0x15:
		e->fccob[1] = e->fccob[2] = e->fccob[3] = e->fccob[4] = e->fccob[5] = 0;
		break;
	default:
		st = 0x20;
		emu_halt(e, "unimplemented flash command %02X at %06X", cmd, e->gpc);
		break;
	}
	ev.status = (uint8_t)(0x80 | st);
	e->regs[FSTAT] = ev.status;
	if (e->nv_n < NV_LOG) e->nv[e->nv_n] = ev;
	e->nv_n++;
}

bool ftm_read(emu_t *e, uint16_t a, uint8_t *v)
{
	if (a == 0x10A || a == 0x10B) {
		uint16_t w = e->fccob[e->regs[FCCOBIX] % 6];
		*v = a == 0x10A ? (uint8_t)(w >> 8) : (uint8_t)w;
		return true;
	}
	*v = e->regs[a];
	return true;
}

bool ftm_write(emu_t *e, uint16_t a, uint8_t v)
{
	switch (a) {
	case FCLKDIV:
		e->regs[a] = (uint8_t)(v | 0x80); /* FDIVLD */
		return true;
	case FCCOBIX:
		e->regs[a] = v & 7;
		return true;
	case 0x10A: case 0x10B: {
		uint16_t *w = &e->fccob[e->regs[FCCOBIX] % 6];
		*w = a == 0x10A ? (uint16_t)((*w & 0x00FF) | v << 8) : (uint16_t)((*w & 0xFF00) | v);
		return true;
	}
	case FSTAT:
		e->regs[a] &= (uint8_t)~(v & 0x30); /* ACCERR FPVIOL 지움 */
		if ((v & 0x80) && (e->regs[a] & 0x80)) run(e);
		return true;
	case FERSTAT:
		e->regs[a] &= (uint8_t)~v;
		return true;
	}
	e->regs[a] = v;
	return true;
}
