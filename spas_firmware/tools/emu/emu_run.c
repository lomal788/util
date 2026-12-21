/* emu_s12x 실행기: 원본 이미지를 리셋부터 돌리고 상태를 출력한다.
 *
 *   emu_run [-p P-Flash.bin] [-d D-Flash.bin] [-c 사이클] [-t 틱] [-u 글로벌PC] [-l 최근PC수] [-r]
 *     -c  최대 사이클(기본 50,000,000)
 *     -t  스케줄러 틱 수만큼 진행(그동안 -c 가 상한)
 *     -u  이 글로벌 PC 에 처음 도달하면 멈춘다(16진)
 *     -l  멈출 때 최근 실행 PC 를 이만큼 출력(기본 32)
 *     -r  모델링하지 않은 레지스터 접근 목록 출력
 *     -v  최근 PC 를 명령 바이트·레지스터와 함께 출력
 *     -L  파일  실행한 명령 주소별로 관찰한 길이(다음 PC - PC, 1–8)와 호출·인터럽트 진입 여부를 csv 로 쓴다(디코더 대조용)
 *     -B  BGND 에서 멈춘다(기본: 기록하고 다음 명령으로 진행)
 *     -R  자기 자신으로 가는 분기(COP 리셋 대기)에서 전원이 아닌 리셋을 한다(기본: 멈춤)
 *     -T  파일  BGND 분류표(기본 build/bgnd_traps.csv, tools/emu/bgnd_report.py 출력). 밟은 BGND 보고에 분류를 붙인다
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "emu.h"

#define RING 4096

static uint32_t ring[RING];
static emu_regs ring_r[RING];
static uint32_t ring_n;
static int verbose;
static uint8_t lenmask[0x60000]; /* P-Flash 오프셋별 관찰된 명령 길이(비트 n = n+1 바이트) */
static uint32_t prev_pc = 0xFFFFFFFFu;

static int pf_off(uint32_t g)
{
	if (g < 0x400000u || g > 0x7FFFFFu) return -1;
	unsigned page = (g >> 14) & 0xFF, off = g & 0x3FFF;
	if (page >= 0xE0 && page <= 0xE7) return (int)((page - 0xE0) * 0x4000u + off);
	if (page >= 0xF0) return (int)(0x20000u + (page - 0xF0) * 0x4000u + off);
	return -1;
}
static uint32_t until = 0xFFFFFFFFu;
static int until_hit;

static void trace(void *user, emu_t *e, uint32_t pc)
{
	(void)user;
	if (prev_pc != 0xFFFFFFFFu && pc > prev_pc && pc - prev_pc <= 8) {
		int o = pf_off(prev_pc);
		if (o >= 0) lenmask[o] |= (uint8_t)(1u << (pc - prev_pc - 1));
	}
	prev_pc = pc;
	emu_get_regs(e, &ring_r[ring_n % RING]);
	ring[ring_n++ % RING] = pc;
	if (pc == until) until_hit = 1;
}

static uint8_t *load(const char *path, size_t want)
{
	FILE *f = fopen(path, "rb");
	if (!f) { fprintf(stderr, "cannot open %s\n", path); exit(1); }
	uint8_t *buf = malloc(want);
	size_t n = fread(buf, 1, want, f);
	fclose(f);
	if (n != want) { fprintf(stderr, "%s: %zu bytes, expected %zu\n", path, n, want); exit(1); }
	return buf;
}

/* bgnd_traps.csv: address,local,kind,function,via,next_byte */
#define TRAP_MAX 1024
static struct { uint32_t g; char local[12], kind[16], func[48]; } traps[TRAP_MAX];
static int ntraps;

static void load_traps(const char *path)
{
	FILE *f = fopen(path, "r");
	if (!f) return;
	char line[256];
	if (!fgets(line, sizeof line, f)) { fclose(f); return; }
	while (ntraps < TRAP_MAX && fgets(line, sizeof line, f)) {
		char *col[6] = { 0 };
		int k = 0;
		for (char *t = strtok(line, ",\r\n"); t && k < 6; t = strtok(NULL, ",\r\n")) col[k++] = t;
		if (k < 4) continue;
		traps[ntraps].g = (uint32_t)strtoul(col[0], NULL, 16);
		snprintf(traps[ntraps].local, sizeof traps[0].local, "%s", col[1]);
		snprintf(traps[ntraps].kind, sizeof traps[0].kind, "%s", col[2]);
		snprintf(traps[ntraps].func, sizeof traps[0].func, "%s", col[3]);
		ntraps++;
	}
	fclose(f);
}

