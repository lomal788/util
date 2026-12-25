#pragma once
#include "tpms.h"

void can_begin(void);                              // TWAI 시작 (2단계)
void can_emit_tpms(const tpms_reading_t wheels[4]); // 순정 계기판으로 송신 (2단계)
