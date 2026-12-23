/* 부트로더 진단 분배 백본 — 조립된 UDS 요청 하나를 분배·처리해 응답을 만든다.
 *
 * 원본 상주 루프: RX(9CE6/9F4F ISO-TP 조립) → 9C71(준비) → 9B9E(분배) → 핸들러 → 8E1D(응답 틀) → 9E3F(ISO-TP 송신).
 * 여기서는 그 가운데 9B9E 분배 + 핸들러 + 8E1D 틀 짓기(단일프레임) + 사후처리(968A 세션 전환 등)를 옮긴다.
 * ISO-TP 조립·CAN 드라이버(e0a4)는 시험에서 에뮬레이터로 확인하거나 상위(HAL)가 맡는다.
 *
 * ram 은 지역주소 색인(0xFC000 기준). req 는 조립된 UDS 바이트(SID 가 [0]), reqlen 은 길이.
 * 응답 UDS 바이트를 resp 에 쓰고 길이를 돌려준다(0 = 응답 없음).
 */
#include "boot.h"

#define MSGBUF 0x2100u            /* 시험용 고정 메시지 버퍼(원본은 회전 216C) */

static uint16_t r16(const uint8_t *r, uint16_t a) { return (uint16_t)(r[a] << 8 | r[a + 1]); }
static void w16(uint8_t *r, uint16_t a, uint16_t v) { r[a] = (uint8_t)(v >> 8); r[a + 1] = (uint8_t)v; }
static uint32_t rd32(const uint8_t *p) { return ((uint32_t)p[0]<<24)|((uint32_t)p[1]<<16)|((uint32_t)p[2]<<8)|p[3]; }

/* FE:9A70 보안 상태 리셋: 2155 bit1·bit5 지움, 2027=2, 81E6(스텁) */
static void sec_reset_9a70(uint8_t *ram)
{
	ram[0x2155] &= (uint8_t)~0x02;
	ram[0x2155] &= (uint8_t)~0x20;
	w16(ram, 0x2027, 2);
}

/* FE:9A83 소프트 리셋: 진단 버퍼 회전·2154=0·2146=1·2041=0·2015=0 (버퍼 회전은 상태 비교에 불필요해 생략) */
static void soft_reset_9a83(uint8_t *ram)
{
	w16(ram, 0x2154, 0);
	ram[0x2146] = 1;
	ram[0x2041] = 0;
	ram[0x2015] = 0;
}

/* FE:968A 세션 전환 사후처리 — 203D(요청 세션) != 2146 일 때 전환.
 * 0x81→기본부트(1)+9A01(2) 소프트리셋, 0x85→프로그래밍(4), 0x90→기본(2). */
static void session_switch_968a(uint8_t *ram)
{
	uint8_t req = ram[0x203D];
	if (req == ram[0x2146]) return;
	if (req == 0x81) {              /* 96A7: 2146=1, 9A01(2)→9A83 */
		ram[0x2146] = 1;
		w16(ram, 0x2151, 0);
		soft_reset_9a83(ram);
	} else if (req == 0x85) {       /* 96B4: 2146=4, 2155|=0x04, 9A70 */
		ram[0x2146] = 4;
		ram[0x2155] |= 0x04;
		sec_reset_9a70(ram);
	} else if (req == 0x90) {       /* 96CB: 2146=2, 2155&=~0x04, 2015=0, 9A70 */
		ram[0x2146] = 2;
		ram[0x2155] &= (uint8_t)~0x04;
		ram[0x2015] = 0;
		sec_reset_9a70(ram);
	}
}

/* FE:92CE 3E(TesterPresent): sub 0x80=응답 없음, 0=긍정, 그 외=8280(여기선 공유 경로 간략) */
static void h_3e(uint8_t *ram, uint16_t msg)
{
	uint8_t sub = ram[msg];
	if (sub == 0x80)      { ram[0x2041] = 0; }                       /* 8DF0 */
	else if (sub == 0x00) { w16(ram, 0x203E, 1); ram[0x2041] = 1; }  /* 8DF4 len1 */
	else                  { ram[0x2042] = 0x12; ram[0x2041] = 1; }   /* 8280 간략(미세분기 추후) */
}

