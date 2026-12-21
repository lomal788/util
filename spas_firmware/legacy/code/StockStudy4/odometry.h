#ifndef SPAS_ODOMETRY_H
#define SPAS_ODOMETRY_H
#include <stdint.h>
/* Offline only. m: writable 65536-byte RAM snapshot, p: 393216-byte P-Flash.
   All packed words in the snapshots are big-endian. Slot indices 0..15. */
int odo_init(uint8_t *m,const uint8_t *p,unsigned record);
void odo_receive(uint8_t *m);
unsigned odo_delta(unsigned current,unsigned previous);
void odo_buffer(uint8_t *m,int sign);
int odo_motion(uint8_t *m,uint8_t slot,uint16_t time);
void odo_pose(const uint8_t *m,const uint8_t *p,uint8_t *pose15,uint8_t slot);
#endif
