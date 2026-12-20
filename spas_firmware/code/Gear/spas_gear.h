#ifndef SPAS_GEAR_H
#define SPAS_GEAR_H
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

/* Offline reconstruction. Field names describe observed operations.
   Supply the ECU's configuration and diagnostics separately. No CAN I/O. */
typedef struct {
    uint8_t gear;        /* 2A60, init 14. Stored value may differ from latest raw. */
    uint8_t reverse;     /* 2A7F, may contain a two-bit value */
    uint8_t source;      /* 2A62 last handler marker, not a validity flag */
} GearRx;
typedef struct { uint8_t count, value; } Delay;
typedef struct {
    Delay r_f5, n_f5, r_f8;
    uint8_t previous_r;  /* 2CDD */
} GearTimers;
typedef struct {
    uint8_t group;       /* F4:B1B0 out parameter, 0 other, 1 reverse, 2 forward */
    uint8_t accepted;    /* F4:B1B0 return value, also 1 for code 6 */
} GearClass;

void gear_init(GearRx *s);
/* true means sufficient bytes and recognized message, not a valid gear. */
bool gear_receive(GearRx *s, unsigned id, const uint8_t *data, size_t size,
                  uint8_t ready_136a, uint8_t config_1371);
uint8_t gear_get(const GearRx *s, uint8_t status_52);
bool reverse_get(const GearRx *s, uint8_t flag_1364);
GearClass gear_class(uint8_t code);
void gear_tick(GearTimers *t, uint8_t code, uint8_t config, bool reverse,
               uint8_t limit_f5, uint8_t limit_f8);
/* Local branch only, not an overall park-assist enable. */
bool gear_branch_b395(uint8_t code, uint8_t config, bool reverse,
                      bool stable_r, bool stable_n);
bool gear_bit_ab82(uint8_t code, uint8_t config, bool reverse,
                   bool stable_r, bool speed_within_limit);

typedef struct {
    uint8_t left, right;  /* 2A65, 2A64 */
    uint8_t pulses[4];    /* 2A6E, 2A6C, 2A6A, 2A68, received byte range */
    uint8_t updated;      /* valid pulse slots for this call only */
} WheelRx;
/* Pass the outcome of the separate ECU integrity check. A rejected
   checksum leaves cached data intact. A 0xFF slot alone is not updated. */
bool wheel_receive(WheelRx *w, const uint8_t *data, size_t size, bool integrity_ok);
int direction_mode2(uint8_t left, uint8_t right, bool reverse);

typedef struct {
    int8_t remembered, result;
    uint8_t flags, phase, target_l, target_r;
} Motion;
void motion_init(Motion *s);
/* Each pulse is a valid counter 0..254. The caller supplies F7:BCC4. */
bool direction_mode3(Motion *s, const WheelRx *w, bool reverse, bool flag_bcc4);
/* Other observed fields, names deliberately do not assign a vehicle function. */
uint8_t field_47f(uint8_t b0);
bool predicate_a37c(uint8_t value);
uint8_t field_4f1(uint8_t b3);
uint8_t field_580(uint8_t b0);
#endif

