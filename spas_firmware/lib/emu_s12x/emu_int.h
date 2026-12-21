/* emu_s12x 내부 구조. 외부에서는 emu.h 만 쓴다. */
#ifndef EMU_S12X_INT_H
#define EMU_S12X_INT_H

#include "emu.h"

/* MMC 레지스터 (S12XE) */
#define R_GPAGE  0x0010
#define R_DIRECT 0x0011
#define R_PPAGE  0x0015
#define R_RPAGE  0x0016
#define R_EPAGE  0x0017
#define R_IVBR   0x0121

/* CCR */
#define F_C 0x01
#define F_V 0x02
#define F_Z 0x04
#define F_N 0x08
#define F_I 0x10
#define F_H 0x20
#define F_X 0x40
#define F_S 0x80

/* 글로벌 메모리 구역 */
#define G_RAM    0x0FA000u
#define G_RAM_N  0x6000u
#define G_DFLASH 0x100000u
#define G_EEE    0x13F000u
#define G_EEE_N  0x1000u

#define CAN_RXQ 64
#define CAN_TXQ 256
#define NV_LOG  4096
#define REG_LOG 0x800

typedef struct {
	/* MSCAN0 */
	uint8_t tx[3][16];         /* 송신 버퍼 3개: IDR0–3, DSR0–7, DLR, TBPR, TSRH, TSRL */
	uint8_t tbsel;             /* CANTBSEL 로 선택된 버퍼 번호(0–2), 없으면 0xFF */
	emu_can_frame rxq[CAN_RXQ];
	int rx_head, rx_n;
	emu_can_frame txq[CAN_TXQ];
	uint64_t txq_cycle[CAN_TXQ];
	int tx_head, tx_n;
	uint8_t tx_pending;        /* TXE 가 0 이 된 버퍼(전송 대기) */
	uint32_t rx_accepted, rx_filtered, rx_dropped; /* 앞 버퍼에 올림 / 수락 필터로 버림 / 대기열 가득 */
} mscan_t;

typedef struct {
	uint64_t base_cycle;       /* TCNT 기준 시점 */
	uint16_t base_tcnt;
	uint16_t last_tcnt;    /* 출력 비교 검사용 */
} ect_t;

typedef struct {
	uint64_t next[8];          /* 채널별 다음 시간 종료 사이클 */
	uint64_t period[8];
} pit_t;

typedef struct {
	uint16_t addr;         /* 0 이면 연결 없음. 따라갈 포트 데이터 레지스터 */
	uint8_t mask;
	uint16_t on, off;      /* 핀이 1/0 일 때 변환값 */
} atd_link_t;

typedef struct {
	uint16_t value[16];
	atd_link_t link[16];   /* 출력 핀 피드백: 래치 값으로 변환값을 정한다 */
	uint64_t done_cycle;   /* 변환 완료 시점, 0 이면 진행 중 아님 */
} atd_t;

typedef struct {
	uint8_t value[0x800];   /* 핀 입력, 데이터 레지스터 주소로 색인 */
} port_t;

typedef struct {
	bool on;
	uint32_t osc_hz;
	emu_us_echo echo[EMU_US_CHANNELS];
	emu_us_echo diag[EMU_US_CHANNELS]; /* 진단 주기 에코(count 0 이면 echo 사용) */
	emu_us_echo side[EMU_US_CHANNELS]; /* 측면 주기 에코(count 0 이면 echo 사용) */
	uint16_t drive_or;         /* TIE 전체 해제 뒤 켜진 송신 출력 합: PTS b6–7 << 8 | PORTA */
	uint8_t use_side;          /* 이번 측정에 측면 에코를 쓰는 채널 */
	uint8_t bursts;            /* TIE 전체 해제 뒤 송신 출력이 0 → 켜짐 된 횟수 */
	bool drive_on;             /* 송신 출력(PORTA·PTS b6–7)이 켜져 있음 */
	uint8_t use_diag;          /* 이번 측정에 진단 에코를 쓰는 채널 */
	uint8_t armed;             /* 에지 일정이 진행 중인 채널 */
	uint64_t t0[EMU_US_CHANNELS];      /* 측정 시작 사이클 */
	uint8_t next[EMU_US_CHANNELS];     /* 다음 에지 번호: 짝수 = 하강(에코 시작), 홀수 = 상승 */
	uint64_t edge_at[EMU_US_CHANNELS]; /* 다음 에지 사이클 */
	/* PWM 채널 3 → XIRQ */
	bool pwm_running;
	uint64_t pwm_next;         /* 다음 펄스 사이클 */
	uint64_t pulse_end;        /* 펄스가 끝나는 사이클 */
	bool xirq_pulse;           /* XIRQ 를 Low 로 당기는 중(진입하면 내린다) */
	emu_us_stats st;
} us_t;

struct emu {
	/* CPU */
	uint8_t a, b;
	uint16_t x, y, sp, pc;
	uint16_t ccr;
	uint16_t tmp2, tmp3;
	emu_state_t state;
	char halt_reason[160];
	uint64_t cycles, insns;
	uint16_t ipc;              /* 지금 명령의 시작 PC(로컬) */
	uint32_t gpc;              /* 지금 명령의 시작 PC(글로벌) */
	bool cond_seen;            /* 이번 명령이 조건 분기였는지 */
	bool cond_taken;

	/* 메모리 */
	uint8_t regs[0x800];
	uint8_t ram[G_RAM_N];
	uint8_t dflash[EMU_DFLASH_SIZE];
	uint8_t eee[G_EEE_N];
	uint8_t pflash[EMU_PFLASH_SIZE];
	uint8_t cover[EMU_PFLASH_SIZE];

