/* 주차(SPAS) 상태 기계의 RAM (원본 주소 그대로) — park_*.c 와 탐지·조향(pd_ st_ geo_)이 같이 쓴다. 뜻은 notes/spas_sm_map.md
 *
 * pas_mem.h 와 같은 방식이다: 원본 주소의 바이트 블록, 16비트 값은 큰 끝. 8000 이상은 글로벌 RAM 0F:xxxx.
 * 탐지·조향 모듈의 RAM(mod_ram.h)도 여기 kb·kw·ksb·ksw 로 읽고 쓴다.
 */
#ifndef SPAS_PARK_MEM_H
#define SPAS_PARK_MEM_H

#include <stdint.h>

#include "geo_math.h"
#include "mod_ram.h"

/* X(시작, 바이트 수, 이름) */
#define PARK_RAM_LIST(X) \
	X(1086, 2, hold)      /* 앞뒤 가까움 표시(AC56 b0 b1)를 붙잡는 세기. 리셋 뒤에도 남는다 */ \
	X(1176, 3, look)      /* 사양 부호 받아들이기 (F4:9BC7): 단계·428 있음·기다림 */ \
	X(117A, 7, sel)       /* 117A–117E 바퀴 펄스 멈춤 (F4:9B4E) · 117F 1180 부호 바꾸기 단계와 답 */ \
	X(1189, 1, hmi1)      /* 말을 505 로 내는 횟수 (F4:BECB) */ \
	X(12C6, 12, lim)      /* 멈춤 판정 기준값 12개 (F8:9685 가 받아 둔다) */ \
	X(1332, 4, test)      /* 조향 시험(3B E1): 1332 깃발 1333 단계 1334 낼 각도 */ \
	X(2388, 16, out)      /* 화면으로 넘기는 값 16개 (F4:BD65 가 2ABB 로 옮긴다) */ \
	X(2A46, 3, code)      /* 지금 사양 부호 (F4:9BC7) */ \
	X(3388, 14, sw)       /* 스위치 (F8:80E2 82E9) */ \
	X(3400, 0x2F, stop)   /* 조향 진행과 멈춤 까닭 (F8:941F–9790) */ \
	X(35A8, 7, link)      /* MDPS 와 주고받는 단계 (F9:A027) */ \
	X(AC47, 0x1A, mode)   /* 모드 상태 기계 (F1) */ \
	X(AC61, 4, turn)      /* F2 회전 반경 사양과 준비 표시 AC64 */ \
	X(BB58, 9, way)       /* 주차 종류·차속·시간 (F7:B7CD–BFA3) */ \
	X(BB74, 5, lnk)       /* F9: BB74 준비, BB75 사양, BB76, BB77 멈춤 까닭, BB78 조향 허락 */

typedef struct {
#define X(a, n, name) uint8_t name[n];
	PARK_RAM_LIST(X)
#undef X
} park_ram_t;
extern park_ram_t park_ram;

uint8_t *park_find(uint16_t a);       /* 실행 때 정해지는 주소. 목록에 없으면 0 */
uint8_t *park_none(uint16_t a);       /* RAM 에 든 주소가 가리키는 곳: ROM 표와 NV 영상까지. 어디에도 없으면 BGND 표시를 남긴다 */
uint16_t km_at(const uint8_t *p);     /* km 의 반대: 저장 위치 → 원본 주소. RAM 에 포인터를 적어 둘 때 쓴다 */

uint8_t *km_off(const uint8_t *p, int off);   /* p 에서 off 떨어진 원본 주소의 저장 위치. 원본이 색인으로 구역 밖까지 읽는 자리에 쓴다. C 에 없는 곳이면 0 이 든 자리 */

/* 원본 주소 → 저장 위치. 주소가 상수면 컴파일할 때 정해진다 */
static inline __attribute__((always_inline)) uint8_t *km(uint16_t a)
{
	if (__builtin_constant_p(a)) {
#define X(b, n, name) if (a >= 0x##b && a < 0x##b + (n)) return &park_ram.name[a - 0x##b];
		PARK_RAM_LIST(X)
#undef X
#define X(b, n) if (a >= 0x##b && a < 0x##b + (n)) return &mod_ram.r##b[a - 0x##b];
		MOD_RAM_LIST(X)
#undef X
	}
	return park_none(a);
}
/* 16·32비트 값은 큰 끝이다. 한 값이 두 구역에 걸치는 일은 없다 */
static inline uint8_t kb(uint16_t a) { return *km(a); }
static inline uint16_t kw(uint16_t a) { return b16(km(a)); }
static inline int32_t kl(uint16_t a) { return b32(km(a)); }
static inline void ksb(uint16_t a, uint8_t v) { *km(a) = v; }
static inline void ksw(uint16_t a, uint16_t v) { b16s(km(a), v); }
static inline void ksl(uint16_t a, int32_t v) { b32s(km(a), v); }
static inline void kset(uint16_t a, uint8_t m) { *km(a) |= m; }
static inline void kclr(uint16_t a, uint8_t m) { *km(a) &= (uint8_t)~m; }
static inline void kput(uint16_t a, uint8_t m, int on) { if (on) kset(a, m); else kclr(a, m); }

