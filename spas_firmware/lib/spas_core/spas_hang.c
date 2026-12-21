/* 원본 제자리 루프 F4:AC99·AC9B (BRA *) 의 C 판.
 * 원본은 여기서 COP 워치독이 리셋할 때까지 돈다. C 도 돌아오지 않으므로 주 루프의 hal_wdt_kick 이 멈추고
 * 워치독이 리셋한다. ESP32 는 태스크 워치독이 패닉(리셋)하도록 설정되어 있어야 한다(CONFIG_ESP_TASK_WDT_PANIC).
 */
#include "spas_ext.h"

void spas_hang_info(uint32_t gaddr, uint32_t info)
{
	spas_hang_enter(gaddr, info);
	for (;;) {
	}
}

void spas_hang(uint32_t gaddr) { spas_hang_info(gaddr, 0); }
