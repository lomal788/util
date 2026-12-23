/* Each comparison owns its emulator. Only copies in memory are perturbed. */
typedef struct {
    uint8_t reg[0x368], value[64];
    uint16_t addr[64];
    unsigned writes;
} BootDevice;
static uint8_t boot_ram[0x4000], boot_program[EMU_PFLASH_SIZE], boot_data[EMU_DFLASH_SIZE];
static BootDevice boot_dev;

static uint8_t boot_rd(void *ctx, uint16_t a) { return ((BootDevice *)ctx)->reg[a]; }

static void boot_wr(void *ctx, uint16_t a, uint8_t v)
{
    BootDevice *d = ctx;
    TEST_ASSERT_LESS_THAN(64, d->writes);
    d->addr[d->writes] = a;
    d->value[d->writes++] = v;
    if (a == 0x345) d->reg[a] &= ~v;
    else if (a == 0x37) d->reg[a] &= ~(v & 0xf6);
    else d->reg[a] = v;
    if (a == 0x34 || a == 0x35) d->reg[0x37] = (d->reg[0x37] & ~8) | 0x10;
}

static BootBus boot_fixture(void)
{
    memset(&boot_dev, 0, sizeof boot_dev);
    boot_dev.reg[0x37] = 0x48;
    boot_dev.reg[8] = 3;
    memset(boot_ram, 0, sizeof boot_ram);
    memcpy(boot_program, pf, sizeof boot_program);
    memcpy(boot_data, df, sizeof boot_data);
    return (BootBus){boot_program, boot_data, boot_ram, &boot_dev, boot_rd, boot_wr};
}

static void boot_ram_eq(emu_t *m, uint16_t local, unsigned size)
{
    for (unsigned i = local; i < local + size; ++i) {
        uint8_t v = emu_read_global(m, 0xfc000 + i);
        if (boot_ram[i] != v) {
            printf("RAM %04X emu=%02X C=%02X\n", i, v, boot_ram[i]);
            TEST_ASSERT_EQUAL_HEX8(v, boot_ram[i]);
        }
    }
}

static emu_regs boot_until(emu_t *m, uint16_t pc, uint16_t alt)
{
    emu_regs r;
    for (unsigned i = 0; i < 300000; ++i) {
        emu_get_regs(m, &r);
        if (r.pc == pc || (alt && r.pc == alt)) return r;
        if (emu_step(m) != EMU_RUNNING) break;
    }
    printf("boot stopped at %02X:%04X %s\n", r.ppage, r.pc, emu_halt_reason(m));
    TEST_FAIL_MESSAGE("boot destination not reached");
    return r;
}

static emu_regs boot_call(emu_t *m, uint16_t pc, uint16_t d, const uint8_t *args, size_t n)
{
    emu_regs in = {.a=d >> 8, .b=(uint8_t)d, .sp=0x3fff, .rpage=0xfd, .gpage=0x7f, .ccr=0x50}, out;
    TEST_ASSERT_EQUAL_INT(EMU_CALL_RETURNED, emu_call(m, 0xfe, pc, true, &in, args, n, &out, 500000));
    return out;
}

static void test_boot_reset(void)
{
    BootBus b = boot_fixture();
    BootCpu cpu;
    emu_t *m = emu_create(pf, df);
    for (unsigned i = 0x1000; i < 0x3100; ++i)
        emu_write_global(m, 0xfc000 + i, boot_ram[i] = 0x5c);
    boot_reset(&b, &cpu);
    emu_regs r = boot_until(m, 0xe83b, 0);
    TEST_ASSERT_EQUAL_HEX16(cpu.sp, r.sp);
    TEST_ASSERT_EQUAL_HEX8(cpu.ppage, r.ppage);
    TEST_ASSERT_EQUAL_HEX8(cpu.rpage, r.rpage);
    TEST_ASSERT_EQUAL_HEX8(cpu.gpage, r.gpage);
    boot_ram_eq(m, 0x1000, 0x2100);
    boot_ram_eq(m, cpu.sp, 2);
    emu_mem_trace(m, true);
    r = boot_until(m, 0xec88, 0);
    TEST_ASSERT_FALSE(boot_clock_step(&b, &cpu));
    TEST_ASSERT_FALSE(boot_clock_step(&b, &cpu));
    TEST_ASSERT_EQUAL_INT(BOOT_WAIT_EVENT, cpu.clock);
    boot_dev.reg[0x37] |= 0x10;
    TEST_ASSERT_FALSE(boot_clock_step(&b, &cpu));
    TEST_ASSERT_FALSE(boot_clock_step(&b, &cpu));
    TEST_ASSERT_EQUAL_INT(BOOT_WAIT_LOCK, cpu.clock);
    boot_dev.reg[0x37] |= 8;
    TEST_ASSERT_TRUE(boot_clock_step(&b, &cpu));
    TEST_ASSERT_TRUE(cpu.masked && (r.ccr & 0x10));
    TEST_ASSERT_EQUAL_UINT32(48000000, emu_bus_hz(m));
    size_t n;
    uint32_t total;
    const emu_mem_access *log = emu_mem_log(m, &n, &total);
    unsigned j = 0;
    TEST_ASSERT_EQUAL_UINT32(total, n);
    for (size_t i = 0; i < n; ++i) {
        if (!log[i].write || log[i].addr < 0x34 || log[i].addr > 0x3f) continue;
        TEST_ASSERT_LESS_THAN(boot_dev.writes, j);
        TEST_ASSERT_EQUAL_HEX8(log[i].addr, boot_dev.addr[j]);
        TEST_ASSERT_EQUAL_HEX8(log[i].value, boot_dev.value[j++]);
    }
    TEST_ASSERT_EQUAL_UINT(j, boot_dev.writes);
    boot_ram_eq(m, 0x1000, 0x2100);
    printf("PLL writes=%u CRGFLG=%02X\n", j, emu_read_global(m, 0x37));
    emu_destroy(m);
}

