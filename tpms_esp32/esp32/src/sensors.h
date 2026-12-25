#pragma once
#include "tpms.h"
#include "config.h"

#define SENSORS_MAX 12

// 들린 센서를 ID 기준으로 최신값 유지(검색 목록).
void sensors_upsert(const tpms_reading_t *r, wheel_t w);

// 현재 알려진 센서들을 콜백으로 전달(폰 연결 시 즉시 목록 전송용).
void sensors_replay(void (*cb)(const tpms_reading_t *r, wheel_t w));
