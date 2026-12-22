/* 초음파 구동·측정·거리·고장 판정 (원본 E4·E5·F0·F2·F8·F9 쪽, 인터럽트 FF:C000·C51D–CCB5)
 *
 *   us_drv.c   센서 구동 인터럽트, 에코 캡처, 기동 명령
 *   us_seq.c   측정 차례, 사양 → 패턴 표, 상태 기계 E5:8000
 *   us_mode.c  앞·뒤 줄 켜기와 모드 E4:89BC, 사양 값 읽기
 *   us_echo.c  캡처 → 에코 → 센서 거리 208E
 *   us_zone.c  센서 거리 → 구역 거리 2444–26CF, 줄맞춤
 *   us_fault.c 센서 고장 판정과 DEM 보고
 */
#ifndef SPAS_US_H
#define SPAS_US_H

#include <stdbool.h>
#include <stdint.h>

/* ---- 슬롯과 초기화 */
void us_init(void);                          /* E4:895F */
void us_main(void);                          /* E4:89BC  슬롯 1·3 */
void us_temp(void);                          /* E4:8BB6  슬롯 13 */

/* ---- us_drv.c */
void us_drv_init(uint16_t pat, uint8_t rows, uint16_t map, uint16_t mask);   /* F9:9333 */
void us_timer_isr(void);                     /* FF:C000 */
void us_capture_isr(uint8_t ch, uint16_t tc);/* FF:C51D + n */
void us_line_count(uint8_t res, uint16_t p); /* F9:93AD */
void us_cmd_build(uint16_t src, uint16_t dst, uint8_t mask);                 /* F9:93CF */
uint8_t us_cmd_level(uint16_t p);            /* F9:949B */
void us_cmd_out(uint8_t v);                  /* F9:9526 */
extern uint16_t us_out;                      /* 지금 켠 구동 출력 (원본은 PORTA·PTS 를 되읽는다) */

/* ---- us_seq.c */
void us_seq_init(uint8_t n);                 /* F9:A2D5 */
void us_seq_next(uint8_t *win, uint8_t *type);                               /* F9:A319 */
void us_seq_step(void);                      /* F9:A3FE */
void us_seq_sum(void);                       /* F9:A45A */
void us_seq_set(uint8_t i, uint8_t v);       /* F9:A4B8 */
void us_seq_try(void);                       /* F9:A4F2 */
void us_seq_apply(void);                     /* F9:A540 */
void us_seq_req(const uint8_t p[4]);         /* F9:A5A5 */
void us_seq_get(uint8_t p[4]);               /* F9:A5E8 */
void us_run(void);                           /* E5:8000 */
void us_block(uint16_t off);                 /* E5:8192 */
void us_rec_new(uint8_t slot);               /* E5:8299 */
uint8_t us_running(void);                    /* E5:8374 */
uint8_t us_spec_kind(uint16_t p);            /* E5:8380 */
void us_pat_add(uint16_t tab, uint8_t rows, uint8_t kind, uint8_t side);     /* E5:83DD */
void us_pat_pick(void);                      /* E5:85D7 */
void us_pat_clear(void);                     /* E5:8641 */
void us_ofs_load(void);                      /* E5:86A8 */
void us_pat_load(void);                      /* E5:86E0 */
void us_spec_load(void);                     /* E5:87A8 */
uint8_t us_cmd_all(void);                    /* E5:88BD */
void us_kind_set(uint8_t kind, uint8_t dist);/* E5:913D */
uint8_t us_kind_now(void);                   /* E5:924E */
void us_pat_fix(void);                       /* E5:92A1 */
void us_level_fix(void);                     /* E5:92D3 */
void us_side_swap(uint8_t type);             /* E5:9363 */
uint16_t us_nbr_load(void);                  /* E5:9033 */
void us_tri_load(uint16_t p);                /* E5:90AB */