static void test_boot_flags(void)
{
    const uint16_t request[] = {0, 0xa5a5, 0xa5a4, 0xa4a5, 0xffff};
    for (int warm = 0; warm < 2; ++warm) for (unsigned k = 0; k < 5; ++k) {
        BootBus b = boot_fixture();
        emu_t *m = emu_create(pf, df);
        boot_ram[0x1000] = request[k] >> 8;
        boot_ram[0x1001] = (uint8_t)request[k];
        memset(boot_ram + 0x1002, 0x79, 3);
        for (unsigned i = 0; i < 5; ++i) emu_write_global(m, 0xfd000 + i, boot_ram[0x1000 + i]);
        if (warm) { emu_reset_warm(m); boot_dev.reg[0x37] = 8; }
        for (int repeat = 0; repeat < 2; ++repeat) {
            emu_regs r = boot_call(m, 0x8953, 0, NULL, 0);
            TEST_ASSERT_EQUAL_HEX8(r.b, boot_reset_cause(&b));
            TEST_ASSERT_EQUAL_HEX8(emu_read_global(m, 0x37), boot_dev.reg[0x37]);
            boot_ram_eq(m, 0x1000, 5);
        }
        emu_destroy(m);
    }
}

static void test_boot_vectors(void)
{
    BootBus b = boot_fixture();
    emu_t *m = emu_create(pf, df);
    for (unsigned off = 0x10; off <= 0xfe; off += 2) {
        const uint8_t *entry = pf + 0x5ff00 + off;
        uint16_t dest = (uint16_t)((entry[0] << 8) | entry[1]);
        if (off >= 0xf8) TEST_ASSERT_EQUAL_HEX16(0xe2d0, dest);
        if (off == 0xfe) continue;
        emu_regs r = {.sp=0x3ffd, .ppage=0xff, .rpage=0xfd, .ccr=0x50};
        r.pc = off < 0xf8 ? dest : (uint16_t)(0xeaca + 5 * ((off - 0xf8) / 2));
        emu_set_regs(m, &r);
        unsigned steps = off == 0xfc ? 5 : 6;
        for (unsigned i = 0; i < steps; ++i) TEST_ASSERT_EQUAL_INT(EMU_RUNNING, emu_step(m));
        emu_get_regs(m, &r);
        TEST_ASSERT_EQUAL_HEX16(boot_vector(&b, off), r.pc);
        TEST_ASSERT_EQUAL_HEX16(0x3ffd, r.sp);
    }
    emu_destroy(m);
}

static void test_boot_config(void)
{
    BootBus b = boot_fixture();
    emu_t *m = emu_create(pf, df);
    uint8_t bytes[255];
    for (unsigned i = 0; i < sizeof bytes; ++i)
        emu_write_global(m, 0xfe286 + i, bytes[i] = (uint8_t)(i * 53 + 11));
    for (unsigned i = 0; i < 256; ++i) {
        uint8_t args[] = {0x22, 0x86, (uint8_t)i};
        uint16_t tag = (uint16_t)(i * 257 + 2);
        emu_regs r = boot_call(m, 0xa548, tag, args, 3);
        TEST_ASSERT_EQUAL_HEX16((r.a << 8) | r.b, boot_record_sum(&b, tag, bytes, (uint8_t)i));
    }
    emu_destroy(m);
}

static void test_boot_markers(void)
{
    BootBus b = boot_fixture();
    const unsigned tails[] = {0x5dbf0, 0x5dbf8, 0x5dff0, 0x5dff8};
    unsigned rejected = 0, accepted = 0;
    for (unsigned k = 0; k < 262; ++k) {
        memcpy(boot_program, pf, sizeof boot_program);
        if (k < 256) boot_program[tails[k / 64] + (k / 8) % 8] ^= 1u << (k % 8);
        if (k == 256) boot_program[0x5f09d] ^= 1;
        if (k == 257) boot_program[0x5f09e] = 0;
        emu_t *m = emu_create(boot_program, df);
        emu_write_global(m, 0xfe00a, boot_ram[0x200a] = 0x22);
        emu_write_global(m, 0xfe00b, boot_ram[0x200b] = 0x86);
        emu_write_global(m, 0xfe286, boot_ram[0x2286] = (uint8_t)k);
        emu_write_global(m, 0xfd003, boot_ram[0x1003] = 0xd9);
        emu_regs r = boot_call(m, 0x8bf2, 0, NULL, 0);
        TEST_ASSERT_EQUAL_UINT8(r.b, boot_app_present(&b));
        boot_ram_eq(m, 0x1003, 1);
        if (k < 256) { if (r.b) ++accepted; else ++rejected; }
        emu_destroy(m);
    }
    TEST_ASSERT_EQUAL_UINT(64, rejected);
    TEST_ASSERT_EQUAL_UINT(192, accepted);
}

static void test_boot_route(void)
{
    for (unsigned k = 0; k < 16; ++k) {
        BootBus b = boot_fixture();
        BootCpu cpu;
        if (k & 4) boot_program[0x5dff9] ^= 1;
        if (k & 8) boot_program[0x5dbf8] ^= 1;
        emu_t *m = emu_create(boot_program, boot_data);
        if (k & 2) {
            emu_write_global(m, 0xfd000, boot_ram[0x1000] = 0xa5);
            emu_write_global(m, 0xfd001, boot_ram[0x1001] = 0xa5);
        }
        emu_write_global(m, 0xfd003, boot_ram[0x1003] = 0x55);
        if (k & 1) { emu_reset_warm(m); boot_dev.reg[0x37] = 8; }
        boot_reset(&b, &cpu);
        boot_clock_step(&b, &cpu);
        boot_dev.reg[0x37] |= 0x18;
        boot_clock_step(&b, &cpu);
        TEST_ASSERT_TRUE(boot_clock_step(&b, &cpu));
        TEST_ASSERT_EQUAL_INT(BOOT_NV_AGREE, boot_load_config(&b));
        BootPath path = boot_route(&b, &cpu);
        emu_regs r = boot_until(m, 0xcdd1, 0xe870);
        printf("route %u pc=%04X flags=%02X cause=%02X\n", k, r.pc,
               emu_read_global(m, 0x37), emu_read_global(m, 0xfe1ee));
        TEST_ASSERT_EQUAL_HEX16(r.pc, cpu.pc);
        TEST_ASSERT_EQUAL_HEX16(r.sp, cpu.sp);
        TEST_ASSERT_EQUAL_INT(r.pc == 0xcdd1 ? BOOT_APPLICATION : BOOT_RESIDENT, path);
        boot_ram_eq(m, 0x1000, 0x2000);
        boot_ram_eq(m, cpu.sp, 0x3fff - cpu.sp);
        emu_can_frame tx;
        uint64_t cycle;
        TEST_ASSERT_FALSE(emu_can_pop_tx(m, &tx, &cycle));
        size_t n;
        emu_nv_log(m, &n);
        TEST_ASSERT_EQUAL_UINT(0, n);
        emu_destroy(m);
    }
}

