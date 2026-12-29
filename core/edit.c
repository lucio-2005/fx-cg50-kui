#include "core/edit.h"
#include <string.h>

/* What the keys type, from the row of X,theta,T down to the row of 0. The
   letters are the ones written on the keys. */
static char const plain[6][7] = {
    "x\0\0\0\0\0", "/\0(),\0", "789\0\0\0", "456*/\0", "123+-\0", "0.e-\0\0" };
static char const alpha[6][7] = {
    "ABCDEF", "GHIJKL", "MNO\0\0\0", "PQRST\0", "UVWXY\0", "Z \":\0\0" };
static char const shifted[6][7] = {
    "\0\0\0\0\0\0", "\0\0\0\0\0\0", "\0\0\0\0\0\0", "\0\0\0{}\0", "\0\0\0[]\0",
    "i=\0\0\0\0" };

/* 8 on each line */
#define SYMBOLS 32
static char const symbols[] = "!\"#$%&'()*+,-./:;<=>?@[\\]^_`{|}~";

/* Bytes after the first one of a letter, in UTF-8 */
static int inside(char c)
{
    return ((unsigned char)c & 0xc0) == 0x80;
}

int ui_edit_start(ui_edit_t *e, char const *text, int len, int kind)
{
    if(len > UI_TEXT) return 0;
    memcpy(e->text, text, len);
    e->text[len] = 0;
    e->len = e->cursor = len;
    e->kind = kind;
    e->shift = e->alpha = e->symbols = e->modified = 0;
    return 1;
}

void ui_edit_unit(ui_edit_t *e, char const *unit)
{
    int n = 0;
    for(; n < 8 && unit[n]; n++) e->unit[n] = unit[n];
    e->unit[n] = 0;
}

static void insert(ui_edit_t *e, char c)
{
    if(e->len >= UI_TEXT) return;
    memmove(e->text + e->cursor + 1, e->text + e->cursor,
        e->len - e->cursor + 1);
    e->text[e->cursor++] = c;
    e->len++;
    e->modified = 1;
}

static void delete(ui_edit_t *e)
{
    int start = e->cursor;
    if(!start) return;
    do start--; while(start && inside(e->text[start]));
    memmove(e->text + start, e->text + e->cursor, e->len - e->cursor + 1);
    e->len -= e->cursor - start;
    e->cursor = start;
    e->modified = 1;
}

/* Character of a key, or 0 */
static char character(ui_edit_t const *e, int key)
{
    int row = 6 - (key >> 4), column = (key & 15) - 1;
    char c;

    if(key == PORT_KEY_POWER && !e->shift && !e->alpha) return '^';
    if(key == PORT_KEY_SQUARE && !e->shift && e->alpha)
        return e->lower ? 'r' : 'R';
    if(row < 0 || row > 5 || column < 0 || column > 5) return 0;
    if(e->shift) return shifted[row][column];
    if(!e->alpha) return plain[row][column];
    c = alpha[row][column];
    return e->lower && c >= 'A' && c <= 'Z' ? c + 32 : c;
}

static void insert_text(ui_edit_t *e, char const *text)
{
    while(*text) insert(e, *text++);
}

/* The prefixes that the F-keys go through. The space is for no prefix. */
#define PREFIXES 8
static char const prefixes[] = "pnum kMG";

static int is_digit(char c)
{
    return (c >= '0' && c <= '9') || c == '.';
}

static int is_letter(char c)
{
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}

/* Position in [prefixes] of a letter after a number, or -1 */
static int prefix_at(ui_edit_t const *e, int i)
{
    char const *p = e->text[i] ? strchr(prefixes, e->text[i]) : NULL;
    if(!p || *p == ' ' || !i || !is_digit(e->text[i - 1])) return -1;
    /* Not in a word, such as 2pi */
    char next = e->text[i + 1];
    if(is_letter(next) && next != 'j' && next != 'i') return -1;
    if(next == 'i' && e->text[i] == 'p') return -1;
    return p - prefixes;
}

/* Find the prefix of the number at the cursor. Returns -1 if there's no number,
   and otherwise its position in [prefixes]. *place is where it is or would be. */
