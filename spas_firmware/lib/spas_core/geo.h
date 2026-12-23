/* 주차 공간 탐지(pd_*.c)와 조향 계산(st_*.c), 둘이 같이 쓰는 것(geo_*.c)

   RAM 은 park_mem.h 의 kb·kw·ksb·ksw(원본 주소), C 변수로 옮긴 RAM 은 그 변수를 쓴다. 넘겨받는 포인터는 큰 끝 바이트 줄이라 b16·b32 로 읽는다.
   원본은 정수만 쓴다. 나눗셈·밀기·넘침은 원본과 비트까지 같게 geo_math.h 에 모았다. */
#ifndef SPAS_GEO_H
#define SPAS_GEO_H

#include "can_net.h"
#include "geo_math.h"
#include "nv_mem.h"
#include "park_mem.h"
#include "spas_ext.h"
#include "us.h"
#include "us_mem.h"

/* ---- geo_e1.c */
uint8_t e1_8f76(uint8_t a);                                  /* E1:8F76 */
uint8_t e1_956b(void);                                       /* E1:956B */
void e1_99ef(uint8_t *p, uint8_t *p2, uint8_t *p3);          /* E1:99EF */
void e1_ba76(uint8_t a);                                     /* E1:BA76 */

/* ---- geo_e2.c */
void e2_85dd(void);                                          /* E2:85DD */
uint8_t *e2_8fb6(uint8_t a);                                 /* E2:8FB6 */
void e2_8fcd(uint8_t *p);                                    /* E2:8FCD */
uint8_t e2_90c9(uint8_t a);                                  /* E2:90C9 */
void e2_a027(void);                                          /* E2:A027 */
uint8_t e2_ac4d(void);                                       /* E2:AC4D */

/* ---- geo_f2.c */
void f2_9f8c(uint8_t *p);                                    /* F2:9F8C */
void f2_b8f3(uint8_t *p);                                    /* F2:B8F3 */
void f2_b990(uint8_t *p);                                    /* F2:B990 */
uint8_t f2_bdf5(uint8_t *p, uint8_t a);                      /* F2:BDF5 */
void f2_be6c(uint8_t *p, uint8_t a);                         /* F2:BE6C */

/* ---- geo_f3.c */
int32_t f3_8e86(int32_t a, uint8_t b);                       /* F3:8E86 */
int32_t f3_8f05(int32_t a);                                  /* F3:8F05 */
int32_t f3_8f0e(int32_t a);                                  /* F3:8F0E */
int32_t f3_8f1c(uint32_t a, uint16_t b);                     /* F3:8F1C */
uint16_t f3_8f77(uint32_t a);                                /* F3:8F77 */
void f3_8fea(uint8_t *p);                                    /* F3:8FEA */
void f3_8ffb(uint8_t *p);                                    /* F3:8FFB */
void f3_97d8(uint8_t *p, uint8_t a);                         /* F3:97D8 */
void f3_9d80(uint8_t *p);                                    /* F3:9D80 */
void f3_9db3(uint8_t *p, uint8_t *p2, uint8_t *p3, uint16_t a, uint16_t b); /* F3:9DB3 */
void f3_a2b3(uint8_t *p);                                    /* F3:A2B3 */
void f3_a2f8(uint8_t *p, uint8_t *p2, uint16_t a, uint16_t b, uint8_t c); /* F3:A2F8 */
void f3_b00c(void);                                          /* F3:B00C */
void f3_b0c2(void);                                          /* F3:B0C2 */
uint8_t f3_b159(uint8_t *p);                                 /* F3:B159 */
uint8_t f3_b1f8(uint8_t *p);                                 /* F3:B1F8 */
void f3_b7cc(uint8_t *p);                                    /* F3:B7CC */
void f3_bb63(void);                                          /* F3:BB63 */

/* ---- geo_f4.c */
uint8_t f4_9e81(void);                                       /* F4:9E81 */
void f4_a276(uint8_t *p, uint8_t *p2);                       /* F4:A276 */
uint8_t f4_a289(void);                                       /* F4:A289 */
uint16_t f4_a62b(void);                                      /* F4:A62B */
uint16_t f4_a62f(void);                                      /* F4:A62F */
uint16_t f4_a633(void);                                      /* F4:A633 */
uint16_t f4_a637(void);                                      /* F4:A637 */

/* ---- geo_f7.c */
int32_t f7_9b0c(int32_t a, uint32_t b);                      /* F7:9B0C */
int32_t f7_9c4f(uint32_t a, uint32_t b);                     /* F7:9C4F */
uint16_t f7_9ca8(int32_t a, uint16_t b, uint16_t c);         /* F7:9CA8 */
void f7_a017(uint16_t a, uint8_t *p, uint8_t *p2, uint8_t *p3, uint16_t b); /* F7:A017 */
uint16_t f7_a0f1(uint16_t a, uint16_t b, uint16_t c, uint16_t d, uint16_t e); /* F7:A0F1 */
uint16_t f7_a1ed(uint16_t a, uint8_t *p, uint8_t *p2, uint16_t b); /* F7:A1ED */
uint16_t f7_a247(uint32_t a);                                /* F7:A247 */
uint16_t f7_a357(uint16_t a);                                /* F7:A357 */
uint16_t f7_a398(uint16_t a);                                /* F7:A398 */
uint16_t f7_a3d1(uint16_t a);                                /* F7:A3D1 */
uint16_t f7_a425(uint16_t a);                                /* F7:A425 */
uint16_t f7_a4ad(uint16_t a);                                /* F7:A4AD */
void f7_abac(void);                                          /* F7:ABAC */
void f7_abcc(void);                                          /* F7:ABCC */
void f7_abec(uint8_t a, uint8_t b);                          /* F7:ABEC */
void f7_ac33(uint8_t a);                                     /* F7:AC33 */
uint8_t *f7_ac7a(void);                                      /* F7:AC7A */
uint8_t *f7_ac7e(void);                                      /* F7:AC7E */
uint8_t f7_bcab(void);                                       /* F7:BCAB */
uint8_t f7_bcbf(void);                                       /* F7:BCBF */
uint8_t f7_bcc4(void);                                       /* F7:BCC4 */

/* ---- geo_f8.c */
void f8_b76d(uint8_t *p);                                    /* F8:B76D */
void f8_b78c(uint8_t *p);                                    /* F8:B78C */
void f8_b7ab(uint8_t a, uint8_t *p);                         /* F8:B7AB */
void f8_b7d7(uint8_t a, uint8_t *p);                         /* F8:B7D7 */

/* ---- geo_f9.c */
uint16_t f9_969a(uint8_t a);                                 /* F9:969A */

/* ---- pd_e1.c */
uint8_t e1_845c(uint8_t *p, uint8_t *p2);                    /* E1:845C */
uint8_t e1_8565(uint8_t *p);                                 /* E1:8565 */
uint16_t e1_85c0(uint8_t *p, uint8_t a);                     /* E1:85C0 */
void e1_85ef(uint8_t *p, uint8_t *p2, uint8_t *p3, uint8_t *p4); /* E1:85EF */
void e1_87bd(uint8_t *p, uint8_t *p2, uint8_t *p3);          /* E1:87BD */
void e1_888c(uint8_t *p, uint8_t *p2, uint8_t *p3);          /* E1:888C */
void e1_896b(uint8_t *p, uint8_t *p2, uint8_t a);            /* E1:896B */
uint8_t e1_8a2a(uint8_t *p, uint8_t a);                      /* E1:8A2A */
uint8_t e1_8b7d(uint8_t *p, uint8_t a);                      /* E1:8B7D */
uint8_t e1_8c8e(uint16_t a, uint16_t b, uint16_t c, uint8_t d); /* E1:8C8E */
uint8_t e1_8cd1(uint16_t a, uint16_t b, uint16_t c, uint8_t d, uint8_t *p); /* E1:8CD1 */
uint16_t e1_8e7a(int16_t a, uint16_t b);                     /* E1:8E7A */
void e1_8e95(uint8_t *p, uint8_t a);                         /* E1:8E95 */
uint8_t e1_8fc5(uint8_t a, uint16_t b, uint16_t c, uint8_t d); /* E1:8FC5 */
uint8_t e1_9039(uint8_t a, uint16_t b, uint16_t c, uint16_t d, uint8_t e, uint16_t g, uint16_t h, uint8_t i, uint8_t *p); /* E1:9039 */
uint16_t e1_91b9(uint16_t a, uint16_t b);                    /* E1:91B9 */
void e1_91f4(uint8_t *p);                                    /* E1:91F4 */
void e1_931e(uint8_t *p);                                    /* E1:931E */
uint16_t e1_941d(uint8_t *p);                                /* E1:941D */
uint16_t e1_94c3(uint16_t a, uint16_t b);                    /* E1:94C3 */
void e1_9503(uint8_t *p, uint8_t *p2);                       /* E1:9503 */
uint16_t e1_9557(uint8_t a);                                 /* E1:9557 */
void e1_95b7(uint8_t a, uint8_t b, uint8_t *p, uint16_t c);  /* E1:95B7 */
void e1_967f(uint8_t a, uint8_t b, uint8_t *p, uint16_t c);  /* E1:967F */
void e1_9740(uint8_t *p);                                    /* E1:9740 */
void e1_97c7(uint8_t *p);                                    /* E1:97C7 */
void e1_984c(uint8_t a, uint8_t *p);                         /* E1:984C */
void e1_9910(uint8_t a, uint16_t b);                         /* E1:9910 */
void e1_992f(uint8_t a, uint8_t *p, uint8_t *p2);            /* E1:992F */
uint8_t e1_9ae2(uint16_t a, uint16_t b, uint16_t c, uint16_t d, uint16_t e, uint8_t *p); /* E1:9AE2 */
void e1_9c6d(uint8_t *p, uint8_t a);                         /* E1:9C6D */
void e1_9e28(uint8_t a);                                     /* E1:9E28 */
void e1_9edb(uint8_t *p, uint16_t a, uint16_t b, uint8_t c, uint8_t d, uint8_t e); /* E1:9EDB */
uint8_t e1_9f81(uint8_t *p, uint8_t a, uint8_t b, uint8_t c); /* E1:9F81 */
uint8_t e1_a175(uint8_t *p, uint8_t a, uint8_t b, uint8_t c); /* E1:A175 */
uint8_t e1_a2ad(uint8_t *p, uint8_t *p2, uint8_t a, uint8_t b, uint8_t c); /* E1:A2AD */
int32_t e1_a3c6(uint8_t *p, uint8_t *p2, uint8_t a, uint8_t b, uint8_t c); /* E1:A3C6 */
void e1_a464(uint8_t *p, uint8_t a);                         /* E1:A464 */
uint8_t e1_a48c(uint8_t a, uint8_t *p);                      /* E1:A48C */
void e1_a4b5(uint8_t *p, uint8_t a);                         /* E1:A4B5 */
void e1_a4f1(uint8_t *p);                                    /* E1:A4F1 */
void e1_a55b(uint8_t *p);                                    /* E1:A55B */
void e1_a5be(uint8_t *p);                                    /* E1:A5BE */
uint8_t e1_a67b(uint8_t *p, uint8_t a, uint16_t b, uint16_t c, uint8_t d, uint8_t e); /* E1:A67B */
void e1_a703(void);                                          /* E1:A703 */
uint8_t e1_a751(uint8_t *p, uint8_t a, uint8_t b, uint16_t c, uint16_t d); /* E1:A751 */
uint8_t e1_a84f(uint8_t *p, uint8_t *p2, uint8_t a);         /* E1:A84F */
uint8_t e1_a98a(uint8_t *p, uint8_t *p2, uint8_t a);         /* E1:A98A */
void e1_aa32(uint16_t a, uint16_t b, uint8_t c, uint8_t d);  /* E1:AA32 */
void e1_aab9(uint8_t *p, uint8_t *p2, uint8_t a);            /* E1:AAB9 */
void e1_ab42(uint8_t *p, uint8_t a);                         /* E1:AB42 */
uint8_t e1_abbd(uint8_t *p, uint8_t *p2, uint8_t a);         /* E1:ABBD */
uint8_t e1_acde(uint8_t *p, uint8_t *p2, uint8_t a);         /* E1:ACDE */
uint8_t e1_ad46(uint8_t *p, uint8_t *p2, uint8_t a, uint8_t b, uint8_t c); /* E1:AD46 */
uint8_t e1_ad8e(uint8_t *p, uint8_t *p2, uint8_t a);         /* E1:AD8E */
uint8_t e1_af1d(uint8_t *p, uint8_t *p2, uint8_t a);         /* E1:AF1D */
uint8_t e1_b021(uint8_t *p, uint8_t *p2, uint8_t a, uint8_t b, uint8_t c); /* E1:B021 */
uint8_t e1_b069(uint8_t *p, uint8_t a);                      /* E1:B069 */
uint8_t e1_b0dd(uint8_t *p, uint8_t a);                      /* E1:B0DD */
uint8_t e1_b201(uint8_t *p, uint8_t *p2, uint8_t a, uint8_t b); /* E1:B201 */
uint8_t e1_b25b(uint8_t *p, uint8_t *p2, uint8_t a, uint8_t b, uint8_t c); /* E1:B25B */
uint8_t e1_b321(uint8_t *p, uint8_t *p2, uint8_t a, uint8_t b); /* E1:B321 */
uint8_t e1_b379(uint8_t *p, uint8_t *p2, uint8_t a);         /* E1:B379 */
void e1_b3ed(uint8_t a, uint8_t b);                          /* E1:B3ED */
void e1_b479(uint8_t a);                                     /* E1:B479 */
void e1_b53b(uint16_t a, uint16_t b, uint8_t c);             /* E1:B53B */
void e1_b59c(uint16_t a, uint16_t b);                        /* E1:B59C */
void e1_b678(uint16_t a, uint16_t b);                        /* E1:B678 */
uint8_t e1_b754(uint8_t *p, uint8_t *p2, uint16_t a, uint16_t b, uint8_t c); /* E1:B754 */
uint8_t e1_b7ce(uint8_t *p, uint8_t a, uint8_t b, uint8_t c, uint8_t d, uint8_t e, uint8_t g); /* E1:B7CE */
void e1_b9a3(uint8_t *p, uint8_t a);                         /* E1:B9A3 */
void e1_ba58(uint8_t *p);                                    /* E1:BA58 */
uint8_t e1_bc07(uint8_t *p, uint8_t a, uint8_t b, uint8_t c, uint8_t d, uint8_t e); /* E1:BC07 */
void e1_bcdd(uint8_t *p);                                    /* E1:BCDD */
void e1_bd25(uint8_t *p, uint8_t a, uint8_t b, uint16_t c, uint8_t d); /* E1:BD25 */
void e1_bd72(uint8_t *p, uint8_t a, uint16_t b, uint16_t c); /* E1:BD72 */
uint16_t e1_bda5(uint8_t *p, uint8_t *p2, uint8_t a, uint8_t b, uint8_t c, uint8_t d); /* E1:BDA5 */
uint16_t e1_be75(uint8_t *p, uint8_t *p2, uint8_t *p3, uint8_t a); /* E1:BE75 */
void e1_befd(uint8_t *p, uint8_t *p2, uint8_t a);            /* E1:BEFD */

