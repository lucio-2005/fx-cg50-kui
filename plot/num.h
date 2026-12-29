/* Numbers for graphs: logarithms, rounding and text with SI prefixes. There's no
   printf() for decimals in a module, and the C library's logarithm is large. */
#pragma once
#include <stdint.h>

/* 0 for infinity and "not a number" */
int num_finite(double v);
double num_abs(double v);
int num_floor(double v);
double num_sqrt(double v);
/* About 13 right digits. [v] must be positive. */
double num_log10(double v);
double num_pow10(double v);

#define NUM_TEXT 24
/* A value with a number of digits, such as "3.142kV". Units without prefixes,
   like dB, get none. If [strip] is 1, zeros at the end are left out. [unit] can
   have up to 8 letters. */
void num_format(char text[NUM_TEXT], double v, int digits, int strip,
    char const *unit);

/* Round values between two others: n * step * 10^exp, for n from first to
   last. The step is 1, 2 or 5. */
typedef struct {
    int first, last, step, exp;
    double size;                        /* step * 10^exp */
} num_ticks_t;
void num_ticks(num_ticks_t *t, double lo, double hi, int max);
/* Text for one of them. All of them use the same prefix. */
void num_tick_text(char text[NUM_TEXT], num_ticks_t const *t, int n,
    char const *unit);
