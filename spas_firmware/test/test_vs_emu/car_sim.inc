/* 차 모형. 길가에 선 차 두 대 사이를 지나 자리를 찾고, 390 의 조향각을 MDPS 처럼 따라가며 후진한다.
 * 입력은 CAN 과 초음파 에코뿐이다. RAM 에는 아무것도 넣지 않는다.
 * 원본을 돌릴 때 읽은 390 의 상태와 조향각을 적어 두고 C 혼자 돌 때 그대로 쓴다. 두 쪽이 받는 입력은 같다.
 * 옆 센서: 채널 6 이 오른쪽, 7 이 왼쪽 (조향 부호가 그렇다: 자리가 있는 쪽으로 꺾는다). 판정에는 둘째 에코가 있어야 한다 */
#include <math.h>
typedef struct {
	int side, len, d, wall, v, rev, ev, ticks, noise;      /* 1 오른쪽 2 왼쪽, 자리 길이 dm, 옆 거리 cm, 벽 cm(0 없음), 찾는 속도, 후진 속도, 중간에 생기는 일, 이 바퀴의 틱 수, 잡음 */
} car_set;
static const car_set *car_tab;
static struct { double x, y, a, st, w[4]; int go, stop, i, t0, froze, done, mid; } car;
static uint16_t car_cmd[SR_TK + 1];
#define CS (&car_tab[car.i])
#define CAR_T0 1100                                       /* 1051틱에 사양을 다시 읽으며 탐지가 처음부터 시작한다 */
#define CAR_L 4.5
static int car_box(double x, double y)
{
	double a = 2 + CAR_L + CS->len / 10.0, s = CS->side == 1 ? -y : y, d = CS->d / 100.0 + 0.9;
	if (s > d && s < d + 1.8 && ((x > 2 && x < 2 + CAR_L) || (x > a && x < a + CAR_L))) return 1;
	if (CS->noise == 2 && s > d && s < d + 0.4 && x > 2 + CAR_L + 1.5 && x < 2 + CAR_L + 1.9) return 1;      /* 자리 가운데 기둥 */
	return CS->wall && s > 0.9 + CS->wall / 100.0;
}
static int car_ray(double fx, double fy, double dir)      /* 차의 (fx, fy) 에서 dir 쪽 첫 물체까지 cm, 0 = 없음 */
{
	double c = cos(car.a), s = sin(car.a), x = car.x + fx * c - fy * s, y = car.y + fx * s + fy * c, u = cos(car.a + dir), v = sin(car.a + dir);
	for (int i = 5; i < 420; i++) if (car_box(x + i * 0.01 * u, y + i * 0.01 * v)) return i;
	return 0;
}
static void car_echo(int c, int a)
{
	emu_us_echo x = { 0 };
	x.count = 1; x.p[0].width_us = 700;
	if (a < 0) x.p[0].start_us = 40000;       /* 제 울림도 없음: 듣는 창 밖. 개수를 0 으로 하면 에뮬레이터는 보통 에코로 되돌아간다 */
	/* 둘째 에코는 40 cm 뒤. 20 ms 창 끝에 걸치면 몇 µs 차이로 갈리므로 멀면 넣지 않는다. 앞 펄스와 겹치면 한 펄스로 이어진다 */
	for (int k = 0; a > 0 && k < (a > 240 ? 1 : 2); k++) {
		int st = (a + k * 40) * 583 / 10 + 29, end = x.p[x.count - 1].start_us + x.p[x.count - 1].width_us;
		if (st <= end + 20) x.p[x.count - 1].width_us = (uint16_t)(st + 320 > end ? st + 320 - x.p[x.count - 1].start_us : end - x.p[x.count - 1].start_us);
		else { x.p[x.count].start_us = (uint16_t)st; x.p[x.count++].width_us = 320; }
	}
	iv_new[c][2] = x; iv_newm |= 1u << (c * 3 + 2);
}
static void car_event(int ev, int q)          /* q: 조향이 시작되고 지난 틱 */
{
	switch (ev) {
	case 1: case 2: case 3: case 4: case 5: case 6: if (q == 100) { static const uint8_t why[6] = { 1, 2, 3, 5, 8, 0 }; iv.closed = 0; iv.mdps = 7; iv.fail = why[ev - 1]; } break;       /* MDPS 가 거절 */
	case 7: if (q == 100) { iv.closed = 0; iv.mdps = 6; } if (q == 170) iv.closed = 1; break;                /* MDPS 고장 */
	case 8: if (q == 100) iv.esc = 4; if (q == 150) iv.esc = 0; break;
	case 9: if (q == 100) iv.torque = 0x800 + 700; if (q == 150) iv.torque = 0x800; break;                   /* 운전자가 잡았다 */
	case 10: if (q == 100) iv.torque = 0x800 - 700; break;
	case 11: if (q == 100) iv.kmh = 14; break;                                                              /* 빠르다 */
	case 12: if (q == 100) iv.gear = 5; break;
	case 13: if (q == 100) iv.kmh = 0; if (q == 200) iv.gear = 5; if (q == 210) iv.kmh = 3; break;           /* 멈추고 앞으로 */
	case 14: if (q == 100) car.froze = 1; break;                                                            /* 조향이 따라오지 않는다 */
	case 15: if (q == 100) iv_pm7(1); if (q == 120) iv_pm7(0); break;
	case 16: if (q == 100) iv.kmh = 0; if (q == 190) iv_pe3(1); if (q == 210) iv_pe3(0); break;
	case 17: if (q == 100) for (int c = 0; c < 8; c++) { iv_echo(c, 0, 20); iv_echo(c, 1, 20); } break;     /* 앞뒤 모두 30 cm 안 */
	case 18: if (q == 100) iv.kmh = 0; if (q == 300) iv.kmh = 3; break;                                     /* 멈췄다가 이어 한다 */
	case 19: if (q == 100) iv.drop = F392; if (q == 210) iv.drop = 0; break;
	case 20: if (q == 60) iv_lamp(1, 0); if (q == 130) iv_lamp(1, 0x7D); break;                              /* 0B → 7 */
	case 21: if (q == 60) iv_volt(0, 0x40); if (q == 200) iv_volt(0, 0x94); break;                           /* 0B → 0 */
	case 22: if (q == 60) iv.kmh = 0; if (q == 210) iv.gear = 5; if (q == 219) iv_pm7(1); if (q == 227) iv_pm7(0); break;      /* 거른 후진이 풀리기 전에 다시 켠다: 모드 5 */
	case 23: if (q == 100) iv.drop = F4B1; if (q == 200) iv.drop = 0; break;                                 /* 바퀴 펄스가 끊긴다 */
	case 24: if (q == 100) IV_DIAG(0x10, 0x90); if (q == 140) IV_DIAG(0x3B, 0xE1, 1); break;
	/* 앞뒤로 나누어 들어가기: 꺾인 채 멈춰 D 로 조금 나갔다가 다시 R. 25 는 처음 꺾은 뒤, 26 은 되돌려 꺾는 중에 */
	case 25: case 26: { int b = ev == 25 ? 1000 : 2100, f = ev == 25 ? 550 : 300; if (q == b || q == b + 150 + f) iv.kmh = 0; if (q == b + 100) iv.gear = 5; if (q == b + 250 + f) iv.gear = 7; if (q == b + 150 || q == b + 300 + f) iv.kmh = 3; break; }
	case 27: if (q == 1200) IV_DIAG(0x14, 0xFF, 0); break;                                                 /* 조향 중 사양 다시 읽기: 390 의 상태가 1 이 된다 */
	default: break;
	}
}
/* 자리 옆을 지나는 중에 생기는 일 (ev 30 부터). q: 자리 가운데에 온 뒤 지난 틱 */
static double car_wheel;
static void car_pass(int ev, int q)
{
	switch (ev) {
	case 30: if (q < 300) iv.kmh = 0; break;                                                                /* 섰다가 다시 */
	case 31: iv.kmh = q < 60 ? 0 : q < 400 ? (iv.gear = 7, 3) : q < 460 ? 0 : (iv.gear = 5, iv.kmh); break;   /* 후진했다가 다시 */
	case 32: car_wheel = q < 150 ? 1500 : q < 300 ? -1500 : 0; break;                                       /* 크게 꺾으며 */
	case 33: if (q == 0) iv.drop = F4B1; if (q == 160) iv.drop = 0; break;
	case 34: if (q == 0) iv.drop = F392 | F1F1; if (q == 200) iv.drop = 0; break;
	case 35: iv.kmh = 34; break;
	case 36: if (q == 10) iv.gear = 6; if (q == 80) iv.gear = 5; break;
	case 37: if (q == 0) IV_DIAG(0x14, 0xFF, 0); break;
	default: break;                                                                                         /* 38: 옆 센서가 끊김, 39: 헛에코 */
	}
}
static int car_nv = -1;                       /* 0 부터: 사양 묶음 */
static void in_car(int t)
{
	CLEAR_DTC(t);
	if (t == 0) { memset(&car, 0, sizeof car); iv.closed = 1; car.i = -1; car.t0 = CAR_T0; iv.w4 = 1; }
	if (car_nv >= 0) { sm_set = car_nv; in_sm_nv(t); }
	if (!iv.c && t <= SR_TK) car_cmd[t] = ew(0xBB48);
	if (t < CAR_T0) return;
	if (car.done) return;
	if (car.i < 0 || t == car.t0 + CS->ticks) {
		if (car.i >= 0) car.t0 = t;
		car.i++;
		if (CS->ticks == 0) { car.i--; car.done = 1; return; }
		double w[4]; memcpy(w, car.w, sizeof w);
		car.x = car.y = car.a = car.st = 0; car.stop = car.go = car.froze = car.mid = 0; car_wheel = 0;
		iv.gear = 5; iv.kmh = 0; iv.fail = 0; iv.closed = 1; iv.torque = 0x800; iv.esc = 0; iv.mdps = 3; iv.drop = iv.bad = 0;
		for (int c = 0; c < 8; c++) { iv_echo(c, 0, 0); iv_echo(c, 1, 0); }
		iv_pm7(0); iv_pe3(0); iv_lamp(1, 0x7D); iv_volt(0, 0x94);
	}
	int at = t - car.t0, left = CS->side == 2, s = sr_s35[(t <= SR_TK ? t : SR_TK) & ~1], from = left ? 460 : 40;
	if (at == 10) iv_pm7(1);
	if (at == 25) iv_pm7(0);
	if (left && at == 430) iv_pm7(1);         /* 2초 뒤 한 번 더: 오른쪽 → 왼쪽 */
	if (left && at == 445) iv_pm7(0);
	if (at >= from && !car.stop) { int v = (at - from) / 8 + 1; iv.kmh = v < CS->v ? v : CS->v; }
	if (at >= from && !car.stop && CS->ev >= 30 && car.x > 2 + CAR_L + CS->len / 20.0 - 3.3) { if (!car.mid) car.mid = at; car_pass(CS->ev, at - car.mid); }
	if (!car.stop && car.x > 2 + CAR_L * 2 + CS->len / 10.0 - 1.5) car.stop = at;
	if (car.stop) {
		int q = at - car.stop;
		if (q < 60 && q % 3 == 0 && iv.kmh > 0) iv.kmh--;
		if (q == 60) iv.kmh = 0;
		if (q == 100) iv.gear = 7;
		if (!car.go && q > 120 && s >= 5 && iv.mdps == 5) { car.go = at; iv.kmh = CS->rev; }
		if (car.go) { car_event(CS->ev, at - car.go); if (s < 4 && at > car.go + 20 && (!CS->ev || CS->ev >= 25)) iv.kmh = 0; }
	}
	double want = iv.mdps == 5 ? (int16_t)car_cmd[t <= SR_TK ? t : SR_TK] : car_wheel;      /* 0.1도, 왼쪽이 양수, 초당 300도 */
	if (!car.froze) car.st += want > car.st + 15 ? 15 : want < car.st - 15 ? -15 : want - car.st;
	iv.angle = (int)lround(car.st) & 0xFFFF;
	double k = tan(car.st * 0.1 * M_PI / 180 / 15.0) / 2.70, ds = iv.kmh / 3.6 * (iv.gear == 7 ? -1 : 1) * 0.005;
	car.x += ds * cos(car.a); car.y += ds * sin(car.a); car.a += ds * k;
	for (int i = 0; i < 4; i++) {
		double r = 1 - (i & 1 ? -1 : 1) * 0.775 * k;
		if (i < 2) r = hypot(r, 2.70 * k);
		car.w[i] += fabs(ds) * r / 0.02081;
		iv.w[i] = (uint8_t)fmod(car.w[i], 0xFC);
	}
	if (t % 4 == 0) {
		int r = car_ray(3.3, -0.9, -M_PI / 2), l = car_ray(3.3, 0.9, M_PI / 2);
		if (CS->noise == 3) {                 /* ±1 cm, 이백 번에 한 번 안 들림 */
			int k = (int)(sm_rnd(t, 50) % 200), j = (int)(sm_rnd(t, 51) % 3) - 1;
			r = k && r ? r + j : 0;
		}
		if (CS->noise == 1) {                 /* ±3 cm, 스무 번에 한 번 안 들림, 마흔 번에 한 번 헛에코 */
			if (r) r += (int)(sm_rnd(t, 50) % 7) - 3;
			if (l) l += (int)(sm_rnd(t, 51) % 7) - 3;
			if (sm_rnd(t, 52) % 20 == 0) r = l = 0;
			if (sm_rnd(t, 53) % 40 == 0) r = l = 40 + (int)(sm_rnd(t, 54) % 200);
		}
		if (CS->ev == 38 && car.mid && at < car.mid + 120) r = l = -1;                                      /* 옆 센서: 제 울림도 없음 */
		if (CS->ev == 39 && car.mid && at % 40 < 8) r = l = 60;
		car_echo(6, r); car_echo(7, l);
	}
}
/* 끝까지 주차 */
#define CAR(name, title, n, ...) static void name(void) { static const car_set tab[] = { __VA_ARGS__, { 0 } }; car_tab = tab; sm_seed = 77; sm_case(title, n, in_car); }
CAR(test_car_right, "오른쪽 주차", 5000, { 1, 60, 100, 0, 20, 3, 0, 3900, 0 })
CAR(test_car_left, "왼쪽 주차", 5400, { 2, 55, 80, 0, 20, 3, 0, 4300, 0 })
CAR(test_car_wall, "벽이 있는 자리 주차", 5000, { 1, 60, 100, 300, 15, 4, 0, 3900, 0 })
CAR(test_car_near, "좁은 간격 주차", 5000, { 1, 52, 60, 0, 12, 4, 0, 3900, 0 })
CAR(test_car_noise, "잡음 속 주차", 5000, { 1, 65, 100, 0, 15, 3, 0, 3900, 1 })
CAR(test_car_noise2, "잡음 속 주차 2", 5000, { 1, 80, 70, 0, 12, 4, 0, 3900, 1 })
CAR(test_car_noise3, "잡음 속 주차 3", 5000, { 1, 65, 100, 0, 15, 4, 0, 3900, 3 })
/* 앞뒤로 나누어 들어가기 */
CAR(test_car_multi1, "나누어 주차", 6180, { 1, 60, 100, 0, 20, 3, 26, 5080, 0 })
CAR(test_car_multi2, "나누어 주차 왼쪽", 6190, { 2, 55, 80, 0, 20, 3, 26, 5090, 0 })
CAR(test_car_early, "일찍 앞으로", 4000, { 1, 60, 100, 0, 20, 3, 25, 2900, 0 })
/* 찾거나 못 찾는 문턱: 짧음, 멂, 벽, 기둥, 속도 */
CAR(test_car_size, "자리 크기", 6000, { 1, 48, 100, 0, 20, 3, 0, 900, 0 }, { 1, 50, 100, 0, 20, 3, 15, 1150, 0 }, { 1, 60, 150, 0, 20, 3, 15, 1000, 0 }, { 1, 60, 100, 250, 20, 3, 15, 1000, 0 }, { 1, 60, 100, 0, 27, 3, 15, 1000, 2 })
CAR(test_car_size2, "자리 크기 왼쪽", 6100, { 2, 47, 90, 0, 20, 3, 0, 1300, 0 }, { 2, 90, 40, 0, 25, 3, 12, 1700, 1 }, { 2, 60, 120, 0, 10, 3, 8, 2000, 0 })
/* 지나는 중의 일: 섬, 후진, 큰 조향, 바퀴 펄스 끊김, 차속·392 끊김, 빠름, N, 사양 다시 읽기, 옆 센서 끊김, 헛에코 */
CAR(test_car_pass1, "지나는 중 1", 6190, { 1, 60, 100, 0, 15, 3, 30, 1500, 0 }, { 1, 60, 100, 0, 15, 3, 31, 1700, 0 }, { 2, 60, 100, 0, 12, 3, 32, 1880, 0 })
CAR(test_car_pass2, "지나는 중 2", 6190, { 1, 60, 100, 0, 15, 3, 33, 1250, 0 }, { 1, 60, 100, 0, 15, 3, 34, 1250, 0 }, { 1, 60, 100, 0, 20, 3, 35, 1150, 0 }, { 1, 60, 100, 0, 15, 3, 36, 1400, 0 })
CAR(test_car_pass3, "지나는 중 3", 6190, { 1, 60, 100, 0, 15, 3, 38, 1250, 0 }, { 1, 60, 100, 0, 15, 3, 39, 1250, 0 }, { 1, 60, 100, 0, 15, 3, 37, 2500, 0 })
CAR(test_car_reload, "조향 중 사양 다시 읽기", 4200, { 1, 60, 100, 0, 20, 3, 27, 3000, 0 })
/* 사양 묶음마다 찾고 꺾기 시작할 때까지 (묶음 1–8. 0 은 위 시험들), 그 위는 무작위 사양 */
static void car_sets(int lo, int hi)
{
	static const car_set tab[] = { { 1, 58, 90, 0, 18, 4, 0, 1900, 0 }, { 0 } };
	for (car_nv = lo; car_nv < hi; car_nv++) { char m[40]; snprintf(m, sizeof m, "사양 %d 로 주차", car_nv); car_tab = tab; sm_seed = 77u + (unsigned)car_nv; sm_case(m, 3000, in_car); }
	car_nv = -1;
}
static void test_car_sets1(void) { car_sets(1, 5); }
static void test_car_sets2(void) { car_sets(5, 9); }
static void test_car_sets3(void) { car_sets(9, 13); }
/* 끝나는 까닭 */
#define EV(ev) { 1, 55, 100, 0, 20, 3, ev, 1200, 0 }
#define EVL(ev) { 2, 55, 90, 0, 20, 3, ev, 1620, 0 }
CAR(test_car_end1, "조향 끝 1", 6000, EV(1), EV(2), EV(3), EV(4))
CAR(test_car_end2, "조향 끝 2", 6000, EV(5), EV(6), EV(7), EV(8))
CAR(test_car_end3, "조향 끝 3", 6000, EV(9), EVL(10), EV(11), EV(12))
CAR(test_car_end4, "조향 끝 4", 6100, EV(13), EV(14), EVL(15), EV(16))
CAR(test_car_end5, "조향 끝 5", 6100, EV(17), EVL(18), EV(19), EV(20))
CAR(test_car_end6, "조향 끝 6", 6100, EV(21), EV(22), EVL(23), EV(24))