/* ---- pd_e2.c */
void e2_829d(void);                                          /* E2:829D */
void e2_844b(void);                                          /* E2:844B */
void e2_85b9(void);                                          /* E2:85B9 */
void e2_8619(uint8_t a);                                     /* E2:8619 */
uint8_t e2_86e2(uint8_t a);                                  /* E2:86E2 */
void e2_87a3(void);                                          /* E2:87A3 */
void e2_87ae(void);                                          /* E2:87AE */
uint8_t e2_87bb(uint8_t a);                                  /* E2:87BB */
void e2_8e5d(uint8_t *p);                                    /* E2:8E5D */
uint8_t *e2_8e91(void);                                      /* E2:8E91 */
uint8_t *e2_8e95(void);                                      /* E2:8E95 */
void e2_8e99(uint8_t *p, uint8_t a, uint8_t b, uint8_t *p2, uint8_t c, uint8_t d, uint16_t e); /* E2:8E99 */
void e2_8eb8(uint8_t *p, uint8_t a, uint8_t b, uint8_t *p2, uint8_t c, uint8_t d, uint16_t e); /* E2:8EB8 */
void e2_8ed7(uint8_t *p, uint8_t a, uint8_t b, uint8_t *p2, uint8_t c, uint8_t d, uint16_t e); /* E2:8ED7 */
void e2_8ef6(uint8_t *p, uint8_t a, uint8_t b, uint8_t *p2, uint8_t c, uint8_t d, uint16_t e); /* E2:8EF6 */
uint8_t e2_9102(uint8_t *p);                                 /* E2:9102 */
uint8_t *e2_9138(uint8_t *p);                                /* E2:9138 */
void e2_9168(uint8_t *p);                                    /* E2:9168 */
uint8_t *e2_9197(uint8_t *p);                                /* E2:9197 */
void e2_91c7(uint8_t *p);                                    /* E2:91C7 */
uint8_t e2_91e1(uint8_t *p, uint8_t *p2);                    /* E2:91E1 */
uint8_t e2_9243(uint8_t *p, uint8_t *p2);                    /* E2:9243 */
void e2_93e2(uint8_t *p);                                    /* E2:93E2 */
void e2_945b(uint8_t *p, uint8_t *p2);                       /* E2:945B */
uint8_t e2_95b8(uint8_t *p, uint16_t a, uint8_t b);          /* E2:95B8 */
uint8_t e2_969e(uint8_t *p, int16_t a, uint8_t b);           /* E2:969E */
void e2_9865(uint8_t *p);                                    /* E2:9865 */
void e2_98fa(uint8_t *p, int16_t a, uint16_t b, uint8_t c);  /* E2:98FA */
void e2_9a2f(uint8_t *p, int16_t a, uint16_t b, uint8_t c, uint8_t d); /* E2:9A2F */
void e2_9aac(uint8_t *p, uint8_t a);                         /* E2:9AAC */
void e2_9c1c(uint8_t *p);                                    /* E2:9C1C */
void e2_9dc7(uint8_t *p);                                    /* E2:9DC7 */
uint8_t e2_9f06(uint8_t *p);                                 /* E2:9F06 */
uint8_t e2_a008(uint8_t *p);                                 /* E2:A008 */
void e2_a061(uint8_t *p, uint8_t *p2);                       /* E2:A061 */
void e2_a1a0(uint8_t *p, uint8_t *p2);                       /* E2:A1A0 */
void e2_a455(uint8_t *p);                                    /* E2:A455 */
void e2_a539(uint8_t *p, int16_t a);                         /* E2:A539 */
void e2_a62f(uint8_t *p, uint8_t a);                         /* E2:A62F */
void e2_a675(uint8_t *p, uint16_t a);                        /* E2:A675 */
void e2_a6b0(uint8_t *p, uint8_t a);                         /* E2:A6B0 */
void e2_a6f3(uint8_t *p, uint8_t *p2, uint8_t a);            /* E2:A6F3 */
void e2_a7eb(uint8_t *p);                                    /* E2:A7EB */
uint8_t e2_a888(uint8_t *p);                                 /* E2:A888 */
uint8_t e2_a908(uint8_t *p, uint8_t *p2, uint8_t a, uint8_t b); /* E2:A908 */
void e2_aabb(uint8_t *p, uint8_t a, uint8_t *p2);            /* E2:AABB */
void e2_ab75(uint8_t *p, uint8_t *p2, uint8_t *p3, uint8_t a, uint8_t b); /* E2:AB75 */
uint16_t e2_aca3(uint8_t *p, uint8_t *p2, uint8_t a);        /* E2:ACA3 */
void e2_afbd(uint8_t *p, uint16_t a, uint8_t b, uint8_t c, uint8_t d, uint16_t e, uint8_t g); /* E2:AFBD */
void e2_b063(uint8_t *p, uint16_t a, int16_t b, uint8_t c);  /* E2:B063 */
void e2_b21e(int16_t a, int16_t b, uint16_t c, uint8_t d);   /* E2:B21E */
void e2_b456(int16_t a, int16_t b, uint16_t c, uint8_t *p);  /* E2:B456 */
void e2_b613(uint16_t a, uint16_t b, uint8_t c, uint8_t *p, uint8_t *p2, uint8_t *p3); /* E2:B613 */
uint8_t e2_b840(uint8_t *p, uint16_t a, uint16_t b, uint16_t c, uint8_t d, int16_t e); /* E2:B840 */
uint8_t e2_bb9c(uint8_t *p, uint16_t a, uint16_t b, uint8_t c, uint8_t d, uint8_t e); /* E2:BB9C */
uint16_t e2_bbf4(uint16_t a, uint16_t b, uint8_t c);         /* E2:BBF4 */
uint16_t e2_bcb8(uint16_t a, uint16_t b, uint8_t c, uint8_t d); /* E2:BCB8 */
uint8_t e2_bd98(uint16_t a, uint16_t b, uint8_t c, uint8_t d); /* E2:BD98 */
uint8_t e2_bde1(uint8_t *p);                                 /* E2:BDE1 */
uint16_t e2_bed8(uint8_t *p, int16_t a);                     /* E2:BED8 */
uint16_t e2_bf25(uint16_t a);                                /* E2:BF25 */
uint16_t e2_bf2a(uint16_t a);                                /* E2:BF2A */
uint16_t e2_bf2f(uint16_t a, uint16_t b, uint8_t c, uint8_t d, uint8_t *p); /* E2:BF2F */
uint8_t e2_bf86(uint8_t *p);                                 /* E2:BF86 */

/* ---- pd_e3.c */
void e3_809b(void);                                          /* E3:809B */

