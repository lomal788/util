/* 원본 전체를 시나리오로 돌리며 함수 입구의 상태를 모은다: cap.exe <시나리오> <나올 파일> */
#define main tm_main
#include "test_main.c"
#undef main
#include "ftab.inc"       /* static const struct { uint32_t g; } ft[] */
typedef struct { uint32_t fi; uint16_t sp; uint8_t a, b; uint16_t x, y; uint32_t t; uint8_t lo[0x3000], hi[0x2000]; } snap;
static int16_t *hot; static uint32_t hits[2000], nextn[2000]; static FILE *out;
static void (*cin)(int); static int cend, cdone, ctick; static long nsnap;
static void ctrace(void *u, emu_t *em, uint32_t pc)
{
	(void)u;
	if (pc < 0x400000 || pc >= 0x800000 || cdone) return;
	if (pc == SR_TICK) { emu_can_frame f; while (emu_can_pop_tx(em, &f, NULL)) {} ctick = ew(0x1320); if (ctick >= cend) { cdone = 1; return; } iv_bus(ctick); cin(ctick); return; }
	int k = hot[pc - 0x400000]; if (!k) return; k--;
	if (++hits[k] < nextn[k]) return;
	nextn[k] = hits[k] < 6 ? hits[k] + 1 : hits[k] + hits[k] / 2;
	emu_regs r; emu_get_regs(em, &r);
	static snap s; s.fi = ft[k].g; s.sp = r.sp; s.a = r.a; s.b = r.b; s.x = r.x; s.y = r.y; s.t = ctick;
	emu_read_block(em, 0xFD000, s.lo, 0x3000); emu_read_block(em, 0xFA000, s.hi, 0x2000);
	fwrite(&s, sizeof s, 1, out); nsnap++;
}
#include "scen.inc"
int main(int argc, char **argv)
{
	(void)argc;
	pf = load("org/P-Flash.bin", EMU_PFLASH_SIZE); df = load("org/D-Flash.bin", EMU_DFLASH_SIZE);
	hot = calloc(0x400000, 2); for (int i = 0; i < FT_N; i++) { hot[ft[i].g - 0x400000] = (int16_t)(i + 1); nextn[i] = 1; }
	int si = -1; for (int i = 0; i < (int)(sizeof scen / sizeof scen[0]); i++) if (!strcmp(scen[i].name, argv[1])) si = i;
	if (si < 0) return 2;
	scen_arg = scen[si].arg; cend = scen[si].ticks; cin = scen[si].in;
	out = fopen(argv[2], "wb");
	hal_pc_reset(); e = emu_create(pf, df);
	iv_reset(0); iv_start(); iv_swap(); so_echo_swap = iv_swap; rt_reset();
	nv_run_to(0x7E4F0F);
	emu_set_trace(e, ctrace, NULL);
	uint64_t lim = emu_cycles(e) + 40000000ull + (uint64_t)cend * 600000ull;
	int sw = 0;
	while (!cdone && emu_cycles(e) < lim) { if (emu_run_cycles(e, 20000) == EMU_HALT) { printf("멈춤 %s\n", emu_halt_reason(e)); break; } if (ctick != sw) { sw = ctick; iv_swap(); } }
	fclose(out);
	int n = 0; for (int i = 0; i < FT_N; i++) n += hits[i] != 0;
	size_t bn; uint32_t bt; emu_bgnd_log(e, &bn, &bt);
	printf("%s: 틱 %d 함수 %d/%d 표본 %ld 모드 %X 242E %02X BB55 %02X 줄 %d %d BGND %u\n", argv[1], ctick, n, FT_N, nsnap, eb(K_MODE), eb(0x242E), eb(0xBB55), eb(0x331C), eb(0x32A3), (unsigned)bt);
	if (getenv("CAP_MISS")) for (int i = 0; i < FT_N; i++) if (!hits[i]) printf("%06X ", (unsigned)ft[i].g);
	return 0;
}
