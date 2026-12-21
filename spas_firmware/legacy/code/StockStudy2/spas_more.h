#ifndef SPAS_MORE_H
#define SPAS_MORE_H
#include <stdint.h>
/* Offline integer models. All scalar returns are raw counts, not SI units.
   Arrays named be and rom contain big-endian words. No communication layer. */
typedef uint8_t U8;
typedef uint16_t U16;
typedef uint32_t U32;
U16 echo_expand(U8 code);
U16 echo_compensate(U16 n,U8 temp);
U16 echo_index(U8 code,U8 temp);
U16 echo_times10(U8 code,U8 temp);
U16 echo_offset(U16 d,U8 spacing);
U16 temp_encoded(U8 value);
U16 mode_recode(U8 index,U8 config1377,U8 config1370);
U16 mode_group(U8 selected);
U16 mdps_rx(U16 raw,U8 *sign,U16 *mag,U16 *tenth);
U16 feedback(U8 sign,U16 mag,U16 bias,U8 bypass,U8 arg);
U16 wheel_mean(const U8 *data);
U16 angle_source(U8 flags,U16 normal,U16 alternate);
void tx_fields(U8 *local,U8 *counter,U8 status,U8 mode,U16 sample,U8 tick);
U16 qsin(const U8 *rom,U16 angle);
U16 qcos(const U8 *rom,U16 angle);
U16 qasin(const U8 *rom,U16 q);
U16 distance16(U16 x,U16 y,U16 x0,U16 y0);
U16 signed_distance(const U8 *rom,U16 dx,U16 dy,U16 heading);
U16 line_xy(U16 x,const U8 *be,const U8 *anchor,U16 *out);
U16 arc_xy(const U8 *rom,U16 x,const U8 *be,U8 first,U16 *out);
U16 reference_point(const U8 *rom,U16 x,const U8 *first,const U8 *second,
                    const U8 *line1,const U8 *line2,U8 previous,U8 side,U16 *out);
U16 mdps_frame(const U8 *v,U8 *r,U8 *sticky,U8 timer);
U16 temp_frame(const U8 *v,U8 *state,U8 diag56,U8 diag57);
U16 error_terms(U8 *m,U8 heading,U16 error,U8 direction,U16 kp,U16 kd,U16 ki);
void limit_step(U8 *m,U16 target,U16 extra,U8 reset,U16 lim1,U16 lim2);
U16 shadow_step(U8 *m,const U8 *rom,const U8 *in);
U16 selection_event(U8 *m);
void display_fields(U8 *m,U8 code);
U16 load_record(U8 *m,const U8 *rom,U8 id);
U16 control_cycle(U8 *m,const U8 *rom,U8 enabled,U8 direction,U16 alt,U8 alt_flag);
/* Mutable 64 KiB snapshot, read-only 384 KiB image. No device access.
   1 copy feedback, 2 hold, 3 reference, 4 tracking, 5 initialized,
   6 configuration unavailable, 0 unsupported marker or invalid pointer. */
U16 control_from_ram(U8 *m,const U8 *rom);
int route_lookup(const U8 *m,int x);
#endif
