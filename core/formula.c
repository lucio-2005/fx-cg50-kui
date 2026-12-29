#include "core/formula.h"
#include "core/ui.h"
#include <string.h>

/* Empty space, in pixels */
#define LETTERS 2               /* between letters */
#define PARTS 3                 /* next to fractions, roots and brackets */
#define LINES 3                 /* between a line and what's over or under it */
#define THICK 2                 /* thickness of lines */

/* ---- structures ---- */

static int opens(char c)
{
    return c >= F_FRAC && c <= F_NROOT;
}

/* ---- constants ---- */

static ui_constant_t const *constants;
static int constant_count;

void ui_formula_constants(ui_constant_t const *list, int count)
{
    constants = list;
    constant_count = count < F_CONSTANTS ? count : F_CONSTANTS;
}

ui_constant_t const *ui_formula_constant(int *count)
{
    *count = constant_count;
    return constants;
}

static ui_constant_t const *constant(char c)
{
    int i = (unsigned char)c - F_CONSTANT;
    return i >= 0 && i < constant_count ? constants + i : NULL;
}

/* ---- letters ---- */

static int is_digit(char c)
{
    return (c >= '0' && c <= '9') || c == '.';
}

static int is_letter(char c)
{
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}

/* Bytes after the first one of a letter, in UTF-8 */
static int inside(char c)
{
    return ((unsigned char)c & 0xc0) == 0x80;
}

int ui_formula_end(char const *text, int start, int *next)
{
    int depth = 0, i = start;
    for(; text[i]; i++)
    {
        if(opens(text[i])) depth++;
        if(text[i] == F_NEXT && depth == 1 && next) *next = i + 1;
        if(text[i] == F_END && !--depth) break;
    }
    return i;
}

int ui_formula_start(char const *text, int end)
{
    int depth = 0, i = end;
    for(; i > 0; i--)
    {
        if(text[i] == F_END) depth++;
        if(opens(text[i]) && !--depth) break;
    }
    return i;
}

/* The bracket that closes the one at [i], or 0 */
static int closing(char const *text, int i, int end)
{
    int depth = 0;
    for(; i < end; i++)
    {
        if(opens(text[i])) i = ui_formula_end(text, i, NULL);
        else if(text[i] == '(') depth++;
        else if(text[i] == ')' && !--depth) return i;
    }
    return 0;
}

/* ---- drawing ---- */

/* PLACE finds the cursor */
enum { MEASURE, PLACE, PAINT };
enum { NOTHING, LETTER, SIGN, POWER, PART };

typedef struct {
    char const *text;
    int color, lines;
    ui_area_t const *area;
    int place;
    ui_cursor_t *cursor;
} formula_t;

static void box(formula_t const *f, int x, int y, int w, int h, int color)
{
    ui_area_t const *a = f->area;
    int x2 = x + w - 1, y2 = y + h - 1;
    if(x < a->x1) x = a->x1;
    if(y < a->y1) y = a->y1;
    if(x2 > a->x2) x2 = a->x2;
    if(y2 > a->y2) y2 = a->y2;
    if(x <= x2 && y <= y2) ui_box(x, y, x2, y2, color);
}

static uint32_t const *glyph(int size, char c)
{
    struct ui_font const *font = ui_font(size);
    int i = (unsigned char)c, extra = i - F_MU;
    i = extra >= 0 && extra <= F_INFINITY - F_MU ? 95 + extra :
        i >= 32 && i < 127 ? i - 32 : '?' - 32;
    return font->rows + font->height * i;
}

/* Letters have the same width, without the space on both sides */
static int letter_width(int size)
{
    return ui_font(size)->width - LETTERS;
}

static void letter(formula_t const *f, int size, char c, int x, int y)
{
    struct ui_font const *font = ui_font(size);
    uint32_t const *rows = glyph(size, c);
    y -= font->up + font->cap;
    if(size == UI_LARGE) x--;
    for(int dy = 0; dy < font->height; dy++)
        for(int dx = 0; dx < font->width; dx++)
            if(rows[dy] >> dx & 1) box(f, x + dx, y + dy, 1, 1, f->color);
}

