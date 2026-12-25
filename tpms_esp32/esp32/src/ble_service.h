#pragma once
#include "tpms.h"

void ble_begin(void);
void ble_notify(const tpms_reading_t wheels[4]);   // 4바퀴 압력/온도 알림
