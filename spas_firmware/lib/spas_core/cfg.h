/* 사양 값 (원본 E0:8000–9058·90C7–91B4, E7:8000–80D4, E3:BA85–BD09·BF7A 의 논리 부분)
 *
 * 차량 사양(핸들·모터·기능 유무)을 NV 영상에서 읽어 RAM 136F–137B 에 풀어 놓고, 다른 모듈이 getter 로 읽는다.
 *   137C–137E  사양 부호 3바이트. NV +1F1 +1F4 +1F7 의 세 사본을 다수결로 읽는다 (E0:8892)
 *   136F–137B  부호를 푼 값 13바이트 (E0:8000). 처음 값 FD:6634
 *   1380       상태 기계 (E0:8A08, sched_slot5): 0 기다림 → 1 → 2/3 → 7 → 9 (쉼). 4 5 6 사양 묶음 새로 읽기, 8 다시 쓰기
 *   136A       사양 준비됨: 136A = 1 이어야 송신 등이 열린다
 * 사양 묶음 표(P-Flash)를 찾고 NV +234 로 옮기는 부분은 cfg_spec.c, 표 바이트는 cfg_spec_rom.c.
 */
#ifndef SPAS_CFG_H
#define SPAS_CFG_H

#include <stdint.h>

#define CFG_LO 0x1349u
#define CFG_HI 0x1381u
#define CFG_ROM_BASE 0x65B0u
#define CFG_ROM_END  0x66A0u

#define CFG_SPEC_ADDR 0x924Fu               /* E3 */
#define CFG_SPEC_LEN  0x40Au
#define CFG_SPEC_SETS 9u
#define CFG_REC_ADDR  0xDC00u               /* FF */
#define CFG_REC_SIZE  0x400u

extern uint8_t cfg_ram[CFG_HI - CFG_LO];    /* 1349–1380 */
extern uint8_t cfg_idx[5];                  /* 1036–103A */
extern uint8_t cfg_set[3];                  /* 159F–15A1: 지금 묶음 번호, 새 묶음 번호, 옮기기 단계 */
extern uint8_t cfg_fmt_req[1];              /* 1003  0 아니면 켤 때 NV 페이지 영역을 다시 만든다 (쓰는 곳은 부트 쪽) */
extern uint8_t cfg_e7_st[1];                /* 1A1E */
extern uint8_t cfg_rec_base[2];             /* 1034  덧붙임 레코드 자리 (DC00) */
extern uint8_t cfg_copy[9];                 /* 1498–14A0: 묶음 옮기기 남은 길이, NV 자리, 원본 자리, 레코드 자리, 쓸 바이트 */
extern const uint8_t cfg_spec_rom[CFG_SPEC_SETS * CFG_SPEC_LEN];
extern const uint8_t cfg_rec_rom[CFG_REC_SIZE];
extern const uint8_t *cfg_rec;              /* 보통 cfg_rec_rom. 시험이 다른 레코드로 바꾼다 */
extern const uint8_t cfg_rom[CFG_ROM_END - CFG_ROM_BASE];

void cfg_init(void);                        /* E0:9052 */
void cfg_periodic(void);                    /* E0:8A08  sched_slot5 */
void cfg_defaults_step(void);               /* E0:90D7  쉬는 동안: 한 번도 안 쓴 칸에 처음 값 */
void cfg_idle(void);                        /* E0:90C7 */
void cfg_set_init(void);                    /* E3:BA85 */
uint8_t cfg_spec_find(uint8_t set);         /* E3:BD2C  0 없음, 1 있음, 2 NV 아직 */
uint8_t cfg_spec_read(uint8_t set, uint16_t addr, uint8_t *out, uint8_t len);   /* E3:BD91 */
void cfg_spec_step(void);                   /* E3:BAE0 의 단계 1–B */
void cfg_92ca(void);                        /* E0:92CA  [136C] = 1: 사양을 다시 읽어라 */
void cfg_format_init(void);                 /* E7:80B1 */
void cfg_format_step(void);                 /* E7:80B9  sched_slot6 */

