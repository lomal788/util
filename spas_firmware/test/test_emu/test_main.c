/* emu_s12x native 빌드 확인 (pio test -e native -f test_emu, gcc 필요).
 * 원본 이미지 org/P-Flash.bin, org/D-Flash.bin 을 읽어 앱 main 진입까지 실행하고, emu_call 로 원본 함수 하나를 부른다.
 * Python 쪽 자세한 시험은 tools/emu/test_us_call.py. */
#include <stdio.h>
#include <stdlib.h>
#include <unity.h>

#include "emu.h"

static uint8_t *load(const char *path, size_t n)
{
	FILE *f = fopen(path, "rb");
	if (!f) return NULL;
	uint8_t *b = malloc(n);
	size_t got = fread(b, 1, n, f);
	fclose(f);
	if (got != n) { free(b); return NULL; }
	return b;
}

static emu_t *e;

void setUp(void) {}
void tearDown(void) {}

static void test_boot_to_ticks(void)
{
	TEST_ASSERT_EQUAL_UINT32(20, emu_run_ticks(e, 20, 100000000ull));
	TEST_ASSERT_EQUAL_INT(EMU_RUNNING, emu_state(e));
}

/* FUN_794374 (E5:8374): [0FD836] == 3 이면 B = 1 */
static void test_call_and_trace(void)
{
	emu_regs r;
	emu_get_regs(e, &r);
	r.ccr |= 0x10;
	r.sp = 0x3F00;
	for (int val = 2; val <= 3; val++) {
		emu_write_global(e, 0x0FD836, (uint8_t)val);
		emu_mem_trace(e, true);
		emu_regs out;
		int res = emu_call(e, 0xE5, 0x8374, true, &r, NULL, 0, &out, 100000);
		emu_mem_trace(e, false);
		TEST_ASSERT_EQUAL_INT(EMU_CALL_RETURNED, res);
		TEST_ASSERT_EQUAL_UINT8(val == 3 ? 1 : 0, out.b);
		size_t n;
		const emu_mem_access *log = emu_mem_log(e, &n, NULL);
		int seen = 0;
		for (size_t i = 0; i < n; i++)
			if (log[i].addr == 0x0FD836 && !log[i].write && log[i].value == val) seen++;
		TEST_ASSERT_EQUAL_INT(1, seen);
	}
}

int main(void)
{
	uint8_t *p = load("org/P-Flash.bin", EMU_PFLASH_SIZE), *d = load("org/D-Flash.bin", EMU_DFLASH_SIZE);
	if (!p || !d) { printf("org/P-Flash.bin, org/D-Flash.bin not found (run from project root)\n"); return 1; }
	e = emu_create(p, d);
	UNITY_BEGIN();
	RUN_TEST(test_boot_to_ticks);
	RUN_TEST(test_call_and_trace);
	int rc = UNITY_END();
	emu_destroy(e);
	free(p);
	free(d);
	return rc;
}