/* FE:906E 10(DiagnosticSessionControl): sub 0x81/0x85/0x90 → 긍정 len1·203D=sub.
 * 2146==4 이고 sub==0x90 이며 앱 유효(8BF2)면 NRC 0x22. 그 외 sub → 8280(간략). */
static void h_10(const uint8_t *prog, uint8_t *ram, uint16_t msg)
{
	uint8_t sub = ram[msg];
	if (sub == 0x81 || sub == 0x85 || sub == 0x90) {
		w16(ram, 0x203E, 1); ram[0x2041] = 1;   /* 8DF4 len1 */
		ram[0x203D] = sub;
		if (ram[0x2146] == 4 && sub == 0x90) {
			BootBus bb = { 0 };
			bb.program = prog; bb.ram = ram;
			if (boot_app_present(&bb)) ram[0x2042] = 0x22;  /* 90AC */
		}
	} else {
		ram[0x2042] = 0x12; ram[0x2041] = 1;    /* 8280 간략 */
	}
}

/* FE:9278 11(ECUReset): 프로그래밍 세션(2146==4) 미해제면 NRC 0x33.
 * sub==1 이면 빈 긍정 응답 [51] 뒤 리셋(9A01→사후 96ED→9A83). */
static void h_11(uint8_t *ram, uint16_t msg)
{
	if (ram[0x2146] == 4 && !(ram[0x2155] & 0x02)) { ram[0x2042] = 0x33; ram[0x2041] = 1; return; }
	uint8_t sub = ram[msg];
	if (sub == 0x01) { w16(ram, 0x203E, 0); ram[0x2041] = 1; }  /* 빈 긍정 [51] */
	else             { ram[0x2042] = 0x12; ram[0x2041] = 1; }   /* 8280 간략 */
}

/* FE:852C 21: 이 이미지에서는 모든 서브에 NRC 0x12 (사실상 미지원) */
static void h_21(uint8_t *ram)
{
	ram[0x2042] = 0x12; ram[0x2041] = 1;
}

/* FE:92FE 23(ReadMemoryByAddress): [aHi,aMid,aLo,size].
 * 8F2B 가 24비트 주소(aHi:aMid:aLo)를 허용 영역표(prog[0x50000+0xEFA2], 개수 prog[0x50000+0xF062],
 * 8바이트 {start32,end32})에 대조해 검증. 그런데 실제 복사 출처는 **저 16비트(aMid:aLo)를 지역 CPU
 * 주소로** 쓴다(고 바이트는 검증에만 쓰고 읽기에는 안 씀 — 원본 9341: LDX 3,SP = 저 워드만 포인터).
 * 지역 주소 공간(레지스터·RAM·PPAGE 창·고정 플래시)을 다 모델하지 않으므로 여기서는 RAM 영역만 재현한다
 * (에뮬레이터와 RAM 읽기에서 일치). 미유효=NRC 0x52, 크기 오류=NRC 0x53. */
static void h_23(const uint8_t *prog, uint8_t *ram, uint16_t msg)
{
	uint32_t addr = ((uint32_t)ram[msg] << 16) | ((uint32_t)ram[msg + 1] << 8) | ram[msg + 2];
	uint16_t local = (uint16_t)(((uint16_t)ram[msg + 1] << 8) | ram[msg + 2]);
	uint8_t size = ram[msg + 3];
	const uint8_t *tbl = prog + 0x50000u + 0xEFA2u;
	unsigned cnt = prog[0x50000u + 0xF062u];
	int found = 0;
	for (unsigned i = 0; i < cnt; i++) {
		uint32_t st = rd32(tbl + i * 8), en = rd32(tbl + i * 8 + 4);
		if (addr >= st && addr <= en) { found = 1; break; }
	}
	if (!found)                 { ram[0x2042] = 0x52; ram[0x2041] = 1; return; }
	if (size == 0 || size >= 0xFF) { ram[0x2042] = 0x53; ram[0x2041] = 1; return; }
	uint8_t tmp[0xFF];
	for (uint8_t i = 0; i < size; i++) {
		uint16_t a = (uint16_t)(local + i);
		tmp[i] = (a < 0x4000u) ? ram[a] : 0;   /* RAM 범위만; 그 밖(레지스터·플래시 창)은 미모델 */
	}
	for (uint8_t i = 0; i < size; i++) ram[msg + i] = tmp[i];
	w16(ram, 0x203E, size); ram[0x2041] = 1;
}