/* ---- pd_e4.c */
uint8_t e4_93a5(uint8_t *p, uint8_t a);                      /* E4:93A5 */
uint8_t e4_94b3(uint8_t *p, uint8_t a);                      /* E4:94B3 */
void e4_95c2(uint8_t *p, uint8_t a);                         /* E4:95C2 */
void e4_95fa(uint8_t *p);                                    /* E4:95FA */
void e4_968c(uint8_t *p, uint8_t a);                         /* E4:968C */
void e4_9886(uint8_t *p, uint8_t *p2, uint8_t a);            /* E4:9886 */
void e4_9b0b(uint8_t *p, uint8_t a, uint8_t b, uint8_t c);   /* E4:9B0B */
uint8_t e4_9b5e(uint8_t *p, uint8_t a, uint8_t b, uint16_t c); /* E4:9B5E */
uint8_t e4_9bca(uint8_t *p, uint8_t a, uint8_t b, int16_t c); /* E4:9BCA */
uint8_t e4_9c4f(uint8_t *p, uint8_t a, uint8_t b, uint8_t c, int16_t d); /* E4:9C4F */
uint8_t e4_9cfd(uint8_t *p, uint8_t a, uint8_t b, uint8_t c, uint16_t d); /* E4:9CFD */
uint16_t e4_9d6c(uint8_t *p, uint8_t a, uint8_t b, uint8_t c); /* E4:9D6C */
void e4_9db1(uint8_t *p, uint8_t a, uint8_t b, uint8_t c, uint8_t d, uint8_t e); /* E4:9DB1 */
void e4_9e5a(uint8_t *p, uint8_t a, uint8_t b, uint8_t c, uint16_t d); /* E4:9E5A */
uint8_t e4_9ec3(uint8_t *p, uint8_t a, uint8_t b);           /* E4:9EC3 */
uint8_t e4_9fe3(uint8_t *p, uint8_t a, uint8_t b);           /* E4:9FE3 */
void e4_a099(uint8_t *p, uint8_t a);                         /* E4:A099 */
void e4_a1cf(uint8_t *p, uint8_t a);                         /* E4:A1CF */
void e4_a349(uint8_t *p, uint8_t a);                         /* E4:A349 */
void e4_a39d(uint8_t *p, uint8_t a);                         /* E4:A39D */
uint8_t e4_a4f6(uint8_t *p, uint8_t a);                      /* E4:A4F6 */
uint8_t e4_a525(uint8_t *p, uint8_t a, uint8_t b);           /* E4:A525 */
uint16_t e4_a613(uint8_t *p, uint8_t a, uint8_t b);          /* E4:A613 */
void e4_a66e(uint8_t *p, uint8_t a);                         /* E4:A66E */
uint8_t e4_a907(uint8_t *p, uint8_t a, uint8_t b);           /* E4:A907 */
uint8_t e4_aa1f(uint8_t *p, uint8_t a, uint8_t b, uint8_t c); /* E4:AA1F */
uint8_t e4_aa56(uint8_t *p, uint8_t a, uint8_t b);           /* E4:AA56 */
uint8_t e4_ab9c(uint8_t *p, uint8_t a, uint8_t b);           /* E4:AB9C */
uint8_t e4_ac99(uint8_t *p, uint8_t a, uint8_t b, uint8_t c); /* E4:AC99 */
void e4_ad1a(uint8_t *p, uint8_t a);                         /* E4:AD1A */
void e4_ae23(uint8_t *p);                                    /* E4:AE23 */
void e4_af60(uint8_t a, uint8_t b, uint8_t c);               /* E4:AF60 */
void e4_af85(uint8_t *p, uint8_t a);                         /* E4:AF85 */
uint8_t e4_b0c3(uint16_t a, uint16_t b, uint16_t c);         /* E4:B0C3 */
uint8_t e4_b0e8(uint16_t a, uint16_t b, uint16_t c, uint16_t d); /* E4:B0E8 */
void e4_b132(uint8_t *p, uint8_t a, uint8_t b, uint8_t c, uint8_t d); /* E4:B132 */
uint16_t e4_b1b6(uint8_t *p, uint8_t a, uint8_t b, uint8_t c, uint8_t d); /* E4:B1B6 */
uint16_t e4_b2f6(uint8_t *p, uint8_t a, uint8_t b, uint8_t c, uint8_t d); /* E4:B2F6 */
uint16_t e4_b3c0(uint8_t *p, uint8_t a, uint8_t b, uint8_t c, uint8_t d); /* E4:B3C0 */
uint16_t e4_b4b0(uint8_t *p, uint8_t a, uint8_t b, uint8_t c); /* E4:B4B0 */
uint8_t e4_b571(uint8_t *p, uint8_t a, uint8_t b, uint8_t c, uint8_t d); /* E4:B571 */
uint8_t e4_b619(uint8_t *p, uint8_t a, uint8_t b, uint8_t c, uint8_t d); /* E4:B619 */
uint8_t e4_b6e7(uint8_t *p, uint8_t a, uint8_t b);           /* E4:B6E7 */
void e4_b7da(uint8_t *p, uint16_t a, uint8_t b);             /* E4:B7DA */
uint8_t e4_b834(uint8_t *p, uint8_t a, uint8_t b, uint8_t c, uint8_t d); /* E4:B834 */
void e4_b88b(uint8_t *p, uint8_t a);                         /* E4:B88B */
void e4_b8c7(uint8_t *p, uint8_t a, uint8_t b, uint8_t c, uint8_t d, uint8_t e); /* E4:B8C7 */
void e4_b92b(uint8_t *p, uint8_t a, uint8_t b, uint8_t c, uint8_t d); /* E4:B92B */
uint8_t e4_baa0(uint8_t *p, uint8_t a, uint8_t b, uint8_t c, uint8_t d); /* E4:BAA0 */
uint8_t e4_bb7b(uint8_t *p, uint8_t a, uint8_t b);           /* E4:BB7B */
void e4_bbaa(uint8_t *p, uint8_t a);                         /* E4:BBAA */

/* ---- pd_f2.c */
void f2_9fca(uint8_t *p);                                    /* F2:9FCA */
void f2_9ff3(uint8_t *p);                                    /* F2:9FF3 */
uint16_t f2_a01d(uint8_t *p);                                /* F2:A01D */
void f2_a073(uint8_t *p);                                    /* F2:A073 */
uint8_t f2_a0b1(uint8_t *p);                                 /* F2:A0B1 */
void f2_a130(uint8_t *p);                                    /* F2:A130 */
void f2_a15b(uint8_t *p);                                    /* F2:A15B */
void f2_a188(uint8_t *p);                                    /* F2:A188 */
void f2_a253(uint8_t *p);                                    /* F2:A253 */
void f2_a35c(uint8_t *p);                                    /* F2:A35C */
void f2_a3d5(uint8_t *p);                                    /* F2:A3D5 */
void f2_a3fd(uint8_t *p, uint8_t a, uint8_t *p2);            /* F2:A3FD */
void f2_a499(uint8_t *p, uint8_t a, uint8_t *p2, uint8_t b, uint8_t c); /* F2:A499 */
void f2_a53c(uint8_t *p);                                    /* F2:A53C */
uint8_t f2_a616(uint8_t *p, uint8_t a, uint16_t b);          /* F2:A616 */
void f2_a699(uint8_t *p, uint8_t a, uint8_t b, uint8_t *p2, uint8_t *p3); /* F2:A699 */
void f2_a76c(uint8_t *p, uint16_t a, uint8_t *p2, uint8_t *p3); /* F2:A76C */
void f2_a7c8(uint8_t *p, uint8_t *p2);                       /* F2:A7C8 */
void f2_a7d8(uint8_t *p, uint8_t *p2);                       /* F2:A7D8 */
void f2_a7e3(uint8_t *p, uint8_t *p2, uint8_t *p3);          /* F2:A7E3 */
void f2_a817(uint8_t *p, int16_t a, uint16_t b, uint16_t c, uint8_t *p2, uint8_t *p3); /* F2:A817 */
uint16_t f2_a863(uint8_t *p, uint8_t a, uint8_t *p2, uint8_t b); /* F2:A863 */
void f2_a940(uint8_t *p, uint8_t a, uint8_t *p2, uint8_t b); /* F2:A940 */
void f2_a9d5(uint8_t *p, uint8_t a, uint8_t *p2, uint8_t b); /* F2:A9D5 */
uint8_t f2_aa09(uint8_t *p, uint8_t *p2, uint8_t a);         /* F2:AA09 */
void f2_aa4d(uint8_t *p, uint8_t *p2, uint8_t a, uint8_t b); /* F2:AA4D */
void f2_ab1f(uint8_t *p, uint8_t a, uint8_t b);              /* F2:AB1F */
void f2_abaf(uint8_t *p, uint8_t a, uint8_t b);              /* F2:ABAF */
uint8_t f2_acc3(uint8_t *p, uint8_t *p2, uint8_t a, uint8_t b); /* F2:ACC3 */
void f2_ad6c(uint8_t *p, uint8_t a, uint8_t b);              /* F2:AD6C */
void f2_af52(uint8_t *p, uint8_t a, uint8_t b, uint8_t c);   /* F2:AF52 */
void f2_b055(uint8_t *p, uint8_t a);                         /* F2:B055 */
uint8_t f2_b0ae(uint8_t *p, uint8_t *p2, uint8_t *p3, uint8_t a); /* F2:B0AE */
void f2_b135(uint8_t *p, uint8_t *p2, uint8_t a);            /* F2:B135 */
void f2_b28b(uint8_t *p, uint8_t a);                         /* F2:B28B */
void f2_b37a(uint8_t *p, int16_t a, uint16_t b);             /* F2:B37A */
void f2_b402(uint8_t *p, int16_t a, uint16_t b);             /* F2:B402 */
uint16_t f2_b4e5(uint8_t *p, uint8_t a);                     /* F2:B4E5 */
uint16_t f2_b514(uint8_t *p, uint8_t a);                     /* F2:B514 */
void f2_b5de(uint8_t *p, uint8_t *p2, uint8_t *p3, uint8_t *p4, int16_t a, int16_t b); /* F2:B5DE */
void f2_b67c(uint8_t *p, uint8_t *p2, uint16_t a, uint16_t b, uint8_t c); /* F2:B67C */
void f2_b71f(uint8_t *p);                                    /* F2:B71F */
uint16_t f2_b77a(uint8_t *p, uint8_t a);                     /* F2:B77A */
uint8_t f2_b7df(void);                                       /* F2:B7DF */
uint8_t f2_b7f3(uint8_t *p);                                 /* F2:B7F3 */
uint8_t f2_b85b(uint8_t *p);                                 /* F2:B85B */
void f2_b870(uint8_t *p, uint8_t *p2);                       /* F2:B870 */
uint16_t f2_b88d(uint8_t *p, uint8_t *p2);                   /* F2:B88D */
void f2_b910(uint8_t *p, uint8_t a);                         /* F2:B910 */
void f2_b9b4(uint8_t *p);                                    /* F2:B9B4 */
void f2_b9e0(uint8_t *p);                                    /* F2:B9E0 */
void f2_ba23(uint8_t *p);                                    /* F2:BA23 */
uint16_t f2_bacb(uint8_t *p, uint8_t a);                     /* F2:BACB */
uint16_t f2_baef(uint8_t *p);                                /* F2:BAEF */
uint16_t f2_bb15(uint8_t *p);                                /* F2:BB15 */
uint16_t f2_bb64(uint8_t *p, uint8_t a);                     /* F2:BB64 */
uint16_t f2_bb87(uint8_t *p, uint8_t a);                     /* F2:BB87 */
void f2_bbb1(uint8_t *p, uint16_t a);                        /* F2:BBB1 */
uint16_t f2_bd19(uint8_t *p, uint8_t a);                     /* F2:BD19 */
uint16_t f2_bd70(uint8_t *p, uint8_t *p2);                   /* F2:BD70 */
uint8_t f2_bdcd(uint8_t a);                                  /* F2:BDCD */
uint8_t f2_bdda(uint8_t *p);                                 /* F2:BDDA */
uint8_t f2_bea4(uint8_t a);                                  /* F2:BEA4 */
void f2_beb3(uint8_t *p, uint8_t *p2, uint16_t a, uint16_t b); /* F2:BEB3 */
void f2_bf0b(uint8_t *p, uint8_t *p2, uint8_t *p3, int16_t a, int16_t b); /* F2:BF0B */

