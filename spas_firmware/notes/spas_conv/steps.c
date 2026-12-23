/* 틱마다 C 가 지나는 기본 블록 수 (gcc -fsanitize-coverage=trace-pc) 를 세어 최악을 찍는다 */
#include <stdio.h>
#include <stdint.h>
static uint64_t n, mx, sum, k, big; static uint32_t at; static uint64_t h[12];
#include <stdlib.h>
static uint32_t H[2][1 << 21]; static uint32_t cur[1 << 21]; static int wh; static uint64_t mx2; static uint32_t at2; extern char __image_base__;
void __sanitizer_cov_trace_pc(void) { n++; uint64_t o = (uint64_t)((char *)__builtin_return_address(0) - &__image_base__); if (o < 1 << 21) { cur[o]++; if (wh) H[0][o]++; } }
void __real_spas_tick(uint32_t ms);
__attribute__((destructor)) static void show(void) { fprintf(stderr, "걸음: 틱 %llu, 최악 %llu (ms %u), 평균 %.0f, 분포(2^k천)", (unsigned long long)k, (unsigned long long)mx, at, k ? (double)sum / k : 0); for (int i = 0; i < 12; i++) fprintf(stderr, " %llu", (unsigned long long)h[i]); fprintf(stderr, " | 11초 뒤 최악 %llu (ms %u)\n", (unsigned long long)mx2, at2); FILE *f = fopen(getenv("STEPH"), "wb"); if (f) { fwrite(H, sizeof H, 1, f); fclose(f); } }
void __wrap_spas_tick(uint32_t ms)
{
	static uint64_t acc; uint64_t a = n;
	__real_spas_tick(ms); acc += n - a;
	if (ms % 5 == 4) { if (ms > 11000 && acc > mx2) { mx2 = acc; at2 = ms; __builtin_memcpy(H[1], cur, sizeof cur); } if (ms > 11000) wh = 1; __builtin_memset(cur, 0, sizeof cur); if (acc > mx) { mx = acc; at = ms; } sum += acc; k++; int b = 0; while (b < 11 && acc >> b >= 1000) b++; h[b]++; acc = 0; }
}
