#ifndef SPAS_CHOICES_H
#define SPAS_CHOICES_H
#include "spas_more.h"
#include <stddef.h>
/* Offline. 64 KiB scratch snapshot with FD fixed data and 384 KiB ROM.
   Discard output after -1 (unsupported state or arithmetic domain). */
U8 choices_limit(U32 base,U32 a,U32 b,U8 valid_a,U8 valid_b);
int choices_fit(U8 *m,const U8 *rom,U16 src);
int choices_reference(U8 *m,const U8 *rom,U16 entry,U16 input);
void choices_rx(U8 *m,U16 id);
void choices_cluster_flags(U8 *m);
int choices_unpack(U8 *out,const U8 *in);
int choices_vote(U8 *out,const U8 *copies);
void choices_poll(U8 *m,const U8 *cfg,U8 read_status);
int choices_queue(U8 *m,U8 ok);
int source_route(U8 *m,const U8 *rom,U16 entry,U16 input);
/* Storage and receive study. All pointers refer to disposable host arrays.
   m is 65536 bytes. Record trace has two 12-byte entries. */
int source_frame(U8 *m,U16 id,U16 packet,U16 dest);
int source_setting(U8 *m,U16 obj,U16 access,U16 current,U8 read_error);
void source_task(U8 *m,U8 finished);
int source_shadow(U8 *m,U16 dest);
U16 source_crc(const U8 *m,U16 ptr,U16 length);
int source_prepare(U8 *m,U8 mirror);
int source_record(U8 *m,U16 id,U16 ptr,U8 payload_error,U8 key_error,U8 *trace);
int source_step(U8 *m,const U8 *old,U8 *trace);
void source_cursor(U8 *m);
int source_finish(U8 *m);
int source_input(U8 *m,const U8 *rom,U16 frame);
U8 source_gate(const U8 *m,U16 id);
int source_replicate(U8 *m);
/* Synthetic RAM only. args contains 16 bytes of CPU12X stack arguments.
   event kinds: 0 read fault, 1 program result, 2 erase trace, 3 busy, 4 yield. */
typedef int (*OriginEvent)(int kind,int address,int length,const U8 *data);
int origin_exec(U8 *m,const U8 *rom,U32 id,U16 input,const U8 *args);
int origin_lookup(U8 *m,const U8 *image,U16 key,OriginEvent event);
int origin_gc(U8 *m,const U8 *image,OriginEvent event);
/* Passive reference only. 515/410 from comparison DBCs. 4F1 from F4:AAD1. */
int decision_field(U16 id,const U8 *data,U8 length);
int decision_exec(U8 *m,const U8 *rom,U32 id,U16 input,const U8 *args,const U8 *image,int fault);
/* Offline only. Same RAM/ROM/args contract as decision_exec. Image is a
   read-only 32768-byte D snapshot. See docs/StockStudy2/peripheral.md. */
int peripheral_exec(U8 *m,const U8 *rom,U32 id,U16 input,const U8 *args,const U8 *image,int fault);
int peripheral_apply(const U8 *m,U8 *copy,size_t len);
int peripheral_panel(U8 *m,unsigned event,const U8 *payload,unsigned len);
#endif
