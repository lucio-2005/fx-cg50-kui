#include "core/edit.h"
#include "core/formula.h"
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

/* The prefixes that F5 and F6 go through. The space is for no prefix. */
#define PREFIXES 8
#define NO_PREFIX 4
static char const prefixes[] = "pnum kMG";

static int is_digit(char c)
{
    return (c >= '0' && c <= '9') || c == '.';
}

/* Separate the prefix of a number, such as 4.7k. Prefixes inside of longer
   calculations stay there. */
static void read_prefix(ui_edit_t *e)
{
    int i = 0, last = e->len - 1;
    if(last < 1 || !is_digit(e->text[last - 1])) return;
    for(i = e->text[0] == '-'; i < last; i++)
        if(!is_digit(e->text[i])) return;
    for(i = 0; i < PREFIXES; i++)
    {
        if(i == NO_PREFIX || prefixes[i] != e->text[last]) continue;
        e->prefix = i;
        e->text[--e->len] = 0;
    }
}

int ui_edit_start(ui_edit_t *e, char const *text, int len, int kind)
{
    e->prefix = NO_PREFIX;
    if(kind == UI_EDIT_NUMBER)
    {
        len = ui_formula_read(e->text, sizeof e->text, text, len);
        if(len < 0) return 0;
        e->len = len;
        if(e->prefixes) read_prefix(e);
    }
    else
    {
        if(len > UI_TEXT) return 0;
        memcpy(e->text, text, len);
        e->text[len] = 0;
        e->len = len;
    }
    e->cursor = e->len;
    e->kind = kind;
    e->shift = e->alpha = e->symbols = e->modified = 0;
    return 1;
}

void ui_edit_unit(ui_edit_t *e, char const *unit, int with_prefixes)
{
    int n = 0;
    for(; n < 8 && unit[n]; n++) e->unit[n] = unit[n];
    e->unit[n] = 0;
    /* These don't have prefixes */
    e->prefixes = with_prefixes && strcmp(e->unit, "dB") && strcmp(e->unit, "deg")
        && strcmp(e->unit, "%");
}

int ui_edit_calculation(ui_edit_t const *e, char *text, int max)
{
    return ui_formula_write(text, max, e->text,
        e->prefix == NO_PREFIX ? 0 : prefixes[e->prefix]);
}

