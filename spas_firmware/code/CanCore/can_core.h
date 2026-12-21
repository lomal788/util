#ifndef SPAS_CAN_CORE_H
#define SPAS_CAN_CORE_H
#include <stddef.h>
#include <stdint.h>
/* Optional in-order event sink for combined offline replay. */
typedef int (*SpasCanEvent)(void *,unsigned,uint16_t);
int spas_core_event(uint8_t *,unsigned,unsigned,uint16_t *,SpasCanEvent,void *);
/* Named offline entries for the two CAN IDs. Requires boot_fixture ROM.
   TX 912 (0x390) reads the projected global BB48 word, returns 0/1/2.
   RX 914 (0x392) consumes the emulated 0160..016C buffer. Returns -1 for
   another ID, 0 for rejected frames, 10 for dispatch. trace[3] is the
   F0:BC28 report 5500/5501 for a dispatched 914. */
int spas_tx_912(uint8_t *m,size_t size);
int spas_rx_914(uint8_t *m,size_t size,uint16_t trace[8]);
/* Offline local snapshot. Load fixed ROM with boot_fixture before use.
   entry = original PC. arg = TX index (4514,44B3), mailbox (4872).
   9E88 takes the F7:82F9 sample in arg. 9333 takes the configuration byte.
   82E8 copies 33F4 to projected BB48. 82F9 returns that word.
   969A returns raw feedback with selector arg. A610 computes the next
   profile word. A99A runs it in state 6 and sets trace[0] to A610.
   diag_accept is the supplied return byte of F6:9A74/92EF.
   trace[0..7] reports BC28 (event << 8 | argument), F6 hooks or BGND.
   Returns -1 on invalid input, -2 for a bounded hardware wait,
   otherwise request result for 4514/9E88/A623, status for 4A43/4A47, RX index + 1 or 0 for 4711/4207, 0 elsewhere.
   CFC3/CFD5 return 1 for terminal loop, 2 for STOP path.
   No access to a device or operating system. */
int spas_core(uint8_t *m,size_t size,unsigned entry,unsigned arg,
              uint8_t diag_accept,uint16_t trace[8]);
/* E5:89C2. rows are 2-byte destination PC and 9 stack argument bytes.
   Returns the number of downstream calls, up to six, or -1 for unsupported input. */
int spas_echo_route(uint8_t *m,size_t size,unsigned record,uint8_t option,
                    uint8_t rows[6][11]);
#endif
