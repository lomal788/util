/* PWM (0300–0327): 쓴 값을 레지스터에 저장하고 쓰기 기록(emu_pwm_log)에 남긴다. 출력 파형은 만들지 않는다.
 * 계수기 30C–313 은 쓴 값을 저장하되(초음파 출력 대조용) 읽으면 0 이다(쓰면 0 으로 리셋되는 하드웨어 동작).
 * 레지스터: PWME 300, PWMPOL 301, PWMCLK 302, PWMPRCLK 303, PWMCAE 304, PWMCTL 305, PWMPRSC 307,
 *          PWMSCLA 308, PWMSCLB 309, PWMCNT0–7 30C–313, PWMPER0–7 314–31B, PWMDTY0–7 31C–323, PWMSDN 324.
 * 채널 2:3(연결) 은 초음파 송신 주기(→ XIRQ)다. 계수기 쓰기는 us.c 가 주기를 다시 시작한다(us_pwm_cnt_write).
 */
#include "../emu_int.h"

bool pwm_read(emu_t *e, uint16_t a, uint8_t *v)
{
	if (a >= 0x30C && a <= 0x313) { *v = 0; return true; } /* 계수기: 실행 중 값은 만들지 않는다 */
	*v = e->regs[a];
	return true;
}

bool pwm_write(emu_t *e, uint16_t a, uint8_t v)
{
	e->pwmlog[e->pwmlog_n % EMU_PWM_LOG] = (emu_pwm_write){ e->cycles, a, v };
	e->pwmlog_n++;
	e->regs[a] = v;
	if (a >= 0x30C && a <= 0x313) us_pwm_cnt_write(e, a); /* PWMCNT0–7 */
	return true;
}
