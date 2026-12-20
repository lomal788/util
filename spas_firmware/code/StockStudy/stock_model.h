#ifndef STOCK_MODEL_H
#define STOCK_MODEL_H
#include <stdint.h>
#include <stdbool.h>
/* Offline process memory only. No transport, I/O registers or firmware writer.
   m is a private 65536 byte array. Global operands refer to a single snapshot,
   separate from the local data below 0x4000. No PPAGE/GPAGE switching. */
typedef uint8_t u8;
typedef uint16_t u16;
enum { REC_BYTES=0x40a, NUM_REC=9 };
bool record_slice(unsigned id, unsigned relative_to_base, unsigned count, u16 *local);
bool dcopy(const u8 raw[32768], unsigned logical, u8 out[REC_BYTES]);
u16 sensor_addr(u8 i);
u16 minimum(const u16 v[12], unsigned bank, u8 enables);
u8 bucket(u16 sample, u8 prev, const u8 thresholds[4]);
u8 space_state(u8 *m, u8 state, const u8 sp5_9[5]);
enum result { INACTIVE, REJECT, ACCEPT };
int candidate(u8 phase, u8 ready, u8 valid, u8 side, u16 ref_y, u16 obj_y,
              u16 ref_aux, u16 obj_aux, u8 lim_minus, u8 lim_plus, u16 lim_aux);
void mode_hmi(u8 *m, u8 mode, u8 side, u8 status_a023, u8 status_99b3);
u8 debounce(u8 state, u8 high);
void button_sample(u8 *m);
void switch_masks(u8 *m);
void indicators(u8 *m);
void hmi_step(u8 *m, u16 value_bc9a);
void hmi_cycle(u8 *m, u16 value_bc9a);
void display(u8 *m, u8 code);
void timed(u8 *m, u8 code, u8 duration);
u8 display_route(u8 *m);
void display_distances(u8 *m);
u8 key_class(u8 h);
void button_events(u8 *m);
void space_calibration(u8 *m,const u8 rec[REC_BYTES]);
u8 space_region(u16 raw,const u8 *first,const u8 *second,u8 previous);
bool space_latch(u8 *m,u8 arg);
u8 space_error(u16 raw,u8 threshold);
int space_window(const u8 *m);
#endif
