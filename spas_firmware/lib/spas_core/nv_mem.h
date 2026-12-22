/* 비휘발 저장 RAM·ROM (원본 주소 그대로) — nv_flash.c, nv_page.c, nv_job.c, nv.c 가 같이 쓴다
 *
 * 원본 NV 코드는 블록 구조체와 NV 영상을 16비트 주소로 가리키고, 블록 번호 6(= 블록 없음)으로 표 끝 바로 뒤의
 * 상태 변수(2BF3–2BF7)를 건드리는 곳도 있다. 그 뜻을 그대로 두려고 RAM 을 원본 주소의 바이트 블록으로 둔다.
 * 16비트 값은 큰 끝이다. 자세한 뜻은 notes/nv_map.md.
 *
 *   로컬 RAM
 *   118A       블록 찾기 순번                      11F6       NV 영상 바탕 주소 (3734)
 *   11F8–11F9  부팅 읽기 상태·블록 (F6:B7C3)       11FA–11FF  백업 7E00 (F6:B8A0)
 *   1200–1202  페이지 영역 지우기 (F6:B968)        1203       백업 되돌리기 (F6:B9C4)
 *   138A 138C  Flash 명령 시작 시각·제한 (500 µs)
 *   2B8C–2B95  읽기 작업 (F5:84F9)                 2B96–2B9E  작업 관리자 상태
 *   2B9F + 14b 블록 작업: +0 요청 +1 결과 +2 읽기 결과 비트 +3 쓰기 결과 비트 +4 대상 RAM +6 원본 주소(4) +10 부분 시작 +12 부분 길이
 *   2BF3–2BF7  지금 블록·요청·형식화 오류·페이지 옮기기 오류·단계
 *   2E44–2E56  페이지 쓰기 (F6:8D48): 2E53/2E54 쓸 칸/페이지, 2E55 다음 빈 페이지, 2E56 가장 오래된 페이지
 *   2F0E–2F10  처음 값 채움, 관리자 상태, nv_write 잠금
 *   34F6–34F9  페이지 검사·형식화                  35A0–35A7  고정 블록 쓰기 (F9:97E3)
 *   3734–3D7B  NV 영상 (블록 0–5)
 *   글로벌 RAM (0F:xxxx)
 *   AEC9 + 2id 레코드 위치 (페이지, 칸)            B1BF + 6p  페이지 머리 (표시, 지운 횟수, 차례 번호)
 *   B297 B6E7  블록 버퍼 (두 번째 사본, 작업)
 */
#ifndef SPAS_NV_MEM_H
#define SPAS_NV_MEM_H

#include <stdint.h>

#include "nv_clock.h"

#define NV_IMG_LO 0x3734u
#define NV_IMG_HI 0x3D7Cu
#define NV_JOB_LO 0x2B8Cu
#define NV_JOB_HI 0x2BF8u
#define NV_PGW_LO 0x2E44u
#define NV_PGW_HI 0x2E57u
#define NV_MGR_LO 0x11F6u
#define NV_MGR_HI 0x1204u
#define NV_G_LO   0xAEC9u
#define NV_G_HI   0xBB37u

extern uint8_t nv_img[NV_IMG_HI - NV_IMG_LO];
extern uint8_t nv_job[NV_JOB_HI - NV_JOB_LO];
extern uint8_t nv_pgw[NV_PGW_HI - NV_PGW_LO];
extern uint8_t nv_mgr[NV_MGR_HI - NV_MGR_LO];
extern uint8_t nv_scan[1];     /* 118A */
extern uint8_t nv_tmr[4];      /* 138A */
extern uint8_t nv_sta[3];      /* 2F0E */
extern uint8_t nv_fmt[4];      /* 34F6 */
extern uint8_t nv_raw[8];      /* 35A0 */
extern uint8_t nv_g[NV_G_HI - NV_G_LO];

uint8_t *nv_mem(uint16_t a);   /* 로컬 주소 → 저장 위치 */
uint8_t *nv_gmem(uint16_t a);  /* 글로벌 0F:a → 저장 위치 (C000 + 로컬 주소 창 포함) */

