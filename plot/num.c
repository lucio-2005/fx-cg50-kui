#include "plot/num.h"
#include <string.h>

typedef union { double v; uint64_t bits; } bits_t;

int num_finite(double v)
{
    bits_t b = { .v = v };
    return (b.bits >> 52 & 0x7ff) != 0x7ff;
}

double num_abs(double v)
{
    bits_t b = { .v = v };
    b.bits &= ~(1ull << 63);
    return b.v;
}

int num_floor(double v)
{
    int i = (int)v;
    return i - (i > v);
}

double num_sqrt(double v)
{
    if(!(v > 0)) return 0;
    /* Start with half of the exponent */
    bits_t b = { .v = v };
    b.bits = (b.bits >> 1) + (511ull << 52) + (1ull << 51);
    for(int i = 0; i < 6; i++) b.v = (b.v + v / b.v) * 0.5;
    return b.v;
}

double num_log10(double v)
{
    bits_t b = { .v = v };
    int e = (int)(b.bits >> 52 & 0x7ff) - 1023;
    if(e == -1023) return -308;         /* too small */
    b.bits = (b.bits & 0xfffffffffffffull) | 0x3ff0000000000000ull;
    if(b.v > 1.4142135623730951) { b.v *= 0.5; e++; }

    /* ln(m) = 2 * (s + s^3/3 + s^5/5 + ...) */
    double s = (b.v - 1) / (b.v + 1), s2 = s * s;
    double sum = 1.0 / 15;
    static double const inverse[] = { 1.0 / 13, 1.0 / 11, 1.0 / 9, 1.0 / 7,
        1.0 / 5, 1.0 / 3, 1 };
    for(int i = 0; i < 7; i++) sum = sum * s2 + inverse[i];
    return s * sum * 0.8685889638065036 + e * 0.3010299956639812;
}

double num_pow10(double v)
{
    if(v < -307) return 0;
    if(v > 308) v = 308;
    v *= 3.321928094887362;
    int n = num_floor(v + 0.5);
    double x = (v - n) * 0.6931471805599453, sum = 1;
    static double const inverse[] = { 1.0 / 12, 1.0 / 11, 1.0 / 10, 1.0 / 9,
        1.0 / 8, 1.0 / 7, 1.0 / 6, 1.0 / 5, 1.0 / 4, 1.0 / 3, 1.0 / 2, 1 };
    for(int i = 0; i < 12; i++) sum = sum * x * inverse[i] + 1;
    bits_t b = { .v = sum };
    b.bits += (uint64_t)(int64_t)n << 52;
    return b.v;
}

/* 10^n, exact for small numbers */
static double power(int n)
{
    double r = 1;
    for(int i = n < 0 ? -n : n; i; i--) r *= 10;
    return n < 0 ? 1 / r : r;
}

static int floor3(int e)
{
    return e >= 0 ? e / 3 * 3 : -((2 - e) / 3 * 3);
}

static int has_prefix(char const *unit)
{
    return strcmp(unit, "dB") && strcmp(unit, "deg") && strcmp(unit, "%");
}

/* Power of ten to write a value of about 10^e, or 99 to write it as 1.2e-30 */
static int choose_prefix(int e, char const *unit)
{
    if((!*unit || !has_prefix(unit)) && e >= -4 && e <= 5) return 0;
    /* Not P and E: they look like pico and an exponent when they're typed */
    if(has_prefix(unit) && e >= -18 && e < 15) return floor3(e);
    return 99;
}

/* Write n * 10^exp, which is about 10^e */
static void write(char *text, int negative, uint32_t n, int exp, int e,
    int prefix, int strip, char const *unit)
{
    char digits[12];
    int count = 0, extra = prefix == 99;
    int point = (extra ? e : prefix) - exp;     /* digits after the point */

    if(negative && n) *text++ = '-';
    while(strip && n && point > 0 && n % 10 == 0) n /= 10, point--;
    if(!n) point = 0;
    do digits[count++] = '0' + n % 10; while(n /= 10);
    if(point >= count) *text++ = '0';
    for(int i = count; i-- > 0;)
    {
        if(i == point - 1) *text++ = '.';
        else if(i == count - 1 && point > count)
        {
            *text++ = '.';
            for(int k = point; k > count; k--) *text++ = '0';
        }
        *text++ = digits[i];
    }
    for(; point < 0; point++) *text++ = '0';
    if(extra)
    {
        *text++ = 'e';
        if(e < 0) *text++ = '-', e = -e;
        if(e >= 100) *text++ = '0' + e / 100;
        if(e >= 10) *text++ = '0' + e / 10 % 10;
        *text++ = '0' + e % 10;
    }
    else if(prefix) *text++ = "afpnum kMGT"[prefix / 3 + 6];
    for(int i = 0; i < 8 && unit[i]; i++) *text++ = unit[i];
    *text = 0;
}

void num_format(char text[NUM_TEXT], double v, int digits, int strip,
    char const *unit)
{
    double a = num_abs(v);
    if(!num_finite(v))
    {
        strcpy(text, "-");
        return;
    }
    if(a < 1e-300)
    {
        write(text, 0, 0, 0, 0, 0, 0, unit);
        return;
    }
    int e = num_floor(num_log10(a));
    uint32_t limit = 1;
    for(int i = 0; i < digits; i++) limit *= 10;
    /* The logarithm may be on the wrong side of a power of 10 */
    uint32_t n = (uint32_t)(a * power(digits - 1 - e) + 0.5);
    if(n < limit / 10) n = (uint32_t)(a * power(digits - 1 - --e) + 0.5);
    if(n >= limit) n = (n + 5) / 10, e++;
    write(text, v < 0, n, e - digits + 1, e, choose_prefix(e, unit), strip,
        unit);
}

void num_ticks(num_ticks_t *t, double lo, double hi, int max)
{
    double least = (hi - lo) / max;
    t->exp = num_floor(num_log10(least));
    double base = power(t->exp);
    t->step = least <= base * 1.000001 ? 1 : least <= 2 * base ? 2 :
        least <= 5 * base ? 5 : 10;
    if(t->step == 10) t->step = 1, t->exp++, base *= 10;
    t->size = base * t->step;
    /* A bit wider, so that values at the ends aren't lost by rounding */
    double first = lo / t->size - 1e-6, last = hi / t->size + 1e-6;
    if(num_abs(first) > 1e8 || num_abs(last) > 1e8)
    {
        t->first = 0;
        t->last = -1;
        return;
    }
    t->first = -num_floor(-first);
    t->last = num_floor(last);
}

void num_tick_text(char text[NUM_TEXT], num_ticks_t const *t, int n,
    char const *unit)
{
    int most = t->last > -t->first ? t->last : -t->first, e = t->exp;
    for(most *= t->step; most >= 10; most /= 10) e++;
    int prefix = choose_prefix(e, unit);
    if(!n)
    {
        strcpy(text, "0");
        return;
    }

    uint32_t value = (n < 0 ? -n : n) * t->step;
    if(prefix == 99)
    {
        e = t->exp;
        for(uint32_t k = value; k >= 10; k /= 10) e++;
    }
    write(text, n < 0, value, t->exp, e, prefix, 1, unit);
}
