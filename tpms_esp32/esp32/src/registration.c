// 센서 등록(ID↔바퀴). 공기압 빼기 방식 + NVS 영구 저장.
#include "registration.h"
#include "nvs.h"
#include <math.h>

static const char *NS = "tpms";
static uint32_t s_map[4] = {0, 0, 0, 0};   // s_map[wheel] = id

// 공기압 빼기 학습
static bool     s_learn = false;
#define MAX_CAND 12
static struct { uint32_t id; float last_kPa; bool has; } s_cand[MAX_CAND];
static int      s_ncand = 0;
static uint32_t s_changed = 0;
static const float DELTA_KPA = 15.0f;      // ~0.15bar 변화를 "이 바퀴" 신호로 간주

void reg_begin(void)
{
    nvs_handle_t h;
    if (nvs_open(NS, NVS_READONLY, &h) == ESP_OK) {
        for (int w = 0; w < 4; w++) {
            char k[4] = { 'w', (char)('0' + w), 0, 0 };
            uint32_t v = 0;
            if (nvs_get_u32(h, k, &v) == ESP_OK) s_map[w] = v;
        }
        nvs_close(h);
    }
}

wheel_t reg_lookup(uint32_t id)
{
    for (int w = 0; w < 4; w++) if (s_map[w] == id) return (wheel_t)w;
    return WHEEL_UNKNOWN;
}

void reg_assign(uint32_t id, wheel_t w)
{
    if (w > WHEEL_RR) return;
    s_map[w] = id;
    nvs_handle_t h;
    if (nvs_open(NS, NVS_READWRITE, &h) == ESP_OK) {
        char k[4] = { 'w', (char)('0' + w), 0, 0 };
        nvs_set_u32(h, k, id);
        nvs_commit(h);
        nvs_close(h);
    }
}

void reg_clear(uint32_t id)
{
    nvs_handle_t h;
    bool opened = (nvs_open(NS, NVS_READWRITE, &h) == ESP_OK);
    for (int w = 0; w < 4; w++) {
        if (s_map[w] == id) {
            s_map[w] = 0;
            if (opened) {
                char k[4] = { 'w', (char)('0' + w), 0, 0 };
                nvs_set_u32(h, k, 0);
            }
        }
    }
    if (opened) { nvs_commit(h); nvs_close(h); }
}

void reg_learn_mode(bool on) { s_learn = on; s_changed = 0; if (on) s_ncand = 0; }
uint32_t reg_last_changed_id(void) { uint32_t c = s_changed; s_changed = 0; return c; }

void reg_feed(const tpms_reading_t *r)
{
    if (!s_learn) return;                    // 학습모드에서만 공기압 추적
    for (int i = 0; i < s_ncand; i++) {
        if (s_cand[i].id == r->id) {
            if (s_cand[i].has && fabsf(r->pressure_kPa - s_cand[i].last_kPa) > DELTA_KPA)
                s_changed = r->id;           // 이 ID = 방금 공기 뺀 바퀴
            s_cand[i].last_kPa = r->pressure_kPa;
            s_cand[i].has = true;
            return;
        }
    }
    if (s_ncand < MAX_CAND) {
        s_cand[s_ncand].id = r->id;
        s_cand[s_ncand].last_kPa = r->pressure_kPa;
        s_cand[s_ncand].has = true;
        s_ncand++;
    }
}