static void test_boot_nv_selection(void)
{
    for (unsigned k = 0; k < 5; ++k) {
        BootBus b = boot_fixture();
        BootCpu cpu;
        boot_reset(&b, &cpu);
        if (k & 1) boot_data[0] ^= 1;
        if (k & 2) boot_data[256] ^= 1;
        if (k == 4) {
            boot_data[257] ^= 4;
            uint16_t sum = boot_record_sum(&b, 2, boot_data + 256, 38);
            boot_data[294] = sum >> 8;
            boot_data[295] = (uint8_t)sum;
        }
        emu_t *m = emu_create(pf, boot_data);
        boot_until(m, 0xe850, 0);
        BootNv pick = boot_load_config(&b);
        size_t n;
        emu_nv_log(m, &n);
        printf("NV case %u selected=%d events=%u valid=%u\n", k, pick, (unsigned)n,
               emu_read_global(m, 0xfe009));
        static const BootNv expected[] = {BOOT_NV_AGREE, BOOT_NV_MIRROR, BOOT_NV_PRIMARY,
                                          BOOT_NV_DEFAULT, BOOT_NV_PRIMARY};
        TEST_ASSERT_EQUAL_INT(expected[k], pick);
        boot_ram_eq(m, 0x2286, 256);
        boot_ram_eq(m, 0x2008, 4);
        emu_destroy(m);
    }
}

static void boot_compare_peripherals(emu_t *m, BootBus *b)
{
    boot_resident_begin(b);
    TEST_ASSERT_FALSE(boot_resident_ready(b));
    boot_dev.reg[0x141] = 1;
    TEST_ASSERT_TRUE(boot_resident_ready(b));
    size_t n;
    uint32_t total;
    const emu_mem_access *log = emu_mem_log(m, &n, &total);
    TEST_ASSERT_EQUAL_UINT(total, n);
    unsigned j = 0;
    for (size_t i = 0; i < n; ++i) {
        uint32_t addr = log[i].addr;
        if (!log[i].write || (addr >= 0x10 && addr < 0x140)) continue;
        if (addr >= 0x140 && addr < 0x180 && log[i].pc >= 0x7fe0a4) continue;
        TEST_ASSERT_LESS_THAN(boot_dev.writes, j);
        TEST_ASSERT_EQUAL_HEX16(addr, boot_dev.addr[j]);
        TEST_ASSERT_EQUAL_HEX8(log[i].value, boot_dev.value[j++]);
    }
    TEST_ASSERT_EQUAL_UINT(boot_dev.writes, j);
    boot_ram_eq(m, 0x21e1, 9);
    boot_ram_eq(m, 0x21f0, 107);
    boot_ram_eq(m, 0x2283, 1);
    boot_ram_eq(m, 0x21da, 2);
    printf("resident IO writes=%u\n", j);
}

/* 보안 27 시드·키 함수를 원본과 비교: FE:8244(시드, PITCNT0 입력)·FE:81AB(키 확인) */
static void test_boot_sec(void)
{
    emu_t *m = emu_create(pf, df);
    /* 상주 유휴(0xE241)까지 가면 보안 타이머 PIT 채널0 이 돈다. 사이클을 흘리며 8244 를 불러 그때 PITCNT0 로 대조. */
    emu_write_global(m, 0xfd000, 0xa5);
    emu_write_global(m, 0xfd001, 0xa5);
    emu_reset_warm(m);
    boot_until(m, 0xe870, 0);
    boot_until(m, 0xe241, 0);
    int seen_lo[256] = {0}, distinct = 0;
    for (int k = 0; k < 600; k++) {
        emu_run_cycles(m, 101u + (uint32_t)((k * 53u) % 997u));
        emu_mem_trace(m, true);
        emu_regs out = boot_call(m, 0x8244, 0, NULL, 0);
        size_t n; uint32_t total;
        const emu_mem_access *log = emu_mem_log(m, &n, &total);
        int hi = -1, lo = -1;
        for (size_t i = 0; i < n; i++)
            if (!log[i].write) { if (log[i].addr == 0x34A) hi = log[i].value; else if (log[i].addr == 0x34B) lo = log[i].value; }
        TEST_ASSERT_TRUE_MESSAGE(hi >= 0 && lo >= 0, "8244 가 PITCNT0 을 안 읽음");
        uint16_t t = (uint16_t)(hi << 8 | lo);
        uint32_t seed = boot_seed(t);
        uint32_t got = (uint32_t)out.x << 16 | (uint16_t)(out.a << 8 | out.b);
        if (seed != got) { printf("시드 PITCNT0=%04X 원본=%08X C=%08X\n", t, got, seed); TEST_ASSERT_EQUAL_HEX32(got, seed); }
        if (!seen_lo[lo]++) distinct++;
    }
    printf("27 시드: 600 회 같음 (PITCNT0 하위 %d 가지)\n", distinct);
    TEST_ASSERT_TRUE(distinct > 20);

    /* 키: 저장 시드(2004:2005=하위, 2006:2007=상위)와 받은 키 4바이트로 81AB 비교 */
    int ok = 0, ng = 0;
    for (int k = 0; k < 4000; k++) {
        uint16_t sl = (uint16_t)rnd(), sh = (uint16_t)(rnd() % 3);   /* 상위는 작게(나머지 분포) */
        emu_write_global(m, 0xfc000 + 0x2004, (uint8_t)(sl >> 8));
        emu_write_global(m, 0xfc000 + 0x2005, (uint8_t)sl);
        emu_write_global(m, 0xfc000 + 0x2006, (uint8_t)(sh >> 8));
        emu_write_global(m, 0xfc000 + 0x2007, (uint8_t)sh);
        uint32_t key = boot_key(sh, sl);
        uint8_t kb[4] = { (uint8_t)(key >> 24), (uint8_t)(key >> 16), (uint8_t)(key >> 8), (uint8_t)key };
        unsigned mode = rnd() % 3;
        if (mode == 1) kb[3] ^= 1;                       /* 틀린 키 */
        if (mode == 2) { kb[0] = (uint8_t)rnd(); kb[1] = (uint8_t)rnd(); kb[2] = (uint8_t)rnd(); kb[3] = (uint8_t)rnd(); }
        for (int i = 0; i < 4; i++) emu_write_global(m, 0xfc000 + 0x2131 + i, kb[i]);
        emu_regs out = boot_call(m, 0x81AB, 0x2130, NULL, 0);     /* D=IY 포인터, 키는 IY+1.. */
        uint8_t c_bad = boot_key_ok(sh, sl, kb) ? 0 : 1;
        if (out.b != c_bad) { printf("키 시드 %04X:%04X 키 %02X%02X%02X%02X 원본=%u C=%u\n", sh, sl, kb[0],kb[1],kb[2],kb[3], out.b, c_bad); TEST_ASSERT_EQUAL_HEX8(out.b, c_bad); }
        if (out.b == 0) ok++; else ng++;
    }
    printf("27 키: 4000 회 같음 (맞음 %d, 틀림 %d)\n", ok, ng);
    TEST_ASSERT_TRUE(ok > 500 && ng > 500);
    emu_destroy(m);
}

