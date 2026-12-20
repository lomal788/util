/* Offline arithmetic notes for the C483 / SPAS dump. No device or bus I/O.
 * The ranges below exclude overflow and invalid samples. They are mathematical
 * test domains, not vehicle operating limits. No target command is produced.
 * Build with cl /W4 /std:c11 SPAS_390_math.c
 */
#include <stdint.h>
#include <stdio.h>
#include <assert.h>
#include <stdlib.h>

/* F4:AC28..AC72 and F9:969A for the caller with argument 2.
 * The second input is the effective correction (zero if unapplied).
 * This result is an input to the controller, not its output. */
static int feedback_sample(int raw, int correction)
{
    assert(raw > -32768 && raw < 32767);
    assert(2 * abs(raw) <= 65535);
    int magnitude = (2 * abs(raw)) / 3;
    int corrected = (raw < 0 ? -magnitude : magnitude) - correction;
    assert(corrected >= -10922 && corrected <= 10922);
    return (corrected * 3) / 2;
}

/* F4:A7A9. The 0xfff case does not publish a new result here. */
static int rear_pair(unsigned left, unsigned right, unsigned *mean)
{
    assert(left <= 4095 && right <= 4095);
    if (left == 4095 || right == 4095) return 0;
    *mean = (left + right) >> 1;
    return 1;
}

/* F8:90B2..9129. Projection sign only. Inputs are differences and
 * previously computed Q14 table samples. Zero goes to the negative arm. */
static int projection_sign(int dx, int dy, int sin_q14, int cos_q14)
{
    int64_t normal = (int64_t)dy * cos_q14 - (int64_t)dx * sin_q14;
    return normal > 0 ? 1 : -1;
}

int main(void)
{
    int equal = 0, diff1 = 0;
    for (int r = -16000; r <= 16000; ++r) {
        int v = feedback_sample(r, 0);
        assert(feedback_sample(-r, 0) == -v);
        assert(abs(v) == abs(r) - (abs(r) % 3 != 0));
        if (v == r) ++equal;
        else ++diff1;
    }
    assert(feedback_sample(302, 1) == 300);
    assert(feedback_sample(302, 0) == 301);
    assert(feedback_sample(-302, 0) == -301);
    unsigned m = 0;
    assert(rear_pair(40, 41, &m) && m == 40);
    assert(!rear_pair(4095, 41, &m) && m == 40);
    assert(!rear_pair(40, 4095, &m) && m == 40);
    assert(projection_sign(1, 2, 0, 16384) == 1);
    assert(projection_sign(1, 2, 16384, 0) == -1);
    printf("PASS: %d unaltered, %d one-count differences.\n", equal, diff1);
    puts("PASS: effective correction, rear mean, invalid markers and projection sign.");
    return 0;
}

