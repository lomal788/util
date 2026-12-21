/* emu_s12x: 원본 P-Flash/D-Flash 를 그대로 실행하는 MC9S12XEQ384 에뮬레이터.
 *
 * 범위 (notes/design.md 7.1)
 *  - CPU12X 명령어 전체. 퍼지 명령(MEM, REV, REVW, WAV, EMACS, ETBL)은 미구현으로 기록하고 멈춘다.
 *  - MMC: PPAGE/RPAGE/EPAGE/GPAGE/DIRECT 창 변환.
 *  - 주변장치는 HAL 과 같은 경계까지만: MSCAN0, ECT, PIT, CRG, Flash(FTM), ATD0, 포트.
 *    모델링하지 않은 레지스터는 저장만 하고 접근 기록(emu_reg_log)에 남긴다.
 *  - 시간: 버스 접근 1회 = 1 사이클로 센다(사이클 정확도는 없다). TCNT 와 PIT 는 이 사이클로 진행한다.
 *
 * 입출력 구조체는 lib/hal/hal.h 가 정해지면 hal 타입으로 바꾼다.
 */
#ifndef EMU_S12X_H
#define EMU_S12X_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct emu emu_t;

#define EMU_PFLASH_SIZE 0x60000u /* 384 KiB: E0–E7, F0–FF */
#define EMU_DFLASH_SIZE 0x8000u  /* 32 KiB */

typedef enum {
	EMU_RUNNING = 0,
	EMU_WAIT,  /* WAI: 인터럽트 대기 */
	EMU_STOP,  /* STOP */
	EMU_HALT   /* 실행 불가: 이유는 emu_halt_reason() */
} emu_state_t;

typedef struct {
	uint8_t a, b;
	uint16_t x, y, sp, pc;
	uint16_t ccr;  /* CCRW: 비트 0–7 = CCR, 비트 8–10 = IPL */
	uint8_t ppage, rpage, epage, gpage, direct;
} emu_regs;

typedef struct {
	uint32_t id;
	uint8_t ext, rtr, dlc;
	uint8_t data[8];
} emu_can_frame;

typedef struct {
	uint64_t cycle;
	uint8_t cmd;       /* Flash 명령 (0x11 D-Flash 쓰기, 0x12 섹터 지우기 등) */
	uint32_t addr;     /* 글로벌 주소 */
	uint8_t nwords;
	uint16_t data[4];
	uint8_t status;    /* 실행 후 FSTAT */
} emu_nv_event;

typedef struct {
	uint16_t addr;
	uint32_t reads, writes;
	uint32_t first_pc; /* 글로벌 주소 */
} emu_reg_use;

/* 커버리지: P-Flash 바이트마다 비트 플래그 */
#define EMU_COV_EXEC  0x01 /* 명령 시작 주소로 실행됨 */
#define EMU_COV_TAKEN 0x02 /* 조건 분기: 분기함 */
#define EMU_COV_NOT   0x04 /* 조건 분기: 분기 안 함 */
#define EMU_COV_COND  0x08 /* 조건 분기 명령 */
#define EMU_COV_ENTRY 0x10 /* 호출(BSR/JSR/CALL)이나 인터럽트로 들어간 주소 */

/* ---- 생성과 실행 ---- */
/* pflash: P-Flash.bin 384 KiB (E0–E7, F0–FF 순서), dflash: D-Flash.bin 32 KiB. NULL 이면 FF 로 채운다. */
emu_t *emu_create(const uint8_t *pflash, const uint8_t *dflash);
void emu_destroy(emu_t *e);
void emu_reset(emu_t *e);

emu_state_t emu_state(const emu_t *e);
const char *emu_halt_reason(const emu_t *e);
emu_state_t emu_step(emu_t *e);                  /* 명령 하나 또는 인터럽트 진입 하나 */
emu_state_t emu_run_cycles(emu_t *e, uint64_t cycles);
/* 스케줄러 틱 단위 진행. 틱 카운터(기본: 글로벌 0x0FD320, 16비트)가 ticks 만큼 바뀔 때까지 실행한다.
 * max_cycles 를 넘거나 멈추면 그때까지 진행한 틱 수를 돌려준다. */
uint32_t emu_run_ticks(emu_t *e, uint32_t ticks, uint64_t max_cycles);
void emu_set_tick_counter(emu_t *e, uint32_t global_addr);
uint64_t emu_cycles(const emu_t *e);
uint64_t emu_instructions(const emu_t *e);

/* ---- 입력 ---- */
bool emu_can_push(emu_t *e, const emu_can_frame *f);           /* 수신 대기열에 넣는다 */
bool emu_can_pop_tx(emu_t *e, emu_can_frame *f, uint64_t *cycle);
/* 수신 집계: 앞 버퍼에 올린 수, 수락 필터로 버린 수, 대기열이 가득해 버린 수 */
void emu_can_rx_stats(const emu_t *e, uint32_t *accepted, uint32_t *filtered, uint32_t *dropped);
void emu_ect_edge(emu_t *e, int ch);                           /* 입력 캡처 채널에 지금 에지 발생 */
void emu_atd_set(emu_t *e, int ch, uint16_t value);            /* 오른쪽 정렬 변환값 */
void emu_port_input(emu_t *e, uint16_t reg, uint8_t mask, uint8_t value); /* 입력 핀 값 */
void emu_xirq(emu_t *e, bool level_low);