/* 27 처리기(FE:9158) 전체를 원본과 비교: RAM 상태·요청을 넣고 응답틀·보안상태·버퍼를 대조 */
static void test_boot_sec27(void)
{
    enum { LO = 0x2000, HI = 0x2160, MSG = 0x2100 };
    static uint8_t cram[0x4000];
    emu_t *m = emu_create(pf, df);
    unsigned grant = 0, badkey = 0, lock = 0, n37 = 0, n79 = 0, n22 = 0, n33 = 0, seedok = 0;

    for (int k = 0; k < 9000; k++) {
        memset(cram, 0, sizeof cram);
        /* 보안 상태 난수 */
        uint16_t s2000 = (uint16_t)rnd(), s2002 = (uint16_t)rnd();
        uint16_t save_hi = (uint16_t)(rnd() % 4), save_lo = (uint16_t)rnd();
        uint8_t  f2155 = (uint8_t)(rnd() & 0x22);           /* bit1 풀림·bit5 시드발급 */
        uint16_t c2027 = (uint16_t)(rnd() % 4);             /* 남은 시도 0..3 */
        uint16_t d2029 = (rnd() % 4 == 0) ? (uint16_t)(1 + rnd() % 0x2710) : 0;
        uint8_t  base = (uint8_t)rnd();                     /* 2014 */
        cram[0x2000] = (uint8_t)(s2000 >> 8); cram[0x2001] = (uint8_t)s2000;
        cram[0x2002] = (uint8_t)(s2002 >> 8); cram[0x2003] = (uint8_t)s2002;
        cram[0x2004] = (uint8_t)(save_lo >> 8); cram[0x2005] = (uint8_t)save_lo;
        cram[0x2006] = (uint8_t)(save_hi >> 8); cram[0x2007] = (uint8_t)save_hi;
        cram[0x2014] = base;
        cram[0x2027] = (uint8_t)(c2027 >> 8); cram[0x2028] = (uint8_t)c2027;
        cram[0x2029] = (uint8_t)(d2029 >> 8); cram[0x202a] = (uint8_t)d2029;
        cram[0x2155] = f2155;
        /* 요청: 서브 + 키 4바이트. 짝수(키) 때 종종 올바른 키·서브로 성공 유도 */
        uint8_t sub;
        unsigned pick = rnd() % 8;
        if (pick < 3) sub = (rnd() & 1) ? 0x01 : 0xFD;      /* 시드 요청 */
        else if (pick < 5) sub = (uint8_t)(base + 1);        /* 키: 서브=2014+1 */
        else sub = (uint8_t)rnd();
        cram[MSG] = sub;
        uint32_t key = boot_key(save_hi, save_lo);
        uint8_t kb[4] = { (uint8_t)(key >> 24), (uint8_t)(key >> 16), (uint8_t)(key >> 8), (uint8_t)key };
        if (rnd() & 1) { kb[3] ^= (uint8_t)(1 + rnd() % 255); }   /* 절반은 틀린 키 */
        for (int i = 0; i < 4; i++) cram[MSG + 1 + i] = kb[i];
        /* 길이: 1·5 를 주로, 가끔 다른 값 */
        uint16_t len = (rnd() % 5 == 0) ? (uint16_t)(rnd() % 8) : ((sub & 1) ? 1 : 5);

        /* 같은 상태를 에뮬레이터에 올리고 2042(디스패처가 미리 0)·2041 비움 */
        cram[0x2041] = 0; cram[0x2042] = 0;
        emu_write_block(m, 0xfc000 + LO, &cram[LO], HI - LO);

        uint8_t args[2] = { (uint8_t)(len >> 8), (uint8_t)len };
        emu_regs out = boot_call(m, 0x9158, MSG, args, 2);
        (void)out;

        boot_sec_27(cram, MSG, len);

        for (int a = LO; a < HI; a++) {
            uint8_t ev = emu_read_global(m, 0xfc000 + a);
            if (ev != cram[a]) {
                printf("27핸들러 sub=%02X len=%u RAM %04X 원본=%02X C=%02X\n", sub, len, a, ev, cram[a]);
                TEST_ASSERT_EQUAL_HEX8(ev, cram[a]);
            }
        }
        if (cram[0x2042] == 0x37) n37++;
        else if (cram[0x2042] == 0x79) n79++;
        else if (cram[0x2042] == 0x22) n22++;
        else if (cram[0x2042] == 0x33) n33++;
        else if (cram[0x2042] == 0x35) { badkey++; if (cram[0x2028] == 2 && (cram[0x2155] & 0x20) == 0 && cram[0x202a] == 0x10) lock++; }
        else if (cram[0x2041] && (cram[0x2155] & 0x02) && cram[MSG + 1] == 0x34) grant++;
        else if (cram[0x2041] && (cram[0x2155] & 0x20)) seedok++;
    }
    printf("27 핸들러: 9000 회 같음 (시드발급 %u, 풀림 %u, 키틀림 %u, 잠금 %u, N37 %u N79 %u N22 %u N33 %u)\n",
           seedok, grant, badkey, lock, n37, n79, n22, n33);
    TEST_ASSERT_TRUE(grant > 20 && badkey > 50 && seedok > 50 && lock > 0);
    emu_destroy(m);
}

