#include "diag_mem.h"

#include "can_drv.h"
#include "spas_ext.h"

uint8_t diag_svc_ram[DIAG_SVC_HI - DIAG_SVC_LO];
uint8_t diag_tp_ram[DIAG_TP_HI - DIAG_TP_LO];
uint8_t diag_boot_flag[2];
uint8_t diag_app_flag[4];
uint8_t diag_jobs[6];
uint8_t diag_wr_ram[11];
uint8_t diag_io_ram[1];
uint8_t diag_sec_ram[10];

uint8_t *dmem(uint16_t a)
{
	static uint8_t reg;
	if (a >= DIAG_SVC_LO && a < DIAG_SVC_HI) return &diag_svc_ram[a - DIAG_SVC_LO];
	if (a >= DIAG_TP_LO && a < DIAG_TP_HI) return &diag_tp_ram[a - DIAG_TP_LO];
	if (a >= CAN_BUF_BASE && a < CAN_BUF_END) return CAN_BUF(a);
	if (a == 0x1000 || a == 0x1001) return &diag_boot_flag[a - 0x1000];
	if (a >= 0x100A && a <= 0x100D) return &diag_app_flag[a - 0x100A];
	if (a >= 0x2E38 && a <= 0x2E42) return &diag_wr_ram[a - 0x2E38];
	if (a >= 0x11A3 && a <= 0x11A8) return &diag_jobs[a - 0x11A3];
	if (a == 0x11AA) return diag_io_ram;
	if (a >= 0x11AB && a <= 0x11B4) return &diag_sec_ram[a - 0x11AB];
	/* 진단 코드가 가리키는 곳은 위뿐이다. 채널 주소 0 으로 +5 를 읽는 것처럼 원본이 레지스터(0000–03FF)를 건드리게 되는
	 * 경우는 버리는 칸으로 보내고, 그 밖은 옮긴 코드의 잘못이라 BGND 표시를 남긴다 */
	if (a >= 0x0400) spas_bgnd(0xD1A60000u | a);
	return &reg;
}
