/* 진단 30 ioControlByLocalId (원본 F6:A1B8, F6:9BD6–9C08, F9:A6FC A746)
 *
 * 요청은 식별자, 제어, (값) 이다. 표에 없는 식별자는 12, 없는 제어나 값은 31, 길이가 안 맞으면 79.
 *   00 출력 시험  00 끄기(길이 2) · 01 상태(2) · 07 값 00/01(3)
 *   01 조향 시험  00 끄기(2) · 01 상태(2) · 07 값 06 = 시작(3)
 * 출력 시험은 [11AA] 에 남는다: 0 꺼짐, 1 = 07 01 로 켬, 2 = 07 00 으로 끔. 01 은 1 일 때만 1 을 답한다.
 * 세션이 바뀔 때마다(S3 시간 초과 포함) diag_io_stop 이 불려 시험이 끝난다.
 * 조향 시험의 상태 [1332][1333] 은 3B E1(각도·시간 표)이 준비하고 F9:A8A4(park_link.c)가 움직인다. 여기서는 읽고 표시만 세운다.
 *
 * 출력 시험은 부저다: snd.c 의 snd_test_on, snd_test_off, snd_test_end.
 */
#ifndef SPAS_DIAG_IO_H
#define SPAS_DIAG_IO_H

#include <stdint.h>

void diag_h_30(uint16_t arg);                 /* F6:A1B8 */
void diag_io_set(uint8_t on);                 /* F6:9BD6  1 = 켜기, 나머지 = 끄기 */
void diag_io_stop(void);                      /* F6:9BF2  시험을 끝내고 출력을 돌려준다 */
uint8_t diag_io_active(void);                 /* F6:9BFA  [11AA] != 0. 원본에서도 부르는 곳이 없다 */
uint8_t up_a6fc(void);                        /* F9:A6FC  조향 시험 상태 0–5 */
uint8_t up_a746(uint8_t v);                   /* F9:A746  조향 시험 시작. 돌려준 값 = NRC, 0 이면 됨 */

#endif
