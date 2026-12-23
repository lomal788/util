/* 부트로더 진단 디스패처 뼈대 — 서비스 표(FE:A58D)·SID 검색(FE:9B68)·사전검사(FE:9AE5).
 *
 * 서비스 표: 22바이트 행, FF 행이 끝. 행 구조(디스패처 9B9E 가 쓰는 오프셋):
 *   [0]   SID
 *   [1]   세션 마스크 (2146 과 AND, 0 이면 그 세션에서 서비스 금지)
 *   [2-3] 길이 규칙: bit15=1 이면 정확(하위15=요청길이-1), 0 이면 최소(요청길이-1 ≥ 값)
 *   [4-5] 요구 세션 플래그 값, [6-7] 세션 마스크 (2154 과 AND 한 값이 [4-5] 와 같아야 허용)
 *   [8-9] 성공 시 2154 에 세울 비트
 *   [a-d] 사전검사 함수(9044 없음 / 9046 프로그래밍 세션 요구)
 *   [e-11] 핸들러 함수, [12-15] 사후처리(968A 세션전환 / 96ED 리셋 / 967F 34성공 / 967E 없음)
 * 주소는 부트로더 고정창(program + 0x50000 + 지역주소)로 읽는다(boot.c 와 같은 방식).
 */
#include "boot.h"

#define SVC_LOCAL 0xA58Du          /* FE:A58D */
#define SVC_STRIDE 0x16            /* 22바이트 */

static const uint8_t *svc_row(const uint8_t *prog, int idx)
{
	return prog + 0x50000u + SVC_LOCAL + (unsigned)idx * SVC_STRIDE;
}

static uint16_t d16(const uint8_t *p) { return (uint16_t)(p[0] << 8 | p[1]); }
static uint16_t r16(const uint8_t *r, uint16_t a) { return (uint16_t)(r[a] << 8 | r[a + 1]); }
static void dnrc(uint8_t *ram, uint8_t code) { ram[0x2042] = code; ram[0x2041] = 1; }

/* FE:9B68 — SID 로 행 번호를 찾는다. 일치 SID 또는 FF(끝) 행의 번호. */
int boot_service_row(const uint8_t *prog, uint8_t sid)
{
	for (int i = 0;; i++) {
		uint8_t s = svc_row(prog, i)[0];
		if (s == 0xFF || s == sid) return i;
	}
}

/* FE:9AE5 — 행의 세션·길이·세션플래그 검사. 통과면 0, 아니면 1(NRC 를 2042 에).
 * ram 은 지역주소 색인. 2146(세션), 2154/2155(플래그), 216A(요청길이-1) 를 읽는다. */
uint8_t boot_prevalidate(const uint8_t *prog, uint8_t *ram, int idx)
{
	const uint8_t *r = svc_row(prog, idx);

	if ((r[1] & ram[0x2146]) == 0) { dnrc(ram, 0x80); return 1; }   /* 세션에서 금지 */

	uint16_t lenspec = d16(&r[2]);
	uint16_t la = r16(ram, 0x216A);
	if (lenspec & 0x8000) { if ((uint16_t)(la | 0x8000) != lenspec) { dnrc(ram, 0x79); return 1; } }
	else                  { if (la < lenspec)                      { dnrc(ram, 0x79); return 1; } }

	uint16_t mask = d16(&r[6]), req = d16(&r[4]), cur = r16(ram, 0x2154);
	if ((uint16_t)(mask & cur) != req) {
		if (!(r[5] & 0x02))           dnrc(ram, 0x22);   /* 요구값 bit1 없음 */
		else if (ram[0x2155] & 0x02)  dnrc(ram, 0x22);   /* 이미 풀림 */
		else                          dnrc(ram, 0x33);   /* 잠김 */
		return 1;
	}
	return 0;
}