uint8_t cfg_92d4(void);                     /* E0:92D4  [136A] */
uint8_t cfg_976d(void);                     /* E0:976D–9785  [136F]–[1375] */
uint8_t cfg_9771(void);
uint8_t cfg_9775(void);
uint8_t cfg_9779(void);
uint8_t cfg_977d(void);
uint8_t cfg_9781(void);
uint8_t cfg_9785(void);
uint8_t cfg_833f(void);                     /* E0:833F–834B  [1377] [1376] [1378] [1379] */
uint8_t cfg_8343(void);
uint8_t cfg_8347(void);
uint8_t cfg_834b(void);
uint8_t cfg_98d4(void);                     /* E0:98D4  [1364] */
void cfg_9956(uint8_t v);                   /* E0:9956 */
uint8_t cfg_row(void);                      /* [1363]  지금 줄 (0–3, 그 밖 = +332 묶음) */
uint8_t cfg_row_put(uint8_t w, uint8_t o, uint8_t v);         /* E0:AFF4(o = 0)·B06E(o = 1)  3B B1 */
uint8_t cfg_row_used(uint8_t i);            /* E0:972D  +234 표의 줄 0–7 가운데 쓰는 줄 (1 2 4 5 6) */
uint16_t cfg_row_addr(uint8_t i, uint8_t d, uint8_t e);       /* E0:B4A1·B7E3  그 줄 8바이트의 NV 오프셋 */
void cfg_942a(uint8_t v);                   /* E0:942A  [137F]  사양 부호 이상(이벤트 44) 보고 허가 */
uint8_t cfg_code_now(uint8_t out[3]);       /* E0:9833  지금 사양 부호. 0 = 얻음 */
void cfg_code_change(const uint8_t c[3], uint8_t *st);        /* E0:978C  부호 바꾸기: 1 모르는 부호, 2 바쁨, 3 쓰는 중, 4 끝 */
uint8_t cfg_a294(void);                     /* E0:A294  [136A] ? NV+227 : 0  (65C–68D 송신 허가) */
uint8_t cfg_8473(void);                     /* E0:8473  [1378] = 1 이면 0 */
uint8_t cfg_8484(void);                     /* E0:8484  [1378] = 1 이면 1 */
/* ---- PAS 가 읽는 값. 준비되지 않았을 때의 값이 저마다 다르다 */
void cfg_9440(uint8_t v);                   /* E0:9440  1–4 이면 [1363] = v - 1 */
uint8_t cfg_9758(void);                     /* E0:9758  늘 1 */
uint8_t cfg_9a16(void);                     /* E0:9A16  PAS 를 끄는 차속 km/h (+33D, 2D) */
uint8_t cfg_a02d(void);                     /* E0:A02D  +31E: 켤 때 소리 */
uint8_t cfg_a049(void);                     /* E0:A049  +200 (준비 전 1) */
uint8_t cfg_a0cc(void);                     /* E0:A0CC  경고하는 차속 km/h (+32F–331, 0F) */
uint8_t cfg_a176(void);                     /* E0:A176  +209 켜진 뒤 버티는 시간 */
uint8_t cfg_a185(void);                     /* E0:A185  +20A 꺼진 뒤 버티는 시간 */
uint8_t cfg_a266(void);                     /* E0:A266  후진 거르기 시간 (+228 229, 5) */
uint8_t cfg_a2b7(void);                     /* E0:A2B7  +22B (5) */
uint8_t cfg_a2e8(void);                     /* E0:A2E8  전원 문턱 (+22E, 65) */
uint8_t cfg_a2fe(void);                     /* E0:A2FE  +22F × 2 (4) */
uint16_t cfg_aad0(void);                    /* E0:AAD0  +203 × 5 */
uint16_t cfg_aaeb(void);                    /* E0:AAEB  +204 × 5 */
/* ---- 주차(park_*.c)가 읽는 값. +xxx 는 NV 자리, 뒤의 값은 준비 전 */
uint8_t cfg_8140(void);                     /* E0:8140  버튼 하나로 PAS·SPAS 를 겸하나. 이 ROM 은 늘 0 */
uint8_t cfg_84ed(void);                     /* E0:84ED  가운데 센서의 가까움 cm (+5DC 5DD) */
uint8_t cfg_851e(void);                     /* E0:851E  바깥 센서의 가까움 cm (+5DE 5DF) */
uint8_t cfg_995a(void);                     /* E0:995A  들어가기 찾기 차속 km/h (+33B, 1B) */
uint8_t cfg_9972(void);                     /* E0:9972  나가기 찾기 차속 (+33C, 11) */
uint8_t cfg_99ea(void);                     /* E0:99EA  +33B 에 3 을 더한 값 */
uint8_t cfg_9a00(void);                     /* E0:9A00  +33C 에 3 을 더한 값 */
uint8_t cfg_9a58(void);                     /* E0:9A58  조향 중 차속 한계: 목표 앞 (+33E, 0A) */
uint8_t cfg_9a70(void);                     /* E0:9A70  목표 뒤 (+33F, 7) */
uint8_t cfg_9a88(void);                     /* E0:9A88  +340, 5 */
uint16_t cfg_9aa0(void);                    /* E0:9AA0  멈춘 뒤 기다리는 시간 (+341 × 50, FF = 세지 않음) */
uint8_t cfg_9abd(void);                     /* E0:9ABD  바퀴 펄스가 멈췄다고 보는 횟수 (+342, 14) */
uint16_t cfg_9ad5(void);                    /* E0:9AD5  조향 전체 시간 (+343 × 100, 1E) */
uint8_t cfg_9b16(void);                     /* E0:9B16  방향지시등으로 쪽 고르기: 0 켜진 동안만 (+345) */
uint8_t cfg_9b28(void);                     /* E0:9B28  조향 다시 시작 횟수 (+347, 2) */
uint8_t cfg_9b40(void);                     /* E0:9B40  길게 누름 (+348, 32) */
uint8_t cfg_9bee(void);  uint8_t cfg_9bf0(void);  uint8_t cfg_9bf2(void);   /* E0:9BEE 9BF0 9BF2  늘 0 */
uint8_t cfg_9bf4(void);                     /* E0:9BF4  [134A] 초음파 구역 표 바꿈 */
void cfg_9ee1(uint8_t v);                   /* E0:9EE1 */
uint8_t cfg_a2a1(void);                     /* E0:A2A1  통신 DTC 를 보기 전 기다림 (+22A, 5) */
uint8_t boot_req_80cf(void);                /* E7:80CF → F6:BF91  85 진입 1단계 */
uint8_t boot_req_80d4(void);                /* E7:80D4 → F6:BFB3  2단계: 백업이 끝나 다시 준비됨 */

#endif
