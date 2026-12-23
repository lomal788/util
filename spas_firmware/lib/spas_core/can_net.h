/* CAN 망 계층: 원본 F4 spas_net 의 C 판 (notes/can_map.md 1.3, 3, 5절)
 *
 * - 수신 처리기 12개: 버퍼(can_buf) 바이트 → RAM 변수. 수신마다 dem_report 로 이벤트를 보낸다(원본 F0:BC28 과 같은 순서·인자).
 * - getter: 상위 함수가 읽는 한 줄 함수. 원본 주소 이름 그대로 둔다.
 * - 송신: 390(F4:9E88), 65C–68D(F4:9F75…), 505(F4:A4B5·A623) 버퍼 채우기와 요청. 값을 만드는 함수는 spas_ext.h 경계다.
 * - 주기 작업: sched_slot7(F4:9DAA, 4틱) = can_net_slot7, sched_slot8(F4:A5B5, 10틱) = can_net_slot8.
 * 결과를 아무도 읽지 않는 계산(153 합·계수, getter 만 있는 변수 등)도 원본대로 둔다.
 */
#ifndef SPAS_CAN_NET_H
#define SPAS_CAN_NET_H

#include <stdint.h>

typedef struct {
	uint8_t wheel_upd;      /* 2A49  4B1 B0–B3 갱신 비트 */
	uint8_t sens_off;       /* 2A4A  4F1 B3 b0 */
	uint8_t v47f;           /* 2A4B  47F B0 b2–4 */
	uint8_t lvl505[10];     /* 2A4C–2A55  505 B1–B5 3비트 단계(F4:A6A8) */
	uint8_t b1_505;         /* 2A56  505 B1 b0–1 */
	uint8_t tmr505;         /* 2A57  505 B6 상위 유지 시간 */
	uint8_t b6hi505;        /* 2A58  505 B6 b4–7 */
	uint8_t b6mid505;       /* 2A59  505 B6 b2–3 */
	uint8_t b6lo505;        /* 2A5A  505 B6 b0–1 */
	uint8_t unk_2a5b;       /* 2A5B  초기값 1, getter F4:A4A4 */
	uint8_t unk_2a5c;       /* 2A5C */
	uint8_t unk_2a5d;       /* 2A5D */
	uint8_t inv392;         /* 2A5E  392 무효 */
	uint8_t inv_chs;        /* 2A5F  1F1·220·4B1 무효 */
	uint8_t gear;           /* 2A60  43F B1 하위 4비트 */
	uint8_t wheel_stuck;    /* 2A61  F4:9B4E 가 쓴다 */
	uint8_t rev_src;        /* 2A62  43F = 1, 690 = 0 */
	uint8_t tcnt_hi_4b1;    /* 2A63 */
	uint8_t dir_b46;        /* 2A64  4B1 B4 >> 6 */
	uint8_t dir_b44;        /* 2A65  4B1 B4 b4–5 */
	uint16_t tcnt_4b1;      /* 2A66 */
	uint16_t wheel3;        /* 2A68  4B1 B3 */
	uint16_t wheel2;        /* 2A6A  4B1 B2 */
	uint16_t wheel1;        /* 2A6C  4B1 B1 */
	uint16_t wheel0;        /* 2A6E  4B1 B0 */
	uint8_t v220_ok;        /* 2A73 */
	int16_t v220;           /* 2A74  ((B2–B3) - 3FF) * 32 / 100 */
	uint8_t unk_2a76;       /* 2A76  getter 만 있음 */
	uint8_t unk_2a77;       /* 2A77  getter 만 있음 */
	uint8_t unk_2a78;       /* 2A78  getter 만 있음 */
	uint8_t v580;           /* 2A79 */
	uint8_t unk_2a7a;       /* 2A7A  getter 만 있음 */
	uint8_t unk_2a7b;       /* 2A7B  getter 만 있음 (F8:970C 가 쓴다) */
	uint8_t v153;           /* 2A7C */
	uint16_t speed;         /* 2A7D  1F1 차속 */
	uint8_t reverse;        /* 2A7F */
	uint8_t unk_2a80;       /* 2A80  getter 만 있음 */
	uint8_t unk_2a81;       /* 2A81  getter 만 있음 */
	uint8_t cnt392;         /* 2A82 */
	uint8_t tcnt_hi_392;    /* 2A83 */
	uint16_t mag392a;       /* 2A84  |B1–B2 - 800h| * 256 / 375 */
	uint8_t sign392a;       /* 2A86 */
	uint8_t sign392b;       /* 2A87 */
	uint16_t mag392b;       /* 2A88  2|B3–B4| / 3 */
	int16_t div392b;        /* 2A8A  B3–B4 / 10 */
	uint8_t mdps;           /* 2A8C  392 B0 하위 4비트 */
	uint8_t cnt390;         /* 2A8D  390 B4 */
	uint16_t mag220b;       /* 2A8E */
	uint8_t sign220b;       /* 2A90 */
	uint8_t unk_2a91;       /* 2A91 */
	uint8_t unk_2a92;       /* 2A92 */
	uint8_t cnt153;         /* 2A93 */
	uint8_t v350;           /* 2A94 */
	uint8_t v350_t;         /* 2A95  v350/2 - 40 */
	uint8_t cfg_cnt;        /* 2A97  F4:A218 이 지운다 */
	uint8_t hmi_116c;       /* 116C */
	uint8_t hmi_116d;       /* 116D */
	uint8_t diag_116e;      /* 116E  F4:ACA1 이 1(진단 29: 송신 다시 켬), F4:AC9D 가 0(28: 끔) */
	uint8_t flag580;        /* 116F  F4:A3D2 가 580 에서 세운다 */
	uint8_t flag220;        /* 1170  F4:A3D2 가 220 에서 세운다 */
	uint8_t bfd5_done;      /* 1175 */
	uint8_t cnt428;         /* 1179  428 수신 횟수 */
} can_net_state;

