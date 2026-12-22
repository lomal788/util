/* 전압 판정·PAS 모드·PAS 경고 모듈의 RAM (원본 주소 그대로) — pwr.c, pas_mode.c, pas_warn.c 가 같이 쓴다. 뜻은 notes/pas_map.md
 *
 * us_mem.h 와 같은 방식이다: 원본 주소의 바이트 블록, 16비트 값은 큰 끝. 8000 이상은 글로벌 RAM 0F:xxxx.
 */
#ifndef SPAS_PAS_MEM_H
#define SPAS_PAS_MEM_H

#include <stdint.h>

/* X(시작, 바이트 수, 이름) */
#define PAS_RAM_LIST(X) \
	X(1182, 7, warn)      /* 1182 다시 읽기 표시, 1183 소리를 직접 냄, 1184 CAN 소리 확인, 1185, 1186 1187 센서 거리 없음, 1188 마지막 HMI 부호 */ \
	X(11A0, 1, wait)      /* F5:A70C 기다림 표시 */ \
	X(1312, 1, pwr1)      /* F9:8266 첫 번째 뒤 */ \
	X(1336, 5, lim)       /* 경고 거리 cm 4단과 133A (NV +336–33A) */ \
	X(133C, 1, lamp0)     /* 표시등 구동부 */ \
	X(1382, 8, led)       /* 표시등 두 개(+0 PAS +1 SPAS)의 까닭: 1382 고장, 1384 시험, 1386 켜짐, 1388 부트 */ \
	X(2A9C, 0x2F, sound)  /* 2A9C 뒷줄 2AA8 앞줄 거리 6개씩, 2AB4–2AB9 소리·경고 요청, 2ABA–2ACA HMI 쪽 상태 */ \
	X(2CBA, 0x2C, mode)   /* PAS 모드 상태 기계 (F5:A639–B28C) */ \
	X(2E24, 0x13, adc)    /* 2E24 읽음 2E25 끝남 2E26 멈춤, 2E27–2E36 변환값 AN15–AN0 */ \
	X(34FA, 0x11, pwr)    /* 34FA–34FD 전압·전원 상태, 34FE–3501, 3502–350A 표시·전달 값 */ \
	X(35F4, 0x1B, lvl)    /* 경고 단계 35F4–35F6, 칸마다 단계 35F7–360E */ \
	X(3610, 14, lamp)     /* 표시등 구동부 3610–361D. 3610 전원 전압으로 정한 위 문턱, 361D 361C 가 낼 모양 */ \
	X(AE91, 0x22, tone)   /* 소리 시간 AEA2–AEAC, 깃발 AEB0 AEB1 */

typedef struct {
#define X(a, n, name) uint8_t name[n];
	PAS_RAM_LIST(X)
#undef X
} pas_ram_t;
extern pas_ram_t pas_ram;

uint8_t *pas_none(uint16_t a);        /* 목록에 없는 주소: 옮긴 코드의 잘못이라 BGND 표시를 남긴다 */

static inline uint8_t *pm(uint16_t a)
{
#define X(b, n, name) if (a >= 0x##b && a < 0x##b + (n)) return &pas_ram.name[a - 0x##b];
	PAS_RAM_LIST(X)
#undef X
	return pas_none(a);
}
static inline uint8_t pb(uint16_t a) { return *pm(a); }
static inline uint16_t pw(uint16_t a) { return (uint16_t)(*pm(a) << 8 | *pm((uint16_t)(a + 1u))); }
static inline void psb(uint16_t a, uint8_t v) { *pm(a) = v; }
static inline void psw(uint16_t a, uint16_t v) { *pm(a) = (uint8_t)(v >> 8); *pm((uint16_t)(a + 1u)) = (uint8_t)v; }
static inline void pset(uint16_t a, uint8_t m) { *pm(a) |= m; }
static inline void pclr(uint16_t a, uint8_t m) { *pm(a) &= (uint8_t)~m; }

/* ---- 전압·전원 (F9:8120–8426) */
#define V_VOLT  0x34FAu    /* 0 낮음 1 아래쪽 2 정상 (AN2) */
#define V_POWER 0x34FBu    /* 0 꺼짐 1 낮음 2 정상 3 높음 4 너무 높음 (AN0) */
#define V_AN2   0x34FCu    /* 변환값 + 6 */
#define V_AN0   0x34FDu
#define V_OFF   0x34FEu    /* 전원이 꺼져 요청을 모두 끈 상태 */
#define V_OK    0x34FFu    /* F4:A393 = 늘 1 */
#define V_PREV  0x3500u    /* 슬롯 1 이 옮겨 둔 전원 상태 */
#define V_SEEN  0x3501u    /* 공통이 옮겨 둔 전원 상태 */
/* ---- PAS 모드 (F5) */
#define P_NVST  0x2CCEu    /* 켠 횟수 [2CCF] 갱신 단계 */
#define P_NVCNT 0x2CCFu
#define P_PREV  0x2CD0u    /* 앞 모드 */
#define P_MODE  0x2CD1u    /* 지금 모드: 0 시작 전 1 꺼짐 2 대기(후진 중에 꺼짐) 3 켜짐 4 고장 */
#define P_LAST  0x2CD2u
#define P_WANT  0x2CD3u    /* 갈 모드 0–3 */
#define P_PWR   0x2CD5u    /* 전원 상태 (34FB) */
#define P_KEY   0x2CD6u    /* 켜진 까닭: 1 후진 2 스위치 */
#define P_WARN  0x2CD8u    /* 경고 내기 → 2AB9 */
#define P_FAULT 0x2CD9u    /* 앞뒤 센서 모두 고장 */
#define P_REV   0x2CDEu    /* 걸러진 후진 */
#define P_F2    0x2CE2u    /* b0 너무 빠름 */
#define P_F3    0x2CE3u    /* b0 후진 켜짐 b1 후진 끝남 b2 경고 막음(빠름·P) b4 켜기 부탁 b5 느림 b6 모드 바뀜 b7 4F1 센서 끔이 풀림 */
#define P_F4    0x2CE4u    /* b0 후진 b1 4F1 센서 끔 b2 스위치 눌림 b3 눌렀다 뗌 b4 끈 상태 기억 b5 b6 b7 */
#define P_SW    0x2CE5u    /* 스위치 거르기: b7 걸러진 값(1 놓음) b6 놓임 b5 눌림 b0–3 세기 */
#define P_BOOT  0x100Cu    /* 리셋 뒤에도 남기는 모드 표시: C814 처음, A4C2 꺼짐, 281E 후진, 82E1 스위치, A6C8 대기 */
/* ---- 경고 (F4) */
#define W_READ  0x1182u
#define W_REAR  0x2A9Cu    /* 뒷줄 칸 거리 6개 (26BF) */
#define W_FRONT 0x2AA8u    /* 앞줄 칸 거리 6개 (269A) */
#define W_ON    0x2AB9u    /* 1 경고를 낸다 */
#define W_B0    0xAEB0u
#define W_B1    0xAEB1u

#endif
