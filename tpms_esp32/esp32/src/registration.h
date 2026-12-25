#pragma once
#include "config.h"
#include "tpms.h"
#include <stdbool.h>

void     reg_begin(void);                      // NVS에서 매핑 로드
wheel_t  reg_lookup(uint32_t id);              // ID → 바퀴(없으면 WHEEL_UNKNOWN)
void     reg_assign(uint32_t id, wheel_t w);   // 수동 지정/수정 + NVS 저장
void     reg_clear(uint32_t id);               // 해당 ID 바퀴 지정 해제 + NVS
void     reg_feed(const tpms_reading_t *r);    // 자동학습 + 공기압변화 감지(학습모드)
void     reg_learn_mode(bool on);              // 공기압 빼기 등록 모드 on/off
uint32_t reg_last_changed_id(void);            // 학습모드 중 압력이 크게 변한 ID(0=없음)
