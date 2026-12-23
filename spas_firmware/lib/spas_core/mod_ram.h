/* 주차 공간 탐지(pd_*.c)와 조향 계산(st_*.c, geo_*.c)의 RAM (원본 주소 그대로, 바이트 배열)
 *
 * 읽고 쓰는 것은 park_mem.h 의 kb·kw·ksb·ksw(원본 주소)다. 주소가 8000 이상이면 글로벌 RAM 0F:xxxx, 아니면 로컬 RAM 이다.
 * 구역은 다른 모듈의 C 변수와 겹치지 않는다(can_ram_map.c). 진단 1A·21·3B 가 읽거나 "다시 읽기 표시"(A42A AE86 AEB3 BB44 BB47 BB4C BB61 BB73)를
 * 지우는 자리도 여기 있다: 1 = 사양을 다 읽어 둠, 3B 로 NV 를 바꾸면 0 으로 만들어 그 모듈이 다시 읽게 한다.
 * 뜻은 notes/park_detect_map.md, notes/steer_map.md.
 */
#ifndef SPAS_MOD_RAM_H
#define SPAS_MOD_RAM_H

#include <stdint.h>

#define MOD_RAM_LIST(X) \
	X(1058, 46) /* 직각·평행 사양 (E6 F1) */ \
	X(1088, 124) \
	X(1130, 9) /* 소리 (snd.c) */ \
	X(113A, 1) /* 소리 출력 상태 (snd_drv.c) */ \
	X(113C, 48) \
	X(118C, 20) \
	X(11B6, 64) \
	X(1204, 2) /* 소리 */ \
	X(1206, 192) \
	X(130E, 4) \
	X(1314, 12) \
	X(1322, 16) \
	X(1348, 1) /* E0:865B 가 남기는 값 */ \
	X(138E, 266) \
	X(1860, 446) /* E5 E6 E7 직각 계산. 1860–1863 은 측면 센서 고장 결과 */ \
	X(1A20, 520) \
	X(2398, 172) /* F1 들어가는 길 */ \
	X(26D0, 36) /* 소리 (snd.c) */ \
	X(26F4, 850) \
	X(2BF8, 194) \
	X(2E7E, 144) \
	X(2F12, 1138) /* 탐지 결과 줄 (F7 F6). 2FAA–2FDA 는 소리 구동부 (snd_drv.c) */ \
	X(3396, 106) /* 탐지 판정 (F6 F7) */ \
	X(3430, 90) \
	X(34AE, 72) \
	X(350C, 12) \
	X(3520, 44) \
	X(355C, 17) /* 소리 출력 고장 재기 (F9:912E) */ \
	X(359C, 3) /* NV 에 적을 조향각 보정 (F9:95F0) */ \
	X(35C6, 46) /* F9: 3B E1 이 채우는 시간·각도 표 */ \
	X(361E, 88) \
	X(A000, 3143) /* E7 사양, E1–E2 탐지 표 */ \
	X(AC65, 556) \
	X(AEB3, 22) /* 이어 하기 (F5) */ \
	X(BB37, 33) \
	X(BB61, 19) /* 조향 단계 표시(F8:B516)와 F9:95F0 */

typedef struct {
#define X(a, n) uint8_t r##a[n];
	MOD_RAM_LIST(X)
#undef X
} mod_ram_t;
extern mod_ram_t mod_ram;

#endif