/* ---- 1A(ReadDataByIdentifier) 레코드 리더 ----
 * NV = 지역 RAM 설정 블록(200a=0x2286 기준). DF = D-Flash(GPAGE 0x10 → df[(2012<<8)+off]).
 * PF = 고정 플래시 창(지역 0xC000-0xFFFF → prog[0x50000+지역]). dst 에 cnt 바이트 복사. */
static uint8_t nv_copy(uint8_t *ram, uint16_t dst, uint16_t nvoff, uint8_t cnt)
{
	for (uint8_t i = 0; i < cnt; i++) ram[dst + i] = ram[(uint16_t)(0x2286u + nvoff + i)];
	return cnt;
}
static uint8_t df_copy(const uint8_t *df, uint8_t *ram, uint16_t dst, uint16_t off, uint8_t cnt)
{
	uint16_t base = (uint16_t)((ram[0x2012] << 8) + off);
	for (uint8_t i = 0; i < cnt; i++) ram[dst + i] = df[base + i];
	return cnt;
}
static uint8_t pf_copy(const uint8_t *prog, uint8_t *ram, uint16_t dst, uint16_t local, uint8_t cnt)
{
	for (uint8_t i = 0; i < cnt; i++) ram[dst + i] = prog[0x50000u + local + i];
	return cnt;
}
/* 고정 플래시(지역)에서 0xFF 를 만나면 멈추고 복사(8741), 복사한 수 반환 */
static uint8_t pf_stop(const uint8_t *prog, uint8_t *ram, uint16_t dst, uint16_t local, uint8_t max)
{
	uint8_t c = 0;
	for (uint8_t i = 0; i < max; i++) {
		uint8_t b = prog[0x50000u + local + i];
		if (b == 0xFF) break;
		ram[dst + i] = b; c++;
	}
	return c;
}

/* FE:8317 1A(ReadDataByIdentifier): DID(0x80, 0x8A-0x99)별 레코드를 응답에. 0x90/0x96/0x97 과
 * 그 밖은 NRC 0x12. 응답 = [DID 에코(이미 자리에) + 데이터], 203E = 1+cnt. */
static void h_1a(const uint8_t *prog, const uint8_t *df, uint8_t *ram, uint16_t msg)
{
	uint8_t did = ram[msg];
	uint16_t dst = (uint16_t)(msg + 1);
	uint8_t cnt;
	switch (did) {
	case 0x80: cnt = df_copy(df, ram, dst, 0x221, 29); break;         /* 86D7 */
	case 0x8A: cnt = nv_copy(ram, dst, 0x18, 10); break;              /* 88CB */
	case 0x8B: cnt = nv_copy(ram, dst, 0x14, 4); break;               /* 88F3 */
	case 0x8C: cnt = pf_copy(prog, ram, dst, 0xE000, 4); break;       /* 84A2: 지역 0xE000 */
	case 0x8D: cnt = df_copy(df, ram, dst, 0x20B, 1); break;          /* 870D */
	case 0x8E: cnt = pf_stop(prog, ram, dst, 0xDC00, 2); break;       /* 8741 */
	case 0x8F: {                                                       /* 835C: 복합(9개 리더) */
		uint16_t d = dst;
		d += nv_copy(ram, d, 0x18, 10);      /* 88CB */
		d += nv_copy(ram, d, 0x14, 4);       /* 88F3 */
		d += df_copy(df, ram, d, 0x200, 11); /* 87A9 */
		d += nv_copy(ram, d, 0x06, 10);      /* 891A */
		d += nv_copy(ram, d, 0x02, 4);       /* 8940 */
		d += pf_copy(prog, ram, d, 0xE000, 4); /* 83BD: 지역 0xE000 */
		d += df_copy(df, ram, d, 0x20B, 1);  /* 870D */
		d += pf_stop(prog, ram, d, 0xDC00, 2); /* 8741 */
		d += df_copy(df, ram, d, 0x215, 1);  /* 8815 */
		cnt = (uint8_t)(d - dst); break; }
	case 0x91: cnt = df_copy(df, ram, dst, 0x200, 11); break;         /* 87A9 */
	case 0x92: cnt = df_copy(df, ram, dst, 0x20E, 7); break;          /* 87DF */
	case 0x93: cnt = df_copy(df, ram, dst, 0x215, 1); break;          /* 8815 */
	case 0x94: cnt = df_copy(df, ram, dst, 0x216, 7); break;          /* 8849 */
	case 0x95: cnt = df_copy(df, ram, dst, 0x21D, 4); break;          /* 887F */
	case 0x98: cnt = nv_copy(ram, dst, 0x06, 10); break;              /* 891A */
	case 0x99: cnt = nv_copy(ram, dst, 0x02, 4); break;               /* 8940 */
	default:   ram[0x2042] = 0x12; ram[0x2041] = 1; return;           /* 8523 */
	}
	w16(ram, 0x203E, (uint16_t)(1 + cnt)); ram[0x2041] = 1;
}

