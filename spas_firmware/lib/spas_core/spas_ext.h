/* 여러 모듈이 함께 부르는 자리: 시계와 멈춤
 *
 * 원본 함수를 대신하는 대역은 없다. 아래 함수의 몸통은 spas_ext_stub.c 에 있고, 시험은 그 기록을 원본과 견준다.
 */
#ifndef SPAS_EXT_H
#define SPAS_EXT_H

#include <stdint.h>

#include "cfg.h"        /* E0·E7·E3 사양 값 */
#include "dem.h"        /* F0 진단 이벤트 */
#include "diag_dtc.h"   /* F6 14·17·18, F4:A152 정지 화면, F1 운전 주기 */
#include "diag_sec.h"   /* F6 27 */
#include "diag_io.h"    /* F6 30, F9:A6FC A746 */
#include "diag_id.h"    /* F9·F7·F6 1A·21·3B, F9:A697 */
#include "nv.h"         /* F6 비휘발 저장 */
#include "park.h"       /* F1·F4·F7·F8·F9 주차 상태 기계 */
#include "pas.h"        /* F9·F6·F5·E1·F4 전압, PAS 모드·경고 */

/* ---- 타이머: 원본 TCNT(0044) 16비트. 1 = 2 µs */
uint16_t spas_tcnt(void);
uint16_t spas_tcnt_model(uint16_t v);         /* NV 의 가상 시각 v 를 그대로 돌려준다. 시험이 원본의 TCNT 를 넣어 둔 때만 그 값 */

/* ---- 시험만: 원본의 빈 함수가 받은 값을 적어 둔다. 하는 일은 없다 */
void spas_note(uint32_t gaddr, uint32_t v);

/* ---- 원본 BGND(디버그 정지) 자리. 에뮬레이터는 기록하고 다음 명령으로 간다. 같은 동작을 한다 */
void spas_bgnd(uint32_t gaddr);
/* 원본 제자리 루프 F4:AC99·AC9B (BRA *): 워치독 리셋을 기다린다.
 * 진단은 F4:AC99(ISO-TP 원인 코드), F6:9C23(F6:9C1F 확인 실패), F6:A2E5(11 01), F6:A3CA(85) 에서 멈춘다.
 * spas_hang 은 spas_hang.c 에 있고 돌아오지 않는다. 그 안에서 먼저 spas_hang_enter 를 부른다(PC 는 기록, 시험은 빠져나옴). */
void spas_hang(uint32_t gaddr);
void spas_hang_info(uint32_t gaddr, uint32_t info);   /* info: F4:AC99 은 B(원인 코드), F6:9C1F 는 코드 << 16 | 줄 */
void spas_hang_enter(uint32_t gaddr, uint32_t info);

#endif
