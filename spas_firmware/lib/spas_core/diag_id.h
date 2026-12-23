/* 진단 식별자 서비스 1A·21 읽기(diag_id.c), 3B 쓰기와 뒤처리(diag_wr.c)
 *
 * 1A  F9:85B5  표 FD:7BCA (7바이트 × 14)   ECU 식별 문자열. NV 영상에서 읽는다
 * 21  F7:B74D  표 FD:7A22 (7바이트 × 45)   측정값·사양·모듈이 쓰고 있는 설정값
 * 3B  F6:8894  표 FD:72E5 (8바이트 × 44)   NV 에 쓰기. NRC 78 을 먼저 보내는 것은 뒤처리(F6:895E)가 나중에 답한다
 * 접근 칸(표 +1–+2)은 F6:A35A 에 넘긴다: 하위 바이트 = 허용 세션, 상위 = 보안. 모두 보안 0 이고
 * FF = 모든 세션, 10 = 세션 FA 만.
 *
 * 원본 그대로 둔 것
 * - 사양이 아직 준비 안 된 때의 21 BB BC C1 CB 는 길이를 쓰지 않아 응답 자리 주소의 하위 바이트가 길이가 된다.
 * - 21 C8 은 길이를 두 번 더해 A6h 를 돌려준다. 뒤 51h 바이트는 버퍼에 남아 있던 값이다.
 * - 21 C2 C6 의 빈칸은 쓰지 않는다(버퍼에 남아 있던 값이 나간다).
 * - 3B C8 은 +5DC–5DF 에 값을 못 쓴다: E0:85D7 이 그 칸의 "주소"가 아니라 "값"을 쓸 주소로 쓴다. 답은 긍정이다.
 * 원본과 다르게 둔 것 (원본은 초기화하지 않은 스택 값을 쓰므로 같게 만들 수 없다)
 * - 3B C6 이 쓰는 2Eh 바이트 가운데 3바이트만 요청 값이고, C8 의 끝 4바이트(+5DC–5DF)도 채우지 않는다.
 *   원본은 그 자리에 스택 찌꺼기를 쓴다. 여기서는 NV 에 있던 값을 그대로 둔다. 사양이 준비 안 된 때의 +56–+60 도 같다.
 */
#ifndef SPAS_DIAG_ID_H
#define SPAS_DIAG_ID_H

#include <stdint.h>

void diag_h_1a(uint16_t arg);                 /* F9:85B5  readEcuIdentification */
void diag_h_21(uint16_t arg);                 /* F7:B74D  readDataByLocalId */
void diag_h_3b(uint16_t arg);                 /* F6:8894  writeDataByLocalId */

/* 3B 뒤처리. diag_periodic 이 표시 [11A3]–[11A7] 이 0 이 아닐 때 부른다 */
void diag_job_8506(void);                     /* [11A3]  BB: +33D…+348 한 바이트씩 */
void diag_job_829c(void);                     /* [11A4]  B0: +2A4 +2AC +2B4 +2C4 */
void diag_job_87e6(void);                     /* [11A5]  D1 E0: 사양 부호 바꾸기 */
void diag_job_8433(void);                     /* [11A6]  B4–BA D4–DA */
void diag_job_8349(void);                     /* [11A7]  B1 */

uint8_t diag_name(uint8_t *out);              /* E0:834F  "YD SPAS MDL …" 1Dh 바이트 */
extern const uint8_t cfg_vol_rom[10];         /* FD:66F9 */
uint8_t cfg_sel(uint8_t w, uint8_t o);        /* E0:AB3B(o = 0)·ABC5(o = 1)  지금 줄의 뒤(w = 0)·앞(1) 소리 크기와 음높이 단계 */
uint8_t cfg_ac48(uint8_t w);                  /* E0:AC48  지금 줄의 값(E0:ABC5)을 표 66F9 로 바꾼다. 30 출력 시험이 w = 0 으로 부른다 */
void up_a697(uint8_t b);                      /* F9:A697  b = 0 이면 390 시험 요청을 끈다 */

/* 표 (시험이 ROM 과 맞춰 본다) */
typedef struct { uint8_t id; uint16_t access; uint32_t orig; uint8_t len; } diag_id_info;
#define DIAG_N_1A 14u
#define DIAG_N_21 45u
#define DIAG_N_3B 44u
diag_id_info diag_id_row(uint8_t sid, uint8_t i);
extern const uint8_t diag_ver_rom[4];         /* 7F:E000  1A 8C ([1080] = E000 이 가리키는 부트 영역) */

#endif