int ui_edit_empty(ui_edit_t *e)
{
    for(int i = 0; i < e->len; i++)
    {
        char c = e->text[i], next = e->text[i + 1];
        if((c == F_NEXT || (c >= F_FRAC && c <= F_NROOT))
            && (next == F_NEXT || next == F_END))
        {
            e->cursor = i + 1;
            return 1;
        }
    }
    return 0;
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

/* Delete one byte somewhere else */
static void delete_at(ui_edit_t *e, int i)
{
    int cursor = e->cursor;
    e->cursor = i + 1;
    delete(e);
    e->cursor = cursor > i ? cursor - 1 : cursor;
}

static void insert_at(ui_edit_t *e, int i, char c)
{
    int cursor = e->cursor, len = e->len;
    e->cursor = i;
    insert(e, c);
    e->cursor = cursor + (cursor >= i && e->len > len);
}

/* ---- formulas ---- */

/* DEL in a formula. Structures are only deleted when one of their parts is
   empty, and what's in the other one stays. */
static void delete_part(ui_edit_t *e)
{
    int i = e->cursor - 1;
    if(i < 0) return;
    char c = e->text[i];
    if(c == F_END) e->cursor--;
    else if(c == F_NEXT || (c >= F_FRAC && c <= F_NROOT))
    {
        char after = e->text[i + 1];
        if(after != F_NEXT && after != F_END)
        {
            e->cursor--;
            return;
        }
        int next = 0, start = i;
        if(c == F_NEXT) start = ui_formula_start(e->text, i + 1);
        int end = ui_formula_end(e->text, start, &next);
        delete_at(e, end);
        if(next) delete_at(e, next - 1);
        delete_at(e, start);
    }
    else delete(e);
}

/* The bracket that opens the one at [i], or -1 */
static int opening(char const *text, int i)
{
    int depth = 0;
    for(; i >= 0; i--)
    {
        char c = text[i];
        if(c == F_END) i = ui_formula_start(text, i);
        else if(c == F_NEXT || (c >= F_FRAC && c <= F_NROOT)) return -1;
        else if(c == ')') depth++;
        else if(c == '(' && !--depth) return i;
    }
    return -1;
}

/* Start of the number, structure or brackets before [i]. It's negative for the
   exponent of a power, as its base is before it. */
static int before(char const *text, int i)
{
    if(!i) return 0;
    char c = text[i - 1];
    if(c == F_END)
    {
        i = ui_formula_start(text, i - 1);
        /* With the base of a power */
        return text[i] == F_POWER || text[i] == F_EXP10 ? -i : i;
    }
    if(c == ')')
    {
        int k = opening(text, i - 1);
        if(k < 0) return i;
        return k && text[k - 1] >= F_SIN && text[k - 1] <= F_LN ? k - 1 : k;
    }
    if(is_digit(c))
    {
        while(i && is_digit(text[i - 1])) i--;
        return i;
    }
    if(c == F_NEXT || (c >= F_FRAC && c <= F_NROOT) || strchr("+-*/<(,=", c))
        return i;
    return i - 1;
}

static int term_start(char const *text, int i, int power)
{
    /* All of a product without signs, or only the base of a power */
    while(i)
    {
        int k = before(text, i);
        if(k == i) break;
        int more = k < 0;
        i = more ? -k : k;
        if(power && !more) break;
    }
    return i;
}

/* Structures inside of each other at the deepest place */
static int depth(char const *text)
{
    int now = 0, most = 0;
    for(; *text; text++)
    {
        if(*text >= F_FRAC && *text <= F_NROOT && ++now > most) most = now;
        if(*text == F_END) now--;
    }
    return most;
}

/* Type a structure with [content] in its first part. The cursor goes there, or
   after the structure if there's something in it. */
static void insert_part(ui_edit_t *e, char kind, char const *content)
{
    int len = strlen(content);
    if(e->len + len + 8 > UI_TEXT) return;

    if(kind == F_POWER && e->cursor && e->text[e->cursor - 1] == F_END)
    {
        /* A power of a power needs brackets */
        char c = e->text[ui_formula_start(e->text, e->cursor - 1)];
        if(c == F_POWER || c == F_EXP10 || c == F_EXP)
        {
            insert_at(e, term_start(e->text, e->cursor, 1), '(');
            insert(e, ')');
        }
    }
    int start = kind == F_FRAC ? term_start(e->text, e->cursor, 0) : e->cursor;
    int filled = start < e->cursor;
    insert_at(e, start, kind);
    if(kind == F_FRAC || kind == F_NROOT) insert(e, F_NEXT);
    for(; *content; content++) insert(e, *content);
    insert(e, F_END);
    if(!len) e->cursor -= kind == F_NROOT || (kind == F_FRAC && !filled) ? 2 : 1;
}

/* Go to the other part of a fraction or root, or of one around it. Returns 0 if there's
   none in that direction. */
static int move_vertical(ui_edit_t *e, int key)
{
    int level = 0, next = 0;
    for(int i = e->cursor - 1; i >= 0; i--)
    {
        char c = e->text[i];
        if(c == F_END) level++;
        else if(c == F_NEXT && !level) next = i;
        else if(c < F_FRAC || c > F_NROOT) continue;
        else if(level) level--;
        else
        {
            /* The cursor is in this one */
            if((c == F_FRAC || c == F_NROOT) && !next == (key == PORT_KEY_DOWN))
            {
                e->cursor = next ? next : ui_formula_end(e->text, i, NULL);
                return 1;
            }
            next = 0;
        }
    }
    return 0;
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

/* What the keys type in formulas, where it's different */
static int formula_key(ui_edit_t *e, int key)
{
    static struct { uint8_t key; char plain, shifted; } const keys[] = {
        { PORT_KEY_XOT, 0, '<' },
        { PORT_KEY_LOG, F_LOG, 0 },
        { PORT_KEY_LN, F_LN, F_EXP },
        { PORT_KEY_SIN, F_SIN, F_ASIN },
        { PORT_KEY_COS, F_COS, F_ACOS },
        { PORT_KEY_TAN, F_TAN, F_ATAN },
        { PORT_KEY_FRAC, F_FRAC, F_FRAC },
        { PORT_KEY_POWER, F_POWER, F_NROOT },
        { PORT_KEY_SQUARE, 0, F_ROOT },
        { PORT_KEY_EXP, 0, F_PI },
    };
    int shift = e->shift;
    char last = e->cursor ? e->text[e->cursor - 1] : 0;

    if((key == PORT_KEY_EXP && !shift) || (key == PORT_KEY_LOG && shift))
    {
        /* Part of the number before it, or a power of 10 */
        e->shift = 0;
        if(key == PORT_KEY_EXP && is_digit(last))
        {
            insert_part(e, F_EXP10, "");
            return 1;
        }
        if(before(e->text, e->cursor) != e->cursor) insert(e, '*');
        insert(e, '1');
        insert(e, '0');
        insert_part(e, F_POWER, "");
        return 1;
    }
    if((key == PORT_KEY_SQUARE && !shift) || (key == PORT_KEY_RIGHTP && shift))
    {
        e->shift = 0;
        insert_part(e, F_POWER, key == PORT_KEY_SQUARE ? "2" : "-1");
        return 1;
    }
    if(key == PORT_KEY_LEFTP && shift)
    {
        int len = e->len;
        e->shift = 0;
        insert_part(e, F_NROOT, "");
        if(e->len == len) return 1;
        insert(e, '3');
        e->cursor++;
        return 1;
    }
    for(int i = 0; i < (int)(sizeof keys / sizeof *keys); i++)
    {
        if(key != keys[i].key) continue;
        char c = shift ? keys[i].shifted : keys[i].plain;
        e->shift = 0;
        if(c >= F_FRAC && c <= F_NROOT) insert_part(e, c, "");
        else if(c) insert(e, c);
        if(c >= F_SIN && c <= F_LN) insert(e, '(');
        return 1;
    }
    return 0;
}

/* Lists over the screen, in e->symbols */
enum { CLOSED, CHARACTERS, CONSTANTS };
#define CONSTANT_ROWS 5

static int constant_key(ui_edit_t *e, int key)
{
    int count, i = e->constant;
    ui_formula_constant(&count);
    if(key == PORT_KEY_UP) i = i ? i - 1 : count - 1;
    if(key == PORT_KEY_DOWN) i = i < count - 1 ? i + 1 : 0;
    if(key == PORT_KEY_LEFT) i = i > CONSTANT_ROWS ? i - CONSTANT_ROWS : 0;
    if(key == PORT_KEY_RIGHT)
        i = i + CONSTANT_ROWS < count ? i + CONSTANT_ROWS : count - 1;
    e->constant = i;
    if(key == PORT_KEY_EXE) insert(e, F_CONSTANT + i);
    if(key == PORT_KEY_EXE || key == PORT_KEY_EXIT || key == PORT_KEY_F1
        || key == PORT_KEY_OPTN) e->symbols = CLOSED;
    return 1;
}

static int symbol_key(ui_edit_t *e, int key)
{
    if(e->symbols == CONSTANTS) return constant_key(e, key);
    int s = e->symbol;
    if(key == PORT_KEY_RIGHT) s++;
    if(key == PORT_KEY_LEFT) s--;
    if(key == PORT_KEY_DOWN) s += 8;
    if(key == PORT_KEY_UP) s -= 8;
    e->symbol = s & (SYMBOLS - 1);
    if(key == PORT_KEY_EXE) insert(e, symbols[e->symbol]);
    if(key == PORT_KEY_EXE || key == PORT_KEY_EXIT || key == PORT_KEY_F6)
        e->symbols = CLOSED;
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
        if(e->kind == UI_EDIT_NUMBER) delete_part(e);
        else delete(e);
        return 1;
    }

    if(e->kind == UI_EDIT_INT)
    {
        char c = character(e, key);
        if(!c || !strchr("0123456789+-", c)) return 0;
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
    if(e->kind == UI_EDIT_NUMBER)
    {
        if(key == PORT_KEY_UP || key == PORT_KEY_DOWN)
            return move_vertical(e, key);
        if(e->prefixes && (key == PORT_KEY_F5 || key == PORT_KEY_F6))
        {
            e->prefix = (e->prefix + (key == PORT_KEY_F5 ? PREFIXES - 1 : 1))
                % PREFIXES;
            e->modified = 1;
            return 1;
        }
        int count;
        if((key == PORT_KEY_F1 || key == PORT_KEY_OPTN)
            && ui_formula_constant(&count))
        {
            e->symbols = CONSTANTS;
            e->shift = e->alpha = 0;
            return 1;
        }
        if(key >= PORT_KEY_F1 && key <= PORT_KEY_F6) return 0;
        /* Too many structures inside of each other would fill the stack */
        ui_edit_t old = *e;
        if(!e->alpha && formula_key(e, key))
        {
            if(depth(e->text) > FORMULA_DEPTH) *e = old;
            return 1;
        }
    }
    if(key == PORT_KEY_F5)
    {
        e->lower = !e->lower;
        return 1;
    }
    if(key == PORT_KEY_F6)
    {
        e->symbols = CHARACTERS;
        return 1;
    }
    char c = character(e, key);
    if(!c) return 0;
    insert(e, c);
    e->shift = 0;
    if(e->alpha == 1) e->alpha = 0;
    return 1;
}

#define CAP 13                  /* height of the capital letters */
#define CURSOR RGB(0, 1, 26)

int ui_edit_height(ui_edit_t const *e)
{
    if(e->kind != UI_EDIT_NUMBER) return UI_FIELD;
    ui_size_t size = ui_formula_size(e->text, 0, NULL);
    if(size.up <= CAP && size.down <= 1) return UI_FIELD;

    /* 4 pixels on both sides, and 2 for the border. The label, the unit and the
       formula are on the same line, if that doesn't need much more space. */
    int least = size.up + size.down + 12;
    int up = 2 * size.up - CAP, down = 2 * size.down + CAP;
    int h = (up > down ? up : down) + 12;
    if(h > least + 8) h = least | 1;
    return h > UI_FIELD_MAX ? UI_FIELD_MAX : h < UI_FIELD ? UI_FIELD : h;
}

/* The end of the text that fits, with the cursor */
static void draw_text(ui_edit_t const *e, int x, int y, int letters)
{
    char part[64];
    int step = ui_text_width(UI_LARGE, "ab") - ui_text_width(UI_LARGE, "a");
    int before = 0, first = 0, n = 0;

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
    /* Between two letters */
    x += step * before;
    ui_box(x - 1, y - 1, x, y + CAP, CURSOR);
}

void ui_edit_draw(ui_edit_t const *e, int x1, int y1, int x2, int y2)
{
    int middle = (y1 + y2 + 1 - CAP) / 2, x = x1 + 4;
    if(e->kind != UI_EDIT_NUMBER)
    {
        draw_text(e, x, middle, (x2 - x1 + 1) / 10);
        return;
    }

    /* The unit is already there, so it doesn't have to be typed */
    ui_area_t area = { x1 + 2, y1 + 1, x2 - 3, y2 - 1 };
    if(e->unit[0])
    {
        area.x2 -= ui_text_width(UI_LARGE, e->unit);
        ui_text(UI_LARGE, area.x2 + 1, middle, 0, UI_GRAY, e->unit);
    }
    if(e->prefix != NO_PREFIX)
    {
        char prefix[2] = { prefixes[e->prefix], 0 };
        area.x2 -= 10;
        ui_text(UI_LARGE, area.x2 + 1, middle, 0, BLACK, prefix);
    }
    if(area.x2 < x2 - 3) area.x2 -= 6;

    ui_cursor_t c;
    ui_size_t size = ui_formula_size(e->text, e->cursor, &c);
    int h = size.up + size.down, room = y2 - y1 + 1 - 8, y = middle + CAP;
    int over = c.x + c.w - (area.x2 + 1 - x);
    if(over > 0) x -= over;
    if(h > room)
    {
        /* Scroll, with the cursor in the middle if possible */
        int top = c.y + c.h / 2 + size.up - room / 2;
        if(top > h - room) top = h - room;
        if(top < 0) top = 0;
        y = y1 + 4 + size.up - top;
    }
    else if(y - size.up < y1 + 3 || y + size.down > y2 - 2)
        y = y1 + 4 + (room - h) / 2 + size.up;

    ui_formula_draw(e->text, x, y, BLACK, BLACK, &area);
    x += c.x;
    y += c.y;
    if(y < area.y1) y = area.y1;
    if(y + c.h - 1 > area.y2) c.h = area.y2 + 1 - y;
    if(x >= x1 && c.h > 0) ui_box(x, y, x + c.w - 1, y + c.h - 1, CURSOR);
}

/* What the field gets: nF or uF, for example */
static char const *prefix_label(ui_edit_t const *e, int i, int arrow, char *label)
{
    char *s = label;
    i = (i + PREFIXES) % PREFIXES;
    *s++ = arrow;
    if(prefixes[i] != ' ') *s++ = prefixes[i];
    for(int k = 0; e->unit[k]; k++) *s++ = e->unit[k];
    if(s == label + 1) *s++ = '1';
    *s = 0;
    return label;
}

/* Unit with raised powers, such as m^2 */
static void unit_draw(char const *unit, int x, int y)
{
    for(; *unit; unit++)
    {
        int raised = *unit == '^' && unit[1];
        char str[2] = { raised ? *++unit : *unit, 0 };
        ui_text(raised ? UI_SMALL : UI_LARGE, x, raised ? y - 4 : y, 0, BLACK, str);
        x += raised ? 8 : 10;
    }
}

static void constants_draw(int selected)
{
    int count, first = selected - CONSTANT_ROWS / 2;
    ui_constant_t const *list = ui_formula_constant(&count);
    ui_area_t area = { 12, 30, 366, 185 };
    char text[24];

    if(first > count - CONSTANT_ROWS) first = count - CONSTANT_ROWS;
    if(first < 0) first = 0;
    ui_window(8, 28, 371, 184);
    for(int row = 0; row < CONSTANT_ROWS && first + row < count; row++)
    {
        int i = first + row, y = 31 + 24 * row;
        int color = i == selected ? WHITE : BLACK;
        if(i == selected) ui_box(12, y + 1, 360, y + UI_FIELD, BLACK);
        text[0] = F_CONSTANT + i;
        text[1] = 0;
        ui_formula_draw(text, 18, y + 19, color, color, &area);
        ui_text(UI_LARGE, 62, y + 6, 0, color, list[i].name);
    }
    /* Which part of the list this is */
    int h = 118 * CONSTANT_ROWS / count;
    int top = 32 + (118 - h) * first / (count - CONSTANT_ROWS);
    ui_box(364, top, 366, top + h - 1, RGB(0, 1, 26));

    ui_box(10, 153, 369, 153, BLACK);
    list += selected;
    if(ui_formula_read(text, sizeof text, list->value, strlen(list->value)) < 0)
        return;
    ui_formula_draw(text, 18, 175, BLACK, BLACK, &area);
    unit_draw(list->unit, 18 + ui_formula_size(text, 0, NULL).w + 10, 162);
}

void ui_edit_extras(ui_edit_t const *e)
{
    static char const labels[][8] = { "A<>a", ">CHAR", ">CONST" };
    char const *fkeys[6] = { 0 };

    int count;
    if(e->kind == UI_EDIT_INT) return;
    char smaller[12], larger[12];
    if(e->kind == UI_EDIT_TEXT)
    {
        fkeys[4] = labels[0];
        fkeys[5] = labels[1];
    }
    else if(e->prefixes)
    {
        fkeys[4] = prefix_label(e, e->prefix - 1, UI_ARROW_DOWN, smaller);
        fkeys[5] = prefix_label(e, e->prefix + 1, UI_ARROW_UP, larger);
    }
    if(e->kind == UI_EDIT_NUMBER && ui_formula_constant(&count))
        fkeys[0] = labels[2];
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

    if(e->symbols == CONSTANTS) constants_draw(e->constant);
    if(e->symbols != CHARACTERS) return;
    ui_window(92, 60, 291, 163);
    for(int i = 0; i < SYMBOLS; i++)
    {
        int x = 96 + 24 * (i % 8), y = 64 + 24 * (i / 8);
        char str[2] = { symbols[i], 0 };
        if(i == e->symbol) ui_box(x, y, x + 23, y + 23, BLACK);
        ui_text(UI_LARGE, x + 12, y + 6, 1, i == e->symbol ? WHITE : BLACK, str);
    }
}