/* ---- us_mode.c */
void us_want(uint8_t *a, uint8_t *b);        /* E4:8000 */
void us_spec_read(void);                     /* E4:806A */
uint8_t us_dir_pick(uint8_t cur, uint8_t t, uint8_t a, uint8_t b, uint8_t c, uint8_t d);   /* E4:820E */
void us_dir(void);                           /* E4:8237 */
uint8_t us_on_pair(uint8_t a, uint8_t want); /* E4:830C */
void us_mode_step(uint16_t p, uint8_t want, uint8_t own, uint8_t own0, uint8_t other);    /* E4:8328 */
uint8_t us_range(uint8_t cur);               /* E4:8679 */
void us_mask(void);                          /* E4:86DE */
uint8_t us_volt(void);                       /* E4:881A */
void us_temp_set(void);                      /* E4:8283 */
uint8_t us_not0(uint8_t v);                  /* E4:8CE1 */
uint8_t us_dir_get(uint8_t side);            /* E4:8E26 */
uint16_t us_cmd_spec(uint8_t side, uint8_t i);                               /* E4:9304 */
uint8_t us_cfg_a(uint8_t i);                 /* E0:BCB7 */
uint8_t us_cfg_b(uint8_t i);                 /* E0:BD8A */
uint8_t us_cfg_c(uint8_t i);                 /* E0:BE27 */
uint8_t us_cfg_d(uint8_t i);                 /* E0:BEC4 */
uint8_t us_cfg_e(uint8_t i);                 /* E0:BF38 */
uint8_t us_cfg_f(uint8_t i, uint8_t w);      /* E0:854F */
uint8_t us_cfg_g(uint8_t i);                 /* E0:859D */
uint8_t us_cfg_lim(uint8_t i);               /* E0:A1A6–A20F, i 0–7 = NV +20B–+212 */
void us_cfg_row(uint8_t row, uint8_t d, uint8_t alt, uint16_t dst);          /* E0:B4A1 */

/* ---- us_echo.c */
typedef struct {                             /* 원본이 스택으로 넘기는 9바이트 */
	uint16_t t0;
	uint8_t side;                        /* 0 뒷줄 센서(id 0–F), 1 앞줄 센서(10–1F) */
	uint8_t id[4];
	uint16_t cap;                        /* 캡처 자리 = 기록 + 7 */
} us_shot;
void us_rec_done(uint8_t slot, uint8_t now); /* E5:89C2 */
void us_shot_count(uint8_t ok);              /* E5:8C43 */
void us_act_count(uint8_t ok);               /* E5:8C57 */
void us_park_feed(uint8_t n, const us_shot *s);                              /* E5:8CB2 8D03 8D55 8DA7 */
void us_track_init(uint16_t p);              /* F0:80AD */
void us_row_init(uint16_t p);                /* F0:81D7 */
uint8_t us_cross(uint8_t id);                /* F0:81F3 */
uint8_t us_foe(uint8_t id, uint16_t cap);    /* F0:8275 */
void us_shot_run(const us_shot *s);          /* F0:83B6 */
void us_dist_copy(uint8_t n);                /* F0:8679 */
uint16_t us_step(uint16_t d);                /* F0:924F */
void us_time(uint16_t t0);                   /* F0:932F */
uint16_t us_cm(uint16_t d);                  /* F0:9389 → 9392 */
void us_wall(uint8_t id, uint16_t cap, uint16_t out);                        /* F0:9810 */
void us_seen_init(void);                     /* F0:9B37 */

/* 함수 단위 시험이 부르는 안쪽 함수 */
uint16_t us_narrow(uint16_t d);              /* F0:8086 */
uint16_t us_widen(uint8_t d);                /* F0:809D */
void us_echo_get(uint8_t id, uint16_t rec);  /* F0:87A3 */
void us_echo_kind(void);                     /* F0:884A */
void us_noise(void);                         /* F0:888C */
void us_ringing(void);                       /* F0:8926 */
uint8_t us_ring_len(uint8_t d);              /* F0:89CA */
void us_floor(void);                         /* F0:8A0E */
uint8_t us_nbr_near(uint8_t id);             /* F0:8ADF */
uint8_t us_nbr_sum(uint8_t a, uint8_t b, uint8_t id);                        /* F0:8B8A */
void us_ghost(void);                         /* F0:8BD2 */
void us_div_near(void);                      /* F0:8CEA */
void us_match(void);                         /* F0:8D0C */
void us_put(uint8_t id);                     /* F0:8DB6 */
void us_choose(void);                        /* F0:8E1A */
uint8_t us_hold(void);                       /* F0:8F97 */
void us_far_drop(void);                      /* F0:8FF6 */
uint16_t us_nbr_min(uint8_t id);             /* F0:90AE */
uint16_t us_nbr_dist(uint8_t id);            /* F0:911E */
void us_smooth(uint16_t d);                  /* F0:9170 */
void us_avg(uint8_t w);                      /* F0:926F */
uint16_t us_cm_at(uint16_t p);               /* F0:93D6 */
uint16_t us_height(uint16_t d, uint8_t w);   /* F0:93FF */
void us_drop(uint8_t i);                     /* F0:9459 */
void us_cut(uint8_t i);                      /* F0:9486 */
uint8_t us_quiet(uint16_t rec);              /* F0:94BF */
void us_row_time(uint16_t row, uint8_t dt);  /* F0:94CE */
void us_corner(void);                        /* F0:954B */
void us_trim(uint8_t w);                     /* F0:96A2 */
uint8_t us_gap_spec(uint16_t p);             /* F0:970D */
uint8_t us_foe_any(uint8_t side);            /* F0:9736 */
uint8_t us_corner_near(uint8_t side);        /* F0:97AE */
uint16_t us_cm_i(uint8_t i);                 /* F0:97F4 */
void us_life(void);                          /* F0:98BA */
uint8_t us_nbr_agree(uint8_t id);            /* F0:9995 */
void us_block_find(uint8_t first);           /* F0:9A7B */
void us_seen(void);                          /* F0:9B4E */
uint8_t us_addsat(uint8_t a, uint8_t b);     /* E4:BF01 */
uint8_t us_subsat(uint8_t a, uint8_t b);     /* E4:BF0F */
uint8_t us_sqrt(uint16_t v);                 /* E4:BF1C */