/* 디스패처 뼈대: SID 검색(9B68)·사전검사(9AE5) 를 원본과 비교 */
static void test_boot_disp(void)
{
    emu_t *m = emu_create(pf, df);

    /* SID 검색: 알려진 SID 전부 + 임의 바이트 */
    for (int t = 0; t < 512; t++) {
        uint8_t sid = (t < 256) ? (uint8_t)t : (uint8_t)rnd();
        emu_regs out = boot_call(m, 0x9B68, sid, NULL, 0);
        uint16_t addr = (uint16_t)(out.a << 8 | out.b);
        int c_idx = boot_service_row(pf, sid);
        uint16_t c_addr = (uint16_t)(0xA58D + c_idx * 0x16);
        if (addr != c_addr) { printf("검색 SID=%02X 원본=%04X C=%04X\n", sid, addr, c_addr); TEST_ASSERT_EQUAL_HEX16(addr, c_addr); }
    }

    /* 사전검사: 모든 행 × 임의 세션/길이/플래그 */
    static uint8_t cram[0x4000];
    int f0 = 0, f1 = 0;
    for (int k = 0; k < 6000; k++) {
        int idx = k % 16;
        memset(&cram[0x2140], 0, 0x40);
        memset(&cram[0x2040], 0, 0x20);
        cram[0x2146] = (uint8_t)rnd();
        uint16_t f2154 = (uint16_t)rnd(), la = (uint16_t)(rnd() % 10);
        cram[0x2154] = (uint8_t)(f2154 >> 8); cram[0x2155] = (uint8_t)f2154;
        cram[0x216a] = (uint8_t)(la >> 8); cram[0x216b] = (uint8_t)la;
        cram[0x2041] = 0; cram[0x2042] = 0;
        emu_write_global(m, 0xfc000 + 0x2146, cram[0x2146]);
        emu_write_global(m, 0xfc000 + 0x2154, cram[0x2154]);
        emu_write_global(m, 0xfc000 + 0x2155, cram[0x2155]);
        emu_write_global(m, 0xfc000 + 0x216a, cram[0x216a]);
        emu_write_global(m, 0xfc000 + 0x216b, cram[0x216b]);
        emu_write_global(m, 0xfc000 + 0x2041, 0);
        emu_write_global(m, 0xfc000 + 0x2042, 0);
        uint16_t rowaddr = (uint16_t)(0xA58D + idx * 0x16);
        emu_regs out = boot_call(m, 0x9AE5, rowaddr, NULL, 0);
        uint8_t c_fail = boot_prevalidate(pf, cram, idx);
        uint8_t e2042 = emu_read_global(m, 0xfc000 + 0x2042), e2041 = emu_read_global(m, 0xfc000 + 0x2041);
        if (out.b != c_fail || e2042 != cram[0x2042] || e2041 != cram[0x2041]) {
            printf("검사 행%d 세션%02X 2154=%04X 길이-1=%u 원본 fail=%u NRC=%02X / C fail=%u NRC=%02X\n",
                   idx, cram[0x2146], f2154, la, out.b, e2042, c_fail, cram[0x2042]);
            TEST_ASSERT_EQUAL_HEX8(out.b, c_fail);
            TEST_ASSERT_EQUAL_HEX8(e2042, cram[0x2042]);
            TEST_ASSERT_EQUAL_HEX8(e2041, cram[0x2041]);
        }
        if (c_fail) f1++; else f0++;
    }
    printf("디스패처: 검색 512 + 검사 6000 회 같음 (통과 %d, 거부 %d)\n", f0, f1);
    TEST_ASSERT_TRUE(f0 > 100 && f1 > 100);
    emu_destroy(m);
}

/* 종단 비교: 유휴 상태에서 UDS 요청을 에뮬레이터에 주입(ISO-TP SF)해 나온 응답을,
 * C 분배 백본 boot_diag_request 가 낸 응답과 바이트로 대조. 타이머·시드는 결정적이지 않아 응답만 비교. */
static void e2e_emu_resp(emu_t *m, const uint8_t *uds, uint8_t n, uint8_t *resp, int *rlen)
{
    emu_can_frame tx; uint64_t cyc;
    while (emu_can_pop_tx(m, &tx, &cyc)) {}                 /* 이전 TX 버림 */
    emu_can_frame rx = { .id = 0x7B1, .dlc = 8 };
    rx.data[0] = n;                                         /* SF PCI = 길이 */
    for (uint8_t i = 0; i < n; i++) rx.data[1 + i] = uds[i];
    emu_can_push(m, &rx);
    for (int t = 0; t < 30; t++) emu_run_cycles(m, 48000);  /* 약 7ms */
    *rlen = 0;
    if (!emu_can_pop_tx(m, &tx, &cyc)) return;
    uint8_t pci = tx.data[0] & 0xF0;
    if (pci == 0x00) {                                       /* 단일프레임 */
        int l = tx.data[0] & 0x0F;
        for (int i = 0; i < l; i++) resp[i] = tx.data[1 + i];
        *rlen = l;
    } else if (pci == 0x10) {                                /* 첫 프레임: FF + FC + CF 재조립 */
        int total = ((tx.data[0] & 0x0F) << 8) | tx.data[1];
        int got = 0;
        for (int i = 0; i < 6 && got < total; i++) resp[got++] = tx.data[2 + i];
        emu_can_frame fc = { .id = 0x7B1, .dlc = 8 };        /* 흐름제어: 0x30 = 전부 보내라 */
        fc.data[0] = 0x30;
        emu_can_push(m, &fc);
        for (int t = 0; t < 40 && got < total; t++) {
            emu_run_cycles(m, 48000);
            while (got < total && emu_can_pop_tx(m, &tx, &cyc))
                for (int i = 1; i < 8 && got < total; i++) resp[got++] = tx.data[i];  /* CF 데이터 7B */
        }
        *rlen = got;
    }
}

/* 에뮬레이터를 실제 해제 흐름으로 푼다: 10 85 → 27 01(시드) → 키 계산 → 27 02. 성공 1. */
static int e2e_unlock(emu_t *m)
{
    uint8_t r[8]; int l;
    uint8_t s85[2] = { 0x10, 0x85 }; e2e_emu_resp(m, s85, 2, r, &l);
    uint8_t s01[2] = { 0x27, 0x01 }; e2e_emu_resp(m, s01, 2, r, &l);
    if (l != 6) return 0;
    uint16_t s2000 = (uint16_t)(r[2] << 8 | r[3]), s2002 = (uint16_t)(r[4] << 8 | r[5]);
    uint32_t div = ((uint32_t)s2002 << 16) | s2000, rem = div % 50435u;
    uint8_t k[6] = { 0x27, 0x02, (uint8_t)(rem >> 24), (uint8_t)(rem >> 16), (uint8_t)(rem >> 8), (uint8_t)rem };
    e2e_emu_resp(m, k, 6, r, &l);
    return (l >= 2 && r[0] == 0x67 && r[1] == 0x02);
}




