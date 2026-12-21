/* 분기 커버리지: P-Flash 바이트마다 실행, 조건 분기의 분기함·안 함을 표시한다.
 * 색인은 P-Flash.bin 파일 오프셋(pflash_offset). 집계·보고는 tools/emu/ 에서 한다.
 */
#include "emu_int.h"

void cover_exec(emu_t *e)
{
	int o = pflash_offset(e->gpc);
	if (o < 0) return;
	uint8_t f = EMU_COV_EXEC;
	if (e->cond_seen) f |= EMU_COV_COND | (e->cond_taken ? EMU_COV_TAKEN : EMU_COV_NOT);
	e->cover[o] |= f;
}

/* 호출·인터럽트로 들어간 주소(지금 PC). 명령 실행 표시와 따로 둔다 */
void cover_entry(emu_t *e)
{
	int o = pflash_offset(mem_l2g(e, e->pc));
	if (o >= 0) e->cover[o] |= EMU_COV_ENTRY;
}

const uint8_t *emu_cover_map(const emu_t *e, size_t *n)
{
	*n = EMU_PFLASH_SIZE;
	return e->cover;
}
