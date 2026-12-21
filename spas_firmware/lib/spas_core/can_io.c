#include <string.h>

#include "can_io.h"

typedef struct {
	uint32_t id;
	can_rx_handler h;
} rx_entry;

static rx_entry table[CAN_RX_HANDLERS_MAX];
static unsigned table_n;
static uint32_t unhandled;

void can_io_init(void)
{
	memset(table, 0, sizeof table);
	table_n = 0;
	unhandled = 0;
}

bool can_io_register(uint32_t id, can_rx_handler h)
{
	for (unsigned i = 0; i < table_n; i++)
		if (table[i].id == id) { table[i].h = h; return true; }
	if (table_n == CAN_RX_HANDLERS_MAX) return false;
	table[table_n].id = id;
	table[table_n].h = h;
	table_n++;
	return true;
}

uint32_t can_io_poll(uint32_t now_ms)
{
	hal_can_frame f;
	uint32_t n = 0;
	while (hal_can_recv(&f)) {
		n++;
		unsigned i;
		for (i = 0; i < table_n; i++)
			if (table[i].id == f.id) { if (table[i].h) table[i].h(&f, now_ms); break; }
		if (i == table_n) unhandled++;
	}
	return n;
}

bool can_io_send(uint32_t id, uint8_t dlc, const uint8_t *data)
{
	hal_can_frame f = { .id = id, .ext = false, .dlc = dlc };
	if (dlc > 8) return false;
	memcpy(f.data, data, dlc);
	return hal_can_send(&f);
}

uint32_t can_io_unhandled(void) { return unhandled; }