/* 34(RequestDownload) 종단 검증: 2015 를 무장(31 의 블롭검증 대체)시킨 뒤 8바이트 요청을
 * 멀티프레임으로 에뮬레이터에 주입한 응답·상태를, C h_34 결과와 대조. (플래시 쓰기는 36=블롭이라 제외) */
static void mf_tx34(emu_t *m, const uint8_t *uds, int n)
{
    emu_can_frame tx; uint64_t cyc;
    while (emu_can_pop_tx(m,&tx,&cyc)) {}
    emu_can_frame ff = { .id=0x7B1, .dlc=8 };
    ff.data[0]=(uint8_t)(0x10|((n>>8)&0x0f)); ff.data[1]=(uint8_t)n;
    for (int i=0;i<6;i++) ff.data[2+i]=uds[i];
    emu_can_push(m,&ff);
    for (int t=0;t<20;t++){ emu_run_cycles(m,48000); if (emu_can_pop_tx(m,&tx,&cyc)) break; }
    emu_can_frame cf={ .id=0x7B1, .dlc=8 }; cf.data[0]=0x21;
    for (int i=0;i<7;i++) cf.data[1+i]=(6+i<n)?uds[6+i]:0;
    emu_can_push(m,&cf);
    for (int t=0;t<40;t++) emu_run_cycles(m,48000);
}
static void test_boot_34(void)
{
    static uint8_t cram[0x4000];
    struct { uint8_t uds[8]; const char *name; } cs[] = {
        { { 0x34,0x78,0x00,0x00, 0x00,0x00,0x04,0x00 }, "34 780000 len400 (정상)" },
        { { 0x34,0x78,0x00,0x00, 0x00,0x00,0x10,0x00 }, "34 780000 len1000 (정상)" },
        { { 0x34,0x78,0x10,0x00, 0x00,0x00,0x04,0x00 }, "34 781000 len400 (정상)" },
        { { 0x34,0x70,0x00,0x00, 0x00,0x00,0x04,0x00 }, "34 700000 (범위밖 40)" },
        { { 0x34,0x7F,0xE0,0x00, 0x00,0x00,0x04,0x00 }, "34 7FE000 (범위밖 40)" },
        { { 0x34,0x78,0x00,0x00, 0x05,0x00,0x04,0x00 }, "34 byte3!=0 (NRC22)" },
    };
    int pass=0;
    for (unsigned k=0;k<sizeof cs/sizeof cs[0];k++){
        emu_t *m = emu_create(pf, df);
        emu_write_global(m,0xfd000,0xa5); emu_write_global(m,0xfd001,0xa5);
        emu_reset_warm(m); boot_until(m,0xe870,0); boot_until(m,0xe241,0);
        e2e_unlock(m);
        emu_write_global(m,0xfc000+0x2015,0x01);     /* 세그먼트0 무장 */
        { uint8_t v=emu_read_global(m,0xfc000+0x2154); emu_write_global(m,0xfc000+0x2154,(uint8_t)(v|0x04)); } /* 2154 bit2=앱검증됨(9789) */
        for (int a=0x2000;a<0x2300;a++) cram[a]=emu_read_global(m,0xfc000+a);
        memset(cram,0,0x2000); memset(&cram[0x2300],0,0x4000-0x2300);

        emu_can_frame tx; uint64_t cyc; while(emu_can_pop_tx(m,&tx,&cyc)){}
        mf_tx34(m, cs[k].uds, 8);
        uint8_t er[16]; int elen=0;
        if (emu_can_pop_tx(m,&tx,&cyc)){ int l=tx.data[0]&0x0f; for(int i=0;i<l;i++) er[i]=tx.data[1+i]; elen=l; }

        uint8_t cr[64];
        uint8_t clen = boot_diag_request(pf, df, cram, cs[k].uds, 8, cr);

        int ok = (clen==elen) && (elen==0 || memcmp(cr,er,elen)==0);
        /* 상태 대조: 201e, 201f..2026(쓸주소·크기), 2153 */
        for (int a=0x201e; a<=0x2026; a++) if (cram[a]!=emu_read_global(m,0xfc000+a)) ok=0;
        if (cram[0x2153]!=emu_read_global(m,0xfc000+0x2153)) ok=0;

        printf("34 %-26s 원본[%d]=",cs[k].name,elen);
        for(int i=0;i<elen;i++) printf("%02X ",er[i]);
        printf("/ C[%d]=",clen); for(int i=0;i<clen;i++) printf("%02X ",cr[i]);
        printf(" 201e원%02X/C%02X %s\n", emu_read_global(m,0xfc000+0x201e), cram[0x201e], ok?"OK":"<<틀림");
        if (ok) pass++;
        emu_destroy(m);
    }
    printf("34 RequestDownload: %d/%u 일치\n", pass, (unsigned)(sizeof cs/sizeof cs[0]));
    TEST_ASSERT_EQUAL_UINT(sizeof cs/sizeof cs[0], (unsigned)pass);
}

