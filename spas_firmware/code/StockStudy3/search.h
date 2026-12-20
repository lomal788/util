#ifndef SPAS_SEARCH_H
#define SPAS_SEARCH_H
#include <stdint.h>
/* Offline C11 model. m = private 65536-byte big-endian RAM image.
   record = one 1034-byte calibration record. No bus or hardware access. */
void search_calibrate(uint8_t *m, const uint8_t *record);
void search_candidates(uint8_t *m, const uint8_t *record120);
uint16_t wheel_filter(uint16_t mean, uint16_t previous);
int search_wheel_receive(uint8_t *m);
void selection_step(uint8_t *m);
int mode_dispatch(uint8_t *m);
void edge_event(uint8_t *m, uint16_t ring, uint16_t sample, uint8_t index);
void edge_spans(uint8_t *record120);
void gap_width(uint8_t *record120);
#endif
