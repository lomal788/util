#include "boot.h"
#include <string.h>

/* FD and FF fixed windows, FE code and constants are contiguous in this dump. */
static const uint8_t *fixed(const BootBus *b, uint16_t addr)
{
    return b->program + 0x50000u + addr;
}

static uint16_t word(const uint8_t *p) { return (uint16_t)((p[0] << 8) | p[1]); }
static uint32_t longword(const uint8_t *p) { return ((uint32_t)word(p) << 16) | word(p + 2); }
static void store(uint8_t *p, uint16_t v) { p[0] = v >> 8; p[1] = (uint8_t)v; }

/* FF:E2D0, specialized to the single global initializer at E2BA in this build. */
void boot_reset(BootBus *b, BootCpu *cpu)
{
    *cpu = (BootCpu){.sp = 0x3fff, .rpage = 0xfd, .ppage = 0xff, .gpage = 0x0f};
    memcpy(b->ram + 0x2000, fixed(b, 0xe2c4), 12);
    memset(b->ram + 0x2386, 0, 0x3000 - 0x2386);
    cpu->gpage = 0x7f;
    cpu->sp -= 2;
    store(b->ram + cpu->sp, 0xe332);
    cpu->pc = 0xe83b;
}

/* FF:E83B through FE:803E. Each wait yields to the caller while the clock
 * settles. Keep the original read/modify/write even on a W1C register. */
bool boot_clock_step(BootBus *b, BootCpu *cpu)
{
    void *dev = b->device;
    switch (cpu->clock) {
    case BOOT_CLOCK_START:
        cpu->masked = true;
        b->ram[0x2283] = 0;
        b->ram[0x21ee] = 2;
        /* FF:E281 has an empty body. */
        b->write_reg(dev, 0x39, b->read_reg(dev, 0x39) & 0x7f);
        b->write_reg(dev, 0x34, 0xc5);
        b->write_reg(dev, 0x35, 0x80);
        b->write_reg(dev, 0x3a, 0x40);
        b->write_reg(dev, 0x37, b->read_reg(dev, 0x37) | 0x10);
        cpu->clock = BOOT_WAIT_EVENT;
        return false;
    case BOOT_WAIT_EVENT:
        if (b->read_reg(dev, 0x37) & 0x10) cpu->clock = BOOT_WAIT_LOCK;
        return false;
    case BOOT_WAIT_LOCK:
        if (!(b->read_reg(dev, 0x37) & 8)) return false;
        b->write_reg(dev, 0x39, b->read_reg(dev, 0x39) | 0x80);
        b->write_reg(dev, 0x3c, 0);
        memset(b->ram + 0x217a, 0, 10); /* FE:8627 */
        b->ram[0x200e] = 0;
        store(b->ram + 0x200c, 500);
        cpu->clock = BOOT_CLOCK_READY;
        return true;
    case BOOT_CLOCK_READY:
        return true;
    }
    return false;
}

/* FE:A548. Two lookup tables for the redundant configuration record. */
uint16_t boot_record_sum(const BootBus *b, uint16_t tag, const uint8_t *record, uint8_t size)
{
    const uint8_t *hi = fixed(b, 0xa6f4), *lo = fixed(b, 0xa7f4);
    uint8_t a = hi[tag & 255], c = lo[tag & 255];
    for (unsigned i = 0; i <= size; ++i) {
        uint8_t index = a ^ (i ? record[i - 1] : (uint8_t)(tag >> 8));
        a = hi[index] ^ c;
        c = lo[index];
    }
    return (uint16_t)((a << 8) | c);
}

/* FF:EC88, readable NV. Report the selection without repairing either copy. */
BootNv boot_load_config(BootBus *b)
{
    const uint8_t *primary = b->data, *mirror = b->data + 256;
    uint8_t *dst = b->ram + 0x2286;
    uint16_t a = boot_record_sum(b, 2, primary, 38);
    uint16_t m = boot_record_sum(b, 2, mirror, 38);
    bool valid_a = a == word(primary + 38), valid_m = m == word(mirror + 38);
    b->ram[0x2008] = 1;
    b->ram[0x2009] = valid_a || valid_m;
    if (valid_a || valid_m) {
        memcpy(dst, valid_a ? primary : mirror, 256);
        if (!valid_a) return BOOT_NV_MIRROR;
        return valid_m && a == m ? BOOT_NV_AGREE : BOOT_NV_PRIMARY;
    }
    memcpy(dst, fixed(b, 0xf408), 20);
    memcpy(dst + 20, fixed(b, 0xf40a), 18);
    store(dst + 38, boot_record_sum(b, 2, dst, 38));
    memset(dst + 40, 0xff, 216);
    return BOOT_NV_DEFAULT;
}

