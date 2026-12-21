#ifndef DIAG_STUDY_H
#define DIAG_STUDY_H
#include <stdint.h>
/* Pure offline analysis of synthetic snapshots. No hardware or transport API.
 * Byte fields in the firmware are stored here at their logical RAM indices.
 * Provide a zeroed 65536-byte snapshot and populate the fields of interest.
 * All calls return local values, never a CAN frame. */
typedef uint8_t U8;
typedef uint16_t U16;
enum trace_event { RESTORE, REPORT, OBSERVED_CHANGE, UNKNOWN_OPTION };
enum path { PWM_PATH, PROFILE_PATH, UNRECOGNIZED_PATH };
U8 profile_report(const U8 *m);
U8 profile_status_nibble(const U8 *m,U8 normal);
U8 test_flag(const U8 *m);
void profile_reset(U8 *m);
void evaluate_cycle(U8 *m,U16 sampled_value); /* isolated test fixture */
U16 profile_step(U8 *m); /* F9:A610, projected 64 KiB state */
void evaluate_cycle_from_ram(U8 *m); /* F9:A99A */
void refresh_inputs(U8 *m,U16 health_bits,U8 interlock);
void inspect_event(U8 *m,enum path path,enum trace_event event,unsigned count,
                   int allowed_value,U8 seen_pwm_state);
int pwm_snapshot(const U8 *m,U8 observed_state,U8 supplied_scale,U8 *result);
#endif
