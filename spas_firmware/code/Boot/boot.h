#ifndef SPAS_BOOT_H
#define SPAS_BOOT_H
#include <stdint.h>
#include <stddef.h>
/* Isolated snapshots for the 96880-A7000 dump. Never use a device address.
   m: 64 KiB local image, p: validated 384 KiB P image. External calls are
   observations only. No function pointer is taken from the ROM. */
enum { BOOT_LOCAL=65536, BOOT_ROM=393216 };
int boot_fixture(uint8_t *m,size_t size,const uint8_t *p,size_t length);
uint16_t boot_reset(uint8_t *m);
uint16_t boot_route(uint8_t *m,uint8_t status37,uint8_t check_result);
/* extra is a separate 58-byte destination for 0F:A000. */
unsigned boot_application(uint8_t *m,uint8_t extra[58],uint16_t injected_word);
uint16_t boot_vector(const uint8_t *m,unsigned offset);
uint16_t boot_can_entry(const uint8_t *m,unsigned offset,uint8_t *arg);
unsigned boot_init_calls(uint8_t *m,uint8_t diagnostic,uint32_t calls[32]);
void boot_timer_start(uint8_t *m,uint16_t count);
/* One dispatch, with task side effects excluded. 0..19 = table slot.
   The previous reference is the minuend, not the hardware sample. */
unsigned boot_poll(uint8_t *m,uint16_t count);
/* Only straight-line wrappers. For slot 19 use boot_scan. */
unsigned boot_jobs(const uint8_t *m,unsigned slot,uint32_t calls[8]);
/* F9:90CD idle slot. -1 unsupported, 0 pending, 1 match, 2 mismatch. */
int boot_scan(uint8_t *m,const uint8_t *p,size_t size);
int boot_capture(uint8_t *m,size_t size,unsigned ch);
#endif
