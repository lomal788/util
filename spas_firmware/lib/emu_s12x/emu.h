/* emu_s12x: 원본 P-Flash/D-Flash 를 그대로 실행하는 MC9S12XEQ384 에뮬레이터.
 *
 * 범위 (notes/design.md 7.1)
 *  - CPU12X 명령어 전체. 퍼지 명령(MEM, REV, REVW, WAV, EMACS, ETBL)은 미구현으로 기록하고 멈춘다.
 *  - MMC: PPAGE/RPAGE/EPAGE/GPAGE/DIRECT 창 변환.
 *  - 주변장치는 HAL 과 같은 경계까지만: MSCAN0, ECT, PIT, CRG, Flash(FTM), ATD0, 포트, PWM(쓰기 기록), 초음파 센서 선(us.c).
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
/* ch 를 출력 래치 피드백으로: (regs[addr] & mask) ? on : off. addr=0 이면 해제 */
void emu_atd_link(emu_t *e, int ch, uint16_t addr, uint8_t mask, uint16_t on, uint16_t off);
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

/* ---- 초음파 센서 모델 (notes/emu.md 8절) ----
 * 원본 구조: 센서 8개가 ECT 입력 캡처 채널 0–7(PTT 핀 0–7)에 하나씩 연결된다.
 *  - 송신: PWM 채널 3(2:3 연결)이 주기마다 짧은 Low 펄스를 내고, 그것이 XIRQ 를 일으킨다(듀티 = 주기 - 1).
 *    XIRQ 처리(FF:C000)가 단계마다 PORTA/PTS 로 센서 선을 구동하고 다음 주기를 정한다.
 *  - 수신: 측정 단계에서 TCTL3/4 = AA(하강 에지), TCNT 를 기준 시각으로 저장하고 TIE = FF 로 연다.
 *    에코가 오면 센서 선이 Low 가 되고(하강) 끝나면 High 로 돌아온다(상승). ECT 처리(FF:C51D–CDCD)가 번갈아 캡처한다.
 * 모델: TIE 비트가 0 에서 1 로 바뀌는 순간을 채널의 측정 시작(t0)으로 보고, 그때부터 정해 둔 시각에 PTT 핀을 내리고 올린다.
 *       채널의 TCTL 에지 설정과 맞으면 그 시각의 TCNT 를 TCn 에 넣고 TFLG1 을 세운다. 핀 기본값은 High(선 해제).
 * 시간은 µs. 버스 클럭(emu_bus_hz)으로 사이클로 바꾼다. 원본 설정(SYNR=C5, REFDV=80, PLLSEL)과 오실레이터 8 MHz 면 48 MHz,
 * TCNT 분주 96 이라 TCNT 1 = 2 µs 이다. */
#define EMU_US_CHANNELS 8
#define EMU_US_PULSES   4
typedef struct {
	uint16_t start_us;   /* 측정 시작(t0)부터 에코 시작(선 Low)까지 */
	uint16_t width_us;   /* 에코 폭(선 Low 유지 시간) */
} emu_us_pulse;
typedef struct {
	uint8_t count;       /* 0 이면 에코 없음 */
	emu_us_pulse p[EMU_US_PULSES];   /* start_us 오름차순, 겹치지 않게 */
} emu_us_echo;
void emu_us_set_echo(emu_t *e, uint8_t ch, const emu_us_echo *echo);   /* 다음 측정부터 적용, NULL 이면 에코 없음 */
void emu_us_set_echo_diag(emu_t *e, uint8_t ch, const emu_us_echo *echo); /* 진단 주기 에코, NULL 이면 진단 주기도 위 에코 */
void emu_us_set_echo_side(emu_t *e, uint8_t ch, const emu_us_echo *echo); /* 측면 주기 에코(PTS 만 구동), NULL 이면 위 에코 */
void emu_us_enable(emu_t *e, bool on);         /* 기본 켬. 끄면 PTT 핀과 XIRQ 를 건드리지 않는다 */
void emu_set_osc_hz(emu_t *e, uint32_t hz);    /* 외부 오실레이터, 기본 8 MHz */
uint32_t emu_bus_hz(const emu_t *e);           /* CRG 설정으로 계산한 버스 클럭 */
typedef struct {
	uint32_t xirq_pulses;    /* PWM→XIRQ 펄스 수 */
	uint32_t arms;           /* 채널 측정 시작 수 (채널 합) */
	uint32_t edges;          /* 핀 에지 수 */
	uint32_t captures;       /* 그중 캡처된 수 */
	uint32_t diag_arms;      /* 그중 진단 주기 에코로 시작한 수 */
	uint32_t side_arms;      /* 그중 측면 주기 에코로 시작한 수 */
} emu_us_stats;
void emu_us_get_stats(const emu_t *e, emu_us_stats *s);

