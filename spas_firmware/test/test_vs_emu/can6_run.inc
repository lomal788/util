/* 65C–68D: 원본 전체와 C 혼자를 전원 켬부터 돌려 여덟 프레임의 바이트와 보낸 틱을 견준다 (test_main.c 가 포함한다. sm_run.inc 의 sm_case)
 *
 * 이 차의 NV+227 은 0 이라 프레임이 나가지 않는다. 양쪽 NV 영상의 그 칸을 1(센서 거리)·2(주차)로 똑같이 바꾼다.
 * 주행 상황은 다른 시험의 것을 그대로 쓴다: 기본 흐름, 고장, 진단, 주차 끝까지(탐지·조향).
 */
static int c6_kind;
static void (*c6_in)(int);
static void in_c6(int t)
{
	if (t > 140 && t < 450) iv_wr(NV_IMG_LO + 0x227, (uint8_t)(0xA0 | c6_kind));
	if (c6_in) c6_in(t);
}
static void c6_case(const char *name, int kind, int ticks, void (*in)(int))
{
	char m[64];
	int n[SR_IDN] = { 0 }, pg[4] = { 0 };
	c6_kind = kind; c6_in = in;
	snprintf(m, sizeof m, "%s, 관찰 %d", name, kind);
	sm_case(m, ticks, in_c6);
	for (int i = 0; i < sr_ofn; i++) for (int k = 0; k < SR_IDN; k++) if (sr_of[i].id == sr_id[k]) { n[k]++; if (k >= 6) pg[k - 6] |= 1 << (sr_of[i].d[0] & 15); }
	printf("  프레임:");
	for (int k = 0; k < SR_IDN; k++) printf(" %03X %d", sr_id[k], n[k]);
	printf(", 쪽 %X %X %X %X\n", pg[0], pg[1], pg[2], pg[3]);
	for (int k = 2; k < SR_IDN; k++) TEST_ASSERT_TRUE(n[k] > ticks / 4 - 160);
	if (kind == 2) TEST_ASSERT_TRUE(pg[0] == 0x1FFF && pg[1] == 0xFF && pg[2] == 0x3F && pg[3] == 0x3F);
}
static void test_can6_run_basic(void) { c6_case("기본 흐름", 1, 2500, in_sm_basic); c6_case("기본 흐름", 2, 2500, in_sm_basic); c6_case("기본 흐름", 3, 700, in_sm_basic); }
static void test_can6_run_fault(void) { sm_kind = 0; c6_case("고장", 1, 2900, in_sm_fault); c6_case("고장", 2, 2900, in_sm_fault); }
static void test_can6_run_diag(void) { c6_case("진단", 1, 2600, in_sm_diag); c6_case("진단", 2, 2600, in_sm_diag); }
static void c6_car(int kind) { static const car_set tab[] = { { 1, 60, 100, 0, 20, 3, 0, 3900, 0 }, { 0 } }; car_tab = tab; sm_seed = 77; c6_case("오른쪽 주차", kind, 5000, in_car); }
static void test_can6_run_car1(void) { c6_car(1); }
static void test_can6_run_car2(void) { c6_car(2); }
static void test_can6_run_left(void) { static const car_set tab[] = { { 2, 55, 80, 0, 20, 3, 0, 4300, 0 }, { 0 } }; car_tab = tab; sm_seed = 77; c6_case("왼쪽 주차", 2, 5400, in_car); }