static inline uint8_t  n8(uint16_t a) { return *nv_mem(a); }
static inline uint16_t n16(uint16_t a) { return (uint16_t)(*nv_mem(a) << 8 | *nv_mem((uint16_t)(a + 1u))); }
static inline void     nw8(uint16_t a, uint8_t v) { *nv_mem(a) = v; }
static inline void     nw16(uint16_t a, uint16_t v) { *nv_mem(a) = (uint8_t)(v >> 8); *nv_mem((uint16_t)(a + 1u)) = (uint8_t)v; }
static inline void     nset(uint16_t a, uint8_t m) { *nv_mem(a) |= m; }
static inline void     nclr(uint16_t a, uint8_t m) { *nv_mem(a) &= (uint8_t)~m; }
static inline uint8_t  nv_is_gmem(const uint8_t *p) { return p >= nv_g && p < nv_g + sizeof nv_g; }
static inline uint8_t  ng8(uint16_t a) { return *nv_gmem(a); }
static inline uint16_t ng16(uint16_t a) { return (uint16_t)(*nv_gmem(a) << 8 | *nv_gmem((uint16_t)(a + 1u))); }
static inline void     ngw8(uint16_t a, uint8_t v) { *nv_gmem(a) = v; }
static inline void     ngw16(uint16_t a, uint16_t v) { *nv_gmem(a) = (uint8_t)(v >> 8); *nv_gmem((uint16_t)(a + 1u)) = (uint8_t)v; }

/* ---- 상태 변수 */
#define NV_SCAN   0x118Au
#define NV_BASEP  0x11F6u
#define NV_LD_ST  0x11F8u
#define NV_LD_BLK 0x11F9u
#define NV_BK_ST  0x11FAu
#define NV_BK_SEC 0x11FBu
#define NV_BK_SRC 0x11FCu
#define NV_BK_DST 0x11FEu
#define NV_ER_ST  0x1200u
#define NV_ER_AD  0x1201u
#define NV_RS_ST  0x1203u
#define NV_T0     0x138Au
#define NV_TLIM   0x138Cu
#define NV_RD_ID  0x2B8Cu
#define NV_RD_CNT 0x2B8Eu
#define NV_RD_BUF 0x2B90u
#define NV_RD_OK  0x2B92u
#define NV_RD_POS 0x2B93u
#define NV_RD_FLG 0x2B95u
#define NV_IDLE   0x2B96u
#define NV_MODE   0x2B98u
#define NV_MT0    0x2B99u
#define NV_FMTED  0x2B9Bu
#define NV_FMT_OK 0x2B9Cu
#define NV_STAT   0x2B9Du    /* 2B9D b4 준비 중, b5 모두 읽기, b6 페이지 옮기기 / 2B9E b0 형식화 안 됨 b1 못 씀 b2 Flash 초기화 실패 b3 다시 형식화 */
#define NV_STAT2  0x2B9Eu
#define NV_CBLK   0x2BF3u
#define NV_COP    0x2BF4u
#define NV_FERR   0x2BF5u
#define NV_PERR   0x2BF6u
#define NV_STEP   0x2BF7u
#define NV_W_SIDE 0x2E44u
#define NV_W_MASK 0x2E45u
#define NV_W_RES  0x2E46u    /* 결과를 쓸 주소 */
#define NV_W_FLG  0x2E48u
#define NV_W_NEWP 0x2E49u
#define NV_W_END  0x2E4Au
#define NV_W_SLOT 0x2E4Cu
#define NV_W_CNT  0x2E4Du
#define NV_W_POS  0x2E4Fu
#define NV_W_ID   0x2E51u
#define NV_SLOT   0x2E53u
#define NV_PAGE   0x2E54u
#define NV_FREE   0x2E55u
#define NV_OLD    0x2E56u
#define NV_FILLED 0x2F0Eu
#define NV_ST     0x2F0Fu
#define NV_LOCK   0x2F10u
#define NV_F_ONE  0x34F6u
#define NV_F_PG   0x34F7u
#define NV_F_SEQ  0x34F8u
#define NV_R_MASK 0x35A0u
#define NV_R_FLG  0x35A1u
#define NV_R_BASE 0x35A2u
#define NV_R_AD   0x35A4u
#define NV_R_LEFT 0x35A6u

#define NV_JB(b, o) ((uint16_t)(0x2B9Fu + 14u * (uint16_t)(b) + (o)))   /* 블록 작업 칸. b = 6 은 원본처럼 2BF3 */
#define NV_IDX(id)  ((uint16_t)(0xAEC9u + 2u * (uint16_t)(id)))
#define NV_PH(p, o) ((uint16_t)(0xB1BFu + 6u * (uint16_t)(p) + (o)))
#define NV_BUF2 0xB297u
#define NV_BUF  0xB6E7u

