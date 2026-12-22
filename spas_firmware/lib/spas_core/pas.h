/* 전압 판정, PAS 켜기 요청, PAS 거리 경고 (원본 F9·F6·F5·E1·E6·F4). 지도는 notes/pas_map.md
 *
 *   pwr.c       ADC 읽기 F6:8000–8047, 전압·전원 상태 F9:8120–8426
 *   pas_mode.c  스위치·기어·차속 → PAS 모드(F5) → 초음파 켜기 요청 15C3·15B8, 표시등 모양(E1), 허가 비트(F9:8034–80DA, E6:8003)
 *   pas_warn.c  구역 거리 → 경고 단계 → 505 값(F4:B77D–B2E7, F9:A9A3–ACF6)
 */
#ifndef SPAS_PAS_H
#define SPAS_PAS_H

#include <stdint.h>

/* ---- pwr.c */
void adc_init(void);                 /* F6:8000 */
void adc_start(void);                /* F6:8029 */
void adc_read(void);                 /* F6:8047  공통 */
void pwr_init(void);                 /* F9:8120 */
void pwr_judge(void);                /* F9:812D  공통 */
void pwr_power(void);                /* F9:815E */
void pwr_volt(void);                 /* F9:820D */
uint8_t pwr_8156(void);  uint8_t pwr_815a(void);  uint8_t pwr_81eb(void);  uint8_t pwr_8205(void);  uint8_t pwr_8209(void);
void pwr_dem_init(void);             /* F9:8250 */
void pwr_dem_mask(void);             /* F9:8266  공통 */
void pwr_dem(void);                  /* F9:82A8  슬롯 1 */
void pwr_can_mask(void);             /* F4:A32E */
void pwr_latch(void);                /* F9:8304  슬롯 1 */
void pwr_stop(void);                 /* F9:8314  슬롯 3 */
uint32_t pwr_allow(void);            /* F9:8367 */
void st_init(void);                  /* F9:8381 */
void st_slot4(void);                 /* F9:83AD */
void st_83ba(uint8_t i);  void st_83cd(uint8_t i);  uint8_t st_83e0(void);
void st_83f8(uint8_t v);  uint8_t st_83fc(void);  void st_8400(uint8_t v);  uint8_t st_8404(void);
void st_8408(void);  void st_840c(void);  uint8_t st_8412(void);
void st_8416(uint8_t v);  uint8_t st_841a(void);  void st_841e(uint8_t v);  uint8_t st_8422(void);
void st_8426(uint8_t v, uint8_t f, uint8_t side);   /* 3502[side] 의 2비트 칸 f */
uint8_t st_845c(uint8_t side);       /* 3502[side] 칸 넷 가운데 가장 큰 값 */
void st_8491(uint8_t b);  uint8_t st_84a5(void);  void st_84b6(void);
uint8_t st_84ba(uint16_t cm, uint8_t near);

/* ---- pas_mode.c */
uint32_t mask_make(uint16_t lo, uint16_t clr, uint16_t hi);                 /* F9:8034 */
uint32_t mask_807b(void);  uint32_t mask_80a3(void);  uint32_t mask_80da(void);
uint32_t park_978d(void);            /* F1:978D  주차 단계 [AC5F] 가 막는 것 */
void park_8dce(void);                /* F1:8DCE  슬롯 2, 주차 단계 0 만 */
void pas_init(void);                 /* F5:A843 */
void pas_common(void);               /* F5:A8D2  공통 */
void pas_slot4(void);                /* F5:A9B5 */
void pas_slot13(void);               /* F5:AA26 */
void pas_inputs(void);               /* F5:AB1A  슬롯 1 */
void pas_step(void);                 /* F5:ACA3  슬롯 2 */
void pas_act(void);                  /* F5:AF45  슬롯 3 */
void pas_a639(void);  void pas_a664(void);  void pas_a6a5(uint16_t v);  uint8_t pas_a6b7(void);  void pas_a6ca(void);  void pas_a6db(void);
void pas_a6e4(void);  void pas_a6f8(void);  void pas_a70c(void);  void pas_a7ba(uint8_t v);  void pas_a7f8(uint8_t v);  void pas_a7ff(void);
uint8_t pas_a81b(void);
uint32_t pas_b127(void);  uint32_t pas_b152(void);
void pas_b1bd(void);  void pas_b1d8(void);  uint8_t pas_b1e1(void);  uint8_t pas_b1e5(void);  uint8_t pas_b20f(void);
void pas_b231(void);  uint8_t pas_b237(void);  void pas_b241(uint8_t v);  void pas_b27e(void);  void pas_b284(void);
uint8_t pas_b288(void);  uint8_t pas_b28c(void);
void pas_b290(void);                 /* F5:B290  RAM 시험과 이벤트 40 */
void pas_e6(void);                   /* E6:8003  슬롯 3 */
uint8_t us_req_bit(uint8_t b, uint8_t old, uint8_t fresh);                  /* E4:82BF */
uint8_t us_req_ok(uint8_t v);        /* E4:82A3 */
void us_req_rear(uint8_t b);         /* E4:8BBB */
void us_req_front(uint8_t b);        /* E4:8BE3 */
void us_req_mask(uint16_t ids, uint8_t k);                                  /* E4:8C38 */
uint8_t us_kind_rear(void);  uint8_t us_kind_front(void);                   /* E4:8E3C 8E6E */
uint16_t us_min_rear(void);  uint16_t us_min_front(void);                   /* E4:8F13 8FA8 */
uint16_t us_zone_cm(uint8_t i);      /* E4:9049 */
void led_init(void);                 /* E1:8188 */
void led_step(void);                 /* E1:81AD  슬롯 5 */
uint8_t led_may(uint8_t w, uint8_t i);  void led_8089(uint8_t i);  uint8_t led_80fa(uint8_t i);  void led_8139(uint8_t w, uint8_t i, uint8_t v);
void e1_82de(uint8_t i);  void e1_82fa(uint8_t i);     /* E1:82DE 82FA  부트로 넘어감 표시 켜기·끄기 */
void led_8214(uint8_t i);  void led_8230(uint8_t i);  void led_8251(uint8_t i, uint8_t v);  void led_827c(uint8_t i);  uint8_t led_82c7(uint8_t i);