static int find_prefix(ui_edit_t const *e, int *place)
{
    int i = e->cursor;
    if(i && prefix_at(e, i - 1) >= 0)
    {
        *place = i - 1;
        return prefix_at(e, i - 1);
    }
    if(!is_digit(e->text[i]) && !(i && is_digit(e->text[i - 1]))) return -1;

    /* 4k7 */
    int start = i;
    while(start && is_digit(e->text[start - 1])) start--;
    if(start && prefix_at(e, start - 1) >= 0)
    {
        *place = start - 1;
        return prefix_at(e, start - 1);
    }
    while(is_digit(e->text[i])) i++;
    *place = i;
    return prefix_at(e, i) >= 0 ? prefix_at(e, i) : 4;
}

/* These don't have prefixes */
static int has_prefixes(ui_edit_t const *e)
{
    return strcmp(e->unit, "dB") && strcmp(e->unit, "deg")
        && strcmp(e->unit, "%");
}

/* Change the prefix of the number at the cursor, to a smaller or larger one */
static void change_prefix(ui_edit_t *e, int direction)
{
    int place, old = find_prefix(e, &place), cursor = e->cursor;
    if(old < 0) return;
    char next = prefixes[(old + direction + PREFIXES) % PREFIXES];

    if(old != 4)
    {
        e->cursor = place + 1;
        delete(e);
        if(cursor > place) cursor--;
    }
    if(next != ' ' && e->len < UI_TEXT)
    {
        e->cursor = place;
        insert(e, next);
        if(cursor >= place) cursor++;
    }
    e->cursor = cursor;
}

/* What the keys type in calculations, where it's different */
static int number_key(ui_edit_t *e, int key)
{
    static struct { uint8_t key; char plain[6], shifted[6]; } const keys[] = {
        { PORT_KEY_XOT, "", "<" },
        { PORT_KEY_LOG, "log(", "10^(" },
        { PORT_KEY_LN, "ln(", "exp(" },
        { PORT_KEY_SIN, "sin(", "asin(" },
        { PORT_KEY_COS, "cos(", "acos(" },
        { PORT_KEY_TAN, "tan(", "atan(" },
        { PORT_KEY_SQUARE, "^2", "sqrt(" },
        { PORT_KEY_EXP, "e", "pi" },
    };
    if(key == PORT_KEY_F1 || key == PORT_KEY_F2)
    {
        if(has_prefixes(e)) change_prefix(e, key == PORT_KEY_F1 ? -1 : 1);
        return 1;
    }
    for(int i = 0; i < (int)(sizeof keys / sizeof *keys); i++)
    {
        if(key != keys[i].key) continue;
        insert_text(e, e->shift ? keys[i].shifted : keys[i].plain);
        e->shift = 0;
        return 1;
    }
    return 0;
}

static int symbol_key(ui_edit_t *e, int key)
{
    int s = e->symbol;
    if(key == PORT_KEY_RIGHT) s++;
    if(key == PORT_KEY_LEFT) s--;
    if(key == PORT_KEY_DOWN) s += 8;
    if(key == PORT_KEY_UP) s -= 8;
    e->symbol = s & (SYMBOLS - 1);
    if(key == PORT_KEY_EXE) insert(e, symbols[e->symbol]);
    if(key == PORT_KEY_EXE || key == PORT_KEY_EXIT || key == PORT_KEY_F6)
        e->symbols = 0;
    return 1;
}

int ui_edit_key(ui_edit_t *e, int key)
{
    if(e->symbols) return symbol_key(e, key);

    if(key == PORT_KEY_LEFT || key == PORT_KEY_RIGHT)
    {
        /* With SHIFT: start or end */
        int step = key == PORT_KEY_LEFT ? -1 : 1;
        int end = key == PORT_KEY_LEFT ? 0 : e->len;
        int all = e->shift;
        e->shift = 0;
        while(e->cursor != end)
        {
            e->cursor += step;
            if(!all && !inside(e->text[e->cursor])) break;
        }
        return 1;
    }
    if(key == PORT_KEY_DEL)
    {
        delete(e);
        return 1;
    }

    if(e->kind == UI_EDIT_INT || e->kind == UI_EDIT_DECIMAL)
    {
        char c = character(e, key);
        if(!c || !strchr(e->kind == UI_EDIT_INT ? "0123456789+-" :
            "0123456789+-.e", c)) return 0;
        insert(e, c);
        return 1;
    }

    if(key == PORT_KEY_SHIFT)
    {
        e->shift = !e->shift;
        if(e->alpha == 1) e->alpha = 0;
        return 1;
    }
    if(key == PORT_KEY_ALPHA)
    {
        /* SHIFT and ALPHA lock it, and ALPHA again unlocks it */
        e->alpha = e->shift ? 2 : !e->alpha;
        e->shift = 0;
        return 1;
    }
    if(e->kind == UI_EDIT_NUMBER && !e->alpha && number_key(e, key)) return 1;
    if(e->kind == UI_EDIT_NUMBER && key >= PORT_KEY_F1 && key <= PORT_KEY_F6)
        return e->alpha ? number_key(e, key) : 0;
    if(key == PORT_KEY_F5)
    {
        e->lower = !e->lower;
        return 1;
    }
    if(key == PORT_KEY_F6)
    {
        e->symbols = 1;
        return 1;
    }
    char c = character(e, key);
    if(!c) return 0;
    insert(e, c);
    e->shift = 0;
    if(e->alpha == 1) e->alpha = 0;
    return 1;
}