/* ---- 출력·검사 ---- */
uint8_t emu_read_global(emu_t *e, uint32_t g);                 /* 부수 효과 없음 */
void emu_write_global(emu_t *e, uint32_t g, uint8_t v);        /* 시험용: 부수 효과 없이 저장. TCNT(0044–0045)는 계수기 값을 바꾼다 */
void emu_write_block(emu_t *e, uint32_t g, const uint8_t *buf, size_t n); /* emu_write_global 반복 */
void emu_read_block(emu_t *e, uint32_t g, uint8_t *buf, size_t n);        /* emu_read_global 반복 */
uint8_t emu_port_output(emu_t *e, uint16_t reg);               /* 레지스터에 마지막으로 쓴 값 */
void emu_get_regs(const emu_t *e, emu_regs *r);
void emu_set_regs(emu_t *e, const emu_regs *r);
uint32_t emu_local_to_global(const emu_t *e, uint16_t local);

const emu_nv_event *emu_nv_log(const emu_t *e, size_t *n);
const emu_reg_use *emu_reg_log(const emu_t *e, size_t *n);     /* 모델링하지 않은 레지스터 접근 */
typedef struct {
	uint32_t g;        /* 글로벌 주소 */
	uint32_t pc;       /* 글로벌 PC */
	uint8_t write;
} emu_unmapped;
/* 메모리가 없는 주소 접근, Flash 에 대한 CPU 쓰기. 처음 EMU_UNMAPPED_LOG 건과 전체 건수 */
#define EMU_UNMAPPED_LOG 256
const emu_unmapped *emu_unmapped_log(const emu_t *e, size_t *n, uint32_t *total);
const uint8_t *emu_cover_map(const emu_t *e, size_t *n);       /* 인덱스 = P-Flash.bin 오프셋 */

/* BGND: 기본은 BDM 이 꺼진 실차처럼 다음 명령으로 진행하고 기록만 한다(근거: notes/emu.md 6절).
 * emu_set_bgnd_halt(e, true) 면 예전처럼 멈춘다(halt 이유에 주소). 기록은 처음 EMU_BGND_LOG 건과 전체 건수. */
typedef struct {
	uint32_t pc;     /* 글로벌 주소 */
	uint64_t cycle;
	uint16_t tick;   /* 그때의 스케줄러 틱 계수기 값(emu_set_tick_counter) */
} emu_bgnd_event;
#define EMU_BGND_LOG 1024
void emu_set_bgnd_halt(emu_t *e, bool halt);
const emu_bgnd_event *emu_bgnd_log(const emu_t *e, size_t *n, uint32_t *total);

/* 자기 자신으로 가는 무조건 분기(BRA *, LBRA *, JMP *)는 COP 리셋을 기다리는 대기다. COP 시간 초과는 모델링하지 않으므로
 * 기본은 멈추고(halt 이유에 주소), emu_set_hang_reset(e, true) 면 그 자리에서 전원이 아닌 리셋(emu_reset_warm)을 한다.
 * 기록 형식은 BGND 와 같다(주소, 사이클, 틱). */
#define EMU_HANG_LOG 256
void emu_set_hang_reset(emu_t *e, bool reset);
const emu_bgnd_event *emu_hang_log(const emu_t *e, size_t *n, uint32_t *total);
void emu_reset_warm(emu_t *e); /* RAM·EEE 유지, CPU·레지스터 초기화, CRGFLG.PORF=0 */

/* 간접 분기 기록: 인덱스 JMP(05)/JSR(15)/CALL(4B) 의 (출발, 도착) 쌍마다 횟수. 해시표로 최대 EMU_INDIRECT_MAX 쌍. */
typedef struct {
	uint32_t src, dst;   /* 글로벌 주소 */
	uint32_t count;
} emu_indirect;
#define EMU_INDIRECT_MAX 8192
const emu_indirect *emu_indirect_log(const emu_t *e, size_t *n); /* 빈 칸(count=0)을 건너뛰며 읽는다. n = 표 크기 */

/* PWM 레지스터 쓰기 기록(0300–0327). 최근 EMU_PWM_LOG 건을 고리로 보관한다. 쓴 값은 레지스터에도 남는다. */
typedef struct {
	uint64_t cycle;
	uint16_t addr;
	uint8_t value;
} emu_pwm_write;
#define EMU_PWM_LOG 4096
/* 오래된 것부터 n 건을 out 에 복사하고 전체 쓰기 건수를 돌려준다 */
uint32_t emu_pwm_log(const emu_t *e, emu_pwm_write *out, size_t max, size_t *n);

/* 명령마다 호출(검증·추적용). NULL 이면 끈다. */
typedef void (*emu_trace_fn)(void *user, emu_t *e, uint32_t global_pc);
void emu_set_trace(emu_t *e, emu_trace_fn fn, void *user);

#ifdef __cplusplus
}
#endif
#endif