/* ---- pd_f3.c */
int32_t f3_8ef6(uint32_t a, uint16_t b);                     /* F3:8EF6 */
uint8_t f3_9f5b(uint8_t *p, uint8_t *p2, int16_t a);         /* F3:9F5B */
uint16_t f3_a287(uint8_t a);                                 /* F3:A287 */
void f3_a399(void);                                          /* F3:A399 */
void f3_a3be(uint8_t *p);                                    /* F3:A3BE */
void f3_a447(uint8_t *p, uint8_t *p2, uint8_t a);            /* F3:A447 */
void f3_a499(uint8_t *p, uint8_t a);                         /* F3:A499 */
void f3_a4ce(uint8_t *p, uint8_t *p2, uint8_t a);            /* F3:A4CE */
void f3_a5c2(uint8_t *p);                                    /* F3:A5C2 */
uint8_t f3_a62a(uint8_t *p, uint8_t a);                      /* F3:A62A */
void f3_a692(uint8_t *p, uint8_t *p2, uint8_t a);            /* F3:A692 */
void f3_a71b(uint8_t *p, uint8_t *p2, uint8_t a, uint16_t b, uint8_t c); /* F3:A71B */
void f3_a78a(uint8_t *p, uint8_t *p2, uint8_t a);            /* F3:A78A */
void f3_a7fa(uint8_t *p, uint16_t a);                        /* F3:A7FA */
void f3_a81b(uint8_t *p, uint8_t *p2, uint8_t a, uint8_t *p3); /* F3:A81B */
void f3_a8ac(uint8_t *p, uint8_t *p2, uint8_t a, uint8_t *p3); /* F3:A8AC */
void f3_a96f(uint8_t *p, uint8_t *p2, uint8_t a, uint8_t *p3); /* F3:A96F */
void f3_a9cf(uint8_t *p, uint8_t a, uint8_t *p2, uint8_t *p3); /* F3:A9CF */
uint16_t f3_aadf(uint16_t a, uint8_t b);                     /* F3:AADF */
void f3_ab09(uint8_t *p, uint8_t *p2, uint8_t a);            /* F3:AB09 */
void f3_ab69(uint8_t *p, uint8_t a, uint8_t *p2);            /* F3:AB69 */
void f3_abde(uint8_t *p, uint8_t *p2);                       /* F3:ABDE */
uint8_t f3_ac6c(uint8_t *p);                                 /* F3:AC6C */
void f3_ad21(uint8_t *p);                                    /* F3:AD21 */
void f3_ad46(uint8_t *p);                                    /* F3:AD46 */
void f3_ad7e(uint8_t *p, uint8_t *p2);                       /* F3:AD7E */
void f3_ae4a(void);                                          /* F3:AE4A */
void f3_ae68(void);                                          /* F3:AE68 */
void f3_ae9e(void);                                          /* F3:AE9E */
void f3_aecf(uint8_t *p);                                    /* F3:AECF */
void f3_af62(uint8_t *p, int16_t a);                         /* F3:AF62 */
void f3_af88(uint8_t *p, uint16_t a);                        /* F3:AF88 */
void f3_afe8(void);                                          /* F3:AFE8 */
void f3_affb(void);                                          /* F3:AFFB */
void f3_b21e(uint8_t *p, uint8_t *p2, int16_t a, int16_t b); /* F3:B21E */
uint8_t f3_b29a(uint8_t *p);                                 /* F3:B29A */
void f3_b2ab(void);                                          /* F3:B2AB */
void f3_b344(uint8_t *p, uint8_t *p2);                       /* F3:B344 */
void f3_b413(uint8_t *p);                                    /* F3:B413 */
void f3_b44f(uint8_t *p);                                    /* F3:B44F */
void f3_b49d(uint8_t *p);                                    /* F3:B49D */
void f3_b4d2(uint8_t *p);                                    /* F3:B4D2 */
void f3_b523(void);                                          /* F3:B523 */
void f3_b556(void);                                          /* F3:B556 */
void f3_b57d(uint8_t *p, uint8_t a);                         /* F3:B57D */
void f3_b5dd(uint8_t *p);                                    /* F3:B5DD */
uint8_t f3_b602(uint8_t *p, uint8_t a);                      /* F3:B602 */
uint8_t f3_b6a0(uint8_t *p, uint8_t a);                      /* F3:B6A0 */
void f3_b719(uint8_t *p);                                    /* F3:B719 */
void f3_b751(uint8_t *p, uint8_t a, uint8_t b, uint8_t *p2, uint8_t c, uint8_t d, uint16_t e, uint8_t *p3); /* F3:B751 */
void f3_b7f5(uint8_t *p, uint8_t *p2);                       /* F3:B7F5 */
void f3_b832(uint8_t *p, uint8_t *p2, uint8_t *p3, uint8_t *p4, uint8_t *p5, uint8_t *p6); /* F3:B832 */
void f3_b908(uint8_t a, uint8_t *p, uint8_t *p2);            /* F3:B908 */
uint16_t f3_b958(uint16_t a, uint16_t b);                    /* F3:B958 */
void f3_b97b(uint8_t *p, uint8_t *p2, uint16_t a, uint8_t b); /* F3:B97B */
uint8_t f3_b9fa(uint16_t a);                                 /* F3:B9FA */
void f3_ba53(uint8_t *p, uint8_t *p2, uint8_t *p3, uint8_t *p4, uint8_t a); /* F3:BA53 */
void f3_badb(uint8_t *p);                                    /* F3:BADB */
void f3_bb1f(uint8_t *p);                                    /* F3:BB1F */
void f3_bc12(uint8_t *p, uint8_t a, uint8_t b, uint8_t *p2, uint8_t c, uint8_t d, uint8_t e); /* F3:BC12 */
void f3_bc82(uint8_t *p, uint8_t a, uint8_t b, uint8_t *p2, uint8_t c, uint8_t d, uint8_t e); /* F3:BC82 */
void f3_bcf2(uint8_t *p, uint8_t a, uint8_t b, uint8_t *p2, uint8_t c, uint8_t d, uint8_t e); /* F3:BCF2 */
void f3_bd5a(uint8_t *p, uint8_t a, uint8_t b, uint8_t *p2, uint8_t c, uint8_t d, uint8_t e); /* F3:BD5A */
void f3_bdc1(uint8_t a, uint8_t b);                          /* F3:BDC1 */
void f3_bdf8(void);                                          /* F3:BDF8 */
void f3_be43(uint8_t *p);                                    /* F3:BE43 */
void f3_be9b(uint8_t *p);                                    /* F3:BE9B */
uint8_t f3_bee0(void);                                       /* F3:BEE0 */
uint16_t f3_bfa8(uint8_t *p);                                /* F3:BFA8 */

/* ---- pd_f4.c */
void f4_80c1(uint8_t *p);                                    /* F4:80C1 */
uint16_t f4_80d9(uint8_t *p);                                /* F4:80D9 */
void f4_818c(uint8_t *p, uint8_t *p2);                       /* F4:818C */
uint16_t f4_822d(uint8_t *p, uint16_t a, uint16_t b);        /* F4:822D */
uint16_t f4_825b(uint8_t *p, int16_t a);                     /* F4:825B */
void f4_827e(uint8_t *p, uint16_t a, uint16_t b);            /* F4:827E */
void f4_82a0(uint8_t *p, uint16_t a, uint16_t b);            /* F4:82A0 */
uint8_t f4_82b5(uint8_t a, uint16_t b, uint8_t c);           /* F4:82B5 */
void f4_82cd(uint8_t *p, uint16_t a, uint16_t b);            /* F4:82CD */
void f4_831a(uint8_t *p, uint16_t a, uint16_t b);            /* F4:831A */
uint16_t f4_83a1(uint8_t *p, uint16_t a, uint16_t b);        /* F4:83A1 */
uint16_t f4_843d(uint16_t a, uint8_t *p);                    /* F4:843D */
void f4_849f(uint8_t *p, uint8_t a, uint8_t b, uint16_t c, uint8_t *p2); /* F4:849F */
void f4_84eb(uint8_t *p, uint8_t a, uint8_t b, uint8_t c, uint16_t d, uint8_t *p2); /* F4:84EB */
void f4_8548(uint8_t *p, uint16_t a);                        /* F4:8548 */
void f4_87a4(uint8_t *p, uint16_t a);                        /* F4:87A4 */
void f4_888f(uint8_t *p);                                    /* F4:888F */
void f4_88c7(uint8_t *p);                                    /* F4:88C7 */
void f4_88ff(void);                                          /* F4:88FF */
void f4_8922(uint8_t *p);                                    /* F4:8922 */
uint8_t f4_89c2(uint8_t *p);                                 /* F4:89C2 */
uint8_t f4_8a08(uint8_t *p);                                 /* F4:8A08 */
uint16_t f4_a2e5(void);                                      /* F4:A2E5 */
uint16_t f4_a305(void);                                      /* F4:A305 */
uint8_t f4_a312(void);                                       /* F4:A312 */
uint8_t f4_a316(void);                                       /* F4:A316 */
uint16_t f4_a324(void);                                      /* F4:A324 */
uint16_t f4_a329(void);                                      /* F4:A329 */
void f4_a3a9(uint8_t *p, uint8_t *p2);                       /* F4:A3A9 */
uint16_t f4_a3ba(void);                                      /* F4:A3BA */
uint8_t f4_a4b1(void);                                       /* F4:A4B1 */

/* ---- pd_f6.c */
void f6_a43c(void);                                          /* F6:A43C */
void f6_a473(void);                                          /* F6:A473 */
void f6_a5d5(uint8_t a, uint8_t b);                          /* F6:A5D5 */
void f6_a611(void);                                          /* F6:A611 */
void f6_a688(void);                                          /* F6:A688 */
void f6_a832(void);                                          /* F6:A832 */
void f6_ad0c(void);                                          /* F6:AD0C */
uint16_t f6_ad68(uint16_t a, uint16_t b);                    /* F6:AD68 */
uint16_t f6_ad73(uint16_t a, uint16_t b);                    /* F6:AD73 */
uint16_t f6_ad7e(int16_t a, int16_t b);                      /* F6:AD7E */
void f6_ad89(uint8_t *p, uint16_t a);                        /* F6:AD89 */
void f6_adc9(uint8_t *p, uint8_t a);                         /* F6:ADC9 */
uint8_t f6_adfa(uint16_t a, uint8_t b);                      /* F6:ADFA */
uint8_t f6_ae1b(uint8_t a, uint8_t b, uint8_t c, uint8_t *p); /* F6:AE1B */
uint8_t f6_ae36(uint8_t *p);                                 /* F6:AE36 */
void f6_aefd(uint8_t a);                                     /* F6:AEFD */
void f6_af04(uint8_t a);                                     /* F6:AF04 */
void f6_af0c(uint8_t a);                                     /* F6:AF0C */
uint16_t f6_af18(uint8_t a);                                 /* F6:AF18 */
uint16_t f6_af21(uint8_t a);                                 /* F6:AF21 */
uint8_t f6_af6d(uint8_t a);                                  /* F6:AF6D */
uint16_t f6_af9e(uint8_t a, uint8_t b);                      /* F6:AF9E */
void f6_b034(uint8_t a);                                     /* F6:B034 */
uint16_t f6_b09c(void);                                      /* F6:B09C */
uint8_t f6_b0c3(int16_t a, uint16_t b);                      /* F6:B0C3 */
void f6_b107(int16_t a);                                     /* F6:B107 */
void f6_b2f3(void);                                          /* F6:B2F3 */
void f6_b44c(void);                                          /* F6:B44C */
uint8_t f6_b4b3(uint8_t *p, uint8_t *p2);                    /* F6:B4B3 */
uint8_t f6_b4db(void);                                       /* F6:B4DB */
uint8_t f6_b545(uint8_t a, uint16_t b);                      /* F6:B545 */
uint8_t f6_b5f2(int16_t a);                                  /* F6:B5F2 */

