/* PWM (0300–0327): 레지스터 저장만 한다. 출력 파형은 만들지 않는다.
 * 레지스터: PWME 300, PWMPOL 301, PWMCLK 302, PWMPRCLK 303, PWMCAE 304, PWMCTL 305, PWMPRSC 307,
 *          PWMSCLA 308, PWMSCLB 309, PWMCNT0–7 30C–313, PWMPER0–7 314–31B, PWMDTY0–7 31C–323, PWMSDN 324.
 * 펌웨어는 초음파 구동 주기마다 채널 4·5 를 다시 설정한다. 송신 파형이 필요해지면 emu_pwm_* 로 노출한다.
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
	if (a >= 0x30C && a <= 0x313) return true; /* 계수기에 쓰면 0 으로 리셋 */
	e->regs[a] = v;
	return true;
}
