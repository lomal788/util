/* 소리: 원본 전체를 전원 켬부터 돌리며 C 와, C 혼자 돈 것을 견준다 (test_main.c 가 포함한다. sm_run.inc 의 sm_case)
 *
 * 이 차의 사양은 거리·안내 소리를 505 로 보내고 부저는 진단 30 에서만 울린다. 부저를 직접 울리는 사양([1183] = 1)은
 * 양쪽 NV 영상과 사양 칸을 똑같이 바꿔 만든다: 원본의 F3 경로가 도는 유일한 길이라서다.
 */
static int sn_loud(void) { int n = 0; for (int i = 0; i < ss_n[0]; i++) n += ss[0][i].op.kind == HAL_PC_SND_OUT && (ss[0][i].op.v & 0x7F); return n; }
static int sn_pitches(void) { uint8_t p[256] = { 0 }; int n = 0; for (int i = 0; i < ss_n[0]; i++) if (ss[0][i].op.kind == HAL_PC_SND_PITCH && !p[ss[0][i].op.v]++) n++; return n; }

static int sn_kind;
static void sn_own(int t)                     /* 부저를 직접 울리는 사양 */
{
	if (t > 140) iv_wr(0x1378, 0);            /* 경고 모듈은 다시 준비할 때마다 이 칸을 읽는다 */
	if (t == 450) iv_wr(0x1183, 1);
	if (sn_kind && t > 140 && t < 450) {      /* 크기·되풀이·바꿔 가기 값도 여러 가지로 */
		uint32_t was = sm_seed;
		sm_seed = 0x91u * (unsigned)sn_kind;
		for (int o = 0x213; o <= 0x226; o++) iv_wr((uint16_t)(NV_IMG_LO + o), (uint8_t)(1 + sm_rnd(o, 1) % 9));
		for (int o = 0x332; o <= 0x335; o++) iv_wr((uint16_t)(NV_IMG_LO + o), (uint8_t)(1 + sm_rnd(o, 1) % 9));
		for (int o = 0x2EA; o <= 0x320; o++) if (o < 0x2F6 || o >= 0x30A) iv_wr((uint16_t)(NV_IMG_LO + o), (uint8_t)(1 + sm_rnd(o, 2) % 14));
		for (int o = 0x300; o < 0x30A; o++) iv_wr((uint16_t)(NV_IMG_LO + o), (uint8_t)(sm_rnd(o, 3) % 10));
		iv_wr(NV_IMG_LO + 0x202, (uint8_t)(sm_rnd(1, 4) % 5));
		sm_seed = was;
	}
}
static void sn_dist(int rear, int front) { for (int c = 0; c < 8; c++) { iv_echo(c, 0, c < 4 ? rear : front); iv_echo(c, 2, c < 4 ? rear : front); } }

