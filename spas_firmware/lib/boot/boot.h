/* Offline model of the SPAS startup path. RAM addresses use the local FD window.
 * Image arrays are immutable, in the same physical order as the two backups. */
#ifndef SPAS_BOOT_H
#define SPAS_BOOT_H
#include <stdbool.h>
#include <stdint.h>

typedef struct {
    const uint8_t *program;       /* 384 KiB */
    const uint8_t *data;          /* 32 KiB */
    uint8_t *ram;                 /* index by local address, 0x4000 bytes */
    void *device;
    uint8_t (*read_reg)(void *, uint16_t);
    void (*write_reg)(void *, uint16_t, uint8_t);
} BootBus;

typedef enum { BOOT_CLOCK_START, BOOT_WAIT_EVENT, BOOT_WAIT_LOCK, BOOT_CLOCK_READY } BootClock;
typedef enum { BOOT_NV_AGREE, BOOT_NV_PRIMARY, BOOT_NV_MIRROR, BOOT_NV_DEFAULT } BootNv;
typedef enum { BOOT_RESIDENT, BOOT_APPLICATION, BOOT_BAD_CONFIG } BootPath;
typedef struct {
    uint16_t sp, pc;
    uint8_t rpage, ppage, gpage;
    bool masked;
    BootClock clock;
} BootCpu;

void boot_reset(BootBus *bus, BootCpu *cpu);
bool boot_clock_step(BootBus *bus, BootCpu *cpu);
BootNv boot_load_config(BootBus *bus);
uint16_t boot_record_sum(const BootBus *bus, uint16_t tag, const uint8_t *record, uint8_t size);
uint8_t boot_reset_cause(BootBus *bus);
bool boot_app_present(BootBus *bus);
BootPath boot_route(BootBus *bus, BootCpu *cpu);
uint16_t boot_vector(const BootBus *bus, uint8_t offset);
/* No request injection or transport. Register callbacks must address 0..0x34d.
 * Begin once at E870; poll the acknowledgement until the device is ready. */
void boot_resident_begin(BootBus *bus);
bool boot_resident_ready(BootBus *bus);
/* True means a self-announcement is pending. Complete it once the model
 * observes TX completion. A tick represents 1 ms, true requests COP wait. */
bool boot_idle_start(BootBus *bus);
void boot_idle_tx_done(BootBus *bus);
bool boot_idle_tick(BootBus *bus);

/* 보안 접근(27) 시드·키 — boot_sec.c. 앱의 27 과 같은 mod 50435. */
uint32_t boot_seed(uint16_t pitcnt0);                 /* FE:8244: 시드 32비트(X:D), 2000=상위·2002=하위 */
uint32_t boot_key(uint16_t seed_hi, uint16_t seed_lo);/* FE:81AB: 기대 키 = (seed_hi<<16|seed_lo) mod 50435 */
bool boot_key_ok(uint16_t seed_hi, uint16_t seed_lo, const uint8_t key[4]);
/* 27 처리기(FE:9158). ram 은 지역주소 색인, msg 는 서브기능 바이트가 [0] 인 메시지 지역주소, len 은 요청 길이.
 * 출력: 응답틀(2041 플래그·2042 NRC·203E 길이)·보안상태(2004-2007,2014,2027,2029,2155)·메시지 버퍼. */
void boot_sec_27(uint8_t *ram, uint16_t msg, uint16_t len);

/* 진단 디스패처 뼈대 — boot_disp.c. prog 는 384 KiB P-Flash 영상. */
int boot_service_row(const uint8_t *prog, uint8_t sid);            /* FE:9B68: SID→행 번호(FF 행이 끝) */
uint8_t boot_prevalidate(const uint8_t *prog, uint8_t *ram, int idx); /* FE:9AE5: 세션·길이·플래그 검사, 0=통과 */
/* 조립된 UDS 요청(SID 가 [0]) 하나를 분배·처리해 응답 UDS 바이트를 resp 에. 반환=응답 길이(0=없음). boot_diag.c */
uint8_t boot_diag_request(const uint8_t *prog, const uint8_t *df, uint8_t *ram, const uint8_t *req, uint8_t reqlen, uint8_t *resp);
#endif
