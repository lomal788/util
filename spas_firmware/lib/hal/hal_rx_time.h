/* CAN 수신 인터럽트 시각과 프레임의 짝 맞추기 (하드웨어를 모르는 계산만. PC 시험 test_core)
 *
 * 인터럽트 핸들러는 불린 시각만 적는다. TWAI 레지스터·수신 버퍼는 드라이버 것이라 읽지도 않는다. 그래서 핸들러는 그 인터럽트가
 * 수신인지 송신 완료인지 오류인지 모른다. 태스크가 1 ms 마다 대기열을 비울 때, 지난번 비운 뒤로 걸린 인터럽트 시각 n 개와 꺼낸
 * 프레임 k 개를 여기서 맞춘다. 두 줄 모두 들어온 차례다.
 *   1. 그 사이 우리 송신이 끝났고 시각이 남으면(n > k), 송신이 끝날 수 있는 가장 이른 때(tx_from) 뒤의 첫 시각 하나를 뺀다.
 *   2. n = k 이면 차례대로. 프레임이 여러 개 쌓였어도 하나마다 인터럽트가 하나라 이것이 보통이다.
 *   3. 그래도 n > k 이면(오류 인터럽트) 앞을 버리고 뒤의 k 개를 쓴다.
 *   4. n < k 이면(한 인터럽트에 프레임이 둘) 남은 프레임은 마지막 시각을 쓴다. n = 0 이면 지금 시각.
 * 짝은 비울 때마다 새로 맞추므로 어긋남이 다음 틱으로 이어지지 않는다. 틀려도 그 틱 안의 시각이라 1 ms 를 넘지 않는다.
 * 시각은 모두 hal_time_us() / 2 의 아래 16비트 */
#ifndef HAL_RX_TIME_H
#define HAL_RX_TIME_H

#include <stdint.h>

static inline void hal_rx_pair(const uint16_t *t, unsigned n, unsigned k, int tx_done, uint16_t tx_from, uint16_t now, uint16_t *out)
{
	unsigned skip = n;
	if (tx_done && n > k)
		for (skip = 0; skip < n && (int16_t)(uint16_t)(t[skip] - tx_from) < 0; skip++) {}
	unsigned m = skip < n ? n - 1 : n, from = m > k ? m - k : 0;
	for (unsigned i = 0; i < k; i++) {
		unsigned j = from + i;
		if (j >= m) j = m ? m - 1 : 0;
		if (skip < n && j >= skip) j++;
		out[i] = m ? t[j] : now;
	}
}

#endif