/* ---- pd_f7.c */
void f7_9000(void);                                          /* F7:9000 */
uint16_t f7_90df(uint8_t *p, uint8_t *p2, uint8_t *p3, int16_t a, uint16_t b); /* F7:90DF */
uint16_t f7_914e(int16_t a);                                 /* F7:914E */
void f7_9192(uint8_t a);                                     /* F7:9192 */
uint8_t f7_91ad(void);                                       /* F7:91AD */
uint16_t f7_92ab(uint8_t a, uint8_t b, uint16_t c);          /* F7:92AB */
uint16_t f7_935e(int16_t a);                                 /* F7:935E */
uint16_t f7_9370(int16_t a, uint8_t b, uint16_t c);          /* F7:9370 */
uint8_t f7_939e(int8_t a);                                   /* F7:939E */
uint16_t f7_93a6(int16_t a);                                 /* F7:93A6 */
void f7_93b8(uint16_t a, uint16_t b, int16_t c, uint16_t d); /* F7:93B8 */
uint16_t f7_9418(int16_t a);                                 /* F7:9418 */
uint16_t f7_9457(int16_t a);                                 /* F7:9457 */
uint16_t f7_9495(uint16_t a);                                /* F7:9495 */
void f7_94bb(uint8_t *p, uint8_t *p2, uint8_t a);            /* F7:94BB */
uint8_t f7_96a1(uint8_t a);                                  /* F7:96A1 */
void f7_96be(void);                                          /* F7:96BE */
uint16_t f7_a68b(uint16_t a);                                /* F7:A68B */
int32_t f7_a690(uint32_t a, uint32_t b);                     /* F7:A690 */
uint16_t f7_a6c7(uint16_t a);                                /* F7:A6C7 */
uint16_t f7_a725(uint16_t a);                                /* F7:A725 */
void f7_a7ac(uint8_t *p, uint8_t *p2, uint16_t a);           /* F7:A7AC */
uint8_t f7_a7de(void);                                       /* F7:A7DE */
void f7_a801(uint8_t a);                                     /* F7:A801 */
void f7_a88b(uint8_t a);                                     /* F7:A88B */
void f7_a92f(uint8_t a, uint8_t *p, uint8_t b);              /* F7:A92F */
void f7_a98b(uint8_t a, uint8_t *p, uint8_t b);              /* F7:A98B */
void f7_aa31(void);                                          /* F7:AA31 */
void f7_ab55(void);                                          /* F7:AB55 */
void f7_ab66(uint8_t a);                                     /* F7:AB66 */
uint16_t f7_bc9f(void);                                      /* F7:BC9F */

/* ---- pd_f8.c */
void f8_8940(void);                                          /* F8:8940 */
void f8_89be(void);                                          /* F8:89BE */
uint8_t f8_89d3(uint16_t a, uint16_t b);                     /* F8:89D3 */
void f8_89f6(uint16_t a, uint16_t b);                        /* F8:89F6 */
void f8_8a30(uint16_t a, uint16_t b, uint8_t c, uint16_t d, uint8_t *p); /* F8:8A30 */
uint8_t f8_8b80(uint16_t a, uint8_t b);                      /* F8:8B80 */
uint8_t f8_8ba7(uint8_t *p, uint8_t a);                      /* F8:8BA7 */
uint8_t f8_8c35(uint8_t a, int8_t b);                        /* F8:8C35 */
uint8_t f8_8c86(void);                                       /* F8:8C86 */
uint8_t f8_8c8a(void);                                       /* F8:8C8A */
uint16_t f8_8ca1(void);                                      /* F8:8CA1 */
uint8_t f8_8cac(uint16_t a, uint8_t b, uint16_t c, uint16_t d, uint8_t *p); /* F8:8CAC */
uint8_t f8_8d1b(uint16_t a, uint16_t b, uint16_t c);         /* F8:8D1B */
void f8_8d37(uint16_t a, uint8_t *p);                        /* F8:8D37 */
uint8_t f8_8d6a(uint8_t a);                                  /* F8:8D6A */
void f8_8d7f(uint8_t *p);                                    /* F8:8D7F */
uint8_t f8_8dbc(uint8_t *p, uint16_t a, uint8_t b);          /* F8:8DBC */
uint8_t f8_8e38(uint8_t a, uint8_t b, uint16_t c, uint8_t d); /* F8:8E38 */
void f8_8e6f(uint8_t a);                                     /* F8:8E6F */
uint8_t f8_8e77(uint8_t a, uint8_t *p);                      /* F8:8E77 */
void f8_99a7(uint8_t *p);                                    /* F8:99A7 */
void f8_9a28(void);                                          /* F8:9A28 */
void f8_9a68(void);                                          /* F8:9A68 */
void f8_9d9f(void);                                          /* F8:9D9F */
void f8_9e72(void);                                          /* F8:9E72 */
void f8_9f19(void);                                          /* F8:9F19 */
uint16_t f8_b80c(void);                                      /* F8:B80C */
uint16_t f8_b819(void);                                      /* F8:B819 */
void f8_b8ba(void);                                          /* F8:B8BA */
void f8_b8c1(void);                                          /* F8:B8C1 */
void f8_b8c7(uint8_t *p);                                    /* F8:B8C7 */
uint8_t f8_b8d7(uint8_t *p, uint8_t *p2, uint16_t a);        /* F8:B8D7 */

/* ---- pd_f9.c */
void f9_8929(void);                                          /* F9:8929 */
uint16_t f9_8987(uint8_t *p, uint8_t *p2, uint8_t *p3, int16_t a, uint16_t b); /* F9:8987 */
uint8_t f9_89f6(uint16_t a, uint16_t b);                     /* F9:89F6 */
void f9_8a37(uint16_t a, uint8_t b, int16_t c, uint16_t d, uint16_t e); /* F9:8A37 */
void f9_8b07(void);                                          /* F9:8B07 */
uint8_t f9_8b2a(uint16_t a, uint16_t b, int16_t c);          /* F9:8B2A */
uint16_t f9_8b72(int16_t a, int16_t b);                      /* F9:8B72 */
uint16_t f9_8b8b(int16_t a, int16_t b);                      /* F9:8B8B */
uint16_t f9_8c63(int16_t a, int16_t b);                      /* F9:8C63 */

/* ---- st_e2.c */
void e2_86b0(void);                                          /* E2:86B0 */
void e2_86c3(void);                                          /* E2:86C3 */
uint8_t e2_8820(void);                                       /* E2:8820 */
uint16_t e2_8e4e(void);                                      /* E2:8E4E */
uint16_t e2_8e53(void);                                      /* E2:8E53 */
uint16_t e2_8e58(void);                                      /* E2:8E58 */

/* ---- st_e4.c */
uint16_t e4_9108(uint8_t a);                                 /* E4:9108 */

/* ---- st_e5.c */
uint16_t e5_9466(uint8_t *p, uint8_t *p2);                   /* E5:9466 */
uint16_t e5_95de(uint8_t *p, uint8_t *p2, uint8_t *p3);      /* E5:95DE */
uint16_t e5_99da(uint8_t *p, uint8_t *p2);                   /* E5:99DA */
uint16_t e5_9a35(uint8_t *p, uint8_t *p2, uint8_t *p3);      /* E5:9A35 */
uint16_t e5_9a88(uint8_t *p, uint8_t *p2, uint16_t a, uint16_t b); /* E5:9A88 */
uint8_t e5_9ad8(uint8_t *p, uint8_t *p2, uint8_t *p3);       /* E5:9AD8 */
void e5_9c57(uint8_t *p, uint8_t *p2, uint8_t *p3);          /* E5:9C57 */
uint8_t e5_9d5e(uint8_t *p, uint8_t *p2, int16_t a, int16_t b, uint16_t c); /* E5:9D5E */
void e5_9dca(uint8_t *p, uint8_t *p2, uint8_t *p3, uint8_t *p4, uint8_t *p5); /* E5:9DCA */
void e5_9e0d(uint8_t *p, uint16_t a, uint16_t b, uint16_t c); /* E5:9E0D */
uint16_t e5_9e38(int16_t a, int16_t b);                      /* E5:9E38 */
uint16_t e5_9e67(uint16_t a, uint16_t b, int16_t c);         /* E5:9E67 */
uint16_t e5_9ebf(uint16_t a, int16_t b);                     /* E5:9EBF */
uint8_t e5_9f0f(uint8_t *p, uint8_t *p2, uint8_t *p3, uint8_t *p4, int16_t a, int16_t b); /* E5:9F0F */
uint8_t e5_a269(uint8_t *p, uint8_t *p2, uint8_t *p3, uint8_t *p4, int16_t a, int16_t b, uint16_t c, int16_t d); /* E5:A269 */
uint16_t e5_a4f1(uint8_t *p, uint16_t a);                    /* E5:A4F1 */
void e5_a52b(uint8_t *p, uint8_t *p2, uint16_t a);           /* E5:A52B */
uint16_t e5_a56b(int16_t a);                                 /* E5:A56B */
uint8_t e5_a5b3(uint8_t *p, uint8_t *p2, uint8_t *p3, uint8_t *p4); /* E5:A5B3 */
void e5_a6bd(uint8_t *p, uint8_t *p2, uint16_t a, uint8_t *p3, int16_t b); /* E5:A6BD */
uint8_t e5_ab61(uint8_t *p, uint8_t *p2, uint8_t *p3, uint8_t *p4, uint8_t a); /* E5:AB61 */
void e5_b0ad(uint8_t *p, uint8_t *p2, uint8_t *p3, uint8_t *p4, uint8_t a); /* E5:B0AD */
uint8_t e5_b468(uint8_t *p, uint8_t *p2, uint8_t *p3, int16_t a, uint8_t *p4); /* E5:B468 */
uint8_t e5_b912(uint8_t *p, uint8_t *p2, uint8_t *p3, int16_t a, uint8_t *p4); /* E5:B912 */
uint16_t e5_bc9f(uint16_t a, uint16_t b, uint16_t c, uint16_t d, uint16_t e, uint16_t g); /* E5:BC9F */
void e5_bcb1(uint8_t *p, uint8_t *p2);                       /* E5:BCB1 */
void e5_bcce(uint8_t *p);                                    /* E5:BCCE */
void e5_bce7(uint8_t *p);                                    /* E5:BCE7 */
void e5_bd20(uint8_t *p);                                    /* E5:BD20 */
uint16_t e5_bd5d(int16_t a);                                 /* E5:BD5D */
uint16_t e5_bd78(int8_t a);                                  /* E5:BD78 */
uint16_t e5_bd83(int16_t a, int16_t b, uint8_t c);           /* E5:BD83 */
uint16_t e5_be0a(int16_t a, int16_t b);                      /* E5:BE0A */
uint16_t e5_be3a(int16_t a, int16_t b);                      /* E5:BE3A */
uint16_t e5_bec1(int32_t a, int32_t b, int32_t c);           /* E5:BEC1 */
uint16_t e5_bef6(int32_t a, uint8_t b);                      /* E5:BEF6 */
uint16_t e5_bf3c(uint16_t a);                                /* E5:BF3C */

