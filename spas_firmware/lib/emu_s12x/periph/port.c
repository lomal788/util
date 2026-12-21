/* 디지털 포트: 데이터 레지스터 읽기 = (출력 래치 & DDR) | (핀 입력 & ~DDR).
 * 핀 입력은 emu_port_input() 으로 데이터 레지스터 주소 단위로 준다(port_t.value). 기본은 0, PE0/PE1(XIRQ/IRQ)만 1.
 * 초음파 모델이 켜져 있으면 PTT·PORTB 핀은 us_line_pins() 가 송신 출력에 맞춰 바꾼다(센서 선 되읽기).
 * 출력은 마지막으로 쓴 래치 값을 emu_port_output() 으로 본다.
 * 이 파일이 맡는 주소: 0000–000F, 001E(IRQCR), 0030–0033, 0240–027F, 0368–037F.
 * 데이터 레지스터가 아닌 주소(DDR, 풀업, PIM 설정 등)는 저장만 한다.
 */
#include "../emu_int.h"

typedef struct { uint16_t data, ddr, in; } port_def;

/* in: 입력 전용 읽기 레지스터(PTIx), 없으면 0 */
static const port_def ports[] = {
	{ 0x000, 0x002, 0 },     /* A */
	{ 0x001, 0x003, 0 },     /* B */
	{ 0x004, 0x006, 0 },     /* C */
	{ 0x005, 0x007, 0 },     /* D */
	{ 0x008, 0x009, 0 },     /* E */
	{ 0x032, 0x033, 0 },     /* K */
	{ 0x240, 0x242, 0x241 }, /* T */
	{ 0x248, 0x24A, 0x249 }, /* S */
	{ 0x250, 0x252, 0x251 }, /* M */
	{ 0x258, 0x25A, 0x259 }, /* P */
	{ 0x260, 0x262, 0x261 }, /* H */
	{ 0x268, 0x26A, 0x269 }, /* J */
	{ 0x270, 0x272, 0 },     /* AD0 상위 */
	{ 0x271, 0x273, 0 },     /* AD0 하위 */
	{ 0x368, 0x36A, 0x369 }, /* R */
	{ 0x370, 0x372, 0x371 }, /* L */
	{ 0x378, 0x37A, 0x379 }, /* F */
};

static const port_def *find(uint16_t a, int *is_in)
{
	for (size_t i = 0; i < sizeof ports / sizeof ports[0]; i++) {
		if (ports[i].data == a) { *is_in = 0; return &ports[i]; }
		if (ports[i].in && ports[i].in == a) { *is_in = 1; return &ports[i]; }
	}
	return NULL;
}

bool port_read(emu_t *e, uint16_t a, uint8_t *v)
{
	int is_in;
	const port_def *p = find(a, &is_in);
	if (!p) { *v = e->regs[a]; return true; }
	uint8_t ddr = e->regs[p->ddr];
	uint8_t pins = us_line_pins(e, p->data, e->port.value[p->data]);
	(void)is_in; /* PTIx 와 데이터 레지스터는 출력 핀도 래치 값으로 읽힌다(핀 부하는 보지 않는다) */
	*v = (uint8_t)((e->regs[p->data] & ddr) | (pins & ~ddr));
	return true;
}

bool port_write(emu_t *e, uint16_t a, uint8_t v)
{
	int is_in;
	const port_def *p = find(a, &is_in);
	if (p && is_in) return true;
	e->regs[a] = v;
	us_port_write(e, a);
	return true;
}

void emu_port_input(emu_t *e, uint16_t reg, uint8_t mask, uint8_t value)
{
	if (reg >= 0x800) return;
	e->port.value[reg] = (uint8_t)((e->port.value[reg] & ~mask) | (value & mask));
}

uint8_t emu_port_output(emu_t *e, uint16_t reg)
{
	return reg < 0x800 ? e->regs[reg] : 0;
}
