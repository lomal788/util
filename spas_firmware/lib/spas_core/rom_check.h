/* 프로그램 ROM 자기 검사 (원본 F9:8E09 와 합 FF:CFE7). 스케줄러 슬롯 19 가 부른다 */
#ifndef SPAS_ROM_CHECK_H
#define SPAS_ROM_CHECK_H

#include <stdint.h>

#define ROM_CHUNK 0x400u          /* 한 번에 읽는 바이트 */

uint8_t rom_check_step(void);     /* F9:8E09  조각 하나. 1 = 한 바퀴 다 봤다([355B] 0 아니면 틀림) */
void rom_check_sum(uint8_t *sum, const uint8_t *p, uint16_t n);   /* FF:CFE7 의 계산: 바이트마다 왼쪽으로 1비트 돌리고 XOR */

#endif