/* ---- pas_warn.c */
void warn_init(void);                /* F4:B77D */
void warn_slot3(void);               /* F4:B866 */
void warn_b85c(void);                /* F4:B85C  사양을 바꾼 뒤 다시 읽게 */
void warn_run(void);                 /* F4:B2E7 */
void warn_beep(uint8_t rsnd, uint8_t fsnd, uint8_t flvl, uint8_t rlvl);     /* F4:B5CD */
void warn_acd9(void);                /* F4:ACD9  뒷줄·앞줄 센서 값 없음 표시 */
uint8_t warn_gear(uint8_t gear, uint8_t *rev);                              /* F4:B1B0 */
void warn_unpack(const uint8_t in[2], uint8_t out[5]);                      /* F4:B1FE */
void warn_fault(uint8_t v[2], uint8_t rear);                                /* F4:B553 */
void warn_hmi(uint8_t code);         /* F4:B23F */
void warn_tmr(uint8_t n, uint16_t t);          /* F4:BA69 BA7E BA93 BAA8 BABD BAD2 (n 0–5): 시간을 넣고 깃발 둘을 지운다 */
uint8_t warn_go(uint8_t n);          /* F4:BE0B BE2B BE4B BE6B BE8B BEAB: 세기 시작, 1 = 새로 */
uint8_t warn_done(uint8_t n);        /* F4:B9C7 B9DB B9EF BA03 BA17 BA3F: 다 셌는가 */
uint8_t warn_ba2b(void);  uint8_t warn_ba57(void);  void warn_bae7(void);
void warn_bf99(void);  void warn_bf9f(void);  void warn_bfa5(uint8_t v);
void lvl_a9a3(uint16_t dist, uint16_t st);     /* F9:A9A3 */
uint8_t lvl_a9d0(uint16_t cm, uint8_t old);
void lvl_aa32(uint16_t st, const uint8_t *tab);
uint8_t lvl_aa9b(uint16_t dist, uint16_t st, uint8_t out[2]);
uint8_t lvl_ab01(uint8_t a, uint8_t b);
void lvl_ab15(const uint8_t *st, uint8_t out[2]);
void lvl_init(void);                 /* F9:AB63 */
void lvl_ab76(uint8_t s);
void lvl_rear(uint8_t out[2], uint8_t s, uint8_t rev, uint16_t dist);       /* F9:ABBC */
void lvl_front(uint8_t out[2], uint8_t s, uint8_t rev, uint16_t dist);      /* F9:AC27 */
uint8_t lvl_ac92(const uint8_t v[2]);
void lvl_acdc(void);  void lvl_ace2(void);  uint8_t lvl_ace6(void);  uint8_t lvl_acee(void);  uint8_t lvl_acf2(void);  void lvl_abb3(void);
void lvl_limits(void);               /* F9:ACF6 */
extern const uint8_t lvl_rom[0x7D3Bu - 0x7CA7u];                            /* FD:7CA7–7D3A */

#endif
