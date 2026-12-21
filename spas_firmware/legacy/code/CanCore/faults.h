#ifndef SPAS_FAULTS_H
#define SPAS_FAULTS_H
#include "network.h"
/* Stock 393216-byte ROM. These operations require a 64 KiB RAM copy
   with F0 projected at 8000..BFFF and the FD fixed bank at 4000..7FFF. */
typedef struct {
    uint32_t enable;
    uint16_t key,first,second,limit;
    uint8_t family,ref_count,refs[3],members,child[5],cycle;
} SpasFaultRule;
int spas_fault_rule(const uint8_t *rom,unsigned i,SpasFaultRule *rule);
int spas_fault_input(SpasNetwork *net,unsigned event,unsigned value);
int spas_fault_cycle(SpasNetwork *net);
int spas_fault_tick_row(SpasNetwork *net,unsigned i);
int spas_fault_references(const uint8_t *m,const SpasFaultRule *r);
/* Caller effects only. Return -1 invalid, 2 no report or the level to report.
   65 consumes the post-callback bytes. The scan at 8E09 is external. */
int spas_fault_65(uint8_t *m,uint8_t completion);
int spas_fault_66(const uint8_t result[6]);
#endif