extern can_net_state can_net;

void can_net_init(void);                         /* F4:9CA6 spas_net_init */
uint8_t can_net_rx_check(uint16_t idx, uint8_t dlc); /* F4:A3D2 */
void can_net_tx_done(void);                      /* F4:A3BE/A3C3/A3C8 → F4:9C51 */
void can_net_supervise(void);                    /* F4:9D9D  sched_slot0·slot2 (2틱) */
void can_net_slot7(void);                        /* F4:9DAA */
void can_net_slot8(void);                        /* F4:A5B5 */
void can_net_ac9d(void);                         /* F4:AC9D  [116E] = 0 */
void can_net_aca1(void);                         /* F4:ACA1  [116E] = 1 */

/* 수신 처리기 (FD:7E56) */
void can_rx_690(void);  /* F4:A731 */
void can_rx_580(void);  /* F4:A9B1 */
void can_rx_4f1(void);  /* F4:AAD1 */
void can_rx_4b1(void);  /* F4:A9F2 */
void can_rx_47f(void);  /* F4:AAC6 */
void can_rx_43f(void);  /* F4:A6B7 */
void can_rx_428(void);  /* F4:A9E7 */
void can_rx_392(void);  /* F4:AB20 */
void can_rx_350(void);  /* F4:A760 */
void can_rx_220(void);  /* F4:A863 */
void can_rx_1f1(void);  /* F4:A7A9 */
void can_rx_153(void);  /* F4:A92A */

/* 도움 함수 */
uint8_t can_sum(const uint8_t *p, uint8_t n);   /* F4:AADA  앞 n-1 바이트 합 */
uint8_t can_xor(const uint8_t *p, uint8_t n);   /* F4:AB02  n 바이트 XOR */
void can_net_9c5c(int8_t t);                    /* F4:9C5C  [2A94] = t*2 + 50h (−40…60 밖이면 0) */
void can_net_9c72(void);                        /* F4:9C72  580/220 표시 → 이벤트 */
void can_net_a218(void);                        /* F4:A218 */
void can_net_tx390(void);                       /* F4:9E88 */
void can_net_tx6xx(uint8_t n);                  /* n = 0..7: F4:9F75 9FAF 9FE9 A023 A05D A097 A0D1 A10B */
void can_6xx_build(uint8_t n, uint8_t o[8]);     /* can_6xx.c  E3:80C2 82C3 8451 860F 87A4 8A7B 8CCC 8D98 */
extern uint8_t can_6xx_left;                    /* 68D 이름표의 끝 글자: 원본이 넣지 않은 지역 변수. 제품에서는 늘 0 이고 시험은 원본의 스택 값을 넣는다 */
void can_net_a4b5(void);                        /* F4:A4B5  505 B1–B6 조립 */
void can_net_a678(void);                        /* F4:A678  [2A57] 감소 */

/* 505 값 설정 (상위 함수가 부른다) */
void can_net_a63f(uint8_t which, uint8_t v);    /* F4:A63F */
void can_net_a65e(uint8_t b6hi, uint8_t tmr);   /* F4:A65E */
void can_net_a68c(uint8_t on);                  /* F4:A68C  [2A56] b1 */
void can_net_a69a(uint8_t on);                  /* F4:A69A  [2A56] b0 */
void can_net_a6a8(const uint8_t lvl[10]);       /* F4:A6A8 */
void can_net_9eed(uint8_t b);                   /* F4:9EED  505 B1 b0–1 */
void can_net_9efa(uint8_t b0);                  /* F4:9EFA */
void can_net_9f1c(uint8_t b0, uint8_t t);       /* F4:9F1C */

/* getter (원본 주소 이름). 상위 함수가 쓴다 */
uint8_t can_a241(void);  uint8_t can_a24f(void);  int16_t can_a25d(void);
void can_a261(uint16_t *mag, uint8_t *sign);      uint8_t can_a272(void);
void can_a276(uint16_t *mag, uint8_t *sign);      uint8_t can_a287(void);
uint8_t can_a289(void);  uint8_t can_a2a6(void);  uint8_t can_a2aa(void);  uint8_t can_a2ae(void);
uint8_t can_a2b2(void);  uint16_t can_a2c8(void); uint16_t can_a2e5(void); uint8_t can_a2e9(void);
uint8_t can_a2ed(void);  uint8_t can_a2f1(void);  uint8_t can_a2f5(void);  uint8_t can_a2f9(void);
uint8_t can_a2fd(void);  uint8_t can_a301(void);  int16_t can_a305(void);  uint16_t can_a309(void);
uint16_t can_a30d(void); uint8_t can_a312(void);  uint8_t can_a316(void);
uint16_t can_a324(void); uint16_t can_a329(void);
uint8_t can_a365(void);  uint8_t can_a37c(void);  uint8_t can_a399(void);  void can_a39d(void);
uint8_t can_a3a1(void);  void can_a3a5(void);     void can_a3a9(uint16_t *mag, uint8_t *sign);
uint16_t can_a3ba(void); uint8_t can_a4a4(void);  uint8_t can_a4a8(void);  uint8_t can_a4b1(void);
uint16_t can_a62b(void); uint16_t can_a62f(void); uint16_t can_a633(void); uint16_t can_a637(void);
uint8_t can_a63b(void);  uint8_t can_a667(void);  uint16_t can_acc1(void); uint8_t can_acc6(void);
uint8_t can_9df4(uint8_t *out); uint8_t can_9e29(void); uint8_t can_9e40(void);
uint8_t can_9e4c(uint8_t *out); uint8_t can_9e81(void);

#endif