/* FE:854A 3B(WriteDataByLocalId): 서브 0x8A/0x8B/0x98/0x99 가 각 NV 레코드를 쓴다.
 * 길이(=reqlen-2)가 레코드 크기와 다르면 NRC 0x79. 쓰기 허가 비트(200E, 기동 시 8BF2 가 0x37 로 셋,
 * 한 번 쓰면 해당 비트 소거)가 없으면 NRC 0x22. 허가면 요청 바이트를 NV 미러(200a=0x2286 기준)에 복사하고
 * D-Flash 프로그램(ec0f, 여기선 RAM 미러만). 성공 응답 [7B, sub]. */
static void h_3b(uint8_t *ram, uint16_t msg, uint16_t hlen)
{
	uint8_t sub = ram[msg];
	uint16_t datalen = (uint16_t)(hlen - 1);   /* 854A 의 DECW 6,SP */
	uint16_t src = (uint16_t)(msg + 1);
	uint8_t need; uint16_t nvoff; uint8_t cnt;
	switch (sub) {
	case 0x8A: need = 0x10; nvoff = 0x18; cnt = 10; break;   /* 88B7 */
	case 0x8B: need = 0x20; nvoff = 0x14; cnt = 4;  break;   /* 88DF */
	case 0x98: need = 0x02; nvoff = 0x06; cnt = 10; break;   /* 8907 */
	case 0x99: need = 0x04; nvoff = 0x02; cnt = 4;  break;   /* 892D */
	default:   ram[0x2042] = 0x12; ram[0x2041] = 1; return;
	}
	if (datalen != cnt)          { ram[0x2042] = 0x79; ram[0x2041] = 1; return; }
	if (!(ram[0x200E] & need))   { ram[0x2042] = 0x22; ram[0x2041] = 1; return; }
	ram[0x200E] &= (uint8_t)~need;
	for (uint8_t i = 0; i < cnt; i++) ram[(uint16_t)(0x2286u + nvoff + i)] = ram[(uint16_t)(src + i)];
	w16(ram, 0x203E, 1); ram[0x2041] = 1;      /* 긍정 [7B, sub] */
}

/* FE:9369 31(RoutineControl): 프로그래밍 세션(2146 bit2)·해제(2155 bit1)·길이 1 이 아니면 NRC.
 * 유효하면 9789(앱 검증)로 들어가 responsePending(0x78)을 보낸 뒤 e367 플래시 체크섬을 수행 —
 * 그 검증은 P-Flash 읽기(명령 0x06)라 에뮬레이터가 멈춘다. 관찰 가능한 응답은 [7F 31 78] 까지이므로
 * 여기서는 그 선까지만 재현(실제 검증·2015 비트 세움은 보류). */
