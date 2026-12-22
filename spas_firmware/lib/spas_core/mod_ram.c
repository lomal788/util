#include "mod_ram.h"

#include <stddef.h>

#include "spas_ext.h"

mod_ram_t mod_ram;

static const struct { uint16_t lo, n, off; } seg[] = {
#define X(a, n) { 0x##a, n, (uint16_t)offsetof(mod_ram_t, r##a) },
	MOD_RAM_LIST(X)
#undef X
};

uint8_t *mod_mem(uint16_t a)
{
	static uint8_t none;
	for (unsigned i = 0; i < sizeof seg / sizeof seg[0]; i++)
		if (a >= seg[i].lo && a < seg[i].lo + seg[i].n) return (uint8_t *)&mod_ram + seg[i].off + (a - seg[i].lo);
	spas_bgnd(0xD1A90000u | a);        /* 옮긴 코드의 잘못 */
	return &none;
}
