/* 소리 출력 견주기: 원본이 쓴 PWM·핀 레지스터 ↔ hal_pc 의 부저 기록 (test_main.c 가 포함한다) */
/* ------------------------------------------------------------ 원본의 출력: 레지스터에 쓴 것을 HAL 호출의 뜻으로 */

#define SND_MAX 1024
static hal_pc_snd_op sno[SND_MAX];
static int sno_n;
static struct { uint8_t pe, pp, pwme, dty5; } snr;       /* 08, 258, 300, 321 */
static void snr_take(void) { snr.pe = emu_read_global(e, 8); snr.pp = emu_read_global(e, 0x258); snr.pwme = emu_read_global(e, 0x300); snr.dty5 = emu_read_global(e, 0x321); }
static void sno_put(hal_pc_snd_kind k, uint8_t v) { if (sno_n < SND_MAX) sno[sno_n] = (hal_pc_snd_op){ k, v }; sno_n++; }

/* 쓰기 하나. F4:8000 은 DTY4(320), 높이는 SCLA(308), F4:803C 는 마지막에 PWME b5(PC 7D00AC 부터)를 쓴다. 1 = 핀 값이 서로 안 맞음 */
static int sno_write(uint32_t a, uint8_t v, uint32_t pc)
{
	switch (a) {
	case 0x08: snr.pe = v; break;
	case 0x258: snr.pp = v; break;
	case 0x321: snr.dty5 = v; break;
	case 0x308: sno_put(HAL_PC_SND_PITCH, v); break;
	case 0x320: sno_put(HAL_PC_SND_INIT, 0); break;
	case 0x300: {
		snr.pwme = v;
		if (pc < 0x7D00ACu || pc > 0x7D00BFu) break;
		uint8_t o = (uint8_t)((v & 0x10 ? 0x80 : 0) | (v & 0x20 ? snr.dty5 : 0));
		sno_put(HAL_PC_SND_OUT, o);
		/* 조용하면 PE6 High·PP4 High, 아니면 둘 다 Low. PP5 는 크기가 0 일 때 Low 로 쓴다 */
		if (((snr.pe & 0x40) != 0) != (o == 0) || ((snr.pp & 0x10) != 0) != (o == 0) || (!(o & 0x7F) && (snr.pp & 0x20))) return 1;
		break;
	}
	default: break;
	}
	return 0;
}
static int snd_ops_o(const char *ctx)
{
	size_t n;
	uint32_t total;
	const emu_mem_access *m = emu_mem_log(e, &n, &total);
	int bad = 0;
	sno_n = 0;
	for (size_t i = 0; i < n; i++) if (m[i].write && m[i].addr < 0x400) bad += sno_write(m[i].addr, m[i].value, m[i].pc);
	if (bad) printf("  [%s] 원본의 소리 핀 값이 문서와 다름\n", ctx);
	return bad;
}
static int snd_ops_cmp(const char *ctx)
{
	uint32_t n;
	const hal_pc_snd_op *c = hal_pc_snd_log(&n);
	for (uint32_t i = 0; i < n || i < (uint32_t)sno_n; i++) {
		if (i < n && i < (uint32_t)sno_n && i < SND_MAX && c[i].kind == sno[i].kind && c[i].v == sno[i].v) continue;
		printf("  [%s] 소리 출력 %u 번째: 원본 %d(%02X) C %d(%02X), 건수 %d/%u\n", ctx, i, i < (uint32_t)sno_n ? sno[i].kind : 0, i < (uint32_t)sno_n ? sno[i].v : 0, i < n ? c[i].kind : 0, i < n ? c[i].v : 0, sno_n, n);
		return 1;
	}
	return 0;
}

/* 전체 실행용: 명령 주소로 안다. F4:8000 의 첫 명령, F7:8F6D 로 SCLA 를 쓴 뒤, F4:803C 의 끝(그때의 레지스터 값) */
#define SNO_PC_INIT  0x7D0000u
#define SNO_PC_PITCH 0x7DCF73u
#define SNO_PC_OUT   0x7D00BFu
static int sno_pc(uint32_t g)                 /* 1 = 핀 값이 서로 안 맞음 */
{
	if (g == SNO_PC_INIT) sno_put(HAL_PC_SND_INIT, 0);
	else if (g == SNO_PC_PITCH) sno_put(HAL_PC_SND_PITCH, emu_read_global(e, 0x308));
	else if (g == SNO_PC_OUT) { snr_take(); return sno_write(0x300, snr.pwme, 0x7D00B0u); }
	return 0;
}
/* 부저 되읽기가 정상인 입력: PJ7 High, AN3 28h */
static void snd_in_ok(void)
{
	emu_port_input(e, 0x268, 0x80, 0x80); emu_atd_set(e, 3, 0x280);
	hal_pc_din_set(HAL_IN_PJ7, 0); hal_pc_ain_set(HAL_AIN_SND, 0x28);
}
