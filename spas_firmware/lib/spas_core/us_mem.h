/* 초음파 모듈 RAM·ROM (원본 주소 그대로) — us_*.c 가 같이 쓴다. 자세한 뜻은 notes/us_map.md
 *
 * 원본은 기록·센서·구역 구조체를 16비트 주소로 서로 가리킨다. 그 뜻을 그대로 두려고 RAM 을 원본 주소의 바이트 블록으로 둔다.
 * 16비트 값은 큰 끝(big-endian)이다. 4000 이상은 ROM(P-Flash FD 쪽) 표다. 다른 모듈이 읽는 결과도 이 주소·형식 그대로다.
 */
#ifndef SPAS_US_MEM_H
#define SPAS_US_MEM_H

#include <stdint.h>

/* X(시작, 바이트 수, 이름) */
#define US_RAM_LIST(X) \
	X(100E, 0x26, echo)   /* 처리 중인 센서의 에코 100E–1021, 구동·측정 인터럽트 1022–1032 */ \
	X(103E, 0x14, dtc)    /* 센서 10개의 고장 비트: 103E 판정한 비트, 1048 고장 비트 */ \
	X(1052, 6, grp)       /* 1052 측정 차례 종류, 1053 지금 상태, 1054 거리, 1055 앞 패턴, 1056 패턴 주소 */ \
	X(1104, 0x15, near)   /* 처음 값이 있는 표: 구역 21개 → 249F 번호. 쓰는 곳이 없다 */ \
	X(1120, 15, tri)      /* 이웃 센서 차이로 구한 자리 5벌 × 3 */ \
	X(12D2, 0x3C, prof)   /* 앞(12D2)·뒤(12F0) 줄맞춤 계수 */ \
	X(15A2, 0x2BE, main)  /* 상태·사양·패턴·기록. 15A2–185F */ \
	X(1C28, 0x3D8, sens)  /* 센서 36개의 에코 추적. 1C28–1FFF */ \
	X(2000, 0x34, side)   /* 앞·뒤 줄 상태 2000 2010, 2020–2033 */ \
	X(2040, 0x8E, dist)   /* 2042 마지막 잡음 거리, 208E 센서 거리 32개. 2040–20CD */ \
	X(2444, 0x28C, zone)  /* 구역 거리. 2444–26CF */ \
	X(348A, 0x24, flat)   /* 줄맞춤 판정 뒤(348A)·앞(349C) */ \
	X(356E, 0x2E, drv)    /* 구동 상태 356E–3581, 선 검사 결과 3582–3599, 기동 명령 자리 359A */ \
	X(35B0, 0x15, seq)    /* 측정 차례 */

typedef struct {
#define X(a, n, name) uint8_t name[n];
	US_RAM_LIST(X)
#undef X
} us_ram_t;
extern us_ram_t us_ram;

#define US_ROM1_LO 0x679Bu
#define US_ROM1_HI 0x6FA4u
#define US_ROM2_LO 0x781Du
#define US_ROM2_HI 0x7A21u
#define US_ROM3_LO 0x7C95u
#define US_ROM3_HI 0x7CA7u
extern const uint8_t us_rom1[US_ROM1_HI - US_ROM1_LO];
extern const uint8_t us_rom2[US_ROM2_HI - US_ROM2_LO];
extern const uint8_t us_rom3[US_ROM3_HI - US_ROM3_LO];

uint8_t *us_far(uint16_t a);          /* 목록 밖 주소: 버리는 칸 (원본이라면 다른 모듈 RAM·레지스터) */
extern unsigned us_far_n;             /* 목록 밖을 건드린 수 (시험용) */

static inline uint8_t *um(uint16_t a)
{
#define X(b, n, name) if (a >= 0x##b && a < 0x##b + (n)) return &us_ram.name[a - 0x##b];
	US_RAM_LIST(X)
#undef X
	return us_far(a);
}
static inline int us_has(uint16_t a)   /* 초음파 RAM 인가 */
{
#define X(b, n, name) if (a >= 0x##b && a < 0x##b + (n)) return 1;
	US_RAM_LIST(X)
#undef X
	return 0;
}
static inline uint8_t ub(uint16_t a)
{
	if (a >= US_ROM1_LO && a < US_ROM1_HI) return us_rom1[a - US_ROM1_LO];
	if (a >= US_ROM2_LO && a < US_ROM2_HI) return us_rom2[a - US_ROM2_LO];
	if (a >= US_ROM3_LO && a < US_ROM3_HI) return us_rom3[a - US_ROM3_LO];
	return *um(a);
}
static inline uint16_t uw(uint16_t a) { return (uint16_t)(ub(a) << 8 | ub((uint16_t)(a + 1u))); }
static inline void sb(uint16_t a, uint8_t v) { *um(a) = v; }
static inline void sw(uint16_t a, uint16_t v) { *um(a) = (uint8_t)(v >> 8); *um((uint16_t)(a + 1u)) = (uint8_t)v; }
static inline void bset(uint16_t a, uint8_t m) { *um(a) |= m; }
static inline void bclr(uint16_t a, uint8_t m) { *um(a) &= (uint8_t)~m; }
/* 비트 묶음 m 만 v 로 바꾼다 (원본은 지우고 다시 켜는 두 명령) */
static inline void bput(uint16_t a, uint8_t m, uint8_t v) { *um(a) = (uint8_t)((*um(a) & (uint8_t)~m) | (v & m)); }
#define AT(a, i) ((uint16_t)((a) + (i)))

