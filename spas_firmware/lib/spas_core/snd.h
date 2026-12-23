/* 소리 (원본 F3:8000–8E85, F7:8830–8FFF, F4:8000–80C0, F9:9120–9335). 뜻은 notes/sound_map.md
 *
 * 부저 하나를 직접 울린다. 부탁은 네 갈래(안내·고장·거리·시험)이고 앞선 것이 있으면 뒤의 것은 말없이 버린다.
 * 사양 [1183] = 1 일 때만 pas_warn.c 가 안내·고장·거리 소리를 여기에 부탁한다(이 차의 값은 0: 소리는 505 로 계기판에 부탁한다).
 * snd.c 가 무엇을 울릴지 정하고, snd_drv.c 가 5 ms 틱마다 울림과 쉼을 세어 HAL 로 낸다.
 */
#ifndef SPAS_SND_H
#define SPAS_SND_H

#include <stdint.h>

void snd_init(uint8_t rear, uint8_t front);   /* F3:8A8B  뒤(0)·앞(1) 소리의 처음 음높이. 두 번째부터는 지금 상태로 다시 낸다 */
void snd_tick(void);                          /* F3:8B16  공통, 틱마다 */
void snd_slot02(void);                        /* F3:8B1B  슬롯 0·2: 안내·고장 소리의 되풀이 */
void snd_slot3(void);                         /* F3:8B24  슬롯 3 */

void snd_power(uint8_t on);                   /* F3:8B61  전원이 정상인가: 1 일 때만 출력 고장을 본다 */
void snd_dist(uint8_t rear, uint8_t front);   /* F3:8BF5  거리 소리: 거리 cm, 0 이어서, FF 없음 */
void snd_dist_stop(void);                     /* F3:8B7A */
void snd_say(uint8_t n);                      /* F3:8BD5  안내 소리 0–9 */
void snd_say_stop(void);                      /* F3:8BEE */
void snd_fault(void);                         /* F3:8B88  고장 소리 (여섯 번) */
void snd_fault_stop(void);                    /* F3:8B8F */
uint8_t snd_say_busy(void);                   /* F3:8E76 */
uint8_t snd_fault_busy(void);                 /* F3:8E65 */

void snd_test_on(uint8_t pitch);              /* F3:8CD1  30 00 07 01 */
void snd_test_off(void);                      /* F3:8CF5  30 00 07 00 */
void snd_test_end(void);                      /* F3:8D5E */

/* ---- 아래는 snd.c 와 snd_drv.c 사이 (시험도 부른다) */
void snd_line(uint8_t ev, uint8_t st);        /* F3:8D6B  출력 고장: 30 끊김, 31 합선 → 이벤트 30–33 */

void drv_init(void);                          /* F7:88E1 */
void drv_clear(void);                         /* F7:883D  울릴 것을 비운다 */
void drv_one(uint8_t side, uint8_t pitch);    /* F7:888F(뒤) 88B8(앞)  끊김 없는 한 음 */
void drv_dist(uint8_t rear, uint8_t front);   /* F7:8957  거리 → 음 길이·간격 */
void drv_tick(void);                          /* F7:8E71 */
void drv_check(void);                         /* F7:8D41 */
uint8_t drv_side(void);                       /* F7:8FD5  지금 나는 쪽: 0 없음 1 뒤 2 앞 */
void drv_out(uint8_t rear, uint8_t front);    /* F4:803C */

/* 사양 값 (E0:86A4–ACDC). 원본은 FD:6691 의 함수 표로 부른다 */
uint8_t cfg_snd_level(uint8_t v);             /* E0:8809  크기 단계 → 0–3F */
uint8_t cfg_snd_vol(uint8_t w);               /* E0:ABBC  거리 소리 크기 (w: 0 뒤 1 앞) */
uint8_t cfg_fault_vol(void);                  /* E0:A8F9 */
uint8_t cfg_fault_pitch(void);                /* E0:A92E */
uint8_t cfg_fault_on(uint8_t i);              /* E0:A94C  i 번째 울림 길이 */
uint8_t cfg_fault_off(uint8_t i);             /* E0:A97C */
uint8_t cfg_say_vol(uint8_t n);               /* E0:A9A6 */
uint8_t cfg_say_pitch(uint8_t n);             /* E0:A9EF */
uint8_t cfg_say_on(uint8_t n);                /* E0:AA18 */
uint8_t cfg_say_off(uint8_t n);               /* E0:AA42 */
uint8_t cfg_say_delay(void);                  /* E0:AAA2 */
uint8_t cfg_side_on(void);                    /* E0:AA6C */
uint8_t cfg_side_off(void);                   /* E0:AA87 */
uint16_t cfg_ramp_from(void);                 /* E0:AC51 */
uint16_t cfg_ramp_len(void);                  /* E0:AC75 */
uint8_t cfg_ramp_vol(uint8_t w);              /* E0:AC99 */

#endif
