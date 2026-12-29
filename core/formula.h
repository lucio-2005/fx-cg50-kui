/* Formulas while they're typed, with the interface's font.

   A formula is a text with these bytes for its structures. Every place between
   two bytes is a place for the cursor. */
#pragma once

enum {
    F_FRAC = 1,                 /* F_FRAC above F_NEXT below F_END */
    F_ROOT,                     /* F_ROOT content F_END, like the next ones */
    F_POWER,
    F_EXP10,                    /* x10 and an exponent, as part of a number */
    F_EXP,                      /* e and an exponent */
    F_NEXT, F_END,
    F_PI, F_SIN, F_COS, F_TAN, F_ASIN, F_ACOS, F_ATAN, F_LOG, F_LN,
};
/* Structures inside of each other */
#define FORMULA_DEPTH 6

typedef struct { int w, up, down; } ui_size_t;
typedef struct { int x1, y1, x2, y2; } ui_area_t;
/* Where the cursor is, from the left of the baseline */
typedef struct { int x, y, w, h; } ui_cursor_t;

/* Size, and position of the cursor if it isn't NULL, for a place in the text */
ui_size_t ui_formula_size(char const *text, int place, ui_cursor_t *cursor);
/* [x, y] is the left of the baseline. Lines have their own color. */
void ui_formula_draw(char const *text, int x, int y, int color, int lines,
    ui_area_t const *area);

/* Start of the structure that ends at [end], and end of the one that starts at
   [start]. [next] is where the second part starts, if it isn't NULL. */
int ui_formula_start(char const *text, int end);
int ui_formula_end(char const *text, int start, int *next);

/* Make a formula from a text such as 2.5e-12, or return -1 if it's too long */
int ui_formula_read(char *formula, int max, char const *text, int len);
/* Make a text to calculate, with a prefix or 0. Returns its length, or -1. */
int ui_formula_write(char *text, int max, char const *formula, char prefix);