/* ---- 처리 중인 센서 하나 (F0:87A3 가 채운다) */
#define E_ID    0x100Eu    /* 센서 번호 0–23h: 0–F 뒷줄, 10–1F 앞줄, 20–23 줄 끝에서 끝까지 듣는 자리 */
#define E_BUF   0x100Fu    /* 에코 시작 거리 8칸, 가까운 순 */
#define E_CNT   0x1017u
#define E_W0    0x1018u    /* 첫 에코 폭 */
#define E_W1    0x1019u
#define E_W2    0x101Au
#define E_RING  0x101Bu    /* 꼬리 울림이라 본 첫 에코 */
#define E_NOISE 0x101Cu    /* → 2042 + 센서 */
#define E_FLG   0x101Eu    /* b0 다른 센서가 쏜 소리를 듣는 자리(교차), b1 두 번째 줄(10–) */
#define E_ROW   0x101Fu    /* → 2000 / 2010 */
#define E_DIV   0x1021u    /* 이동 허용을 나누는 수 */
/* ---- 인터럽트 */
#define T_LIMIT 0x1022u    /* 측정 창 길이 (TCNT) */
#define T_OUT   0x1024u    /* 마지막으로 켠 구동 비트 */
#define T_SLOT  0x1026u    /* 쏘는 중인 기록 0–2 */
#define T_SENSE 0x1027u    /* 듣는 센서 비트 */
#define T_DRIVE 0x1029u    /* 쏘는 센서 비트 */
#define T_GAP   0x102Bu    /* 측정 창 (기록 +2) */
#define T_WIN   0x102Cu    /* 기록 +1. 0 이면 캡처를 버린다 */
#define T_PAT   0x102Du
#define T_T0    0x102Eu    /* 측정 시작 TCNT */
#define T_STEP  0x1030u
#define T_W     0x1031u
#define T_D     0x1032u
/* ---- 측정 상태 기계 */
#define G_KIND  0x1052u
#define G_NOW   0x1053u
#define G_DIST  0x1054u
#define G_LAST  0x1055u
#define G_PAT   0x1056u
/* ---- 켜기·모드 (E4) */
#define M_IN_LOCK 0x15A2u
#define M_DIR_F 0x15A3u
#define M_DIR_R 0x15A4u
#define M_VOLT  0x15A5u    /* 1 전압 이상 */
#define M_WAIT  0x15A6u
#define M_VSTAT 0x15A7u    /* 3 전압 이상, 4 정상 (E4:881A) */
#define M_SPEED 0x15A9u
#define M_RANGE 0x15AAu    /* 거리 묶음 0–4 */
#define M_FRONT 0x15B6u    /* 15B6 모드, 15B7 앞 요청, 15B8 요청. +0B 가 다른 줄 */
#define M_REAR  0x15C1u
#define M_KMH   0x15C4u
#define M_READY 0x15C6u    /* b0 전압 정상, b1 사양 읽음 */
#define M_SEL   0x1836u    /* 측정 상태 기계 (E5:8000) */
#define M_ACT   0x1837u    /* b0 b2 뒷줄, b1 b3 앞줄, b4 준비 */
#define M_FLAG  0x1838u
#define M_TEST  0x1839u    /* 쓰는 곳이 없다: 늘 0 */
/* ---- 기록과 패턴 */
#define REC(n)  ((uint16_t)(0x1761u + 0x47u * (n)))     /* 0 상태(80 준비 40 측정 중 | 패턴) 1–2 창, t0 3 쏨 5 들음 7 + 8×ch 캡처 */
#define PAT(n)  ((uint16_t)(0x16E3u + 0x12u * (n)))     /* 0 2 4 구동 6 들음 8 PORTB 9–C 뒷줄 센서 D–10 앞줄 센서 11 묶음 */
#define FOE(i)  ((uint16_t)(0x1CC5u + 0xBu * (i)))      /* 센서 i 의 추적 (다른 줄이 쏠 때) */
#define TRK(i)  ((uint16_t)(0x1E51u + 0xBu * (i)))      /* 센서 i 의 추적: 0–4 앞 에코 5 고른 것 6 가까운 거리 8 지난 시간 9 새로 고름 A 상태 */
#define DIST(i) ((uint16_t)(0x208Eu + 2u * (i)))        /* 센서 거리 cm, FFFF 없음 */
#define SPECW(i) ((uint16_t)(0x6EA7u + 2u * (i)))       /* 교차 센서면 간격 사양 값의 주소, 아니면 0 */

#endif
