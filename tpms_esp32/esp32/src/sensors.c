// 검색된 센서 테이블(ID별 최신값).
#include "sensors.h"

static struct {
    tpms_reading_t r;
    wheel_t        w;
    bool           used;
} s_tab[SENSORS_MAX];

void sensors_upsert(const tpms_reading_t *r, wheel_t w)
{
    int slot = -1;
    for (int i = 0; i < SENSORS_MAX; i++) {
        if (s_tab[i].used && s_tab[i].r.id == r->id) { slot = i; break; }
        if (!s_tab[i].used && slot < 0) slot = i;
    }
    if (slot < 0) slot = 0;        // 꽉 차면 0번 덮어씀(간단)
    s_tab[slot].r = *r;
    s_tab[slot].w = w;
    s_tab[slot].used = true;
}

void sensors_replay(void (*cb)(const tpms_reading_t *r, wheel_t w))
{
    for (int i = 0; i < SENSORS_MAX; i++)
        if (s_tab[i].used) cb(&s_tab[i].r, s_tab[i].w);
}
