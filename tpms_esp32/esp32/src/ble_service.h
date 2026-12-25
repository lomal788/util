#pragma once
#include "tpms.h"
#include "config.h"

void ble_begin(void);

// 센서 1건의 현재 상태를 폰으로 알림(검색/실시간). w=WHEEL_UNKNOWN 가능.
void ble_notify_sensor(const tpms_reading_t *r, wheel_t w);

// 폰이 연결되는 순간 호출될 콜백(현재 알려진 센서 목록을 즉시 replay 하게).
void ble_set_connect_cb(void (*cb)(void));