/* FE:8953 consumes the retained request once. */
uint8_t boot_reset_cause(BootBus *b)
{
    uint8_t *mail = b->ram + 0x1000;
    uint8_t result = 0xfe;
    if (b->read_reg(b->device, 0x37) & 0x40) {
        mail[3] = 0;
        mail[4] = 0xff;
        store(mail, 0);
        mail[2] = 0;
        b->write_reg(b->device, 0x37, 0x40);
    } else {
        if (word(mail) == 0xa5a5) result = 1;
        store(mail, 0);
        mail[4] = 0;
    }
    return result;
}

/* FF:E557 restricted to the two eight-byte reads per application record.
 * Do not treat unmapped physical addresses as offsets into the host image. */
static bool read_phrase(const BootBus *b, uint32_t g, uint8_t out[8])
{
    if (g >= 0x780000 && g <= 0x79fff8) memcpy(out, b->program + (g - 0x780000), 8);
    else if (g >= 0x7c0000 && g <= 0x7ffff8) memcpy(out, b->program + (g - 0x7a0000), 8);
    else return false;
    return true;
}

/* FE:8AAC */
static bool valid_tail(const BootBus *b, const uint8_t *row)
{
    uint32_t span = row[2] < 2 ? 2 : row[2];
    uint32_t end = longword(row + 4) + longword(row + 8);
    uint8_t first[8], second[8];
    if (!read_phrase(b, end - 2 * span, first) || !read_phrase(b, end - span, second))
        return false;
    return (first[0] ^ second[0] ^ row[3]) == 0xa5 &&
           (first[1] ^ second[1] ^ row[3]) == 0x96;
}

/* FE:8BF2. A failed row returns before updating the two status bits.
 * An absent table still updates them. EE22 accepts a bounded RAM slice. */
bool boot_app_present(BootBus *b)
{
    const uint8_t *table = fixed(b, 0xf09d);
    unsigned count = table[0] == 0xb5 ? table[1] : 0;
    for (unsigned i = 0; i < count; ++i)
        if (!valid_tail(b, table + 2 + 12 * i)) return false;
    uint16_t src = word(b->ram + 0x200a);
    if (src < 0x2286 || src >= 0x22ac) return false;
    b->ram[0x1003] = ~b->ram[src] & 3;
    return count != 0;
}

/* FF:E850. Stop before executing either destination. */
BootPath boot_route(BootBus *b, BootCpu *cpu)
{
    cpu->pc = 0xe870;
    if (boot_reset_cause(b) == 1) {
        b->ram[0x21ee] = (b->ram[0x21ee] & 0xf0) | 1;
    } else {
        uint16_t src = word(b->ram + 0x200a);
        if (src < 0x2286 || src >= 0x22ac) return BOOT_BAD_CONFIG;
        if (boot_app_present(b)) {
            cpu->sp -= 2;
            store(b->ram + cpu->sp, 0xe864);
            cpu->pc = word(fixed(b, 0x7ffe));
            return BOOT_APPLICATION;
        }
    }
    return BOOT_RESIDENT;
}

/* FF:E886..EAD5 supply the low byte. FF:EAD6 loads the page from ROM. */
uint16_t boot_vector(const BootBus *b, uint8_t offset)
{
    uint16_t addr = ((uint16_t)*fixed(b, 0xf0b8) << 8) | offset;
    return word(fixed(b, addr));
}

static void reg16(BootBus *b, uint16_t addr, uint16_t value)
{
    b->write_reg(b->device, addr, value >> 8);
    b->write_reg(b->device, addr + 1, (uint8_t)value);
}

/* FF:EAE0 / EAFC relocate the PIT poll and the watchdog pulse in 4-byte
 * units. The mirror is data only here; boot_idle_tick implements the logic. */
static void prepare_timer(BootBus *b)
{
    uint8_t *ram = b->ram;
    memcpy(ram + 0x21f3, fixed(b, 0xebbb), 84);
    memcpy(ram + 0x2247, fixed(b, 0xe353), 20);
    store(ram + 0x21f0, 0x2247);
    store(ram + 0x2284, 0);
    ram[0x2283] = 1;
    ram[0x21f2] = 1;
    b->write_reg(b->device, 8, b->read_reg(b->device, 8) | 4);
    b->write_reg(b->device, 9, b->read_reg(b->device, 9) | 4);
}