/* ---- 모드 (F1) */
#define K_STEER  0xAC47u    /* 1 = 이어 하기 부탁(F5:9FB4)을 이미 냈다 */
#define K_SCREEN 0xAC48u    /* 화면 부호: 모드 그대로, 0B 는 19–1B, 0C 는 1D–1F (F1:8339) */
#define K_AXIS   0xAC49u    /* 어느 쪽 거리를 보는가: 0 평행, 1 직각 */
#define K_MOVE   0xAC4Au    /* 직각의 방향 1 2, 그 밖 0. 평행은 3 */
#define K_PICK   0xAC4Bu    /* 고른 주차 종류: 3 4 (1 2 는 BGND) */
#define K_PRESS  0xAC4Cu    /* 스위치를 누른 차례: 1 → 3, 2 → 4 */
#define K_TURNR  0xAC4Du    /* 방향지시등의 앞 값 */
#define K_TURNL  0xAC4Eu
#define K_GUIDE  0xAC4Fu    /* 전진·후진 안내: 0 없음 1 전진 2 후진 */
#define K_TRY    0xAC50u    /* 조향이 안 잡힐 때 다시 시작한 횟수 (1–0A) */
#define K_TRYT   0xAC51u
#define K_WHY    0xAC52u    /* 멈춘 까닭 번호 */
#define K_SAY    0xAC53u    /* 알릴 말 번호: 모드가 바뀔 때 [238F] 로 간다 */
#define K_FAULT  0xAC54u    /* 1 = 고장(DEM 마스크 b12) */
#define K_F55    0xAC55u    /* b0 길을 버렸다 b1 b3 b4 b5 사양·쓰지 않음 b6 P 단(사양 [1371] = 1) b7 다시 알림 */
#define K_F56    0xAC56u    /* b0 b1 가까움(뒷줄·앞줄) b2 안내 켬 b3 목표를 지났다 b4 b5 PAS 켜짐 b6 앞뒤 모두 30 cm 안 */
#define K_F57    0xAC57u    /* b0 b1 방향지시등 b2 차속이 한 번 넘었다 */
#define K_F58    0xAC58u    /* b0 ESC 가 끼어듦 b1 b2 켤 수 없음 b3 멈춤 b4 조향 끝 b5 b6 MDPS 준비 b7 조향 되는 중 */
#define K_F59    0xAC59u    /* b0 b1 찾기 차속 안 b2 PAS 차속 안 b3 섰다 b4 탐지 쪽 정상 b5 b6 조향을 기다림 b7 모드 4 5 0B */
#define K_F5A    0xAC5Au    /* b0 끝냄 b1 자리 찾음 b2 b1 의 앞 값 b3 조향 켜짐 b4 찾는 쪽(1 오른쪽) b5 b7 짧게 한 번 */
#define K_F5B    0xAC5Bu    /* b0 후진(거름) b1 4F1 고장 b2 b4 PAS 스위치 b3 스위치 길게 b5 b6 스위치로 켜기 b7 후진 */
#define K_STAGEC 0xAC5Cu
#define K_STAGE  0xAC5Du    /* 모드 0B 안의 단계 0–2 */
#define K_PREV   0xAC5Eu    /* 앞 모드 */
#define K_MODE   0xAC5Fu    /* 모드 0–0B */
#define K_LAMP   0xAC60u    /* 1 = 전압·내부·스위치·통신 고장(DEM 마스크 b13). 모드 4 에서 SPAS 표시등을 끈다 */
/* ---- 화면으로 (2388–2397) */
#define O_ACTIVE 0x2388u    /* 1 = 주차 화면을 띄운다 */
#define O_SAY    0x238Fu    /* 말 번호 */
/* ---- 주차 종류와 시간 (F7) */
#define W_KIND   0xBB58u    /* 0 없음, 2 4 평행, 3 5 직각. 이 펌웨어는 2 만 고른다 */
#define W_SPEED  0xBB59u    /* 차속 (1F1) */
#define W_STOPT  0xBB5Bu    /* 멈춘 뒤 센다 */
#define W_ALLT   0xBB5Du    /* 조향을 시작한 뒤 센다 */
#define W_F5F    0xBB5Fu
#define W_F60    0xBB60u    /* b0 찾는 쪽 b3 b4 세는 중 */
/* ---- 조향 진행 (F8) */
#define S_STEP   0x342Eu    /* 0 쉼 1 준비 2 조향 중 3 끝 */
#define S_WHY    0x342Du    /* 끝난 까닭 */
#define S_KIND   0x342Cu
/* ---- MDPS 와 주고받기 (F9) */
#define L_STEP   0x35ABu
#define L_SUB    0x35AAu
#define L_TMR    0x35A9u
#define L_WHY    0xBB77u
#define L_GO     0xBB78u    /* 1 = 조향 허락 */

#endif
