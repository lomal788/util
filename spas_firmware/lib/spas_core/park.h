/* 주차(SPAS) 모드 상태 기계와 그 둘레. 지도는 notes/spas_sm_map.md
 *
 *   park_in.c    스위치(F8:80E2–8420), 주차 종류·차속·시간(F7:B7CD–BFA3), 사양 준비(F2), 바퀴 펄스(F4:9B4E), 사양 부호(F4:9BC7)
 *   park_mode.c  모드 상태 기계(F1:80B9–9D9D)
 *   park_link.c  조향 진행·멈춤 까닭(F8:941F–99A3), MDPS 와 주고받기(F9:9FDE–B39E), 조향 시험(F9:A610–A996), 390 상태
 *   park_hmi.c   화면 부호·남은 거리(F4:AD05–BFE2, BECB)
 *   park_get.c   탐지·조향 모듈의 결과를 읽기만 하는 함수. 그 모듈의 RAM 은 mod_ram.h
 *   park_lamp.c  표시등 구동과 전류 감시(F9:ADA3–B09B, E1:83C0)
 */
#ifndef SPAS_PARK_H
#define SPAS_PARK_H

#include <stdint.h>

/* ---- park_in.c */
void sw_init(void);                  /* F8:82B1  초기화 */
void sw_sample(void);                /* F8:82E9  공통 */
void sw_step(void);                  /* F8:8389 → 80E2  슬롯 1 */
void sw_slot13(void);                /* F8:838E  슬롯 13 */
void sw_8269(void);  void sw_828b(void);  void sw_823b(void);
uint8_t sw_8215(void);               /* F8:8215  PM7 을 75번 붙잡았다 */
uint8_t sw_8223(void);               /* F8:8223 */
void sw_8231(void);  void sw_8236(void);
uint8_t sw_pas(uint8_t n);           /* F8:83F6  PE3: 0 지금 눌림, 1 2 결과 비트 */
uint8_t sw_spas(uint8_t n);          /* F8:8420  PM7 */
void way_init(void);                 /* F7:B865  초기화 */
void way_slot1(void);                /* F7:B90D  슬롯 1 */
void way_slot13(void);               /* F7:B949  슬롯 13 */
void f7_b7cd(void);
uint8_t f7_bcc9(void);  uint8_t f7_bcdb(void);  void f7_bced(void);  void f7_bd00(void);
void f7_be77(uint8_t v);  void f7_bf7d(uint8_t v);  void f7_bf82(uint8_t v);  void f7_bfa3(void);
uint8_t f7_b974(void);  uint8_t f7_bc73(void);  uint8_t f7_bc78(void);  uint8_t f7_bc89(void);  uint16_t f7_bc9a(void);
void turn_init(void);                /* F2:803C 802D */
void turn_read(void);                /* F2:8000 */
void turn_slot3(void);               /* F2:8042  슬롯 3 */
uint8_t turn_ready(void);            /* F2:8056 */
void wheel_stuck_step(void);         /* F4:9B4E  4B1 바퀴 펄스가 멈췄나 */
void code_step(void);                /* F4:9BC7  계기판이 정한 사양 부호 받아들이기 */
void comm_dtc_wait(void);            /* F4:A604  슬롯 13 */

/* ---- park_mode.c */
void park_init(void);                /* F1:87A2  초기화 */
void park_inputs(void);              /* F1:882E  슬롯 1 */
void park_8dce(void);                /* F1:8DCE  슬롯 2 */
void park_act(void);                 /* F1:9587  슬롯 3 */
void park_det(uint8_t n);            /* F1:80B9 */
void park_goal_in(uint8_t which, int16_t p[4]);  void park_goal_out(uint8_t which, int16_t p[4]);
uint8_t park_turn(void);  void park_8192(void);  void park_81a3(void);  void park_81ae(void);  void park_side(void);
void park_screen(void);  void park_deny(void);  void park_878c(void);  void park_near(void);  void park_guide(void);
uint8_t park_9b29(void);  uint8_t park_9b65(void);  uint8_t park_9ba1(void);  uint8_t park_9bec(void);
uint16_t park_9c52(void);  uint16_t park_9cbd(void);  uint16_t park_9d2f(void);  uint16_t park_9d63(void);