static void test_boot_e2e(void)
{
    static uint8_t cram[0x4000];
    struct { uint8_t uds[6]; uint8_t n; const char *name; int chk146; int unlock; } cases[] = {
        { { 0x3E, 0x00 }, 2, "3E 00 (TesterPresent)", 0, 0 },
        { { 0x3E, 0x80 }, 2, "3E 80 (응답 억제)", 0, 0 },
        { { 0x22, 0x00 }, 2, "22 (미지원 SID)", 0, 0 },
        { { 0x3E },       1, "3E (길이 틀림)", 0, 0 },
        { { 0x11, 0x00 }, 2, "11 00 (리셋 서브 틀림)", 0, 0 },
        { { 0x27, 0x01 }, 2, "27 01 (시드 요청)", 0, 0 },
        { { 0x10, 0x85 }, 2, "10 85 (프로그래밍 세션)", 1, 0 },
        { { 0x10, 0x90 }, 2, "10 90 (기본 세션)", 1, 0 },
        { { 0x10, 0x81 }, 2, "10 81 (기본부트 세션)", 1, 0 },
        { { 0x11, 0x01 }, 2, "11 01 (리셋 미해제)", 0, 0 },
        { { 0x21, 0x8A }, 2, "21 8A (미지원)", 0, 0 },
        { { 0x23, 0x78, 0x00, 0x00, 0x04 }, 5, "23 메모리읽기 780000(잠금)", 0, 0 },
        /* --- 해제 뒤(27 unlock) 보호 서비스 --- */
        { { 0x23, 0x78, 0x21, 0x46, 0x01 }, 5, "23 지역RAM 0x2146(해제)", 0, 1 },
        { { 0x23, 0x78, 0x20, 0x27, 0x02 }, 5, "23 지역RAM 0x2027(해제)", 0, 1 },
        { { 0x23, 0x70, 0x00, 0x00, 0x04 }, 5, "23 영역밖 NRC52(해제)", 0, 1 },
        { { 0x11, 0x01 }, 2, "11 01 (리셋·해제)", 0, 1 },
        /* --- 1A ReadDataByIdentifier: 단일프레임에 맞는 DID (해제 상태) --- */
        { { 0x1A, 0x8B }, 2, "1A 8B (NV 4B)", 0, 1 },
        { { 0x1A, 0x8C }, 2, "1A 8C (고정플래시 4B)", 0, 1 },
        { { 0x1A, 0x8D }, 2, "1A 8D (DF 1B)", 0, 1 },
        { { 0x1A, 0x8E }, 2, "1A 8E (고정플래시 2B)", 0, 1 },
        { { 0x1A, 0x93 }, 2, "1A 93 (DF 1B)", 0, 1 },
        { { 0x1A, 0x95 }, 2, "1A 95 (DF 4B)", 0, 1 },
        { { 0x1A, 0x99 }, 2, "1A 99 (NV 4B)", 0, 1 },
        { { 0x1A, 0x90 }, 2, "1A 90 (NRC12)", 0, 1 },
        /* --- 1A 다중프레임(응답 >7B): ISO-TP FF/CF 재조립 --- */
        { { 0x1A, 0x8A }, 2, "1A 8A (NV 10B·다중)", 0, 1 },
        { { 0x1A, 0x91 }, 2, "1A 91 (DF 11B·다중)", 0, 1 },
        { { 0x1A, 0x92 }, 2, "1A 92 (DF 7B·다중)", 0, 1 },
        { { 0x1A, 0x94 }, 2, "1A 94 (DF 7B·다중)", 0, 1 },
        { { 0x1A, 0x98 }, 2, "1A 98 (NV 10B·다중)", 0, 1 },
        { { 0x1A, 0x80 }, 2, "1A 80 (DF 29B·다중)", 0, 1 },
        { { 0x1A, 0x8F }, 2, "1A 8F (복합 39B·다중)", 0, 1 },
        /* --- 3B WriteDataByLocalId: NV 쓰기 (해제 상태) --- */
        { { 0x3B, 0x99, 0x11, 0x22, 0x33, 0x44 }, 6, "3B 99 (NV 4B 쓰기)", 0, 1 },
        { { 0x3B, 0x8B, 0xAA, 0xBB, 0xCC, 0xDD }, 6, "3B 8B (NV 4B 쓰기)", 0, 1 },
        { { 0x3B, 0x99, 0x11, 0x22 }, 4, "3B 99 (길이 틀림 NRC79)", 0, 1 },
        { { 0x3B, 0x77 }, 2, "3B 77 (서브 틀림 NRC12)", 0, 1 },
        /* --- 31/34/36/37: 재프로그래밍 열 (유효 경로는 P-Flash 라 보류, 도달 가능한 상태만) --- */
        { { 0x31, 0x01 }, 2, "31 01 (유효→펜딩78)", 0, 1 },
        { { 0x31, 0x01, 0x02, 0x02 }, 4, "31 01 (길이틀림 NRC22)", 0, 1 },
        { { 0x34, 0x02, 0x02, 0x7C }, 4, "34 (사전검사 NRC79)", 0, 1 },
        { { 0x36, 0x01, 0x00, 0x00 }, 4, "36 (다운로드미진행 NRC22)", 0, 1 },
        { { 0x37 }, 1, "37 (다운로드미진행 NRC22)", 0, 1 },
        /* --- 20/28/29: 단순 진단 서비스 --- */
        { { 0x20 }, 1, "20 (세션종료 류)", 0, 1 },
        { { 0x20 }, 1, "20 (점화상태)", 0, 0 },
        { { 0x28, 0x01 }, 2, "28 01 (긍정 68)", 0, 1 },
        { { 0x28, 0x02 }, 2, "28 02 (무응답)", 0, 1 },
        { { 0x28, 0x03 }, 2, "28 03 (NRC22)", 0, 1 },
        { { 0x29, 0x01 }, 2, "29 01 (긍정 69)", 0, 1 },
        { { 0x29, 0x02 }, 2, "29 02 (무응답)", 0, 1 },
        { { 0x29, 0x03 }, 2, "29 03 (NRC22)", 0, 1 },
    };
    int npass = 0;
    for (unsigned k = 0; k < sizeof cases / sizeof cases[0]; k++) {
        emu_t *m = emu_create(pf, df);
        emu_write_global(m, 0xfd000, 0xa5); emu_write_global(m, 0xfd001, 0xa5);
        emu_reset_warm(m);
        boot_until(m, 0xe870, 0); boot_until(m, 0xe241, 0);
        /* 첫 접촉 시 부트로더가 프로그래밍 세션 자동 진입(9A42, 2146→4). 3E 점화 또는 27 해제 뒤 그 상태를 C 초기값으로 */
        uint8_t junk[8]; int jl;
        if (cases[k].unlock) {
            e2e_unlock(m);
        } else {
            uint8_t prime[2] = { 0x3E, 0x00 };
            e2e_emu_resp(m, prime, 2, junk, &jl);
        }
        /* 3B 쓰기 허가 비트(200E, 원래 기동 시 8BF2 가 셋)를 무장시켜 실제 쓰기 경로를 태운다 */
        if (cases[k].uds[0] == 0x3B) emu_write_global(m, 0xfc000 + 0x200e, 0x37);
        for (int a = 0x2000; a < 0x2300; a++) cram[a] = emu_read_global(m, 0xfc000 + a);
        memset(cram, 0, 0x2000); memset(&cram[0x2300], 0, 0x4000 - 0x2300);

        uint8_t er[64]; int elen = 0;
        e2e_emu_resp(m, cases[k].uds, cases[k].n, er, &elen);
        uint8_t e146 = emu_read_global(m, 0xfc000 + 0x2146);
        /* 27 시드는 타이머 기반이라 시드 4바이트(응답 [67,sub,seed4])는 제외하고 머리만 비교 */
        int cmplen = elen;
        if (cases[k].uds[0] == 0x27 && elen == 6) cmplen = 2;

        /* 3B 쓰기: 기록된 NV 미러 영역을 요청 직후 에뮬레이터에서 떠둔다(ec0f 체크섬 0x22AC 는 제외) */
        uint8_t env[16]; uint16_t nvo = 0; uint8_t nvc = 0;
        if (cases[k].uds[0] == 0x3B) {
            switch (cases[k].uds[1]) {
            case 0x8A: nvo = 0x18; nvc = 10; break;  case 0x8B: nvo = 0x14; nvc = 4; break;
            case 0x98: nvo = 0x06; nvc = 10; break;  case 0x99: nvo = 0x02; nvc = 4; break;
            }
            for (uint8_t i = 0; i < nvc; i++) env[i] = emu_read_global(m, 0xfc000 + 0x2286 + nvo + i);
        }

        uint8_t cr[64];
        uint8_t clen = boot_diag_request(pf, df, cram, cases[k].uds, cases[k].n, cr);
        uint8_t c146 = cram[0x2146];

        int ok = (clen == elen) && (elen == 0 || memcmp(cr, er, (size_t)cmplen) == 0);
        if (cases[k].chk146 && c146 != e146) ok = 0;
        if (nvc && memcmp(&cram[0x2286 + nvo], env, nvc) != 0) ok = 0;   /* NV 쓰기 결과 대조 */
        printf("E2E %-24s 원본[%d]=", cases[k].name, elen);
        for (int i = 0; i < elen; i++) printf("%02X ", er[i]);
        printf("/ C[%d]=", clen);
        for (int i = 0; i < clen; i++) printf("%02X ", cr[i]);
        if (cases[k].chk146) printf(" | 2146 원본=%02X C=%02X", e146, c146);
        printf(" %s\n", ok ? "OK" : "<<< 다름");
        if (!ok) {
            TEST_ASSERT_EQUAL_INT(elen, clen);
            TEST_ASSERT_EQUAL_HEX8_ARRAY(er, cr, (size_t)cmplen);
            if (cases[k].chk146) TEST_ASSERT_EQUAL_HEX8(e146, c146);
        }
        npass += ok;
        emu_destroy(m);
    }
    printf("E2E: %d/%d 서비스 응답 일치\n", npass, (int)(sizeof cases / sizeof cases[0]));
    TEST_ASSERT_EQUAL_INT((int)(sizeof cases / sizeof cases[0]), npass);
}