/* 1. 후진·전진 거리 소리: 뒤만, 앞만, 겹침(비슷·같음·앞이 가까움), 단계마다, 둘 다 이어지는 소리 */
static void in_sn_dist(int t)
{
	static const struct { int t, rear, front; } s[] = {
		{ 760, 110, 0 }, { 860, 80, 0 }, { 960, 55, 0 }, { 1060, 35, 0 }, { 1160, 25, 0 }, { 1260, 0, 0 },
		{ 1360, 0, 90 }, { 1460, 0, 55 }, { 1560, 0, 28 },
		{ 1660, 60, 90 }, { 1760, 60, 62 }, { 1860, 62, 60 }, { 1960, 70, 45 }, { 2060, 45, 70 }, { 2160, 25, 25 }, { 2360, 25, 60 }, { 2460, 60, 25 }, { 2560, 0, 0 },
		{ 2700, 40, 40 }, { 2800, 100, 100 },
	};
	CLEAR_DTC(t);
	sn_own(t);
	if (t == 600) iv.gear = 7;
	for (unsigned i = 0; i < sizeof s / sizeof s[0]; i++) if (t == s[i].t) sn_dist(s[i].rear, s[i].front);
	if (t == 2900) iv.gear = 5;
	if (t == 2980) iv.gear = 7;
}
static void test_snd_run_dist(void)
{
	for (sn_kind = 0; sn_kind < 2; sn_kind++) { sm_case(sn_kind ? "거리 소리 (바꾼 값)" : "거리 소리", 3060, in_sn_dist); TEST_ASSERT_TRUE(sn_loud() > 60 && sn_pitches() >= 2); }
}
/* 2. 켤 때 소리, 고장 소리, SPAS 안내, 거리 소리 가운데 고장·전원 끊김·다시 켬 */
static void in_sn_say(int t)
{
	CLEAR_DTC(t);
	sn_own(t);
	if (t == 600) iv.gear = 5;
	if (t == 700) iv_pm7(1);                  /* SPAS 를 켜고 끄는 안내 */
	if (t == 725) iv_pm7(0);
	if (t == 850) { iv.gear = 7; sn_dist(45, 0); }
	if (t == 1150) { iv_echo(1, 0, -1); iv_echo(1, 1, -1); iv_echo(1, 2, -1); }       /* 거리 소리 가운데 센서 고장 */
	if (t == 1450) { iv_all(0); sn_dist(0, 0); }
	if (t == 1500) iv.gear = 0;
	if (t == 1560) { iv.gear = 7; sn_dist(30, 0); }
	if (t == 1900) iv_volt(0, 0x40);          /* 거리 소리가 나는 가운데 전원이 꺼진다 */
	if (t == 2060) { iv_volt(0, 0x94); iv.gear = 0; }
	if (t == 2120) iv.gear = 7;
	if (t == 2235) iv_volt(0, 0x30);          /* 켤 때 소리가 나는 가운데 */
	if (t == 2300) { iv_volt(0, 0x94); iv.gear = 0; }
	if (t == 2360) iv.gear = 7;
	if (t == 2700) { iv_echo(6, 0, -1); iv_echo(6, 1, -1); iv_echo(6, 2, -1); }
	if (t == 2900) iv_volt(0, 0x30);          /* 고장 소리가 나는 가운데 */
	if (t == 3000) iv_volt(0, 0x94);          /* R 인 채로 켜진다 */
}
static void test_snd_run_say(void)
{
	for (sn_kind = 0; sn_kind < 3; sn_kind++) { sm_case(sn_kind ? "안내·고장 소리 (바꾼 값)" : "안내·고장 소리", 3100, in_sn_say); TEST_ASSERT_TRUE(sn_loud() > 60); }
}
/* 3. 거리 소리 가운데 진단 30 켜기·끄기·끝, 세션이 끝나 풀림 */
static void in_sn_diag(int t)
{
	CLEAR_DTC(t);
	sn_own(t);
	if (t == 600) { iv.gear = 7; sn_dist(60, 0); }
	if (t > 900 && t < 1900 && t % 100 == 50) IV_DIAG(0x3E, 0);
	switch (t) {
	case 900: IV_DIAG(0x10, 0x90); break;
	case 960: IV_DIAG(0x30, 0, 7, 1); break;
	case 1060: sn_dist(30, 80); break;
	case 1130: IV_DIAG(0x30, 0, 7, 0); break;
	case 1230: IV_DIAG(0x30, 0, 7, 1); break;
	case 1330: IV_DIAG(0x30, 0, 0); break;
	case 1500: IV_DIAG(0x30, 0, 7, 1); break;
	case 1560: IV_DIAG(0x30, 0, 0); break;
	case 1600: IV_DIAG(0x10, 0xFA); break;
	case 1660: IV_DIAG(0x30, 0, 7, 1); break;
	case 1720: IV_DIAG(0x30, 0, 7, 0); break;
	case 1780: IV_DIAG(0x30, 0, 7, 1); break;
	default: break;                           /* 1900 부터 3E 가 없어 S3 로 끝난다 */
	}
}
static void test_snd_run_diag(void) { sn_kind = 0; sm_case("진단 30 과 거리 소리", 3000, in_sn_diag); TEST_ASSERT_TRUE(sn_loud() > 40); }
/* 4. 부저 되읽기: 조용할 때 끊김, 울릴 때 합선·끊김, 풀림 */
static void in_sn_line(int t)
{
	CLEAR_DTC(t);
	sn_own(t);
	if (t == 600) { iv.gear = 7; sn_dist(60, 0); }
	switch (t) {
	case 900: iv_an3(5); break;               /* 합선 */
	case 1200: iv_an3(0x28); break;
	case 1350: iv_pj7(1); iv_an3(5); break;   /* 끊김 */
	case 1600: iv_pj7(0); iv_an3(0x28); break;
	case 1700: sn_dist(25, 0); break;
	case 1800: iv_an3(8); break;
	case 1950: iv_an3(0x10); break;
	case 2050: iv_an3(0x28); break;
	case 2150: iv.gear = 5; sn_dist(0, 0); break;
	case 2250: iv_pj7(1); break;              /* 조용할 때 끊김 */
	case 2500: iv_pj7(0); break;
	case 2600: iv.gear = 7; sn_dist(35, 35); break;
	case 2700: iv_an3(3); break;
	default: break;
	}
}
static void test_snd_run_line(void) { sn_kind = 0; sm_case("부저 고장", 3000, in_sn_line); TEST_ASSERT_TRUE(sn_loud() > 40); }