/* ---- park_link.c */
#define STOP_DB_SPEED 0x3423u        /* 거르기 6바이트: +0 값 +1 처음 세기 +3 거르는 쪽 +4 남은 세기 */
#define STOP_DB_STEER 0x341Du
#define STOP_DB_REV   0x3417u
#define STOP_DB_STILL 0x3411u
void db_init(uint16_t a, uint8_t v, uint8_t n, uint8_t side);                  /* F8:941F */
void db_step(uint16_t a, uint8_t v);  void db_set(uint16_t a, uint8_t v);  uint8_t db_get(uint16_t a);   /* F8:9441 948E 947C */
typedef struct {
	uint8_t go, near_end, still, rev, esc, link, z6;                           /* 원본 입력 묶음 +0–6 */
	uint16_t speed, steer;                                                     /* +7 +9 */
	int16_t x, ang, goal;                                                      /* +B +D +F */
} stop_in;
uint8_t stop_may_start(const stop_in *i);                                      /* F8:94D0 */
uint8_t stop_path_done(void);  uint8_t stop_done(void);                        /* F8:9546 95B0 */
uint8_t stop_why_run(const stop_in *i);  uint8_t stop_why(const stop_in *i);   /* F8:95E8 9648 */
void stop_limits(const uint8_t v[12]);                                         /* F8:9685 */
void stop_kind(uint8_t k);  void stop_reset(void);  void stop_step(const stop_in *i);                    /* F8:96B7 96FE 9790 */
void link_reset(void);  void link_step(void);                                  /* F9:A00C A027 */
uint8_t link_why(void);                                                        /* F9:A254 */
void park_slot5(void);               /* F9:B177  슬롯 5 */
void link_ready(void);               /* F9:B0F8 */
uint8_t f9_a244(void);  uint8_t f9_a248(void);
void f9_b2fd(void);  void f9_b304(void);  uint8_t f9_b321(void);  uint8_t f9_b345(void);  uint8_t f9_b365(void);
uint8_t f9_b371(void);  uint8_t f9_b38f(void);  uint8_t f9_b394(void);  uint8_t f9_b399(void);
void steer_test(void);               /* F9:A996  슬롯 1. 3B E1 조향 시험 */
uint16_t steer_test_angle(void);     /* F9:A610 */
uint8_t f9_a69f(void);               /* 390 B0 b0–3 */
uint8_t f9_a68f(void);               /* 390 B0 b4–5: 조향 시험 중 */
uint16_t f9_a6e5(void);              /* 390 B1 B2: 낼 조향각 */
void reload_all(void);               /* F8:84AB  사양을 다시 읽은 뒤 모듈 열하나의 준비 표시를 지운다 */

/* ---- park_hmi.c */
void hmi_take(void);                 /* F4:BD65  2388–2397 → 2ABB–2ACA, 화면 부호 한 걸음 */
void hmi_send(void);                 /* F4:9F70 → BECB  505 B0 과 소리 */
void f4_baf9(uint8_t move);  void f4_bbc9(int16_t x, int16_t y, uint8_t axis);  void f4_bbda(uint8_t move);
uint8_t f4_bfa9(void);  void f4_bfd6(void);  void f4_bfe2(void);

/* ---- park_get.c */
uint8_t f7_af3f(uint8_t which);  uint8_t f7_af9e(uint8_t which);  uint16_t f7_ac8a(uint8_t which, uint8_t i);
void goal_b76d(int16_t p[4]);  void goal_b78c(int16_t p[4]);  void goal_b7ab(uint8_t i, int16_t p[4]);  void goal_b7d7(uint8_t i, int16_t p[4]);
uint8_t f7_acf8(void);  uint8_t f7_ad09(void);
void f5_9fd9(int16_t o[2]);  void f5_9ffe(int16_t o[2]);
uint8_t f5_a023(void);  uint8_t f5_a033(void);  uint16_t f5_a622(void);
uint8_t f4_99a2(void);  uint8_t f4_99b3(void);  uint8_t f4_99ca(void);  uint8_t f4_99de(void);  uint8_t f4_99e8(void);
uint16_t f4_99f0(void);  uint16_t f4_9a06(void);  uint8_t f4_9a26(void);  uint8_t f4_9a63(void);  uint8_t f4_9e85(void);
uint8_t f6_a3cd_2(void);  uint8_t f6_a646(void);  uint8_t f6_a8e0(void);  uint8_t f6_a8fe(void);
uint8_t park_all_ready(void);        /* F7:B8B2 */

/* ---- park_lamp.c */
void lamp_step(void);                /* F9:B09B  슬롯 5 (E1:81AD 가 먼저 부른다) */
void lamp_event(uint8_t n, uint8_t on);                                        /* E1:83C0 */
void lamp_ada3(void);  void lamp_adc1(void);  void lamp_ae9c(void);  void lamp_af91(void);  void lamp_b016(void);  void lamp_ad72(void);

/* 원본이 넣지 않은 지역 변수(스택에 남아 있던 값)를 쓰는 곳: 0 side(F1:8C12) 1 2 점(F1:98C7) 3 lim(F1:98D9) 4 x(F9:B177).
 * 자리 잡기 종류가 정해지지 않았을 때만 쓰인다. 제품에서는 늘 0 이고, 시험은 원본의 스택 값을 넣는다. */
extern int16_t park_stale[5];

#endif