static void h_31(uint8_t *ram, uint16_t msg, uint16_t hlen)
{
	uint8_t type = ram[msg];
	if (hlen == 0)            { ram[0x2042] = 0x22; ram[0x2041] = 1; return; }
	if (type > 1)             { ram[0x2042] = 0x12; ram[0x2041] = 1; return; }  /* 9406 8280 공유경로 근사 */
	if (!(ram[0x2146] & 0x04)){ ram[0x2042] = 0x33; ram[0x2041] = 1; return; }
	if (hlen != 1)            { ram[0x2042] = 0x22; ram[0x2041] = 1; return; }
	if (!(ram[0x2155] & 0x02)){ ram[0x2042] = 0x33; ram[0x2041] = 1; return; }
	ram[0x2042] = 0x78; ram[0x2041] = 1;    /* responsePending; 이후 e367 검증은 플래시라 보류 */
}

/* FE:90C6 20(StopDiagnosticSession 류): 2155 bit2(비기본 세션?) 가 서 있으면 NRC 0x10,
 * 아니면 203D=0x81 표시하고 긍정 응답(길이=hlen). */
static void h_20(uint8_t *ram, uint16_t hlen)
{
	if (ram[0x2155] & 0x04) { ram[0x2042] = 0x10; ram[0x2041] = 1; return; }
	ram[0x203D] = 0x81; w16(ram, 0x203E, hlen); ram[0x2041] = 1;
}

/* FE:90E2 28(CommunicationControl): 길이 1 이 아니면 NRC 0x22. sub 1→빈 긍정[68],
 * sub 2→응답 억제(2041=0, 무응답), 그 외 NRC 0x22. */
static void h_28(uint8_t *ram, uint16_t msg, uint16_t hlen)
{
	if (hlen != 1) { ram[0x2042] = 0x22; ram[0x2041] = 1; return; }
	uint8_t sub = ram[msg];
	if (sub == 2)      { ram[0x2041] = 0; }                               /* 8df0 억제 */
	else if (sub == 1) { w16(ram, 0x203E, 0); ram[0x2041] = 1; }          /* 긍정 [68] */
	else               { ram[0x2042] = 0x22; ram[0x2041] = 1; }
}

/* FE:9119 29: 28 과 같은 구조 + 유효 sub(1·2)에서 2155 bit3 해제. */
static void h_29(uint8_t *ram, uint16_t msg, uint16_t hlen)
{
	if (hlen != 1) { ram[0x2042] = 0x22; ram[0x2041] = 1; return; }
	uint8_t sub = ram[msg];
	if (sub == 2)      { ram[0x2041] = 0; ram[0x2155] &= (uint8_t)~0x08; }
	else if (sub == 1) { w16(ram, 0x203E, 0); ram[0x2041] = 1; ram[0x2155] &= (uint8_t)~0x08; }
	else               { ram[0x2042] = 0x22; ram[0x2041] = 1; }
}

/* ---- 34(RequestDownload, FE:9415) 보조 ----
 * P-Flash 지우기/쓰기 자체는 암호화 실행 블롭(e367 이 복호·실행)이라 이식 불가지만,
 * 34 의 주소/구역 검증·다운로드 무장은 전부 보이는 로직이므로 충실 이식한다. */