/* ---- st_e6.c */
void e6_8077(void);                                          /* E6:8077 */
void e6_8195(void);                                          /* E6:8195 */
uint8_t e6_834b(void);                                       /* E6:834B */
uint8_t e6_83c1(uint8_t *p);                                 /* E6:83C1 */
uint8_t e6_8523(uint8_t *p, uint8_t *p2);                    /* E6:8523 */
uint8_t e6_85a7(void);                                       /* E6:85A7 */
uint16_t e6_8651(int16_t a);                                 /* E6:8651 */
uint16_t e6_87b8(int16_t a);                                 /* E6:87B8 */
uint16_t e6_882d(void);                                      /* E6:882D */
uint16_t e6_8a83(void);                                      /* E6:8A83 */
uint8_t e6_8c45(void);                                       /* E6:8C45 */
uint8_t e6_8c7e(void);                                       /* E6:8C7E */
void e6_8cb2(uint8_t *p);                                    /* E6:8CB2 */
void e6_8eb4(void);                                          /* E6:8EB4 */
void e6_9176(void);                                          /* E6:9176 */
void e6_9238(uint8_t a, uint8_t b, uint16_t c);              /* E6:9238 */
void e6_948b(uint8_t a);                                     /* E6:948B */
void e6_9523(void);                                          /* E6:9523 */
void e6_958c(int16_t a, uint8_t b);                          /* E6:958C */
int32_t e6_96b9(int16_t a, int16_t b, int16_t c, int16_t d); /* E6:96B9 */
uint8_t e6_96d6(uint8_t *p, int16_t a, int16_t b, int16_t c); /* E6:96D6 */
uint8_t e6_97c2(void);                                       /* E6:97C2 */
void e6_97f2(uint8_t a);                                     /* E6:97F2 */
void e6_9998(uint8_t *p);                                    /* E6:9998 */
uint8_t e6_999f(uint8_t *p, uint8_t *p2, uint8_t *p3, uint16_t a, uint16_t b); /* E6:999F */
uint8_t e6_9c21(uint8_t *p, uint8_t *p2, uint8_t *p3, int16_t a, int16_t b); /* E6:9C21 */
void e6_9ebd(uint16_t a);                                    /* E6:9EBD */
void e6_9eeb(void);                                          /* E6:9EEB */
void e6_9fa1(uint8_t *p, uint8_t *p2);                       /* E6:9FA1 */
void e6_a1d5(uint8_t *p, uint8_t *p2);                       /* E6:A1D5 */
uint8_t e6_a497(uint8_t *p, uint8_t *p2, uint8_t *p3, uint8_t *p4); /* E6:A497 */
uint8_t e6_a4e1(uint8_t *p, uint8_t *p2, uint8_t *p3, uint8_t *p4, uint8_t *p5); /* E6:A4E1 */
uint8_t e6_a595(uint8_t *p, uint8_t *p2, uint8_t *p3, uint8_t *p4); /* E6:A595 */
uint8_t e6_a5df(uint8_t *p, uint8_t *p2, uint8_t *p3, uint8_t *p4, uint8_t *p5); /* E6:A5DF */
uint8_t e6_a6fa(uint8_t *p, uint8_t *p2, uint8_t *p3, uint8_t *p4); /* E6:A6FA */
uint8_t e6_a744(uint8_t *p, uint8_t *p2, uint8_t *p3, uint8_t *p4, uint8_t *p5); /* E6:A744 */
uint8_t e6_a7fb(uint8_t *p, uint8_t *p2, uint8_t *p3, uint8_t *p4); /* E6:A7FB */
uint8_t e6_a845(uint8_t *p, uint8_t *p2, uint8_t *p3, uint8_t *p4, uint8_t *p5); /* E6:A845 */
uint8_t e6_a8d5(uint8_t *p);                                 /* E6:A8D5 */
uint8_t e6_a968(uint8_t *p);                                 /* E6:A968 */
void e6_a983(uint8_t *p, uint8_t *p2);                       /* E6:A983 */
uint16_t e6_a9d6(uint8_t *p, uint8_t *p2, uint8_t a);        /* E6:A9D6 */
uint16_t e6_ac39(uint8_t *p, uint8_t *p2);                   /* E6:AC39 */
uint8_t e6_ad16(uint8_t *p);                                 /* E6:AD16 */
uint8_t e6_aec2(uint8_t *p);                                 /* E6:AEC2 */
uint8_t e6_af5c(uint8_t *p);                                 /* E6:AF5C */
uint8_t e6_afce(uint8_t *p);                                 /* E6:AFCE */
uint8_t e6_affc(uint8_t *p);                                 /* E6:AFFC */
uint8_t e6_b0fb(uint8_t *p);                                 /* E6:B0FB */
uint8_t e6_b215(uint8_t *p);                                 /* E6:B215 */
uint8_t e6_b28c(uint8_t *p);                                 /* E6:B28C */
uint8_t e6_b3b2(uint8_t *p);                                 /* E6:B3B2 */
uint8_t e6_b44f(uint8_t *p);                                 /* E6:B44F */
uint8_t e6_b4ee(uint8_t *p);                                 /* E6:B4EE */
void e6_b5bd(uint8_t *p);                                    /* E6:B5BD */
uint8_t e6_b669(uint8_t *p);                                 /* E6:B669 */
uint8_t e6_b73d(uint8_t *p);                                 /* E6:B73D */
uint8_t e6_b773(uint8_t *p);                                 /* E6:B773 */
uint8_t e6_b883(uint8_t *p);                                 /* E6:B883 */
void e6_b927(uint8_t *p);                                    /* E6:B927 */
void e6_b9a4(void);                                          /* E6:B9A4 */
void e6_b9c6(uint8_t *p);                                    /* E6:B9C6 */
void e6_ba2d(void);                                          /* E6:BA2D */
void e6_bda1(void);                                          /* E6:BDA1 */
void e6_bdc8(uint8_t *p);                                    /* E6:BDC8 */
void e6_bde6(uint8_t *p);                                    /* E6:BDE6 */
void e6_be04(uint8_t *p);                                    /* E6:BE04 */
void e6_bee9(uint8_t a);                                     /* E6:BEE9 */
uint8_t e6_bf05(void);                                       /* E6:BF05 */
uint8_t e6_bf09(void);                                       /* E6:BF09 */
uint16_t e6_bf15(void);                                      /* E6:BF15 */
uint8_t e6_bf19(void);                                       /* E6:BF19 */
void e6_bf25(uint8_t a);                                     /* E6:BF25 */

/* ---- st_e7.c */
void e7_80fc(uint8_t *p);                                    /* E7:80FC */
void e7_8110(uint8_t *p);                                    /* E7:8110 */
void e7_8161(uint8_t *p);                                    /* E7:8161 */
void e7_81a6(uint8_t *p);                                    /* E7:81A6 */
void e7_81ea(uint8_t *p, uint8_t *p2, uint8_t a);            /* E7:81EA */
void e7_8248(uint8_t *p);                                    /* E7:8248 */
void e7_82a6(uint8_t *p, uint8_t *p2);                       /* E7:82A6 */
uint8_t e7_8370(uint8_t *p, uint8_t a);                      /* E7:8370 */
void e7_83a5(uint8_t *p, uint8_t *p2, uint8_t *p3);          /* E7:83A5 */
void e7_83e0(uint8_t *p, uint8_t *p2);                       /* E7:83E0 */
uint8_t e7_843c(uint8_t *p, uint8_t *p2, uint8_t *p3, uint16_t a, int16_t b); /* E7:843C */
uint8_t e7_84f5(uint8_t *p, uint8_t *p2, uint8_t *p3, uint8_t *p4, uint8_t *p5, uint16_t a); /* E7:84F5 */
uint8_t e7_8685(uint8_t *p, uint8_t *p2, uint8_t *p3);       /* E7:8685 */
void e7_87d1(uint8_t *p, uint8_t a);                         /* E7:87D1 */
void e7_89da(uint8_t *p, uint8_t a);                         /* E7:89DA */
void e7_8cb8(uint8_t *p, uint8_t *p2, uint8_t *p3, uint16_t a); /* E7:8CB8 */
void e7_8de0(void);                                          /* E7:8DE0 */
void e7_8e40(uint8_t a, uint8_t *p, uint16_t b);             /* E7:8E40 */
void e7_8ef5(uint8_t a, uint8_t *p, uint16_t b);             /* E7:8EF5 */
void e7_8faa(uint8_t *p);                                    /* E7:8FAA */
uint16_t e7_9170(int16_t a, int16_t b, uint8_t *p);          /* E7:9170 */
void e7_91f2(uint8_t *p, uint8_t *p2, uint8_t a);            /* E7:91F2 */
void e7_9617(uint8_t *p);                                    /* E7:9617 */
void e7_9725(uint8_t *p);                                    /* E7:9725 */
void e7_97dc(uint8_t *p);                                    /* E7:97DC */
void e7_98ca(uint8_t *p);                                    /* E7:98CA */
void e7_99a5(void);                                          /* E7:99A5 */
void e7_9a31(uint8_t *p);                                    /* E7:9A31 */
void e7_9a6b(uint8_t *p);                                    /* E7:9A6B */
void e7_9a7e(void);                                          /* E7:9A7E */
void e7_9a8a(uint8_t a, uint8_t *p, uint8_t b, uint8_t c);   /* E7:9A8A */
uint16_t e7_9b47(void);                                      /* E7:9B47 */
uint16_t e7_9b4c(void);                                      /* E7:9B4C */
uint16_t e7_9b56(void);                                      /* E7:9B56 */
void e7_9b63(uint8_t *p);                                    /* E7:9B63 */
void e7_9b72(uint8_t *p);                                    /* E7:9B72 */
uint16_t e7_9b80(void);                                      /* E7:9B80 */
void e7_9b84(void);                                          /* E7:9B84 */
void e7_9b8c(uint16_t a);                                    /* E7:9B8C */
uint16_t e7_9b91(void);                                      /* E7:9B91 */
uint16_t e7_9b96(void);                                      /* E7:9B96 */
void e7_9b9a(void);                                          /* E7:9B9A */
uint8_t e7_9be3(void);                                       /* E7:9BE3 */
uint8_t e7_9c67(void);                                       /* E7:9C67 */
uint8_t e7_9c9b(uint8_t a, uint8_t b, uint8_t c, int16_t d, uint8_t e); /* E7:9C9B */
uint8_t e7_9d4a(uint8_t a);                                  /* E7:9D4A */
void e7_9ee1(uint8_t a);                                     /* E7:9EE1 */
void e7_9f4c(void);                                          /* E7:9F4C */
void e7_9fbb(uint8_t *p);                                    /* E7:9FBB */
void e7_a027(uint8_t *p);                                    /* E7:A027 */
void e7_a134(uint16_t a, uint8_t b);                         /* E7:A134 */
void e7_a162(uint8_t *p, int8_t a, uint16_t b);              /* E7:A162 */
void e7_a270(uint8_t *p);                                    /* E7:A270 */
void e7_a3ae(uint8_t a, uint8_t *p, uint8_t *p2);            /* E7:A3AE */
void e7_a532(uint8_t *p, uint8_t a);                         /* E7:A532 */
void e7_a5ae(uint8_t a);                                     /* E7:A5AE */
void e7_a63b(uint8_t a);                                     /* E7:A63B */
uint16_t e7_a6bb(uint8_t *p, uint8_t *p2, uint16_t a);       /* E7:A6BB */
uint16_t e7_a6f2(int16_t a, int16_t b, int16_t c);           /* E7:A6F2 */
void e7_a72a(void);                                          /* E7:A72A */
void e7_a757(void);                                          /* E7:A757 */
void e7_a818(void);                                          /* E7:A818 */
void e7_a8cc(void);                                          /* E7:A8CC */
void e7_a91b(void);                                          /* E7:A91B */
void e7_ab4a(void);                                          /* E7:AB4A */
void e7_ac0a(uint8_t *p, uint8_t *p2, int16_t a);            /* E7:AC0A */
void e7_ac77(void);                                          /* E7:AC77 */
uint16_t e7_ad6e(void);                                      /* E7:AD6E */
void e7_afa3(void);                                          /* E7:AFA3 */
void e7_b216(void);                                          /* E7:B216 */
void e7_b24c(void);                                          /* E7:B24C */
void e7_b282(uint8_t *p, uint8_t *p2);                       /* E7:B282 */
void e7_b2e8(void);                                          /* E7:B2E8 */
uint16_t e7_b374(void);                                      /* E7:B374 */
void e7_b383(void);                                          /* E7:B383 */
void e7_b455(void);                                          /* E7:B455 */
void e7_b66e(void);                                          /* E7:B66E */
void e7_b794(void);                                          /* E7:B794 */
void e7_ba0d(uint8_t *p);                                    /* E7:BA0D */
void e7_bb1f(uint8_t *p);                                    /* E7:BB1F */
void e7_bb41(uint8_t *p);                                    /* E7:BB41 */
void e7_bc2c(void);                                          /* E7:BC2C */
void e7_bc49(uint8_t *p);                                    /* E7:BC49 */
void e7_bc63(uint8_t *p);                                    /* E7:BC63 */
uint8_t e7_bcb1(void);                                       /* E7:BCB1 */
uint8_t e7_bcb5(void);                                       /* E7:BCB5 */
uint8_t e7_bcb9(void);                                       /* E7:BCB9 */
void e7_bcbd(uint8_t *p);                                    /* E7:BCBD */
uint16_t e7_bceb(void);                                      /* E7:BCEB */
uint8_t e7_bcef(void);                                       /* E7:BCEF */
uint8_t e7_bcf3(void);                                       /* E7:BCF3 */
void e7_bcf7(uint8_t *p, uint8_t *p2, uint8_t *p3);          /* E7:BCF7 */
void e7_bd4d(void);                                          /* E7:BD4D */
void e7_bd61(uint8_t a);                                     /* E7:BD61 */
void e7_bd81(uint8_t *p);                                    /* E7:BD81 */
void e7_be3b(uint8_t *p, uint16_t a, uint16_t b, uint8_t c, uint8_t d); /* E7:BE3B */