static void test_boot_idle(void)
{
    for (int bad = 0; bad <= 1; ++bad) {
        BootBus b = boot_fixture();
        if (bad) boot_program[0x5dbf8] ^= 1;
        emu_t *m = emu_create(b.program, b.data);
        if (!bad) {
            emu_write_global(m, 0xfd000, 0xa5);
            emu_write_global(m, 0xfd001, 0xa5);
            emu_reset_warm(m);
        }
        boot_until(m, 0xe870, 0);
        emu_mem_trace_range(m, true, 0, 0x367);
        boot_until(m, 0xe241, 0);
        boot_compare_peripherals(m, &b);
        emu_mem_trace(m, false);
        boot_ram[0x21ee] = bad ? 2 : 1;
        bool announce = boot_idle_start(&b);
        boot_ram_eq(m, 0x2151, 2);
        boot_ram_eq(m, 0x2029, 2);
        boot_ram_eq(m, 0x21de, 1);
        boot_ram_eq(m, 0x216c, 2);
        TEST_ASSERT_FALSE(boot_idle_tick(&b));
        uint64_t start = emu_cycles(m);
        unsigned limit = bad ? 1050 : 6000;
        unsigned count = 0;
        bool expired = false;
        for (unsigned t = 0; t <= limit; ++t) {
            if (t) {
                uint64_t target = start + (uint64_t)t * 480000;
                TEST_ASSERT_EQUAL_INT(EMU_RUNNING, emu_run_cycles(m, target - emu_cycles(m)));
                for (unsigned ms = 0; ms < 10; ++ms) {
                    boot_dev.writes = 0;
                    boot_dev.reg[0x345] |= 1;
                    expired = boot_idle_tick(&b);
                    TEST_ASSERT_EQUAL_UINT(4, boot_dev.writes);
                    TEST_ASSERT_EQUAL_INT(!bad && t == limit && ms == 9, expired);
                }
            }
            boot_ram_eq(m, 0x2029, 2);
            boot_ram_eq(m, 0x2151, 2);
            if (!expired) TEST_ASSERT_EQUAL_HEX8(boot_dev.reg[8], emu_port_output(m, 8));
            emu_can_frame frame;
            uint64_t cycle;
            while (emu_can_pop_tx(m, &frame, &cycle)) {
                TEST_ASSERT_TRUE(announce && t == 0);
                TEST_ASSERT_EQUAL_HEX32(0x7b9, frame.id);
                TEST_ASSERT_EQUAL_UINT8(8, frame.dlc);
                ++count;
            }
            if (t == 0 && announce) boot_idle_tx_done(&b);
        }
        TEST_ASSERT_EQUAL_UINT(announce ? 1 : 0, count);
        if (expired) {
            TEST_ASSERT_EQUAL_INT(EMU_HALT, emu_run_cycles(m, 480000));
            emu_regs r;
            emu_get_regs(m, &r);
            TEST_ASSERT_EQUAL_HEX16(0x816e, r.pc);
            TEST_ASSERT_EQUAL_HEX8(0xfe, r.ppage);
            emu_reset_warm(m);
            boot_until(m, 0xcdd1, 0);
        }
        size_t n;
        emu_nv_log(m, &n);
        TEST_ASSERT_EQUAL_UINT(0, n);
        TEST_ASSERT_EQUAL_UINT(0, emu_pwm_log(m,NULL,0,NULL));
        printf("idle invalid=%d snapshots=%u tx=%u cop=%d\n", bad, limit + 1, count, expired);
        emu_destroy(m);
    }
}