/* FF:E282 / E274, E020 and FE:815F. Only the resident peripheral setup. */
void boot_resident_begin(BootBus *b)
{
    void *dev = b->device;
    prepare_timer(b);
    memcpy(b->ram + 0x21e1, fixed(b, 0xf094), 9);
    b->ram[0x21e0] = 0;
    b->write_reg(dev, 0x346, 0);
    reg16(b, 0x348, 47999);
    b->write_reg(dev, 0x347, 0);
    reg16(b, 0x34c, 65535);
    b->write_reg(dev, 0x343, 2);
    b->write_reg(dev, 0x342, 3);
    b->write_reg(dev, 0x340, 0x80);
    store(b->ram + 0x21da, 0x2386);
    b->write_reg(dev, 0x25a, b->read_reg(dev, 0x25a) | 1);
    b->write_reg(dev, 0x258, b->read_reg(dev, 0x258) & 0xfe);
    b->write_reg(dev, 0x140, 1);
}

/* FF:E048. The first call that observes INITAK completes setup. */
bool boot_resident_ready(BootBus *b)
{
    void *dev = b->device;
    uint8_t *cfg = b->ram + 0x21e1;
    if (!(b->read_reg(dev, 0x141) & 1)) return false;
    b->write_reg(dev, 0x141, cfg[1] | 0x80);
    reg16(b, 0x142, word(cfg + 2));
    b->write_reg(dev, 0x14b, cfg[4]);
    reg16(b, 0x150, word(cfg + 5));
    reg16(b, 0x154, 0);
    reg16(b, 0x152, word(cfg + 7));
    reg16(b, 0x156, 0);
    reg16(b, 0x158, 0);
    reg16(b, 0x15c, 0);
    reg16(b, 0x15a, 0);
    reg16(b, 0x15e, 0);
    b->write_reg(dev, 0x140, b->read_reg(dev, 0x140) & 0xfe);
    b->write_reg(dev, 0x140, cfg[0] & 0xfe);
    b->write_reg(dev, 0x145, 0);
    b->ram[0x21de] = 0;
    store(b->ram + 0x21dc, 0);
    return true;
}

/* FE:9A83 plus the no-input branches at FF:E282 and FE:9A42.
 * Only represent notification state. No commands are accepted or sent. */
bool boot_idle_start(BootBus *b)
{
    uint8_t *r = b->ram;
    store(r + 0x216c, 0x2047);
    store(r + 0x2154, 0);
    r[0x2146] = 1;
    r[0x2041] = 0;
    r[0x2015] = 0;
    store(r + 0x2156, 0xf720);
    r[0x2162] = 8;
    store(r + 0x2168, 0xfe00);
    store(r + 0x2166, 0xa4dd);
    store(r + 0x2027, 2);
    bool announce = (r[0x21ee] & 15) == 1;
    store(r + 0x2029, announce ? 0 : 10000);
    store(r + 0x2151, announce ? 4999 : 0);
    r[0x21de] = announce;
    return announce;
}

void boot_idle_tx_done(BootBus *b)
{
    if (b->ram[0x21de]) {
        b->ram[0x21de] = 0;
        store(b->ram + 0x2151, 60000);
    }
}

/* FF:EBBB, E353, FE:9B9E. Valid for idle polling with no received frames.
 * The emulator stops at the COP wait loop, so that is the final event. */
bool boot_idle_tick(BootBus *b)
{
    uint8_t *r = b->ram;
    if (r[0x2283] != 1 || !(b->read_reg(b->device, 0x345) & 1)) return false;
    b->write_reg(b->device, 0x345, 1);
    if (r[0x21f2] && --r[0x21f2] == 0) {
        b->write_reg(b->device, 8, b->read_reg(b->device, 8) ^ 4);
        b->write_reg(b->device, 0x3f, 0x55);
        b->write_reg(b->device, 0x3f, 0xaa);
        r[0x21f2] = 1;
    }
    if (++r[0x21e0] == 0 || r[0x21e0] >= 0x80) return false;
    r[0x21e0] = 0;
    uint16_t quiet = word(r + 0x2029), session = word(r + 0x2151);
    if (quiet) store(r + 0x2029, quiet - 1);
    if (session) store(r + 0x2151, session - 1);
    if (session != 1) return false;
    store(r + 0x2029, 10000);
    return true;
}
