/* NV 의 가상 시계: 원본 CPU 가 NV 일에 쓰는 시간을 버스 접근 수로 흉내 낸다 (notes/nv_map.md 9절)
 *
 * 원본은 한 번 불릴 때 TCNT 로 0.5–1 ms 가 지날 때까지 일한다(F5:8ADB, F5:893B). 새 CPU 는 훨씬 빠르고 PC 시험의 시계는
 * 함수 안에서 흐르지 않으므로, 실제 시계로 끊으면 원본보다 많은 일을 하고 먼저 준비된다. 그래서 실제 시계는 보지 않는다.
 *   지금 = 이번 틱의 예정 시각 + 스케줄러가 NV 에 닿기까지 + nv_cpu 로 쌓은 버스 접근 수 / 96
 * PC 와 ESP32 가 이 파일을 그대로 같이 쓴다.
 *
 * 계수는 원본의 같은 구간을 에뮬레이터로 재어 정수로 맞춘 것이다(명령 하나하나의 합이 아니다). 단위: 버스 접근(바이트 하나 = 1).
 * test_nv 가 부를 때마다 원본의 접근 수와 견준다.
 */
#ifndef NV_CLOCK_H
#define NV_CLOCK_H

#include <stdint.h>

#define NV_CPU_LIST(X) \
	/* 공통 */ \
	X(C_ENTER,    35)   /* 관리자 F6:BDC9 에 들어와 시작 시각을 읽기까지, 다른 비용에 없는 만큼 */ \
	X(C_BUDGET,   57)   /* 한도 검사 F5:893B */ \
	X(C_ON,       26)   /* 한도가 남아 이어 감 */ \
	X(C_STEP,     52)   /* 단계가 끝나지 않고 돌아옴 */ \
	X(C_CRC,     157)   /* CRC F0:8000 한 번 */ \
	X(C_CRC_B,    41)   /* CRC 1바이트 */ \
	X(C_SLOT,    127)   /* 레코드 칸 주소 F6:89CC 와 칸 하나 보기 */ \
	X(C_GCOPY,    80)   /* 버퍼로 1워드 옮김 */ \
	X(C_LCOPY,    79)   /* 영상으로 1워드 옮김 */ \
	/* Flash 명령 E2:8000–826F */ \
	X(C_TIMER,    82) \
	X(C_STATUS,   38) \
	X(C_ERASE,    98) \
	X(C_PROG_G,  104)   /* 글로벌 RAM 에서 쓰기(810A)가 81CD 보다 더 드는 만큼 */ \
	X(C_PROG_TB,  64)   /* 뒤쪽 FFFF 1워드 뺌 */ \
	X(C_PROG_TS, 122)   /* 뒤에서 FFFF 아닌 것을 만남 */ \
	X(C_PROG_GS,  26)   /* 그 가운데 글로벌이 더 드는 만큼 */ \
	X(C_PROG_LB,  72)   /* 앞쪽 FFFF 1워드 뺌 */ \
	X(C_PROG_W,   69)   /* 1워드 보냄 */ \
	/* 레코드 하나 */ \
	X(C_READ,    126)   /* 위치 표 보기 */ \
	X(C_READ_SB, 121)   /* 표에 없어 찾기 시작 */ \
	X(C_READ_POS, 336)  /* 찾음: 자리도 돌려줌 */ \
	X(C_READ_VAL, 159)  /* 찾음: 값만 */ \
	X(C_REC_ID,  132)   /* 값 다음에 번호 쓰기 */ \
	/* 페이지 머리·마운트 */ \
	X(C_HEAD_A,  257)   /* 쓰는 중 머리 쓰기 */ \
	X(C_HEAD_A1, 118)   /* 그 가운데 차례 번호만 쓰기 */ \
	X(C_HEAD_E,  133)   /* 빈 머리 쓰기 */ \
	X(C_HEAD_R,    261)   /* 머리 읽기 */ \
	X(C_HEAD_ACT,   55)   /* 쓰는 중인 페이지 하나가 더 드는 만큼 */ \
	X(C_HEAD_EMP,   48)   /* 빈 페이지 하나가 더 드는 만큼 */ \
	X(C_HEAD_FF,     6)   /* 표시는 FFFF 인데 빈 페이지가 아닌 것 */ \
	X(C_HEAD_SEQ,  11)   /* 가장 큰 차례 번호를 바꿈 */ \
	X(C_HEAD_W,     59)   /* 빈 페이지 확인 1워드 */ \
	X(C_HEAD_WB,    91)   /* 빈 페이지 확인에서 값을 만남 */ \
	X(C_RING,   1588)   /* 페이지 36개의 줄 살피기 F8:BB5B */ \
	X(C_FIND,     93)   /* 쓸 칸 찾기 시작 F8:BA27 */ \
	X(C_FIND_W,   52)   /* 칸이 비었는지 1워드 */ \
	X(C_FIND_PG,   8)   /* 빈 페이지 하나를 다 보고 앞 페이지로 */ \
	X(C_IDX_NEW,  57)   /* 위치 표에 새로 넣음 */ \
	X(C_IDX_OLD,  12)   /* 이미 있음 */ \
	X(C_IDX_NONE, 33)   /* 없는 번호로 표시 */ \
	X(C_BAD_SKIP, 30)   /* 지울 페이지를 찾아 한 쪽 넘어감 */ \
	X(C_BAD_ER,   51) \
	X(C_ER_SKIP,   6)   /* 머리를 새로 쓸 페이지가 아니라 넘어감 */ \
	X(C_MOUNT_N,  75)   /* 단계 12–17 */ \
	/* 페이지 블록 쓰기 */ \
	X(C_WR_SIDE2, 147)  /* 둘째 사본 범위 */ \
	X(C_WR_START, 353) \
	X(C_WR_STEP,  93) \
	X(C_PG_STEP,  67)   /* 페이지 옮기기만 하는 작업의 단계 10·11 한 번 */ \
	X(C_MV_IN,    56)   /* 단계 0D 에 들어옴 */ \
	X(C_MV_SLOT, 119)   /* 옮길 칸 하나 보기 (C_SLOT 대신) */ \
	X(C_MV_ID,     8)   /* 그 칸에 레코드가 있음 */ \
	X(C_MV_NEW,   41)   /* 쓸 칸이 모자라 0D 로 감 */ \
	X(C_WR_CMP,  223)   /* 저장된 값과 비교 */ \
	X(C_WR_EQ,    45)   /* 같은 1워드 */ \
	X(C_WR_CRC,   95)   /* 일부 쓰기 뒤 CRC 레코드로 */ \
	/* 읽기 */ \
	X(C_RD_RAW,  103)   /* 고정 블록 한 번에 읽기 */ \
	X(C_RD_RAW2,  79) \
	X(C_RD_REC,  189)   /* 레코드 고리 한 바퀴 */ \
	X(C_RD_NEXT,  68)   /* 둘째 사본으로 */ \
	X(C_RD_END,  280)   /* 단계 6 */ \
	X(C_RD_EQ,    70)   /* 두 사본 비교 1워드 */ \
	X(C_RD_COP,   52)   /* 작업 2·3 */ \
	X(C_RD_SET,   58)   /* 레코드 블록 읽기 준비 */ \
	X(C_FILL_W,   67)   /* F6:B6AF 1워드 */ \
	X(C_FILL_R,    8)   /* 그 가운데 고정 블록이 더 드는 만큼 */ \
	/* 고정 블록 쓰기 */ \
	X(C_RAW,      98) \
	X(C_RAW_SET,  66)   /* 단계 1 에서 CRC 가 없는 블록이 더 드는 만큼 */ \
	X(C_RAW_EQ,   81)   /* 같은 1워드 */ \
	X(C_RAW_NE,   76)   /* 다름 */ \
	/* 처음·요청 찾기·마무리 */ \
	X(C_INIT,  14120)   /* F5:8A7E: 거의 모두 위치 표 379칸 지우기 */ \
	X(C_LOAD,     97)   /* 읽기 상태 기계 F6:B7C3 (되돌리기 B9C4 도) */ \
	X(C_LOAD_MNT, 358)  /* 마운트가 끝난 것을 봄 */ \
	X(C_LOAD_REQ, 136)  /* 블록 읽기 요청 */ \
	X(C_LOAD_GO, 144)   /* 요청이 끝난 것을 봄 */ \
	X(C_STORE,   270)   /* 블록 쓰기 요청 F6:B732 */ \
	X(C_STORE_W,  43)   /* 못 읽은 영상을 FF 로 1워드 */ \
	X(C_BACK_W,   69)   /* 백업에서 영상으로 1워드 */ \
	X(C_SCAN,     38)   /* 블록 하나 */ \
	X(C_IDLE_S,   27)   /* 할 일이 없는 단계가 돌아옴 (C_STEP 대신) */ \
	X(C_IDLE_L,   46)   /* 쉰 지 5 s 넘음 */ \
	X(C_END1,    97)   /* 마무리: 작업 1, 3, 4, 5 */ \
	X(C_END3,     81) \
	X(C_END4,    165) \
	X(C_END5,    119)

#define X(n, c) n,
enum { NV_CPU_LIST(X) NV_CPU_N };
#undef X

void nv_cpu(uint8_t what, uint16_t n);        /* 원본이 이 일을 n 번 하는 데 드는 버스 접근을 더한다 */
void nv_clock_start(void);                    /* nv_main 에 들어올 때: 쌓은 것을 비운다 */
uint16_t nv_clock(void);                      /* 가상 TCNT */
uint16_t nv_clock_base(void);                 /* nv_main 에 들어온 때의 가상 TCNT */
extern uint16_t nv_reach_fix;                 /* 시험만: 0 이 아니면 예정 시각에서 nv_main 까지를 이 값(TCNT)으로 */

#endif