static uint32_t pf_u32(const uint8_t *prog, unsigned local)
{
	const uint8_t *b = prog + 0x50000u + local;
	return ((uint32_t)b[0]<<24)|((uint32_t)b[1]<<16)|((uint32_t)b[2]<<8)|b[3];
}
/* FE:8F2B: addr 가 든 허용 구역(efa2 {start32,end32}, 개수 f062) 인덱스, 없으면 -1 */
static int region_8f2b(const uint8_t *prog, uint32_t addr)
{
	int cnt = prog[0x50000u + 0xF062u];
	const uint8_t *tbl = prog + 0x50000u + 0xEFA2u;
	for (int i = cnt - 1; i >= 0; i--) {
		uint32_t st = rd32(tbl + i*8), en = rd32(tbl + i*8 + 4);
		if (addr >= st && addr <= en) return i;
	}
	return -1;
}
/* FE:99E2: 2015 비트가 선 첫 세그먼트(0,1)를 2153 에 둔다. 마스크표 FE:A58B+seg. */
static uint8_t seg_99e2(const uint8_t *prog, uint8_t *ram)
{
	uint8_t seg = 0;
	while (seg < 2) {
		uint8_t mask = prog[0x50000u + 0xA58Bu + seg];
		if (mask & ram[0x2015]) break;
		seg++;
	}
	ram[0x2153] = seg;
	return seg;
}
static void st32(uint8_t *ram, uint16_t a, uint32_t v)
{
	ram[a]=(uint8_t)(v>>24); ram[a+1]=(uint8_t)(v>>16); ram[a+2]=(uint8_t)(v>>8); ram[a+3]=(uint8_t)v;
}
/* FE:9702(+8997): 세그먼트 bounds(214b base, 2147 len)를 f0a3 레코드에서 적재.
 * 8997 이 len 에서 2150*2 를 뺀다. f09d!=0xB5 또는 f09e<=seg 면 실패(1). */
static uint8_t bounds_9702(const uint8_t *prog, uint8_t *ram, uint8_t seg)
{
	if (prog[0x50000u + 0xF09Du] != 0xB5) return 1;
	if (prog[0x50000u + 0xF09Eu] <= seg)  return 1;
	uint32_t base = pf_u32(prog, 0xF0A3u + (unsigned)seg*12);
	uint32_t len  = pf_u32(prog, 0xF0A3u + (unsigned)seg*12 + 4);
	st32(ram, 0x214B, base);
	uint8_t v2150 = prog[0x50000u + (((unsigned)(seg*12) - 0xF5Fu) & 0xFFFFu)];
	ram[0x214F] = prog[0x50000u + (((unsigned)(seg*12) - 0xF60u) & 0xFFFFu)];
	if (v2150 < 2) v2150 = 2;
	ram[0x2150] = v2150;
	st32(ram, 0x2147, len - (uint32_t)v2150 * 2);   /* 8997: len -= 2150*2 */
	return 0;
}

/* FE:9415 34(RequestDownload): [addr(3), 0, size(3)] 를 받아 허용 구역·앱 범위에 대조하고
 * 다운로드를 무장(201e=1, 쓸주소·크기 저장). 성공 응답 [74 F9]. 실제 전송/쓰기는 36(블롭). */
static void h_34(const uint8_t *prog, uint8_t *ram, uint16_t msg)
{
	if (ram[0x2015] == 0)  { ram[0x2042]=0x22; ram[0x2041]=1; return; }
	if (ram[msg+3] != 0)   { ram[0x2042]=0x22; ram[0x2041]=1; return; }
	uint32_t addr = ((uint32_t)ram[msg]<<16)   | ((uint32_t)ram[msg+1]<<8) | ram[msg+2];
	uint32_t size = ((uint32_t)ram[msg+4]<<16) | ((uint32_t)ram[msg+5]<<8) | ram[msg+6];
	w16(ram,0x2016,(uint16_t)(addr>>16)); w16(ram,0x2018,(uint16_t)addr);
	w16(ram,0x201A,(uint16_t)(size>>16)); w16(ram,0x201C,(uint16_t)size);

	int cnt = prog[0x50000u + 0xF062u];
	const uint8_t *tbl = prog + 0x50000u + 0xEFA2u;
	int r = region_8f2b(prog, addr);
	uint8_t oor = 0;          /* 12,SP: 범위초과 플래그 */
	uint32_t adjust = 0;      /* 13:15,SP */
	if (r < 0) {
		oor = 1;
	} else {
		uint32_t base = addr, rem = size;
		uint32_t span = rd32(tbl + r*8 + 4) - base + 1;   /* efa6[r] 끝 - addr + 1 */
		for (;;) {
			if (r >= cnt) break;
			if (rem > span) {
				rem -= span; r++;
				if (r >= cnt) break;
				base = rd32(tbl + r*8);                   /* efa2[r] start */
				span = rd32(tbl + r*8 + 4) - base + 1;
			} else break;
		}
		if (r < 0 || r >= cnt) oor = 1;
		else adjust = base - addr;                        /* 9513: 마지막 구역 base - addr */
	}

	uint8_t seg = seg_99e2(prog, ram);
	if (!oor) oor = bounds_9702(prog, ram, seg);
	if (oor)  { ram[0x2042]=0x40; ram[0x2041]=1; return; }

	uint32_t app_base = rd32(&ram[0x214B]);
	uint32_t app_len  = rd32(&ram[0x2147]);
	if (addr < app_base)                            { ram[0x2042]=0x40; ram[0x2041]=1; return; }
	if (addr + size + adjust > app_base + app_len)  { ram[0x2042]=0x40; ram[0x2041]=1; return; }

	ram[0x201E] = 1;
	st32(ram, 0x201F, addr);        /* 쓸 주소 201f:2022 */
	st32(ram, 0x2023, size);        /* 크기 2023:2026 */
	ram[msg] = 0xF9;                /* 응답 데이터 */
	ram[0x2015] &= (uint8_t)~prog[0x50000u + 0xA58Bu + seg];  /* 세그먼트 비트 소거 */
	w16(ram, 0x203E, 1); ram[0x2041] = 1;    /* 긍정 [74 F9] */
}