/* Letters can go under the baseline */
static ui_size_t letter_size(int size, char c)
{
    struct ui_font const *font = ui_font(size);
    uint32_t const *rows = glyph(size, c);
    int first = 0, last = font->height - 1, base = font->up + font->cap;
    while(first < font->up && !rows[first]) first++;
    while(last >= base && !rows[last]) last--;
    return (ui_size_t){ letter_width(size), base - first, last + 1 - base };
}

/* Letters next to each other. Returns the size of all of them. */
static ui_size_t word(formula_t const *f, int size, char const *str, int x, int y,
    int paint)
{
    ui_size_t all = { -LETTERS, ui_font(size)->cap, 0 };
    for(; *str; str++)
    {
        if(paint) letter(f, size, *str, x + all.w + LETTERS, y);
        ui_size_t b = letter_size(size, *str);
        if(b.up > all.up) all.up = b.up;
        if(b.down > all.down) all.down = b.down;
        all.w += b.w + LETTERS;
    }
    return all;
}

static int is_sign(char c)
{
    return c == '+' || c == '-' || c == '*' || c == '/' || c == '<';
}

/* Signs are centered on the line of fractions */
static void sign(formula_t const *f, int size, char c, int x, int y)
{
    int n = letter_width(size), axis = y - ui_font(size)->cap / 2 - 1;
    int color = f->color, half = n / 2 - 1;
    if(c == '+' || c == '-' || c == '/') box(f, x, axis, n, THICK, color);
    if(c == '+') box(f, x + half, axis - half, THICK, n, color);
    if(c == '/')
    {
        box(f, x + half, axis - half - 1, 2, 2, color);
        box(f, x + half, axis + half + 1, 2, 2, color);
    }
    for(int i = 0; c == '*' && i < n - 1; i++)
    {
        box(f, x + i, axis - half + i, 2, 1, color);
        box(f, x + n - 2 - i, axis - half + i, 2, 1, color);
    }
    if(c == '<')
    {
        box(f, x, y - 2, n, THICK, color);
        for(int i = 0; i < n - 1; i++) box(f, x + i, y - 2 - i, 2, 1, color);
    }
}

static void pi(formula_t const *f, int size, int x, int y)
{
    int n = letter_width(size);
    box(f, x, y - n - 1, n, 2, f->color);
    box(f, x + 1, y - n + 1, 2, n - 1, f->color);
    box(f, x + n - 3, y - n + 1, 2, n - 1, f->color);
}

/* A bracket as high as what's in it. It's 5 pixels wide. */
static void bracket(formula_t const *f, int x, int top, int bottom, int right)
{
    for(int y = top; y < bottom; y++)
    {
        int i = y - top < bottom - 1 - y ? y - top : bottom - 1 - y;
        int d = i == 0 ? 3 : i == 1 ? 2 : i < 4 ? 1 : 0;
        box(f, x + (right ? 3 - d : d), y, THICK, 1, f->lines);
    }
}

static void root(formula_t const *f, int x, int y, int top, int bottom, int w)
{
    int h = bottom - top;
    for(int i = 0; i < 6; i++)
        box(f, x + (i + 1) / 2, y + bottom - 6 + i, THICK, 1, f->lines);
    for(int i = 0; i < h; i++)
        box(f, x + 4 + 3 * i / (h - 1), y + bottom - 1 - i, THICK, 1, f->lines);
    box(f, x + 7, y + top, w - 7, THICK, f->lines);
}

static void set_cursor(formula_t const *f, int x, int y, int h)
{
    *f->cursor = (ui_cursor_t){ x, y, 2, h };
}

/* Draw a part of the text, from [i] to [end], or only calculate its size.
   Nesting is limited by FORMULA_DEPTH and by [brackets]. */