static int find_trap(uint32_t g)
{
	for (int i = 0; i < ntraps; i++) if (traps[i].g == g) return i;
	return -1;
}

static void report_bgnd(emu_t *e)
{
	size_t n;
	uint32_t total;
	const emu_bgnd_event *b = emu_bgnd_log(e, &n, &total);
	printf("bgnd traps hit: %u\n", total);
	/* 주소별로 묶어 첫 틱·첫 사이클·횟수를 낸다 */
	for (size_t i = 0; i < n; i++) {
		size_t j;
		for (j = 0; j < i; j++) if (b[j].pc == b[i].pc) break;
		if (j < i) continue;
		unsigned count = 0;
		for (size_t k = i; k < n; k++) if (b[k].pc == b[i].pc) count++;
		int t = find_trap(b[i].pc);
		printf("  BGND %06X %-8s %-13s x%u first tick=%u cycle=%llu %s\n", b[i].pc, t >= 0 ? traps[t].local : "?",
		       t >= 0 ? traps[t].kind : "unlisted", count, b[i].tick, (unsigned long long)b[i].cycle, t >= 0 ? traps[t].func : "");
	}
	if (total > n) printf("  (first %zu of %u recorded)\n", n, total);
}

static void dump_regs(emu_t *e)
{
	emu_regs r;
	emu_get_regs(e, &r);
	printf("PC=%04X (%06X) A=%02X B=%02X X=%04X Y=%04X SP=%04X CCR=%03X PPAGE=%02X RPAGE=%02X EPAGE=%02X GPAGE=%02X DIRECT=%02X\n",
	       r.pc, emu_local_to_global(e, r.pc), r.a, r.b, r.x, r.y, r.sp, r.ccr, r.ppage, r.rpage, r.epage, r.gpage, r.direct);
}