/* ---- 함수 단위 실행 (notes/design.md 7.2.1) ----
 * 함수 하나를 진입점부터 복귀까지 실행한다. in 의 레지스터(pc 제외)를 넣고, stack_args(n 바이트, 메모리 순서)를 스택에 놓은 뒤
 * 복귀 표식을 쌓는다(far_call 이면 CALL 3바이트: 반환 주소 + PPAGE, 아니면 JSR 2바이트). PPAGE = page, PC = addr 로 시작해
 * 표식 주소(로컬 07FE, 레지스터 영역이라 코드가 없다)로 돌아오면 멈춘다. in 이 NULL 이면 지금 레지스터를 쓴다.
 * 돌려주는 값: EMU_CALL_RETURNED, EMU_CALL_TIMEOUT(max_cycles 초과), EMU_CALL_HALTED(멈춤, 이유는 emu_halt_reason) */
enum { EMU_CALL_RETURNED = 0, EMU_CALL_TIMEOUT = 1, EMU_CALL_HALTED = 2 };
#define EMU_CALL_MARKER 0x07FEu
int emu_call(emu_t *e, uint8_t page, uint16_t addr, bool far_call,
             const emu_regs *in, const uint8_t *stack_args, size_t n,
             emu_regs *out, uint64_t max_cycles);

/* 메모리 접근 기록: 데이터 읽기·쓰기(명령 바이트 읽기는 빼고), 글로벌 주소, 값, 명령 PC. 처음 EMU_MEM_LOG 건과 전체 건수 */
typedef struct {
	uint32_t addr;     /* 글로벌 주소 */
	uint32_t pc;       /* 글로벌 PC */
	uint8_t value;
	uint8_t write;     /* 1 = 쓰기 */
} emu_mem_access;
#define EMU_MEM_LOG 65536
void emu_mem_trace(emu_t *e, bool on);         /* 켜면 기록을 비우고 시작한다 */
void emu_mem_trace_range(emu_t *e, bool on, uint32_t lo, uint32_t hi); /* 글로벌 주소 lo–hi 만 기록 */
const emu_mem_access *emu_mem_log(const emu_t *e, size_t *n, uint32_t *total);

/* 하위 호출 대역: gaddr 에 도착하면 실행하지 않고 기록한 뒤 D = ret_d 로 바로 복귀한다.
 * 복귀 방식은 들어온 명령으로 정한다(CALL 이면 RTC, BSR/JSR 이면 RTS). 최대 EMU_STUB_MAX 개 */
#define EMU_STUB_MAX 64
#define EMU_STUB_LOG 4096
typedef struct {
	uint32_t gaddr;    /* 대역 함수 주소 */
	uint32_t caller;   /* 호출한 명령의 글로벌 주소 */
	uint16_t d, x, y, sp;  /* 호출 시점 레지스터(sp 는 반환 주소를 쌓은 뒤) */
	uint8_t far_call;
	uint8_t args[8];   /* 반환 주소 바로 위 스택 8바이트 */
} emu_stub_call;
bool emu_stub(emu_t *e, uint32_t gaddr, uint16_t ret_d);
void emu_stub_clear(emu_t *e);                 /* 대역과 기록을 모두 지운다 */
const emu_stub_call *emu_stub_log(const emu_t *e, size_t *n, uint32_t *total);

/* 명령마다 호출(검증·추적용). NULL 이면 끈다. */
typedef void (*emu_trace_fn)(void *user, emu_t *e, uint32_t global_pc);
void emu_set_trace(emu_t *e, emu_trace_fn fn, void *user);

#ifdef __cplusplus
}
#endif
#endif