/* ---- us_zone.c */
void us_zone_run(uint8_t now);               /* E5:8DF9 */
void us_zone_rear(void);                     /* F8:9F8B */
void us_zone_front(void);                    /* F8:A02E */
void us_zone_rear_init(void);                /* F8:A0D1 */
void us_zone_front_init(void);               /* F8:A181 */
void us_zone_time(uint8_t dt);               /* F8:A231 */
void us_zone_spec(uint16_t p, uint16_t out); /* F8:A26F */
uint16_t us_zone_max(void);                  /* F8:A470 */
void us_far_cm(uint16_t *v);                 /* F8:A4C2 */
uint8_t us_zone_kind(uint16_t p);            /* F8:A4DB */
uint8_t us_flat_near(uint16_t d);            /* F8:9F37 */
uint16_t us_flat_rear(void);                 /* F8:AB69 */
uint16_t us_flat_front(void);                /* F8:AB50 */
void us_flat_run(uint16_t prof, uint16_t st, uint16_t dist);                 /* F8:A826 */
void us_flat_init(const uint8_t in[6], uint16_t prof, uint16_t st);          /* F8:A9F2 */
void us_zone_all(void);                      /* F2:8199 */
uint16_t us_interp(uint16_t x, uint16_t xs, uint16_t ys, uint16_t n);        /* F7:A1ED */
uint16_t us_sqrt16(uint16_t v);              /* F7:A231 */
/* 함수 단위 시험이 부르는 안쪽 함수 */
void uz_8208(void); void uz_825c(void); void uz_842a(void); void uz_8469(void); void uz_8588(void);
void uz_89a7(uint16_t out, uint8_t n); uint8_t uz_9228(uint8_t i, uint8_t n, uint8_t dir);
void uz_9321(void); void uz_94bc(void); void uz_95bf(void); uint8_t uz_963d(void);
void uz_96d7(uint16_t *d, uint8_t *f, uint16_t a, uint16_t b, uint16_t base, uint8_t soft);
uint16_t uz_977c(uint16_t a, uint16_t b, uint8_t base, uint16_t off);
uint8_t uz_97f2(uint16_t d, uint16_t lo, uint16_t hi); void uz_985f(uint16_t p, uint8_t *i); void uz_9892(uint8_t i);
void uz_98e4(uint16_t p, uint16_t lim, uint8_t bit); void uz_995f(void); void uz_9944(void);
void uz_9bbd(uint8_t k); void uz_9c11(void); uint8_t uz_9cb3(uint8_t n); void uz_9d0f(uint8_t n); void uz_9e68(void);
void uz_hold(void);                          /* F9:9D66 */
void uz_hold_time(void);                     /* F9:9F89 */

/* ---- us_fault.c */
void us_fault_shot(const us_shot *s);        /* F0:85EF */
uint8_t us_echo_class(uint16_t p);           /* F0:92AF */
uint8_t us_echo_freq(uint16_t p, uint8_t k); /* F0:8653 */
void us_fault_init(void);                    /* E5:8E23 */
void us_fault_one(uint8_t id, uint8_t k);    /* E5:8E4B */
void us_fault_hold(uint16_t p, uint16_t line, uint8_t id);                   /* E5:8F41 */
uint8_t us_line_pair(uint8_t id);            /* E5:8FBD */
uint8_t us_no_cmd(uint8_t n);                /* E5:8FE0 */
uint8_t us_noise_all(void);                  /* E5:8FF8 */
void us_fault_dem(uint8_t n, uint8_t mask, uint8_t set, uint8_t val);        /* E4:91CB (91A9 91BA) */

#endif