/* 조립된 요청 하나를 분배·처리. 응답 길이 반환(0=없음). */
uint8_t boot_diag_request(const uint8_t *prog, const uint8_t *df, uint8_t *ram, const uint8_t *req, uint8_t reqlen, uint8_t *resp)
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
		case 0x10: h_10(prog, ram, msg); break;
		case 0x11: h_11(ram, msg); break;
		case 0x21: h_21(ram); break;
		case 0x23: h_23(prog, ram, msg); break;
		case 0x1A: h_1a(prog, df, ram, msg); break;
		case 0x3B: h_3b(ram, msg, hlen); break;
		case 0x31: h_31(ram, msg, hlen); break;
		case 0x20: h_20(ram, hlen); break;
		case 0x28: h_28(ram, msg, hlen); break;
		case 0x29: h_29(ram, msg, hlen); break;
		case 0x34: h_34(prog, ram, msg); break;
		/* 36/37(TransferData/TransferExit)의 본체(95E2/962E)는 P-Flash 프로그램/검증이
		 * 암호화 실행 블롭(e367 복호·실행)에 의존 → 보이는 로직만 이식하는 범위 밖(미이식).
		 * 도달 가능한 상태(다운로드 미진행)는 prevalidate(9AE5)가 NRC 0x22 로 막아 둠. */
		default:   ram[0x2042] = 0x11; ram[0x2041] = 1; break;
		}
		/* 성공(2041!=2, 2042==0)이면 2154 에 행[8] 비트 세움 */
		if (ram[0x2041] != 2 && ram[0x2042] == 0) {
			ram[0x2154] |= row[8];
			ram[0x2155] |= row[9];
		}
	}

	/* FE:8E1D 응답 틀(단일프레임) */
	uint8_t rlen;
	if (ram[0x2042] != 0) {                  /* 부정: 7F SID NRC */
		resp[0] = 0x7F; resp[1] = sid; resp[2] = ram[0x2042];
		rlen = 3;
	} else if (ram[0x2041] == 1) {            /* 긍정: SID+0x40 + 데이터(203E) */
		uint16_t dlen = r16(ram, 0x203E);
		ram[MSGBUF] = (uint8_t)(ram[MSGBUF] + 0x40);
		rlen = (uint8_t)(dlen + 1);
		for (uint8_t i = 0; i < rlen; i++) resp[i] = ram[MSGBUF + i];
	} else {
		rlen = 0;                             /* 응답 없음 */
	}

	/* 사후처리(row[0x10]): 긍정 응답일 때만. 세션/리셋 상태 반영 */
	if (ram[0x2042] == 0) {
		if (sid == 0x10) session_switch_968a(ram);              /* 968A */
		else if (sid == 0x11 && ram[0x2041] == 1) soft_reset_9a83(ram); /* 96ED→9A83 */
	}
	return rlen;
}