static ui_size_t row(formula_t const *f, int i, int end, int size, int x, int y,
    int mode, int brackets)
{
    char const *text = f->text;
    int cap = ui_font(size)->cap, axis = -(cap / 2) - 1, left = x;
    int space = size == UI_LARGE ? 5 : 3, letters = letter_width(size);
    int previous = NOTHING, height = cap, n = 0;
    ui_size_t all = { 0, cap, 0 };

    if(i >= end && end)
    {
        /* Empty box, where something has to be typed */
        all.w = letters + 2;
        if(mode == PAINT)
        {
            box(f, x, y - cap, all.w, cap, f->color);
            box(f, x + 1, y - cap + 1, all.w - 2, cap - 2, WHITE);
        }
        if(mode == PLACE && f->place == i)
            set_cursor(f, x + all.w / 2 - 1, y - cap + 2, cap - 4);
        return all;
    }

    for(; i < end; i = n)
    {
        char c = text[i];
        ui_size_t b = { letters, cap, 0 }, a;
        int kind = LETTER, paint = mode == PAINT, last = 0, next = 0;
        static char const names[][4] = {
            "sin", "cos", "tan", "sin", "cos", "tan", "log", "ln" };

        n = i + 1;
        if(inside(c)) continue;
        if(c == '(' && brackets < 4) last = closing(text, i, end);
        /* The sign of a number is close to it */
        if(c == F_EXP10 || (is_sign(c) && (c != '-' || (previous != NOTHING
            && previous != SIGN && !(i && text[i - 1] == '('))))) kind = SIGN;
        else if(c == F_POWER) kind = POWER;
        else if(last || c == F_FRAC || c == F_ROOT || c == F_NROOT) kind = PART;

        int gap = previous == NOTHING ? 0 : kind == SIGN || previous == SIGN ?
            space : kind == PART || previous == PART || previous == POWER ?
            PARTS : LETTERS;
        if(kind == POWER && previous != NOTHING) gap = LETTERS;
        if(mode == PLACE && f->place == i)
            set_cursor(f, previous ? x + (gap - 2) / 2 : x - 2, y - cap - 1, cap + 2);
        x += gap;

        if(opens(c)) last = ui_formula_end(text, i, &next), n = last + 1;
        else if(last) n = last + 1;

        if(c == F_FRAC)
        {
            a = row(f, i + 1, next - 1, size, 0, 0, MEASURE, brackets);
            b = row(f, next, last, size, 0, 0, MEASURE, brackets);
            int w = (a.w > b.w ? a.w : b.w) + 6;
            int above = axis - LINES - a.down, below = axis + THICK + LINES + b.up;
            if(mode)
            {
                row(f, i + 1, next - 1, size, x + (w - a.w) / 2, y + above, mode,
                    brackets);
                row(f, next, last, size, x + (w - b.w) / 2, y + below, mode,
                    brackets);
            }
            if(paint) box(f, x, y + axis, w, THICK, f->lines);
            b = (ui_size_t){ w, a.up - above, below + b.down };
        }
        else if(c == F_ROOT)
        {
            b = row(f, i + 1, last, size, x + 11, y, mode, brackets);
            b.w += 11 + LINES;
            b.up += LINES + THICK;
            if(paint) root(f, x, y, -b.up, b.down, b.w);
        }
        else if(c == F_NROOT)
        {
            /* The index is over the left end of the root */
            a = row(f, i + 1, next - 1, UI_SMALL, 0, 0, MEASURE, brackets);
            b = row(f, next, last, size, 0, 0, MEASURE, brackets);
            int start = a.w > 2 ? a.w - 2 : 0, base = b.down - 6 - LINES - a.down;
            if(mode)
            {
                row(f, i + 1, next - 1, UI_SMALL, x, y + base, mode, brackets);
                row(f, next, last, size, x + start + 11, y, mode, brackets);
            }
            b.w += 11 + LINES;
            b.up += LINES + THICK;
            if(paint) root(f, x + start, y, -b.up, b.down, b.w);
            b.w += start;
            if(a.up - base > b.up) b.up = a.up - base;
        }
        else if(c == '(' && last)
        {
            b = row(f, i + 1, last, size, x + 5 + PARTS, y, mode, brackets + 1);
            b.w += 2 * (5 + PARTS);
            b.up++;
            b.down++;
            if(paint)
            {
                bracket(f, x, y - b.up, y + b.down, 0);
                bracket(f, x + b.w - 5, y - b.up, y + b.down, 1);
            }
        }
        else if(c == F_POWER || c == F_EXP10 || c == F_EXP)
        {
            int before = 0;
            if(c == F_POWER && !previous) height = cap;
            if(c != F_POWER) height = cap;
            if(c == F_EXP)
            {
                if(paint) letter(f, size, 'e', x, y);
                before = letters + LETTERS;
            }
            if(c == F_EXP10)
            {
                int ten = x + letters + space;
                if(paint)
                {
                    sign(f, size, '*', x, y);
                    letter(f, size, '1', ten, y);
                    letter(f, size, '0', ten + letters + LETTERS, y);
                }
                before = ten - x + 2 * (letters + LETTERS);
            }
            a = row(f, i + 1, last, UI_SMALL, 0, 0, MEASURE, brackets);
            /* The bottom is a bit lower than the top of the base */
            int raised = height - (cap + 1) / 2 + a.down;
            if(mode) row(f, i + 1, last, UI_SMALL, x + before, y - raised, mode,
                brackets);
            b.w = before + a.w;
            b.up = raised + a.up;
        }
        else if(kind == SIGN)
        {
            if(paint) sign(f, size, c, x, y);
        }
        else if(c == F_PI)
        {
            if(paint) pi(f, size, x, y);
        }
        else if(c >= F_SIN && c <= F_LN)
        {
            b = word(f, size, names[c - F_SIN], x, y, paint);
            if(c >= F_ASIN && c <= F_ATAN)
            {
                int raised = y - cap + (cap + 1) / 2;
                int w = letter_width(UI_SMALL) + LETTERS;
                if(paint)
                {
                    sign(f, UI_SMALL, '-', x + b.w + LETTERS, raised);
                    letter(f, UI_SMALL, '1', x + b.w + LETTERS + w, raised);
                }
                b.w += 2 * w;
                b.up = y - raised + ui_font(UI_SMALL)->cap;
            }
        }
        else if(constant(c))
        {
            ui_constant_t const *k = constant(c);
            b = word(f, size, k->symbol, x, y, paint);
            if(k->index[0])
            {
                a = word(f, UI_SMALL, k->index, x + b.w + LETTERS, y + 3, paint);
                b.w += a.w + LETTERS;
                if(a.down + 3 > b.down) b.down = a.down + 3;
            }
        }
        else
        {
            b = letter_size(size, c);
            if(paint)
            {
                if(c == '-') sign(f, size, c, x, y);
                else letter(f, size, c, x, y);
            }
        }

        x += b.w;
        previous = kind == SIGN && c == F_EXP10 ? POWER : c == F_EXP ? POWER : kind;
        height = b.up > cap || previous != LETTER ? b.up : cap;
        if(b.up > all.up) all.up = b.up;
        if(b.down > all.down) all.down = b.down;
    }
    if(mode == PLACE && f->place == end)
        set_cursor(f, previous ? x + 2 : x - 2, y - cap - 1, cap + 2);
    all.w = x - left;
    return all;
}