	/* 인터럽트 */
	uint8_t int_prio[128];     /* 벡터(오프셋/2)별 우선순위, 기본 1 */
	bool xirq_low;

	/* 주변장치 */
	uint64_t crg_lock_at;     /* PLL 이 다시 잠기는 사이클, 0 이면 없음 */
	mscan_t can;
	ect_t ect;
	pit_t pit;
	atd_t atd;
	port_t port;
	us_t us;
	uint16_t fccob[6];
	emu_nv_event nv[NV_LOG];
	size_t nv_n;

	/* 기록 */
	emu_reg_use reglog[REG_LOG];
	int16_t reglog_idx[0x800];
	size_t reglog_n;
	emu_unmapped unmapped[EMU_UNMAPPED_LOG];
	bool bgnd_halt;
	bool hang_reset;
	emu_indirect indirect[EMU_INDIRECT_MAX];
	emu_bgnd_event hang[EMU_HANG_LOG];
	uint32_t hang_n;
	emu_bgnd_event bgnd[EMU_BGND_LOG];
	uint32_t bgnd_n;
	emu_pwm_write pwmlog[EMU_PWM_LOG];
	uint32_t pwmlog_n;
	uint32_t unmapped_n;
	uint32_t tick_addr;
	emu_trace_fn trace;
	void *trace_user;

	/* 함수 단위 실행 */
	bool fetching;             /* 명령 바이트 읽는 중(메모리 기록에서 뺀다) */
	bool mtrace;
	uint32_t mtrace_lo, mtrace_hi;   /* 기록할 글로벌 주소 범위 */
	emu_mem_access mlog[EMU_MEM_LOG];
	uint32_t mlog_n;
	uint32_t stub_addr[EMU_STUB_MAX];
	uint16_t stub_ret[EMU_STUB_MAX];
	int stub_n;
	emu_stub_call stublog[EMU_STUB_LOG];
	uint32_t stublog_n;
	uint8_t last_call;         /* 0 없음, 1 JSR/BSR, 2 CALL: 지금 PC 로 들어온 명령 */
	uint32_t last_call_pc;
};

/* mem.c */
uint8_t mem_read8(emu_t *e, uint32_t g);
uint8_t mem_peek8(emu_t *e, uint32_t g); /* 부수 효과·사이클 없음 */
void mem_write8(emu_t *e, uint32_t g, uint8_t v);
uint32_t mem_l2g(const emu_t *e, uint16_t a);
int pflash_offset(uint32_t g); /* P-Flash 글로벌 → 파일 오프셋, 아니면 -1 */
void emu_halt(emu_t *e, const char *fmt, ...);
uint16_t emu_tick_value(emu_t *e);

/* 레지스터 디스패치: 주변장치 모듈이 처리하면 true */
bool crg_read(emu_t *e, uint16_t a, uint8_t *v);
bool crg_write(emu_t *e, uint16_t a, uint8_t v);
void crg_reset(emu_t *e);
void crg_update(emu_t *e);
bool ect_read(emu_t *e, uint16_t a, uint8_t *v);
void ect_update(emu_t *e);
uint16_t ect_tcnt_at(emu_t *e, uint64_t cycle);

/* periph/us.c */
void us_reset(emu_t *e);
void us_update(emu_t *e);
void us_tie_write(emu_t *e, uint8_t old, uint8_t v);
void us_pwm_cnt_write(emu_t *e, uint16_t a);
uint8_t us_line_pins(const emu_t *e, uint16_t data, uint8_t pins);
void us_port_write(emu_t *e, uint16_t a);
void ect_rebase(emu_t *e);
bool ect_write(emu_t *e, uint16_t a, uint8_t v);
void ect_reset(emu_t *e);
uint16_t ect_tcnt(emu_t *e);
bool pit_read(emu_t *e, uint16_t a, uint8_t *v);
bool pit_write(emu_t *e, uint16_t a, uint8_t v);
void pit_reset(emu_t *e);
void pit_update(emu_t *e);
bool mscan_read(emu_t *e, uint16_t a, uint8_t *v);
bool mscan_write(emu_t *e, uint16_t a, uint8_t v);
void mscan_reset(emu_t *e);
void mscan_update(emu_t *e);
bool ftm_read(emu_t *e, uint16_t a, uint8_t *v);
bool ftm_write(emu_t *e, uint16_t a, uint8_t v);
void ftm_reset(emu_t *e);
bool atd_read(emu_t *e, uint16_t a, uint8_t *v);
void atd_update(emu_t *e);
bool atd_write(emu_t *e, uint16_t a, uint8_t v);
void atd_reset(emu_t *e);
bool port_read(emu_t *e, uint16_t a, uint8_t *v);
bool port_write(emu_t *e, uint16_t a, uint8_t v);
bool pwm_read(emu_t *e, uint16_t a, uint8_t *v);
bool pwm_write(emu_t *e, uint16_t a, uint8_t v);
bool int_reg_read(emu_t *e, uint16_t a, uint8_t *v);
bool int_reg_write(emu_t *e, uint16_t a, uint8_t v);

/* int.c */
void int_reset(emu_t *e);
/* 받아들일 인터럽트가 있으면 벡터 오프셋(0x10–0xF4), 없으면 0 */
uint8_t int_pending(emu_t *e, uint8_t *prio);
void int_enter(emu_t *e, uint8_t vec, uint8_t prio);

/* cpu.c */
void cpu_reset(emu_t *e);
void cpu_exec(emu_t *e);
void cpu_push8(emu_t *e, uint8_t v);
void cpu_push16(emu_t *e, uint16_t v);

/* cover.c */
void cover_exec(emu_t *e);
void cover_entry(emu_t *e);

#endif