void ui_edit_draw(ui_edit_t const *e, int x, int y, int letters)
{
    char part[64];
    int step = ui_text_width(UI_LARGE, "ab") - ui_text_width(UI_LARGE, "a");
    int before = 0, first = 0, n = 0;

    if(e->kind == UI_EDIT_NUMBER && e->unit[0])
    {
        /* The unit is already there, so it doesn't have to be typed */
        int unit = strlen(e->unit);
        letters -= unit + 1;
        ui_text(UI_LARGE, x + step * (letters + 1), y, 0, UI_GRAY, e->unit);
    }
    /* One place is for the cursor at the end of the text */
    letters--;
    for(int i = 0; i < e->cursor; i++) before += !inside(e->text[i]);
    for(int skip = before - letters; skip > 0; skip--)
        do first++; while(inside(e->text[first]));
    if(before > letters) before = letters;

    for(int i = first; e->text[i] && n < letters && n < 63; i++)
        if(!inside(e->text[i])) part[n++] = e->text[i];
    part[n] = 0;
    ui_text(UI_LARGE, x, y, 0, BLACK, part);
    x += step * before - 1;
    ui_box(x - 1, y - 3, x, y + 13, RGB(0, 1, 26));
}

static char const *prefix_label(ui_edit_t const *e, int i, char *label)
{
    char *s = label;
    i = (i + PREFIXES) % PREFIXES;
    if(prefixes[i] != ' ') *s++ = prefixes[i];
    for(int k = 0; e->unit[k]; k++) *s++ = e->unit[k];
    if(s == label) *s++ = '1';
    *s = 0;
    return label;
}

void ui_edit_extras(ui_edit_t const *e)
{
    static char const labels[][8] = { "A<>a", ">CHAR" };
    char const *fkeys[6] = { 0 };

    if(e->kind == UI_EDIT_INT || e->kind == UI_EDIT_DECIMAL) return;
    char smaller[12], larger[12];
    if(e->kind == UI_EDIT_TEXT)
    {
        fkeys[4] = labels[0];
        fkeys[5] = labels[1];
    }
    else if(has_prefixes(e))
    {
        /* What the number gets: nF and uF, for example */
        int place, now = find_prefix(e, &place);
        if(now >= 0)
        {
            fkeys[0] = prefix_label(e, now - 1, smaller);
            fkeys[1] = prefix_label(e, now + 1, larger);
        }
    }
    ui_fkeys(fkeys);

    /* Filled if it's locked */
    char tag[2] = { e->shift ? 'S' : e->lower ? 'a' : 'A', 0 };
    if(e->shift || e->alpha)
    {
        int full = !e->shift && e->alpha == 2;
        ui_box(362, 0, 383, 20, WHITE);
        ui_box(364, 3, 379, 18, BLACK);
        if(!full) ui_box(366, 5, 377, 16, WHITE);
        ui_text(UI_SMALL, 368, 6, 0, full ? WHITE : BLACK, tag);
    }

    if(!e->symbols) return;
    ui_window(92, 60, 291, 163);
    for(int i = 0; i < SYMBOLS; i++)
    {
        int x = 96 + 24 * (i % 8), y = 64 + 24 * (i / 8);
        char str[2] = { symbols[i], 0 };
        if(i == e->symbol) ui_box(x, y, x + 23, y + 23, BLACK);
        ui_text(UI_LARGE, x + 12, y + 6, 1, i == e->symbol ? WHITE : BLACK, str);
    }
}