ui_size_t ui_formula_size(char const *text, int place, ui_cursor_t *cursor)
{
    formula_t f = { .text = text, .place = place, .cursor = cursor };
    int len = strlen(text);
    if(!len && cursor)
    {
        int cap = ui_font(UI_LARGE)->cap;
        set_cursor(&f, 0, -cap - 1, cap + 2);
    }
    return row(&f, 0, len, UI_LARGE, 0, 0, cursor && len ? PLACE : MEASURE, 0);
}

void ui_formula_draw(char const *text, int x, int y, int color, int lines,
    ui_area_t const *area)
{
    formula_t f = { .text = text, .color = color, .lines = lines, .area = area };
    row(&f, 0, strlen(text), UI_LARGE, x, y, PAINT, 0);
}

/* ---- text ---- */

int ui_formula_read(char *formula, int max, char const *text, int len)
{
    int n = 0;
    for(int i = 0; i < len; i++)
    {
        int k = i + 1, minus = 0;
        if(n + 8 > max) return -1;
        if(text[i] == 'e' && i && is_digit(text[i - 1]))
        {
            if(k < len && (text[k] == '+' || text[k] == '-'))
                minus = text[k++] == '-';
            int first = k;
            while(k < len && text[k] >= '0' && text[k] <= '9') k++;
            if(k > first)
            {
                formula[n++] = F_EXP10;
                if(minus) formula[n++] = '-';
                while(first < k - 1 && text[first] == '0') first++;
                if(n + k - first + 2 > max) return -1;
                while(first < k) formula[n++] = text[first++];
                formula[n++] = F_END;
                i = k - 1;
                continue;
            }
        }
        /* The bytes of other letters are for constants here */
        if(!inside(text[i]) && (unsigned char)text[i] >= ' ')
            formula[n++] = (unsigned char)text[i] < 127 ? text[i] : '?';
    }
    formula[n] = 0;
    return n;
}

