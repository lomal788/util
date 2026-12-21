#ifndef SPAS_NETWORK_H
#define SPAS_NETWORK_H
#include <stdint.h>
/* Offline 64K scratch model. Load fixed ROM and global RAM projections.
   Active F0 DTC service paths also need the F0 bank at 8000..BFFF.
   A negative return invalidates the scratch copy. No device or bus access.
   hook receives target, D and address of first stack argument. It must
   return the emulated D or -1. Never infer service success from silence. */
typedef int (*NetworkHook)(uint8_t *,uint32_t,uint16_t,uint16_t,void *);
int network_exec(uint8_t *,const uint8_t *,uint32_t,uint16_t,const uint8_t *,NetworkHook,void *);
typedef struct {
    uint8_t *m;
    const uint8_t *rom;
    NetworkHook service;
    void *context;
    uint16_t trace[8]; /* former CanCore event list for last RX or completion */
} SpasNetwork;
/* Distinct scheduler boundaries. Call only for the event being replayed. */
enum SpasNetTask {
    SPAS_NET_INIT = 0xf49ca6,
    SPAS_NET_SUPERVISE = 0xf49d9d,
    SPAS_NET_CONTROL_PUBLISH = 0xf99095,
    SPAS_NET_DISPLAY = 0xf9909e,
    SPAS_NET_CONFIG_START = 0xf4a604,
    SPAS_NET_DIAG_TRANSPORT = 0xf69688,
    SPAS_NET_DIAG_POLL = 0xf5bbc7,
    SPAS_NET_DIAG_TICK = 0xf5bb5c,
    SPAS_NET_DIAG_PROCESS = 0xf5bbd5,
    SPAS_NET_DIAG_MODE = 0xf5b6e8,
    SPAS_NET_BUS_STATE = 0xf98868
};
/* Negative bank:PC is the address of a terminal BRA to itself.
   -1 means unsupported input or an unimplemented service. */
enum SpasNetHalt {
    SPAS_HALT_TRANSPORT=-0xf4ac99, SPAS_HALT_BUS=-0xf4ac9b,
    SPAS_HALT_DIAGNOSTIC=-0xf69c23, SPAS_HALT_COMPLETION=-0xf6a2e5
};
/* Composite observation of the two panel consumers. No implicit scheduling. */
int spas_net_panel(SpasNetwork *);
/* RX returns index + 1 on normal dispatch or zero for drop or F6 consumption.
   done processes a completed mailbox. fast starts AFTER 81B6 and returns
   the 390 request result. slow returns 0 on completion. */
int spas_net_rx(SpasNetwork *);
int spas_net_done(SpasNetwork *,unsigned);
int spas_net_fast(SpasNetwork *);
int spas_net_slow(SpasNetwork *);
int spas_net_run(SpasNetwork *,uint32_t,uint16_t,const uint8_t *); /* args = NULL or 16 bytes */
/* Structured versions of B6E8 and BBD5. 0 for completion, negative for
   unsupported service or a terminal PC. D is not returned by these APIs. */
/* Structured service helpers. These use the same 64 KiB offline projection. */
int spas_net_pending(SpasNetwork *);
int spas_net_transition(SpasNetwork *,uint16_t next);
int spas_net_match(const uint8_t *m,uint16_t request,uint16_t descriptor,uint16_t *prefix_mask);
int spas_net_service_target(const uint8_t *rom,unsigned row);
int spas_net_subtarget(const uint8_t *rom,unsigned row,unsigned key,unsigned length,unsigned state);
int spas_net_mode(SpasNetwork *,uint16_t row);
int spas_net_diag(SpasNetwork *,uint16_t initial_d);
/* IRQ timestamps are unwrapped ticks from a common trace time base.
   start includes vector dispatch, finish is the completed RTI boundary. */
typedef struct {
    uint64_t request, start, finish;
    uint32_t vector;
} SpasIrqSample;
typedef struct {
    uint64_t previous_finish, latency, duration;
    uint32_t entry, mailbox;
} SpasIrqResult;
int spas_net_irq(SpasNetwork *,const SpasIrqSample *,SpasIrqResult *);
typedef struct {
    uint32_t tq_per_bit, clocks_per_bit, sample_tq, ect_divisor, poll_threshold;
    uint32_t can_clock_hz, bus_clock_hz;
} SpasClocks;
int spas_net_clocks(const uint8_t *rom,uint32_t oscillator_hz,uint32_t bus_hz,SpasClocks *);
#endif

