#ifndef SPAS_RECORDS_H
#define SPAS_RECORDS_H
#include "network.h"
/* Supply 65536 bytes of scratch RAM and the checked 393216-byte P image.
   select returns the row index, -1 if absent, -2 on bad arguments.
   read takes a complete service request, returns reply size or -1.
   Use separate input, RAM, ROM and reply buffers. */
int spas_dtc_select(const uint8_t *,const uint8_t *,unsigned);
int spas_dtc_read(const uint8_t *,const uint8_t *,const uint8_t *,unsigned,uint8_t *,unsigned);
/* Negative responses for the tested malformed odd-selector fixture only.
   size includes SID. -1 for unmodeled input, never predicts success. */
int spas_access_rejection(const uint8_t *,unsigned mode,unsigned size);
/* Evaluate one of 44 handlers on the private RAM copy. Low byte only. */
int spas_item44(SpasNetwork *,unsigned key,unsigned data_address,unsigned bytes);
#endif