/* ---- st_f1.c */
void f1_9da1(int16_t a, uint8_t *p, uint8_t *p2, uint8_t *p3); /* F1:9DA1 */
void f1_9dcd(uint8_t *p, uint8_t a, uint8_t *p2);            /* F1:9DCD */
uint16_t f1_9e2e(uint16_t a);                                /* F1:9E2E */
void f1_9e4c(void);                                          /* F1:9E4C */
uint16_t f1_9ed2(int16_t a, uint16_t b, uint8_t c, uint16_t d, uint8_t e); /* F1:9ED2 */
void f1_9fd2(uint16_t a, uint8_t *p, uint8_t *p2, uint8_t *p3); /* F1:9FD2 */
void f1_a0a0(uint8_t *p, uint8_t *p2, uint8_t a, uint8_t *p3); /* F1:A0A0 */
void f1_a0f1(uint8_t *p);                                    /* F1:A0F1 */
void f1_a12c(uint16_t a, uint8_t *p);                        /* F1:A12C */
uint16_t f1_a1e1(int16_t a, int16_t b, uint16_t c);          /* F1:A1E1 */
int32_t f1_a2de(uint16_t a);                                 /* F1:A2DE */
void f1_a2fa(uint16_t a, int16_t b, uint16_t c, uint8_t *p); /* F1:A2FA */
void f1_a390(uint16_t a, uint8_t *p);                        /* F1:A390 */
uint8_t f1_a42f(uint8_t *p, uint8_t *p2, uint8_t *p3, uint8_t *p4); /* F1:A42F */
uint8_t f1_a712(uint8_t *p);                                 /* F1:A712 */
uint8_t f1_a7f9(uint8_t *p);                                 /* F1:A7F9 */
uint8_t f1_a8de(uint8_t *p, uint8_t *p2, uint8_t *p3);       /* F1:A8DE */
uint8_t f1_a9c3(void);                                       /* F1:A9C3 */
uint8_t f1_aa42(uint8_t *p, uint8_t *p2, uint8_t *p3, uint8_t *p4); /* F1:AA42 */
uint8_t f1_ab53(uint8_t *p, uint8_t *p2, uint8_t *p3, uint8_t *p4, uint8_t *p5, uint8_t *p6); /* F1:AB53 */
uint8_t f1_aea1(uint8_t *p, uint8_t *p2, uint8_t *p3, uint8_t *p4); /* F1:AEA1 */
uint8_t f1_b014(uint8_t *p, uint8_t *p2, uint8_t *p3);       /* F1:B014 */
uint8_t f1_b048(uint8_t a, uint8_t *p, uint8_t *p2, uint8_t *p3, uint8_t *p4, uint8_t *p5); /* F1:B048 */
uint8_t f1_b1c5(uint8_t *p);                                 /* F1:B1C5 */
uint16_t f1_b411(uint8_t *p, uint16_t a);                    /* F1:B411 */
uint16_t f1_b47a(uint32_t a);                                /* F1:B47A */
uint8_t f1_b492(uint8_t a, uint8_t *p, uint8_t *p2, uint8_t *p3, uint8_t *p4, uint8_t *p5); /* F1:B492 */
uint16_t f1_b52e(uint16_t a, uint8_t *p);                    /* F1:B52E */
void f1_b56e(uint8_t a);                                     /* F1:B56E */
uint8_t f1_b654(int16_t a);                                  /* F1:B654 */
uint8_t f1_b673(void);                                       /* F1:B673 */
void f1_b6c0(uint8_t *p);                                    /* F1:B6C0 */
void f1_b6cd(uint8_t *p);                                    /* F1:B6CD */
void f1_b6e2(uint8_t *p);                                    /* F1:B6E2 */
uint8_t f1_b6f2(uint8_t a, uint8_t b, uint8_t c, uint8_t d, uint8_t e, uint8_t g); /* F1:B6F2 */
void f1_b782(void);                                          /* F1:B782 */
void f1_b82a(uint8_t *p);                                    /* F1:B82A */
void f1_b860(uint8_t *p);                                    /* F1:B860 */
void f1_b87e(uint8_t *p, uint16_t a, uint16_t b, uint8_t c, uint8_t d, uint8_t e); /* F1:B87E */
void f1_badf(uint8_t *p);                                    /* F1:BADF */
void f1_baff(uint8_t *p, uint8_t *p2);                       /* F1:BAFF */
uint16_t f1_bb9c(void);                                      /* F1:BB9C */
uint8_t f1_bba0(void);                                       /* F1:BBA0 */
uint8_t f1_bba8(void);                                       /* F1:BBA8 */
uint8_t f1_bbac(void);                                       /* F1:BBAC */
uint8_t f1_bbc4(void);                                       /* F1:BBC4 */
void f1_bbc8(void);                                          /* F1:BBC8 */
uint8_t f1_bc26(uint8_t *p);                                 /* F1:BC26 */
uint8_t f1_bc72(uint8_t *p, uint8_t *p2, uint8_t *p3);       /* F1:BC72 */
uint8_t f1_bd04(uint8_t *p, uint8_t *p2);                    /* F1:BD04 */
uint8_t f1_bd56(uint8_t *p, uint8_t *p2, uint8_t *p3);       /* F1:BD56 */
uint8_t f1_bdf8(uint8_t *p, uint8_t *p2, int16_t a, uint8_t *p3); /* F1:BDF8 */
uint8_t f1_be61(uint8_t *p, uint8_t *p2, uint8_t *p3, uint8_t *p4, int16_t a, uint8_t *p5); /* F1:BE61 */
void f1_bee4(uint16_t a, uint8_t *p);                        /* F1:BEE4 */
uint8_t f1_bf03(uint8_t *p, uint8_t *p2, uint8_t *p3, uint8_t *p4, uint8_t *p5, uint8_t *p6, uint8_t *p7); /* F1:BF03 */
int32_t f1_bf6b(uint16_t a);                                 /* F1:BF6B */
void f1_bf89(uint8_t *p);                                    /* F1:BF89 */

/* ---- st_f2.c */
uint8_t f2_811b(uint8_t *p);                                 /* F2:811B */

/* ---- st_f3.c */
int32_t f3_8edb(uint32_t a, int8_t b);                       /* F3:8EDB */
int32_t f3_8f60(uint16_t a);                                 /* F3:8F60 */
int32_t f3_8f80(uint32_t a);                                 /* F3:8F80 */
uint16_t f3_8f98(uint16_t a, uint16_t b);                    /* F3:8F98 */
uint8_t f3_8fb6(uint16_t a, uint16_t b);                     /* F3:8FB6 */
uint8_t f3_9010(uint8_t a, uint8_t b);                       /* F3:9010 */
uint16_t f3_9024(uint16_t a);                                /* F3:9024 */
int32_t f3_9073(int8_t a, int8_t b);                         /* F3:9073 */
int32_t f3_90aa(uint8_t a, uint8_t b);                       /* F3:90AA */
uint16_t f3_90ef(uint8_t *p, uint16_t a);                    /* F3:90EF */
void f3_918c(int8_t a, int16_t b, uint8_t *p, uint8_t *p2);  /* F3:918C */
uint8_t f3_9229(uint8_t a, uint8_t *p);                      /* F3:9229 */
void f3_924e(uint8_t a, uint16_t b);                         /* F3:924E */
void f3_93e0(uint8_t a);                                     /* F3:93E0 */
void f3_9617(uint8_t a);                                     /* F3:9617 */
void f3_97bd(uint8_t a, uint16_t b);                         /* F3:97BD */
void f3_9980(uint8_t *p);                                    /* F3:9980 */
void f3_9a25(uint8_t *p);                                    /* F3:9A25 */
void f3_9ac1(uint8_t *p);                                    /* F3:9AC1 */
void f3_9aef(uint8_t *p);                                    /* F3:9AEF */
void f3_9b44(void);                                          /* F3:9B44 */
void f3_9d27(uint16_t a);                                    /* F3:9D27 */

