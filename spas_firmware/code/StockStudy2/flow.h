#ifndef SPAS_FLOW_H
#define SPAS_FLOW_H
#include "spas_more.h"
/* Offline only. m is a 65536 byte snapshot with the FD fixed page loaded.
   No communication, service dispatch or hardware operations. */
int flow_atan(const U8 *rom,int ratio);
int flow_profile(U8 *m,const U8 *local,unsigned length);
void flow_mdps(U8 *m);
int flow_parking(U8 *m,const U8 *input); /* F8:9790, 17-byte struct */
int flow_reference(U8 *m,const U8 *rom,U16 speed,U8 out[6]); /* F1:B52E */
void flow_primary_copy(U8 *m);
void flow_other_copy(U8 *m);
int flow_track(U8 *m,const U8 *rom,U16 speed,U16 settle,U8 direction,U8 previous);
int flow_switch(U8 *m);
int flow_slot5(U8 *m,U16 position,U16 boundary);
int flow_route(U8 *m,const U8 *rom);
void flow_calibrate(U8 *m,const U8 *record);
int flow_fit_seed(U8 *m,const U8 *rom,U16 span);
int flow_second_arc(U8 *m,const U8 *rom,U16 span,U16 lateral);
int flow_join(U8 *m,const U8 *rom);
int flow_equal_arc(U8 *m);
#endif
