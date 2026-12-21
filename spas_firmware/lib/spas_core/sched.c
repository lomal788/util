#include <stdbool.h>
#include <stddef.h>

#include "sched.h"

#define SCHED_MAX 32

static const sched_task *tab;
static unsigned tab_n;
static uint32_t next_due[SCHED_MAX];
static bool started;

void sched_init(const sched_task *tasks, unsigned n)
{
	tab = tasks;
	tab_n = n > SCHED_MAX ? SCHED_MAX : n;
	started = false;
}

void sched_run(uint32_t now_ms)
{
	if (!started) {
		for (unsigned i = 0; i < tab_n; i++) next_due[i] = now_ms + tab[i].offset_ms;
		started = true;
	}
	for (unsigned i = 0; i < tab_n; i++) {
		if ((int32_t)(now_ms - next_due[i]) < 0) continue;
		tab[i].fn(now_ms);
		next_due[i] += tab[i].period_ms;
		if ((int32_t)(now_ms - next_due[i]) >= 0) next_due[i] = now_ms + tab[i].period_ms; /* 밀렸으면 따라잡지 않는다 */
	}
}