/* ---- st_f4.c */
void f4_88ad(uint8_t *p);                                    /* F4:88AD */
void f4_8a4e(uint8_t a, uint8_t b);                          /* F4:8A4E */
void f4_8ae9(uint8_t *p);                                    /* F4:8AE9 */
void f4_8b19(void);                                          /* F4:8B19 */
void f4_8b1f(uint8_t a, uint8_t b, uint16_t c, uint16_t d, uint8_t e, uint8_t g); /* F4:8B1F */
void f4_8c91(void);                                          /* F4:8C91 */
void f4_9029(void);                                          /* F4:9029 */
void f4_9319(void);                                          /* F4:9319 */
uint16_t f4_9980(void);                                      /* F4:9980 */
uint16_t f4_9984(void);                                      /* F4:9984 */
uint16_t f4_9988(void);                                      /* F4:9988 */
uint16_t f4_998c(void);                                      /* F4:998C */
uint8_t f4_9a7e(void);                                       /* F4:9A7E */
void f4_9b1a(void);                                          /* F4:9B1A */
uint16_t f4_9b3c(uint8_t a);                                 /* F4:9B3C */
void f4_a261(uint8_t *p, uint8_t *p2);                       /* F4:A261 */
uint16_t f4_a30d(void);                                      /* F4:A30D */
uint16_t f4_acc1(void);                                      /* F4:ACC1 */
uint8_t f4_acc6(void);                                       /* F4:ACC6 */

/* ---- st_f5.c */
void f5_8f3b(uint8_t *p, uint8_t *p2, uint8_t a, uint8_t b); /* F5:8F3B */
uint16_t f5_8f82(uint8_t a, uint16_t b, uint16_t c);         /* F5:8F82 */
uint16_t f5_8fe2(uint16_t a);                                /* F5:8FE2 */
uint16_t f5_905b(uint8_t a, int16_t b, int16_t c);           /* F5:905B */
uint16_t f5_91e2(uint8_t a, int16_t b, int16_t c);           /* F5:91E2 */
uint8_t f5_933a(uint8_t *p, uint8_t *p2, uint8_t *p3, uint8_t *p4); /* F5:933A */
uint8_t f5_9387(uint8_t *p, uint8_t *p2, uint8_t *p3, uint8_t *p4); /* F5:9387 */
uint8_t f5_9455(uint8_t *p, uint8_t *p2, uint8_t *p3, uint8_t *p4); /* F5:9455 */
uint8_t f5_95ac(uint8_t *p, uint8_t *p2, uint8_t *p3, uint8_t *p4, uint8_t *p5); /* F5:95AC */
void f5_96ab(uint8_t *p, uint8_t *p2, uint8_t *p3, uint8_t *p4); /* F5:96AB */
void f5_975e(uint8_t *p, uint8_t *p2, uint8_t *p3, uint8_t *p4); /* F5:975E */
uint16_t f5_981b(int16_t a);                                 /* F5:981B */
void f5_9852(void);                                          /* F5:9852 */
void f5_9857(void);                                          /* F5:9857 */
void f5_98b8(uint8_t *p);                                    /* F5:98B8 */
void f5_9917(uint8_t *p);                                    /* F5:9917 */
void f5_993d(uint8_t *p);                                    /* F5:993D */
void f5_9a0b(uint8_t *p);                                    /* F5:9A0B */
void f5_9a1d(uint8_t *p);                                    /* F5:9A1D */
uint16_t f5_9a30(void);                                      /* F5:9A30 */
uint8_t f5_9a38(void);                                       /* F5:9A38 */
uint8_t f5_9a3c(void);                                       /* F5:9A3C */
void f5_9a40(uint16_t a);                                    /* F5:9A40 */
void f5_9a63(int16_t a);                                     /* F5:9A63 */
uint8_t f5_9b78(uint8_t a, uint8_t b, uint8_t c);            /* F5:9B78 */
void f5_9bc5(void);                                          /* F5:9BC5 */
void f5_9df5(void);                                          /* F5:9DF5 */
uint8_t f5_9f0b(void);                                       /* F5:9F0B */
void f5_9fb4(void);                                          /* F5:9FB4 */
uint16_t f5_9fc4(void);                                      /* F5:9FC4 */
uint16_t f5_9fc8(void);                                      /* F5:9FC8 */
uint16_t f5_9fcc(void);                                      /* F5:9FCC */
uint16_t f5_9fd0(void);                                      /* F5:9FD0 */
void f5_a059(void);                                          /* F5:A059 */
uint8_t f5_a61d(void);                                       /* F5:A61D */

/* ---- st_f7.c */
void f7_809a(void);                                          /* F7:809A */
void f7_81b6(void);                                          /* F7:81B6 */
void f7_82f4(void);                                          /* F7:82F4 */
uint16_t f7_97d2(int16_t a, int16_t b);                      /* F7:97D2 */
int32_t f7_9807(int32_t a, int32_t b);                       /* F7:9807 */
uint16_t f7_9849(int16_t a, int16_t b);                      /* F7:9849 */
int32_t f7_98e6(int16_t a, int16_t b);                       /* F7:98E6 */
int32_t f7_9b3e(uint32_t a, uint32_t b);                     /* F7:9B3E */
uint16_t f7_9c2c(uint32_t a, uint32_t b);                    /* F7:9C2C */
uint16_t f7_9cdd(int32_t a, uint16_t b, uint16_t c);         /* F7:9CDD */
uint16_t f7_9d12(int16_t a, int16_t b, uint8_t c);           /* F7:9D12 */
void f7_9faf(int16_t a, uint8_t *p, uint8_t *p2, uint8_t *p3, uint16_t b); /* F7:9FAF */
uint16_t f7_a07f(int16_t a, int16_t b, int16_t c, uint16_t d, uint16_t e); /* F7:A07F */
uint16_t f7_a1a9(uint16_t a, uint8_t *p, uint8_t *p2, uint16_t b); /* F7:A1A9 */
uint16_t f7_a525(int16_t a, int16_t b);                      /* F7:A525 */
uint16_t f7_a61d(int16_t a);                                 /* F7:A61D */
uint16_t f7_a651(uint16_t a);                                /* F7:A651 */
uint8_t f7_aeff(uint8_t a);                                  /* F7:AEFF */
uint8_t f7_af1d(uint8_t a);                                  /* F7:AF1D */
void f7_af5b(uint8_t a, uint8_t b);                          /* F7:AF5B */
uint16_t f7_af8e(void);                                      /* F7:AF8E */

/* ---- st_f8.c */
uint8_t f8_84e5(uint8_t *p, uint16_t a);                     /* F8:84E5 */
uint16_t f8_8507(int16_t a);                                 /* F8:8507 */
uint16_t f8_8517(int16_t a, int16_t b, uint8_t c);           /* F8:8517 */
uint16_t f8_857a(int16_t a, int16_t b);                      /* F8:857A */
uint16_t f8_859e(int16_t a, int16_t b);                      /* F8:859E */
uint16_t f8_85ce(int16_t a, int16_t b);                      /* F8:85CE */
uint16_t f8_8640(int16_t a, int16_t b, int16_t c);           /* F8:8640 */
uint16_t f8_8655(int32_t a, int32_t b, int32_t c);           /* F8:8655 */
uint16_t f8_868a(uint16_t a, int16_t b, uint16_t c, int16_t d); /* F8:868A */
uint16_t f8_86ba(uint16_t a);                                /* F8:86BA */
uint16_t f8_86d8(uint16_t a);                                /* F8:86D8 */
uint16_t f8_86d9(uint16_t a);                                /* F8:86D9 */
void f8_86e2(uint8_t *p, uint16_t a);                        /* F8:86E2 */
void f8_8780(uint8_t *p);                                    /* F8:8780 */
void f8_8900(uint8_t *p);                                    /* F8:8900 */
void f8_890f(uint8_t *p);                                    /* F8:890F */
void f8_891e(void);                                          /* F8:891E */
void f8_8923(void);                                          /* F8:8923 */
void f8_892c(uint16_t a);                                    /* F8:892C */
uint16_t f8_8934(void);                                      /* F8:8934 */
uint16_t f8_8938(void);                                      /* F8:8938 */
void f8_8ea9(uint8_t *p, uint8_t *p2, uint8_t a);            /* F8:8EA9 */
void f8_8ec4(uint8_t *p, uint16_t a, uint16_t b, int8_t c);  /* F8:8EC4 */
void f8_8f72(uint8_t *p, uint16_t a, uint16_t b, int8_t c);  /* F8:8F72 */
void f8_908e(uint8_t *p);                                    /* F8:908E */
void f8_9226(void);                                          /* F8:9226 */
void f8_9238(void);                                          /* F8:9238 */
void f8_9249(uint8_t *p);                                    /* F8:9249 */
void f8_935e(uint8_t *p);                                    /* F8:935E */
uint16_t f8_9413(void);                                      /* F8:9413 */
uint8_t f8_998f(void);                                       /* F8:998F */
uint8_t f8_9993(void);                                       /* F8:9993 */
uint8_t f8_999b(void);                                       /* F8:999B */
uint16_t f8_ab92(int32_t a, int32_t b, int32_t c);           /* F8:AB92 */
uint16_t f8_abc7(int16_t a, int16_t b, uint8_t c);           /* F8:ABC7 */
void f8_ac2a(uint8_t *p);                                    /* F8:AC2A */
void f8_ac43(uint8_t *p, uint8_t *p2);                       /* F8:AC43 */
void f8_ad79(uint8_t *p, uint8_t *p2, uint8_t *p3, uint8_t *p4, uint16_t a, uint16_t b, uint16_t c, uint16_t d); /* F8:AD79 */
void f8_b229(uint8_t a);                                     /* F8:B229 */
uint8_t f8_b22d(uint16_t a, uint16_t b);                     /* F8:B22D */
void f8_b242(void);                                          /* F8:B242 */
void f8_b295(void);                                          /* F8:B295 */
void f8_b34b(void);                                          /* F8:B34B */
void f8_b438(uint8_t *p);                                    /* F8:B438 */
extern uint8_t f8_b440_left;
void f8_b440(void);                                          /* F8:B440 */
void f8_b516(void);                                          /* F8:B516 */
void f8_b68a(void);                                          /* F8:B68A */

/* ---- st_f9.c */
void f9_8635(void);                                          /* F9:8635 */
uint16_t f9_8646(uint16_t a, int16_t b, int16_t c, int16_t d, uint8_t *p); /* F9:8646 */
void f9_957c(void);                                          /* F9:957C */
void f9_95d4(void);                                          /* F9:95D4 */
void f9_95f0(void);                                          /* F9:95F0 */
uint16_t f9_9aaf(int16_t a);                                 /* F9:9AAF */
uint8_t f9_9aca(int8_t a);                                   /* F9:9ACA */
uint16_t f9_9ad3(int16_t a, int16_t b, uint8_t c);           /* F9:9AD3 */
uint16_t f9_9b36(int16_t a, int16_t b);                      /* F9:9B36 */
uint16_t f9_9c11(int32_t a, int32_t b, int32_t c);           /* F9:9C11 */
uint16_t f9_9c46(int32_t a, uint8_t b);                      /* F9:9C46 */
uint16_t f9_9c8c(uint16_t a);                                /* F9:9C8C */
uint16_t f9_9cab(uint16_t a, int16_t b);                     /* F9:9CAB */
uint16_t f9_9cd0(uint16_t a, uint16_t b);                    /* F9:9CD0 */
uint8_t f9_b376(void);                                       /* F9:B376 */
uint8_t f9_b385(void);                                       /* F9:B385 */

#endif