#define NV_BLOCKS 6u
#define NV_IDS    0x17Bu
#define NV_PAGES  0x24u      /* 36 페이지: D-Flash 0600–29FF, 256바이트씩 */
#define NV_ACTIVE 0x16u      /* 쓰는 페이지 22 */
#define NV_SLOTS  0x19u      /* 페이지마다 레코드 칸 25: 0606 + 256p + 10s = 번호 2 + 값 8 */
#define NV_PG_BASE 0x0600u
#define NV_BACKUP  0x7E00u

/* ---- 블록 표 FD:745D + 23 × 블록 */
#define NV_TAB_BASE 0x7444u
#define NV_TAB_END  0x7500u
#define NV_CRC_BASE 0x6C93u
#define NV_CRC_END  0x6E93u
extern const uint8_t nv_tab_rom[NV_TAB_END - NV_TAB_BASE];
extern const uint8_t nv_crc_rom[NV_CRC_END - NV_CRC_BASE];
#define NVT_PAGED 0x745Du    /* 1 = 페이지 레코드 블록, 0 = 고정 자리 블록 */
#define NVT_CRC   0x745Eu
#define NVT_RO    0x745Fu
#define NVT_LEN   0x7460u
#define NVT_AD1   0x7462u    /* 고정: D-Flash 주소. 페이지: 번호 × 8 */
#define NVT_AD2   0x7464u    /* 두 번째 사본, FFFF 없음 */
#define NVT_RAM   0x7466u
static inline uint8_t  nt8(uint16_t f, uint8_t b) { return nv_tab_rom[f - NV_TAB_BASE + 23u * b]; }
static inline uint16_t nt16(uint16_t f, uint8_t b) { return (uint16_t)(nt8(f, b) << 8 | nt8((uint16_t)(f + 1u), b)); }

/* ---- Flash 드라이버 (nv_flash.c) */
uint8_t nvf_init(void);                       /* E2:8000 */
uint8_t nvf_wait(void);                       /* E2:8056 */
void nvf_timer(uint16_t limit);               /* E2:8066 */
uint8_t nvf_status(uint16_t limit);           /* E2:8079  0 끝, 4 진행, 7 시간 초과, 8 오류. limit 0 = 저장해 둔 값 */
void nvf_erase(uint16_t addr);                /* E2:80CF */
void nvf_program(uint16_t addr, const uint8_t *src, uint8_t words);   /* E2:810A(글로벌 RAM), 81CD(로컬 RAM) */
uint16_t nvf_word(uint16_t addr);             /* D-Flash 16비트 읽기 (원본 GLDD, GPAGE 10) */
uint16_t nvf_now(void);                       /* 가상 TCNT(nv_clock.h) / 250 = 500 µs */

/* ---- 페이지 (nv_page.c) */
uint8_t nvp_budget(uint16_t limit);           /* F5:893B  이번 호출에서 쓴 시간이 다 되었으면 1 */
uint8_t nvp_prev(uint8_t p);                  /* F6:8A16 */
uint8_t nvp_next(uint8_t p);                  /* F6:8A09 */
uint16_t nvp_crc(uint16_t seed, uint16_t g, uint16_t len);             /* F0:8000 */
uint8_t nvp_read(uint16_t id, uint8_t *dst, uint8_t *pg, uint8_t *slot); /* F6:8A27(글로벌 대상), 8B47(로컬 대상) */
void nvp_index_clear(void);                   /* F8:BEB7 */
void nvp_mount_step(void);                    /* F8:BFA3 */
void nvp_write_step(void);                    /* F6:8D48 */

/* ---- 작업 관리자 (nv_job.c) */
uint16_t nvj_status(void);                    /* F5:89DD */
uint16_t nvj_result(uint8_t b);               /* F5:8A0C */
uint16_t nvj_busy(uint8_t b);                 /* F5:8A30 */
void nvj_init(uint8_t format_ok);             /* F5:8A7E */
void nvj_main(uint8_t mode);                  /* F5:8ADB */
uint8_t nvj_req_read(uint8_t b, uint16_t ram);    /* F5:8D35 */
uint8_t nvj_req_read_all(void);                   /* F5:8D7F (부르는 곳 없음) */
uint8_t nvj_req_write(uint8_t b, uint16_t src);   /* F5:8DE6 */
uint8_t nvj_req_write_part(uint8_t b, uint16_t src, uint16_t off, uint16_t len);   /* F5:8E64 (부르는 곳 없음) */
void nv_fill_check(void);                     /* F6:B6AF  블록 표의 "못 읽음" 콜백 */

#endif