int main(int argc, char **argv)
{
	const char *pp = "org/P-Flash.bin", *dp = "org/D-Flash.bin";
	uint64_t cycles = 50000000ull;
	uint32_t ticks = 0;
	int last = 32, show_regs = 0;
	const char *len_out = NULL, *trap_csv = "build/bgnd_traps.csv";
	int bgnd_halt = 0, hang_reset = 0;

	for (int i = 1; i < argc; i++) {
		const char *a = argv[i];
		const char *v = i + 1 < argc ? argv[i + 1] : NULL;
		if (!strcmp(a, "-p") && v) { pp = v; i++; }
		else if (!strcmp(a, "-d") && v) { dp = v; i++; }
		else if (!strcmp(a, "-c") && v) { cycles = strtoull(v, NULL, 0); i++; }
		else if (!strcmp(a, "-t") && v) { ticks = (uint32_t)strtoul(v, NULL, 0); i++; }
		else if (!strcmp(a, "-u") && v) { until = (uint32_t)strtoul(v, NULL, 16); i++; }
		else if (!strcmp(a, "-l") && v) { last = atoi(v); i++; }
		else if (!strcmp(a, "-r")) show_regs = 1;
		else if (!strcmp(a, "-v")) verbose = 1;
		else if (!strcmp(a, "-L") && v) { len_out = v; i++; }
		else if (!strcmp(a, "-B")) bgnd_halt = 1;
		else if (!strcmp(a, "-R")) hang_reset = 1;
		else if (!strcmp(a, "-T") && v) { trap_csv = v; i++; }
		else { fprintf(stderr, "unknown argument %s\n", a); return 2; }
	}

	uint8_t *p = load(pp, EMU_PFLASH_SIZE), *d = load(dp, EMU_DFLASH_SIZE);
	emu_t *e = emu_create(p, d);
	emu_set_trace(e, trace, NULL);
	emu_set_bgnd_halt(e, bgnd_halt != 0);
	emu_set_hang_reset(e, hang_reset != 0);
	load_traps(trap_csv);

	uint32_t done = 0;
	if (ticks) {
		done = emu_run_ticks(e, ticks, cycles);
	} else {
		uint64_t end = emu_cycles(e) + cycles;
		while (emu_cycles(e) < end && !until_hit && emu_step(e) != EMU_HALT) {}
	}

	static const char *names[] = { "running", "wait", "stop", "halt" };
	printf("state=%s cycles=%llu insns=%llu", names[emu_state(e)], (unsigned long long)emu_cycles(e),
	       (unsigned long long)emu_instructions(e));
	if (ticks) printf(" ticks=%u/%u", done, ticks);
	if (until_hit) printf(" reached %06X", until);
	printf("\n");
	if (emu_state(e) == EMU_HALT) printf("halt: %s\n", emu_halt_reason(e));
	dump_regs(e);

	if (last > 0) {
		uint32_t n = ring_n < (uint32_t)last ? ring_n : (uint32_t)last;
		if (n > RING) n = RING;
		printf("last %u PCs:", n);
		for (uint32_t i = ring_n - n; i < ring_n; i++) {
			if (verbose) {
				const emu_regs *r = &ring_r[i % RING];
				uint8_t op[6];
				for (int k = 0; k < 6; k++) op[k] = emu_read_global(e, ring[i % RING] + k);
				printf("\n  %06X  %02X %02X %02X %02X %02X %02X  A=%02X B=%02X X=%04X Y=%04X SP=%04X CCR=%03X PP=%02X GP=%02X",
				       ring[i % RING], op[0], op[1], op[2], op[3], op[4], op[5], r->a, r->b, r->x, r->y, r->sp, r->ccr,
				       r->ppage, r->gpage);
			} else {
				printf(" %06X", ring[i % RING]);
			}
		}
		printf("\n");
	}

	size_t n;
	uint32_t total;
	const emu_unmapped *um = emu_unmapped_log(e, &n, &total);
	printf("unmapped accesses: %u\n", total);
	for (size_t i = 0; i < n && i < 16; i++) printf("  %s %06X at %06X\n", um[i].write ? "W" : "R", um[i].g, um[i].pc);

	const emu_reg_use *ru = emu_reg_log(e, &n);
	printf("unmodeled registers: %zu\n", n);
	if (show_regs)
		for (size_t i = 0; i < n; i++)
			printf("  %04X r=%u w=%u first_pc=%06X\n", ru[i].addr, ru[i].reads, ru[i].writes, ru[i].first_pc);

	report_bgnd(e);
	{
		size_t nh;
		uint32_t th;
		const emu_bgnd_event *h = emu_hang_log(e, &nh, &th);
		printf("reset waits (branch to self): %u\n", th);
		for (size_t i = 0; i < nh && i < 16; i++)
			printf("  %06X tick=%u cycle=%llu\n", h[i].pc, h[i].tick, (unsigned long long)h[i].cycle);
	}

	size_t npwm;
	printf("pwm register writes: %u\n", emu_pwm_log(e, NULL, 0, &npwm));

	const emu_nv_event *nv = emu_nv_log(e, &n);
	printf("flash commands: %zu\n", n);
	for (size_t i = 0; i < n && i < 16; i++)
		printf("  cmd=%02X addr=%06X words=%u status=%02X\n", nv[i].cmd, nv[i].addr, nv[i].nwords, nv[i].status);

	emu_can_frame f;
	uint64_t at;
	int ntx = 0;
	while (emu_can_pop_tx(e, &f, &at)) {
		if (ntx++ < 20) {
			printf("  tx %03X [%u]", f.id, f.dlc);
			for (int k = 0; k < f.dlc && k < 8; k++) printf(" %02X", f.data[k]);
			printf(" @%llu\n", (unsigned long long)at);
		}
	}
	printf("can tx frames: %d\n", ntx);

	const uint8_t *cov = emu_cover_map(e, &n);
	size_t exec = 0, cond = 0, both = 0;
	for (size_t i = 0; i < n; i++) {
		if (cov[i] & EMU_COV_EXEC) exec++;
		if (cov[i] & EMU_COV_COND) {
			cond++;
			if ((cov[i] & (EMU_COV_TAKEN | EMU_COV_NOT)) == (EMU_COV_TAKEN | EMU_COV_NOT)) both++;
		}
	}
	printf("coverage: %zu instructions, %zu conditional branches (%zu both ways)\n", exec, cond, both);

	if (len_out) {
		FILE *lf = fopen(len_out, "w");
		if (lf) {
			fprintf(lf, "offset,mask,entry\n");
			for (int o = 0; o < 0x60000; o++)
				if (lenmask[o]) fprintf(lf, "%X,%X,%d\n", o, lenmask[o], (cov[o] & EMU_COV_ENTRY) ? 1 : 0);
			fclose(lf);
		}
	}

	int rc = emu_state(e) == EMU_HALT ? 1 : 0;
	emu_destroy(e);
	free(p);
	free(d);
	return rc;
}