/* Text that's being written. It stops at [max]. */
typedef struct { char *text; int len, max; } output_t;

static void put(output_t *o, char const *str)
{
    for(; *str; str++)
    {
        if(o->len < o->max - 1) o->text[o->len] = *str;
        o->len++;
    }
}

static void put_before(output_t *o, int i)
{
    if(o->len < o->max - 1) memmove(o->text + i + 1, o->text + i, o->len - i);
    o->text[i] = '(';
    o->len++;
}

/* Is it only a number? */
static int is_number(char const *s, char const *end)
{
    if(s < end && *s == '-') s++;
    char const *start = s;
    while(s < end && is_digit(*s)) s++;
    if(s == start) return 0;
    if(s < end && *s == 'e')
    {
        s++;
        if(s < end && *s == '-') s++;
        while(s < end && *s >= '0' && *s <= '9') s++;
    }
    return s == end;
}

int ui_formula_write(char *text, int max, char const *s, char prefix)
{
    static char const names[][5] = { "pi", "sin", "cos", "tan", "asin", "acos",
        "atan", "log", "ln" };
    output_t o = { text, 0, max };
    char stack[FORMULA_DEPTH + 1];
    int depth = 0, number = -1;

    for(int i = 0; s[i]; i++)
    {
        char c = s[i], str[2] = { c, 0 };
        /* Constants are the longest */
        if(o.len + 24 > max) return -1;
        if(is_digit(c)) { if(number < 0) number = o.len; }
        else if(c != F_EXP10) number = -1;

        if(c == F_EXP10)
        {
            int end = ui_formula_end(s, i, NULL), k = i + 1;
            /* 5e6 is read as one number, so it's more precise */
            if(s[k] == '-') k++;
            int first = k;
            while(s[k] >= '0' && s[k] <= '9') k++;
            if(number < 0) number = o.len, put(&o, "1");
            if(k > first && k == end)
            {
                put(&o, "e");
                if(o.len + end - i + 24 > max) return -1;
                for(k = i + 1; k < end; k++) str[0] = s[k], put(&o, str);
                i = end;
                number = -1;
                continue;
            }
            put_before(&o, number);
            put(&o, "*10^(");
            number = -1;
        }
        if(c >= F_PI && c <= F_LN)
        {
            if(o.len && is_letter(text[o.len - 1])) put(&o, " ");
            put(&o, names[c - F_PI]);
            put(&o, " ");
        }
        else if(opens(c))
        {
            if(depth > FORMULA_DEPTH) return -1;
            stack[depth++] = c;
            if((c == F_ROOT || c == F_EXP) && o.len && is_letter(text[o.len - 1]))
                put(&o, " ");
            put(&o, c == F_FRAC || c == F_NROOT ? "((" : c == F_ROOT ? "sqrt(" : c == F_POWER ?
                "^(" : c == F_EXP ? "exp(" : "");
        }
        else if(c == F_NEXT)
            put(&o, depth && stack[depth - 1] == F_NROOT ? ")root(" : ")/(");
        else if(constant(c))
        {
            put(&o, "(");
            put(&o, constant(c)->value);
            put(&o, ")");
        }
        else if(c == F_END)
        {
            char kind = depth ? stack[--depth] : F_ROOT;
            put(&o, kind == F_FRAC || kind == F_NROOT || kind == F_EXP10
                ? "))" : ")");
        }
        else put(&o, str);
    }
    if(o.len + 8 > max) return -1;
    if(prefix && o.len)
    {
        char multiply[] = ")*1?", *end = multiply + 3;
        int single = is_number(text, text + o.len);
        *end = prefix;
        if(!single) put_before(&o, 0);
        put(&o, single ? end : multiply);
    }
    text[o.len] = 0;
    return o.len;
}
