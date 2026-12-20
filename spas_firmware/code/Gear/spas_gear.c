#include "spas_gear.h"

void gear_init(GearRx *s) { *s = (GearRx){14, 0, 0}; }

bool gear_receive(GearRx *s, unsigned id, const uint8_t *data, size_t size,
                  uint8_t ready, uint8_t config)
{
    if (!s || !data) return false;
    if (id == 0x43F && size >= 2) {             /* F4:A6B7 */
        uint8_t v = data[1] & 15;
        if (v < 9 || v == 15) s->gear = v;
        if (ready == 1 && config == 1) s->reverse = (v == 7);
        s->source = 1;
        return true;
    }
    if (id == 0x690 && size >= 6) {             /* F4:A731 */
        if (ready == 1 && config == 0) {
            s->reverse = (data[5] >> 3) & 3;
        }
        s->source = 0;
        return true;
    }
    return false;
}

uint8_t gear_get(const GearRx *s, uint8_t status_52)
{
    return status_52 == 2 ? 15 : s->gear;       /* F4:A365 */
}

bool reverse_get(const GearRx *s, uint8_t flag_1364)
{
    return s->reverse == 1 || flag_1364 != 0;   /* F4:A289 */
}

GearClass gear_class(uint8_t v)                 /* F4:B1B0 */
{
    if (v == 7) return (GearClass){1,1};
    if (v == 6) return (GearClass){0,1};
    if ((v >= 1 && v <= 5) || v == 8) return (GearClass){2,1};
    return (GearClass){0,0};
}

static void confirm(Delay *d, bool on, uint8_t limit)
{
    if (!on) *d = (Delay){0,0};
    else if (limit > d->count) ++d->count;
    else *d = (Delay){0,1};   /* counter resets, confirmed value stays latched */
}

/* One invocation per routine, no assumption about relative task frequencies. */
void gear_tick(GearTimers *t, uint8_t code, uint8_t config, bool reverse,
               uint8_t limit_f5, uint8_t limit_f8)
{
    t->previous_r = t->r_f5.value;
    confirm(&t->r_f5, reverse, limit_f5);                   /* F5:A639 */
    confirm(&t->n_f5, config == 1 && code == 6, limit_f5);  /* F5:A664 */
    confirm(&t->r_f8, reverse, limit_f8);                   /* F8:828B */
}

bool gear_branch_b395(uint8_t code, uint8_t config, bool reverse,
                      bool stable_r, bool stable_n)
{
    GearClass c = gear_class(code);
    bool r = config == 1 ? c.group == 1 : reverse;
    if (!stable_r && r) return false;
    if (config != 1) return true;
    return code != 0 && !(code == 6 && !stable_n) && c.accepted != 0;
}

bool gear_bit_ab82(uint8_t code, uint8_t config, bool reverse,
                   bool stable_r, bool speed_within_limit)
{
    return !speed_within_limit ||
           (!stable_r && (reverse || (config == 1 && code == 0)));
}

bool wheel_receive(WheelRx *w, const uint8_t *data, size_t size, bool integrity_ok)
{
    if (!w || !data || size < 8 || !integrity_ok) return false;
    w->updated = 0;
    for (unsigned i=0; i<4; ++i) {
        if (data[i] != 255) {
            w->pulses[i] = data[i];
            w->updated |= (uint8_t)(1u << i);
        }
    }
    w->left = (data[4] >> 4) & 3;
    w->right = (data[4] >> 6) & 3;
    return w->updated == 15 && w->left != 3 && w->right != 3;
}

/* F6:A43C. Sign of motion, not a selector label. */
int direction_mode2(uint8_t left, uint8_t right, bool reverse)
{
    if (left == 1 && right == 1) return 1;
    if (left == 2 && right == 2) return -1;
    return reverse ? -1 : 1;
}

void motion_init(Motion *s) { *s = (Motion){1,1,0,0,0,0}; }

static void rearm(Motion *s, uint8_t l, uint8_t r)
{
    s->phase = 1;
    s->target_l = (uint8_t)((l + 3u) % 255u);   /* F6:A611 */
    s->target_r = (uint8_t)((r + 3u) % 255u);
}

/* F6:A473. Mode 3 is present but has not been shown to be active on this car. */
bool direction_mode3(Motion *s, const WheelRx *w, bool reverse, bool flag_bcc4)
{
    if (!s || !w || w->left > 3 || w->right > 3 ||
        w->pulses[2] == 255 || w->pulses[3] == 255 || s->phase > 2) return false;
    const uint8_t l = w->pulses[2], r = w->pulses[3];
    const uint8_t dir[2] = {w->left, w->right};
    s->flags &= 0xfc;
    for (unsigned i=0; i<2; ++i) {
        const bool prior_forward = (s->flags & (4u << i)) != 0;
        if ((dir[i] == 1 && !prior_forward) || (dir[i] == 2 && prior_forward)) {
            s->flags |= (uint8_t)(1u << i);
            s->remembered = dir[i] == 1 ? 1 : -1;
        }
    }
    switch (s->phase) {
    case 0:
        rearm(s,l,r);
        if (dir[0] == dir[1] && (dir[0] == 1 || dir[0] == 2))
            s->remembered = dir[0] == 1 ? 1 : -1;
        break;
    case 1:
        s->result = reverse ? -1 : 1;
        /* The original compares absolute counter values after wrapping targets. */
        if ((s->flags & 3) || l >= s->target_l || r >= s->target_r) {
            s->result = s->remembered;
            s->phase = 2;
        }
        break;
    case 2:
        s->result = s->remembered;
        if (flag_bcc4) rearm(s,l,r);
        break;
    }
    for (unsigned i=0; i<2; ++i) {
        if (dir[i] == 1) s->flags |= (uint8_t)(4u << i);
        if (dir[i] == 2) s->flags &= (uint8_t)~(4u << i);
    }
    return true;
}

uint8_t field_47f(uint8_t b0) { return (b0 >> 2) & 7; } /* F4:AAC6 */
bool predicate_a37c(uint8_t value) { return value==2 || value==3; }
uint8_t field_4f1(uint8_t b3) { return b3 & 1; }         /* F4:AAD1 */
uint8_t field_580(uint8_t b0) { return (b0 | (b0 >> 2)) & 1; } /* F4:A9B1 */

