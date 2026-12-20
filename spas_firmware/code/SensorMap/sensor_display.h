#ifndef SPAS_SENSOR_DISPLAY_H
#define SPAS_SENSOR_DISPLAY_H
#include <stddef.h>
#include <stdint.h>

/* RAM snapshots only. p is the verified 384 KiB SPAS program image. */
typedef struct {
    uint16_t code;        /* packed family and numeric code, e.g. 0x5376 */
    uint16_t mask;        /* sensor bits from the diagnostic record */
    uint8_t channel, index, kind;
} SpasSensorFault;

int spas_sensor_fault(const uint8_t *p, size_t length, unsigned row,
                      unsigned group, SpasSensorFault *out);
/* mode is the raw stack byte (0..2). Supply the result of F0:BEA1.
   Assumes a stable diagnostic mask for both group reads. */
int spas_display_step(uint8_t *m, size_t length, unsigned mode, uint16_t faults);
#endif
