/* 진단 이벤트 관리 DEM (원본 F0:A4CC–BFD8)
 *
 * 이벤트 보고(F0:BC28) → 행(98개) → 계열별 상태 기계 → 상태 바이트 [225F + 3×행 + 2] 와 정지 화면 레코드 12개.
 * RAM 은 원본 주소 그대로 바이트 블록(dem_ram, 20CE–2384)에 둔다. 16비트 값은 큰 끝이다.
 *   20CE + 11×k (k < 5)  보류 정지 화면 칸: +0 행(FF 빔), +1–+10 F4:A152 가 채운 10바이트
 *   2105                 주기 번호 읽기 한 번 함
 *   2106 / 2107          운전 주기 번호 / NV 에 쓴 값
 *   2108–210B            활성 마스크 32비트 (행 마스크가 다 들어 있어야 보고·주기 처리)
 *   210C / 210D–2116     저장 비트표 바뀜 / 저장 비트표 80비트 (NV [11F6]+1E2)
 *   2117 NV 쓰기 허가, 2118 DEM 켬, 2119 NV 읽기 성공, 211A 레코드 쓰기 남음
 *   211B + 27×n (n < 12) 정지 화면 레코드: +0 첫 화면 10, +10 확정 화면 10, +20 횟수, +21 주기, +22 상태(1 이력 2 고장),
 *                        +23 행(FF 빔), +24 쓰기 남음, +25 이번 처리 표시, +26 NV 에 있음. +0–+23 이 NV [11F6]+78+24×n
 *   225F + 3×행          +0–+1 계수, +2 상태 (01 관찰 02 이력 04 고장 08 보류 10 입력 20 지움 40/80 정지 화면 표시)
 * 비휘발 저장은 nv.c(F6:BE1E 읽기, F6:BE47 쓰기), 정지 화면 값은 diag_dtc.c(F4:A152)다.
 */
#ifndef SPAS_DEM_H
#define SPAS_DEM_H

#include <stdint.h>

#define DEM_RAM_LO 0x20CEu
#define DEM_RAM_HI 0x2385u
#define DEM_ROM_BASE 0x9D00u
#define DEM_ROM_END  0xAB00u
#define DEM_ROWS 0x62u

extern uint8_t dem_ram[DEM_RAM_HI - DEM_RAM_LO];
extern const uint8_t dem_rom[DEM_ROM_END - DEM_ROM_BASE];
extern const uint32_t dem_fam_orig[8][4];   /* 원본 F0:A3BC 계열 함수 표 (시험이 ROM 과 맞춰 본다). 0 = 빈 칸 */

/* ---- 바깥에서 부르는 함수 (원본 주소). 행·이벤트 번호는 B 레지스터 */
void dem_init(void);                          /* F0:BB30  F9:8F17 앱 초기화 */
void dem_periodic(void);                      /* F0:BB92  F9:9090 sched_slot6 (4틱) */
void dem_report(uint8_t ev, uint8_t status);  /* F0:BC28  스택 = 상태 (0 정상, 0 아님 고장) */
void dem_reset_event(uint8_t row);            /* F0:BCE2  부르는 곳 없음 */
uint8_t dem_state(uint8_t row);               /* F0:BD6A → B1A8  2 고장(04), 1 이력(02), 0 */
uint8_t dem_bd72(uint8_t row);                /* F0:BD72  상태 08 */
uint8_t dem_bd88(uint8_t row);                /* F0:BD88  상태 01 */
uint8_t dem_bd9e(uint8_t row);                /* F0:BD9E  상태 10 (바깥 호출 없음) */
uint8_t dem_bdb4(uint8_t row);                /* F0:BDB4 → B073  저장 비트 0 이면 1 (바깥 호출 없음) */
uint8_t dem_ff_saved(uint8_t row);            /* F0:BDBC  레코드 +26 */
uint8_t dem_ff_cycle(uint8_t row);            /* F0:BDD8  레코드 +21 */
void dem_ff_first(uint8_t row, uint8_t out[10]);   /* F0:BDF2  레코드 +0 (없으면 FF) */
void dem_ff_conf(uint8_t row, uint8_t out[10]);    /* F0:BE39  레코드 +10 */
uint8_t dem_ff_count(void);                   /* F0:BE80  쓰인 레코드 수 */
uint32_t dem_fault_mask(void);                /* F0:BEA1  고장 행 마스크 OR (X:D) */
uint32_t dem_row_mask(uint8_t row);           /* F0:BEDC  행 마스크 (X:D) */
void dem_mask_set(uint32_t mask);             /* F0:BEE9  X:D */
void dem_mask_clear(uint32_t mask);           /* F0:BEFA  X:D */
void dem_enable(void);                        /* F0:BF0F  [2118]=1 (바깥 호출 없음) */
void dem_disable(void);                       /* F0:BF15  [2118]=0 (바깥 호출 없음) */
void dem_nv_on(void);                         /* F0:BF19  (바깥 호출 없음) */
void dem_nv_off(void);                        /* F0:BF65  [2117]=0 (바깥 호출 없음) */
uint8_t dem_occurrence(uint8_t row);          /* F0:BF69  (바깥 호출 없음) */
uint8_t dem_priority(uint8_t row);            /* F0:BF99 */
void dem_cycle(uint8_t cycle);                /* F0:BFA6 → A72F  운전 주기 번호 */
void dem_dtc(uint8_t row, uint8_t out[4]);    /* F0:BFAB  행 +8–+11 */
void dem_clear_row(uint8_t row);              /* F0:BFC1 → ADDB */
void dem_clear_all(void);                     /* F0:BFC6 → AEBB(FFFFFFFF) */
void dem_clear_mask(uint32_t mask);           /* F0:BFD0 → AEBB (바깥 호출 없음) */
uint8_t dem_bfd5(void);                       /* F0:BFD5  [2119] */

#endif
