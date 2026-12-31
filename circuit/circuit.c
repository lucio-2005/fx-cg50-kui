#include "circuit/circuit.h"
#include <string.h>

/* ---- text ---- */

/* Longest option with its end */
#define OPTION 9
/* Words after the direction, for each kind of part. The first one is what it is
   without a word. */
static char const options[][4][OPTION] = {
    [PART_R] = { "zigzag", "box", "var" },
    [PART_L] = { "", "core" },
    [PART_C] = { "", "polar" },
    [PART_V] = { "dc", "ac", "pulse", "battery" },
    [PART_I] = { "dc", "ac" },
    [PART_D] = { "", "led", "zener", "schottky" },
    [PART_Q] = { "npn", "pnp" },
    [PART_M] = { "nmos", "pmos" },
    [PART_U] = { "" },
    [PART_S] = { "open", "closed" },
    [PART_T] = { "" },
    [PART_J] = { "njf", "pjf" },
};

static int is_space(char c)
{
    return c == ' ' || c == '\t' || c == '\r';
}

static int is_end(char c)
{
    return !c || c == '\n';
}

/* Next word in the line, up to 11 letters. Returns its length. */
static int word(char const **p, char text[12])
{
    int n = 0;
    while(is_space(**p)) (*p)++;
    for(; !is_end(**p) && !is_space(**p); (*p)++)
        if(n < 11) text[n++] = **p;
    text[n] = 0;
    return n;
}

static int find(char const *text, char const *list, int size, int n)
{
    for(int i = 0; i < n; i++)
        if(list[i * size] && !strcmp(text, list + i * size)) return i;
    return -1;
}
#define FIND(text, list, n) find(text, list[0], sizeof list[0], n)

/* A position such as 3,1 */
static int position(char const **p, int8_t *x, int8_t *y)
{
    char text[12], *s = text;
    int v[2];
    if(!word(p, text)) return 0;
    for(int i = 0; i < 2; i++)
    {
        int minus = *s == '-', digits = 0;
        s += minus;
        for(v[i] = 0; *s >= '0' && *s <= '9' && digits < 3; s++, digits++)
            v[i] = v[i] * 10 + *s - '0';
        if(!digits || v[i] > 100) return 0;
        if(minus) v[i] = -v[i];
        if(*s != (i ? 0 : ',')) return 0;
        s++;
    }
    *x = v[0];
    *y = v[1];
    return 1;
}

static void copy(char *to, char const *from, int max)
{
    int n = 0;
    while(n < max - 1 && from[n]) to[n] = from[n], n++;
    to[n] = 0;
}

static char const kinds[] = "RLCVIDQMUSTJ";
static char const others[][8] = { "gnd", "vcc", "node", "text" };
static char const directions[][8] = { "right", "down", "left", "up" };

static char const *read_line(circuit_t *c, char const *p)
{
    static char const no_place[] = "a position is missing, such as 3,1";
    char text[12];
    char const *before;

    if(!word(&p, text) || text[0] == '#') return NULL;

    if(!strcmp(text, "wire"))
    {
        int8_t x, y, x2, y2;
        if(!position(&p, &x, &y)) return no_place;
        for(int i = 0;; i++)
        {
            before = p;
            if(!word(&p, text)) return i ? NULL : no_place;
            p = before;
            if(!position(&p, &x2, &y2)) return no_place;
            if(x != x2 && y != y2) return "wires can't be diagonal";
            if(c->wires == CIRCUIT_WIRES) return "too many wires";
            if(i) c->wire[c->wires - 1].last = 0;
            c->wire[c->wires++] = (wire_t){ x, y, x2, y2, !i, 1 };
            x = x2;
            y = y2;
        }
    }

    if(c->parts == CIRCUIT_PARTS) return "too many parts";
    part_t *part = &c->part[c->parts];
    memset(part, 0, sizeof *part);
    int other = FIND(text, others, 4);
    if(other >= 0)
        part->kind = PART_GND + other;
    else
    {
        char first = text[0] >= 'a' && text[0] <= 'z' ? text[0] - 32 : text[0];
        char const *kind = strchr(kinds, first);
        if(!kind || !first) return "unknown part";
        part->kind = kind - kinds;
        copy(part->name, text, CIRCUIT_NAME);
    }
    if(!position(&p, &part->x, &part->y)) return no_place;

    /* The direction and options are before the value */
    for(int got = 0; other < 0;)
    {
        before = p;
        if(!word(&p, text)) break;
        int direction = FIND(text, directions, 4);
        int option = FIND(text, options[part->kind], 4);
        if(direction >= 0 && !(got & 1)) part->direction = direction, got |= 1;
        else if(option >= 0 && !(got & 2)) part->option = option, got |= 2;
        else if(!strcmp(text, "flip") && !(got & 4)) part->flip = 1, got |= 4;
        else
        {
            p = before;
            break;
        }
    }
    while(is_space(*p)) p++;
    /* The value is until the first word with =, if there's one */
    char const *end = p, *params;
    while(!is_end(*end)) end++;
    for(params = other < 0 ? p : end; params < end;)
    {
        char const *s = params;
        while(s < end && !is_space(*s) && *s != '=') s++;
        if(s < end && s > params && *s == '=') break;
        params = s;
        while(params < end && *params == '=') params++;
        while(params < end && !is_space(*params)) params++;
        while(params < end && is_space(*params)) params++;
    }
    int n = 0;
    for(; p < params && *p != '\r' && n < CIRCUIT_VALUE - 1; p++)
        part->value[n++] = *p;
    while(n && is_space(part->value[n - 1])) n--;
    part->value[n] = 0;
    for(n = 0, p = params; p < end && *p != '\r'; p++)
    {
        if(n == CIRCUIT_PARAMS - 1) return "too many parameters";
        part->params[n++] = *p;
    }
    while(n && is_space(part->params[n - 1])) n--;
    part->params[n] = 0;
    c->parts++;
    return NULL;
}

char const *circuit_read(circuit_t *c, char const *text, int *line)
{
    c->parts = c->wires = 0;
    c->marked = CIRCUIT_WIRES;
    for(*line = 1;; (*line)++)
    {
        char const *mistake = read_line(c, text);
        if(mistake) return mistake;
        while(!is_end(*text)) text++;
        if(!*text) return NULL;
        text++;
    }
}

/* Text that's being written. It stops at [max]. */
typedef struct { char *text; int len, max; } output_t;

static void put(output_t *o, char const *str)
{
    for(; *str; str++, o->len++)
        if(o->len < o->max - 1) o->text[o->len] = *str;
}

static void put_number(output_t *o, int v)
{
    char digits[5];
    int n = 4;
    digits[4] = 0;
    if(v < 0) put(o, "-"), v = -v;
    do digits[--n] = '0' + v % 10, v /= 10; while(v && n);
    put(o, digits + n);
}

static void put_place(output_t *o, int x, int y)
{
    put(o, " ");
    put_number(o, x);
    put(o, ",");
    put_number(o, y);
}

int circuit_write(circuit_t const *c, char *text, int max)
{
    output_t o = { text, 0, max };
    for(int i = 0; i < c->parts; i++)
    {
        part_t const *p = &c->part[i];
        int named = p->kind < PART_GND;
        put(&o, named ? p->name : others[p->kind - PART_GND]);
        put_place(&o, p->x, p->y);
        if(named)
        {
            put(&o, " ");
            put(&o, directions[p->direction]);
            if(p->option)
            {
                put(&o, " ");
                put(&o, options[p->kind][p->option]);
            }
            if(p->flip) put(&o, " flip");
        }
        if(p->value[0])
        {
            put(&o, " ");
            put(&o, p->value);
        }
        if(p->params[0])
        {
            put(&o, " ");
            put(&o, p->params);
        }
        put(&o, "\n");
    }
    for(int i = 0; i < c->wires; i++)
    {
        wire_t const *w = &c->wire[i];
        if(w->first)
        {
            put(&o, "wire");
            put_place(&o, w->x1, w->y1);
        }
        put_place(&o, w->x2, w->y2);
        if(w->last) put(&o, "\n");
    }
    if(o.len >= max) return -1;
    text[o.len] = 0;
    return o.len;
}

char circuit_letter(int kind)
{
    return kind < PART_GND ? kinds[kind] : 0;
}

void circuit_name(circuit_t const *c, part_t *p)
{
    p->name[0] = 0;
    if(p->kind >= PART_GND) return;
    for(int number = 1, used = 1; used; number++)
    {
        output_t o = { p->name, 1, CIRCUIT_NAME };
        p->name[0] = kinds[p->kind];
        put_number(&o, number);
        p->name[o.len] = 0;
        used = 0;
        for(int i = 0; i < c->parts; i++) used |= !strcmp(c->part[i].name, p->name);
    }
}

int circuit_options(int kind)
{
    int n = 1;
    if(kind >= PART_GND) return 1;
    while(n < 4 && options[kind][n][0]) n++;
    return n;
}

char const *circuit_option(int kind, int option)
{
    return kind < PART_GND ? options[kind][option] : "";
}

char const *circuit_unit(part_t const *p)
{
    static char const units[][4] = { "ohm", "H", "F", "V", "A" };
    /* The voltage of a zener diode or supply */
    if((p->kind == PART_D && p->option == 2) || p->kind == PART_VCC) return "V";
    return p->kind <= PART_I ? units[p->kind] : "";
}

/* ---- places ---- */

/* From the part's own directions to the grid. u goes along it, and v to the
   right of that. */
static void turn(part_t const *p, int u, int v, int *x, int *y)
{
    if(p->flip) v = -v;
    *x = p->x * CELL + (p->direction == 0 ? u : p->direction == 1 ? -v :
        p->direction == 2 ? -u : v);
    *y = p->y * CELL + (p->direction == 0 ? v : p->direction == 1 ? u :
        p->direction == 2 ? -v : -u);
}

static rect_t turned(part_t const *p, int u1, int v1, int u2, int v2)
{
    int x1, y1, x2, y2;
    turn(p, u1, v1, &x1, &y1);
    turn(p, u2, v2, &x2, &y2);
    /* Lines are 2 pixels thick */
    return (rect_t){ x1 < x2 ? x1 : x2, y1 < y2 ? y1 : y2,
        (x1 > x2 ? x1 : x2) + 1, (y1 > y2 ? y1 : y2) + 1 };
}

/* Terminals after the first one, in cells. Returns how many there are. */
static int terminals(part_t const *p, int8_t const (**list)[2])
{
    static int8_t const two[][2] = { { 0, 0 }, { 2, 0 } };
    static int8_t const transistor[][2] = { { 0, 0 }, { 1, -1 }, { 1, 1 } };
    static int8_t const mosfet[][2] = { { 0, 0 }, { 2, -1 }, { 2, 1 } };
    static int8_t const amplifier[][2] = { { 0, 0 }, { 0, 2 }, { 3, 1 } };
    static int8_t const transformer[][2] = { { 0, 0 }, { 0, 2 }, { 3, 0 }, { 3, 2 } };
    int k = p->kind;
    *list = k == PART_Q || k == PART_J ? transistor : k == PART_M ? mosfet :
        k == PART_U ? amplifier : k == PART_T ? transformer : two;
    return k == PART_Q || k == PART_M || k == PART_J || k == PART_U ? 3 :
        k == PART_T ? 4 : k >= PART_NODE ? 0 : k >= PART_GND ? 1 : 2;
}

static void set_body(part_t *p)
{
    /* Without the lines to the terminals */
    static int8_t const bodies[][4] = {
        [PART_R] = { 6, -6, 26, 6 }, [PART_L] = { 4, -6, 28, 0 },
        [PART_C] = { 13, -8, 19, 8 }, [PART_V] = { 6, -10, 26, 10 },
        [PART_I] = { 6, -10, 26, 10 }, [PART_D] = { 10, -7, 22, 7 },
        [PART_Q] = { 6, -13, 16, 13 }, [PART_M] = { 12, -9, 32, 9 },
        [PART_U] = { 8, -4, 44, 36 }, [PART_S] = { 6, -9, 26, 2 },
        [PART_T] = { 12, -1, 36, 33 }, [PART_J] = { 8, -9, 16, 9 },
        [PART_GND] = { -7, 0, 7, 11 },
        [PART_VCC] = { -7, -8, 7, 0 }, [PART_NODE] = { -3, -3, 3, 3 },
        [PART_TEXT] = { 0, 0, 0, 0 },
    };
    int8_t const *b = bodies[p->kind];
    p->body = turned(p, b[0], b[1], b[2], b[3]);
    if(p->kind == PART_D && p->option == 1)
        p->body = turned(p, b[0], b[1] - 8, b[2] + 4, b[3]);
    if(p->kind == PART_L && p->option == 1)
        p->body = turned(p, b[0], b[1] - 5, b[2], b[3]);
    if(p->kind == PART_R && p->option == 2)
        p->body = turned(p, b[0], b[1] - 4, b[2], b[3] + 4);
}

static int overlap(rect_t const *a, rect_t const *b, int space)
{
    int w = (a->x2 < b->x2 ? a->x2 : b->x2) - (a->x1 > b->x1 ? a->x1 : b->x1) + 1;
    int h = (a->y2 < b->y2 ? a->y2 : b->y2) - (a->y1 > b->y1 ? a->y1 : b->y1) + 1;
    w += space;
    h += space;
    return a->x2 >= a->x1 && b->x2 >= b->x1 && w > 0 && h > 0 ? w * h : 0;
}

static int const empty_x = 1;

static int is_empty(rect_t const *r)
{
    return r->x2 < r->x1;
}

/* How much a label of part [self] would cover. It stops at [limit], as this is
   most of the time that a layout takes. */
static int covered(circuit_t const *c, rect_t const *r, int self, int limit)
{
    int sum = 0;
    if(is_empty(r)) return 0;
    for(int i = 0; i < c->parts && sum < limit; i++)
    {
        part_t const *p = &c->part[i];
        int8_t const (*list)[2];
        if(i != self)
            sum += overlap(r, &p->name_at, 2) + overlap(r, &p->value_at, 2);
        /* Nothing else of a part is further away than this */
        int x = p->x * CELL, y = p->y * CELL, far = 4 * CELL;
        if(r->x1 > x + far || r->x2 < x - far || r->y1 > y + far
            || r->y2 < y - far) continue;
        sum += overlap(r, &p->body, 2);
        /* The lines from the part to its terminals */
        for(int k = 0, n = terminals(p, &list); k < n; k++)
        {
            int u = list[k][0] * CELL, v = list[k][1] * CELL, u2 = u, v2 = v;
            if(p->kind == PART_Q || p->kind == PART_M || p->kind == PART_J)
            {
                if(k) v2 = v > 0 ? 8 : -8;
                else u2 = p->kind == PART_Q ? 6 :
                    p->kind == PART_J ? 8 : 12;
            }
            else if(p->kind < PART_GND) u2 = k && list[k][0] ? u - 12 : 12;
            rect_t lead = turned(p, u, v, u2, v2);
            sum += overlap(r, &lead, 1);
        }
    }
    for(int i = 0; i < c->wires && sum < limit; i++)
    {
        wire_t const *w = &c->wire[i];
        rect_t line = {
            (w->x1 < w->x2 ? w->x1 : w->x2) * CELL,
            (w->y1 < w->y2 ? w->y1 : w->y2) * CELL,
            (w->x1 > w->x2 ? w->x1 : w->x2) * CELL + 1,
            (w->y1 > w->y2 ? w->y1 : w->y2) * CELL + 1 };
        sum += overlap(r, &line, 1);
    }
    return sum;
}

#define HEIGHT 10
#define SPACE 3

/* A label at a side: 0 over the part, 1 under it, 2 right, 3 left. [row] of
   [rows] is for more than one at the same side. */
static rect_t place(rect_t const *body, char const *text, int side, int row,
    int rows)
{
    int w = ui_text_width(UI_SMALL, text), x, y;
    int cx = (body->x1 + body->x2 + 1) / 2, cy = (body->y1 + body->y2 + 1) / 2;
    int all = rows * HEIGHT + (rows - 1) * SPACE, at = row * (HEIGHT + SPACE);
    if(!w) return (rect_t){ empty_x, 0, 0, 0 };
    if(side < 2)
    {
        x = cx - w / 2;
        y = side ? body->y2 + 1 + SPACE + at : body->y1 - SPACE - all + at;
    }
    else
    {
        x = side == 2 ? body->x2 + 1 + SPACE + 1 : body->x1 - SPACE - 1 - w;
        y = cy - all / 2 + at;
    }
    return (rect_t){ x, y, x + w - 1, y + HEIGHT - 1 };
}

/* Returns 1 if a label isn't where it was before */
static int set_labels(circuit_t *c, int i)
{
    part_t *p = &c->part[i];
    rect_t old_name = p->name_at, old_value = p->value_at;
    rect_t none = { empty_x, 0, 0, 0 };
    p->name_at = p->value_at = none;
    if(p->kind == PART_TEXT)
    {
        int x = p->x * CELL, y = p->y * CELL - HEIGHT / 2 + 1;
        p->value_at = (rect_t){ x, y, x + ui_text_width(UI_SMALL, p->value) - 1,
            y + HEIGHT - 1 };
        return 0;
    }
    if(p->kind == PART_GND) return 0;
    if(p->kind == PART_VCC)
    {
        p->value_at = place(&p->body, p->value, 0, 0, 1);
        return 0;
    }

    /* First name and value on both sides of a horizontal part, or together next
       to a vertical one. Then other places. */
    static uint8_t const flat[][2] = { { 0, 1 }, { 0, 0 }, { 1, 1 }, { 2, 2 },
        { 3, 3 }, { 1, 0 }, { 0, 2 }, { 0, 3 }, { 1, 2 }, { 1, 3 } };
    static uint8_t const upright[][2] = { { 2, 2 }, { 3, 3 }, { 3, 2 }, { 0, 0 },
        { 1, 1 }, { 0, 2 }, { 0, 3 }, { 1, 2 }, { 1, 3 }, { 0, 1 } };
    int is_flat = !(p->direction & 1);
    if(p->kind == PART_Q || p->kind == PART_M || p->kind == PART_J)
        is_flat = !is_flat;
    uint8_t const (*sides)[2] = is_flat ? flat : upright;
    int best = -1, two = p->name[0] && p->value[0];
    for(int k = 0; k < 10; k++)
    {
        int a = sides[k][0], b = sides[k][1], same = a == b && two;
        rect_t name = place(&p->body, p->name, a, 0, same ? 2 : 1);
        rect_t value = place(&p->body, p->value, b, same, same ? 2 : 1);
        int size = covered(c, &name, i, best < 0 ? 1 << 30 : best);
        size += covered(c, &value, i, best < 0 ? 1 << 30 : best);
        if(best >= 0 && size >= best) continue;
        best = size;
        p->name_at = name;
        p->value_at = value;
        if(!size) break;
    }
    return memcmp(&old_name, &p->name_at, sizeof old_name)
        || memcmp(&old_value, &p->value_at, sizeof old_value);
}

static void add(rect_t *all, rect_t const *r)
{
    if(is_empty(r)) return;
    if(r->x1 < all->x1) all->x1 = r->x1;
    if(r->y1 < all->y1) all->y1 = r->y1;
    if(r->x2 > all->x2) all->x2 = r->x2;
    if(r->y2 > all->y2) all->y2 = r->y2;
}

void circuit_layout(circuit_t *c)
{
    rect_t all = { 32000, 32000, -32000, -32000 };
    for(int i = 0; i < c->parts; i++) set_body(&c->part[i]);
    for(int i = 0; i < c->parts; i++)
    {
        part_t *p = &c->part[i];
        p->name_at = p->value_at = (rect_t){ empty_x, 0, 0, 0 };
    }
    /* Again when all of them have a place, as the first ones didn't know it */
    for(int again = 0, moved = 1; again < 3 && moved; again++)
    {
        moved = 0;
        for(int i = 0; i < c->parts; i++) moved |= set_labels(c, i);
    }
    for(int i = 0; i < c->parts; i++)
    {
        part_t const *p = &c->part[i];
        int8_t const (*list)[2];
        if(p->kind != PART_TEXT) add(&all, &p->body);
        add(&all, &p->name_at);
        add(&all, &p->value_at);
        for(int k = 0, n = terminals(p, &list); k < n; k++)
        {
            rect_t r = turned(p, list[k][0] * CELL, list[k][1] * CELL,
                list[k][0] * CELL, list[k][1] * CELL);
            add(&all, &r);
        }
    }
    for(int i = 0; i < c->wires; i++)
    {
        wire_t const *w = &c->wire[i];
        rect_t a = { w->x1 * CELL, w->y1 * CELL, w->x1 * CELL + 1, w->y1 * CELL + 1 };
        rect_t b = { w->x2 * CELL, w->y2 * CELL, w->x2 * CELL + 1, w->y2 * CELL + 1 };
        add(&all, &a);
        add(&all, &b);
    }
    if(all.x1 > all.x2) all = (rect_t){ 0, 0, 0, 0 };
    c->all = all;
}

/* ---- changes ---- */

static int same(part_t const *p, int8_t const *terminal, int x, int y)
{
    int tx, ty;
    turn(p, terminal[0] * CELL, terminal[1] * CELL, &tx, &ty);
    return tx == x * CELL && ty == y * CELL;
}

static int has_terminal(part_t const *p, int x, int y)
{
    int8_t const (*list)[2];
    for(int k = 0, n = terminals(p, &list); k < n; k++)
        if(same(p, list[k], x, y)) return 1;
    return 0;
}

int circuit_part_at(circuit_t const *c, int x, int y)
{
    int best = -1, found = -1, px = x * CELL, py = y * CELL;
    for(int i = 0; i < c->parts; i++)
    {
        part_t const *p = &c->part[i];
        rect_t const *b = p->kind == PART_TEXT ? &p->value_at : &p->body;
        if(!has_terminal(p, x, y) && (px < b->x1 - 2 || px > b->x2 + 1
            || py < b->y1 - 2 || py > b->y2 + 1)) continue;
        /* The one with its middle closer, if there's more than one */
        int dx = b->x1 + b->x2 - 2 * px, dy = b->y1 + b->y2 - 2 * py;
        int distance = (dx < 0 ? -dx : dx) + (dy < 0 ? -dy : dy);
        if(p->kind == PART_TEXT) distance = 0;
        if(found >= 0 && distance >= best) continue;
        best = distance;
        found = i;
    }
    return found;
}

void circuit_other_end(part_t const *p, int *x, int *y)
{
    int8_t const (*list)[2];
    int tx, ty;
    *x = p->x;
    *y = p->y;
    if(terminals(p, &list) != 2) return;
    turn(p, 2 * CELL, 0, &tx, &ty);
    *x = tx / CELL;
    *y = ty / CELL;
}

/* Does a wire go through a place? */
static int is_on(wire_t const *w, int x, int y)
{
    int x1 = w->x1 < w->x2 ? w->x1 : w->x2, x2 = w->x1 + w->x2 - x1;
    int y1 = w->y1 < w->y2 ? w->y1 : w->y2, y2 = w->y1 + w->y2 - y1;
    return x >= x1 && x <= x2 && y >= y1 && y <= y2;
}

int circuit_wire_at(circuit_t const *c, int x, int y)
{
    for(int i = c->wires - 1; i >= 0; i--)
    {
        wire_t const *w = &c->wire[i];
        if(is_on(w, x, y)) return i;
    }
    return -1;
}

int circuit_touches(circuit_t const *c, int x, int y)
{
    for(int i = 0; i < c->parts; i++)
        if(has_terminal(&c->part[i], x, y) || (c->part[i].kind == PART_NODE
            && c->part[i].x == x && c->part[i].y == y)) return 1;
    return circuit_wire_at(c, x, y) >= 0;
}

void circuit_remove_part(circuit_t *c, int i)
{
    c->parts--;
    memmove(&c->part[i], &c->part[i + 1], (c->parts - i) * sizeof c->part[0]);
}

void circuit_remove_wire(circuit_t *c, int i)
{
    /* What's before and after it become separate wires */
    if(!c->wire[i].first) c->wire[i - 1].last = 1;
    if(!c->wire[i].last) c->wire[i + 1].first = 1;
    c->wires--;
    memmove(&c->wire[i], &c->wire[i + 1], (c->wires - i) * sizeof c->wire[0]);
}

int circuit_connect(circuit_t *c, int x1, int y1, int x2, int y2, int horizontal)
{
    int x = horizontal ? x2 : x1, y = horizontal ? y1 : y2;
    int first = x != x1 || y != y1, second = x != x2 || y != y2;
    if(c->wires + first + second > CIRCUIT_WIRES) return 0;
    if(first) c->wire[c->wires++] = (wire_t){ x1, y1, x, y, 1, !second };
    if(second) c->wire[c->wires++] = (wire_t){ x, y, x2, y2, !first, 1 };
    return 1;
}

/* ---- connections ---- */

int circuit_terminals(part_t const *p)
{
    int8_t const (*list)[2];
    return terminals(p, &list);
}

static int root_of(short const *parent, int i)
{
    while(parent[i] != i) i = parent[i];
    return i;
}

static void join(short *parent, int a, int b)
{
    a = root_of(parent, a);
    b = root_of(parent, b);
    /* The first one stays, so that every net has its number from there */
    if(a < b) parent[b] = a;
    else parent[a] = b;
}

int circuit_nets(circuit_t const *c, short net[][CIRCUIT_TERMINALS], place_t *place)
{
    /* The ground is first, then the terminals and the wires. A label is like a
       terminal. */
    enum { WIRES = 1 + CIRCUIT_PARTS * CIRCUIT_TERMINALS };
    short parent[CIRCUIT_NETS], number[WIRES];
    place_t at[WIRES];
    uint8_t used[WIRES] = { 0 };
    for(int i = 0; i < CIRCUIT_NETS; i++) parent[i] = i;

    for(int i = 0; i < c->parts; i++)
    {
        part_t const *p = &c->part[i];
        int8_t const (*list)[2];
        int first = 1 + i * CIRCUIT_TERMINALS, n = terminals(p, &list);
        if(p->kind == PART_NODE) n = 1;
        for(int k = 0; k < n; k++)
        {
            int x, y;
            turn(p, list[k][0] * CELL, list[k][1] * CELL, &x, &y);
            at[first + k] = (place_t){ x / CELL, y / CELL };
            used[first + k] = 1;
        }
        if(p->kind == PART_GND) join(parent, 0, first);
        if((p->kind != PART_NODE && p->kind != PART_VCC) || !p->value[0]) continue;
        /* The same label is connected everywhere */
        for(int k = 0; k < i; k++)
            if(c->part[k].kind == p->kind && !strcmp(c->part[k].value, p->value))
                join(parent, first, 1 + k * CIRCUIT_TERMINALS);
    }

    for(int i = 1; i < WIRES; i++)
    {
        if(!used[i]) continue;
        for(int k = 1; k < i; k++)
            if(used[k] && at[k].x == at[i].x && at[k].y == at[i].y)
                join(parent, i, k);
        for(int k = 0; k < c->wires; k++)
            if(is_on(&c->wire[k], at[i].x, at[i].y)) join(parent, i, WIRES + k);
    }
    for(int i = 0; i < c->wires; i++)
    {
        wire_t const *w = &c->wire[i];
        if(!w->last && i + 1 < c->wires) join(parent, WIRES + i, WIRES + i + 1);
        /* Wires that only cross aren't connected, so only look at the ends */
        for(int k = 0; k < c->wires; k++)
            if((w->first && is_on(&c->wire[k], w->x1, w->y1))
                || (w->last && is_on(&c->wire[k], w->x2, w->y2)))
                join(parent, WIRES + i, WIRES + k);
    }

    /* Wires without a part aren't a net */
    int count = 0;
    place[0] = (place_t){ 0, 0 };
    number[0] = 0;
    for(int i = 1; i < WIRES; i++) number[i] = -1;
    for(int i = 1; i < WIRES; i++)
    {
        if(!used[i]) continue;
        /* It's always a terminal, as they're before the wires */
        int root = root_of(parent, i);
        if(number[root] < 0)
        {
            number[root] = ++count;
            place[count] = at[i];
        }
        net[(i - 1) / CIRCUIT_TERMINALS][(i - 1) % CIRCUIT_TERMINALS] = number[root];
    }
    return count;
}

/* ---- drawing ---- */

#define SELECTED RGB(0, 8, 31)

typedef struct {
    part_t const *p;
    int x, y, color;                    /* start of the grid */
    rect_t const *area;
} pen_t;

static void box(pen_t const *pen, int x1, int y1, int x2, int y2)
{
    rect_t const *a = pen->area;
    if(x1 < a->x1) x1 = a->x1;
    if(y1 < a->y1) y1 = a->y1;
    if(x2 > a->x2) x2 = a->x2;
    if(y2 > a->y2) y2 = a->y2;
    if(x1 <= x2 && y1 <= y2) ui_box(x1, y1, x2, y2, pen->color);
}

/* A line of 2 pixels between places on the grid */
static void grid_line(pen_t const *pen, int x1, int y1, int x2, int y2)
{
    x1 += pen->x, x2 += pen->x, y1 += pen->y, y2 += pen->y;
    int dx = x2 > x1 ? x2 - x1 : x1 - x2, dy = y2 > y1 ? y2 - y1 : y1 - y2;
    int n = dx > dy ? dx : dy;
    if(!dx || !dy)
    {
        box(pen, x1 < x2 ? x1 : x2, y1 < y2 ? y1 : y2, (x1 > x2 ? x1 : x2) + 1,
            (y1 > y2 ? y1 : y2) + 1);
        return;
    }
    for(int i = 0; i <= n; i++)
    {
        /* Rounded in the same way in every direction */
        int x = x1 + ((x2 - x1) * i * 2 + (x2 > x1 ? n : -n)) / (2 * n);
        int y = y1 + ((y2 - y1) * i * 2 + (y2 > y1 ? n : -n)) / (2 * n);
        box(pen, x, y, x + 1, y + 1);
    }
}

/* The same in the part's own directions */
static void line(pen_t const *pen, int u1, int v1, int u2, int v2)
{
    int x1, y1, x2, y2;
    turn(pen->p, u1, v1, &x1, &y1);
    turn(pen->p, u2, v2, &x2, &y2);
    grid_line(pen, x1, y1, x2, y2);
}

/* Lines between points, moved by (u, v) */
static void path(pen_t const *pen, int u, int v, int8_t const *points, int n)
{
    for(int i = 0; i < 2 * n - 2; i += 2)
        line(pen, u + points[i], v + points[i + 1], u + points[i + 2],
            v + points[i + 3]);
}
#define PATH(pen, u, v, ...) do { \
    static int8_t const points[] = { __VA_ARGS__ }; \
    path(pen, u, v, points, sizeof points / 2); } while(0)

static void circle(pen_t const *pen, int u, int v, int r)
{
    int x = r, y = 0, error = 1 - r, cx, cy;
    turn(pen->p, u, v, &cx, &cy);
    cx += pen->x;
    cy += pen->y;
    while(x >= y)
    {
        for(int k = 0; k < 8; k++)
        {
            int dx = k & 1 ? x : y, dy = k & 1 ? y : x;
            if(k & 2) dx = -dx;
            if(k & 4) dy = -dy;
            box(pen, cx + dx, cy + dy, cx + dx + 1, cy + dy + 1);
        }
        y++;
        if(error < 0) error += 2 * y + 1;
        else x--, error += 2 * (y - x) + 1;
    }
}

/* Filled arrow from (u, v) in the direction (du, dv), which is one of 8. Its
   length is [size]. */
static void arrow(pen_t const *pen, int u, int v, int du, int dv, int size)
{
    int straight = !du || !dv;
    for(int i = 0; i < size; i++)
    {
        /* Lines across it, which get longer */
        if(straight)
            line(pen, u - du * i - dv * i / 2, v - dv * i - du * i / 2,
                u - du * i + dv * i / 2, v - dv * i + du * i / 2);
        else if(i < size * 3 / 4)
        {
            line(pen, u - du * i, v, u - du * i, v - dv * (size * 3 / 4 - 1 - i));
        }
    }
}

/* + and - don't turn */
static void sign(pen_t const *pen, int u, int v, int plus)
{
    int x, y;
    turn(pen->p, u, v, &x, &y);
    x += pen->x;
    y += pen->y;
    box(pen, x - 2, y, x + 3, y + 1);
    if(plus) box(pen, x, y - 2, x + 1, y + 3);
}

static void draw_part(pen_t const *pen)
{
    part_t const *p = pen->p;
    int option = p->option;
    switch(p->kind)
    {
    case PART_R:
        line(pen, 0, 0, 6, 0);
        line(pen, 26, 0, 32, 0);
        if(option == 1)
            PATH(pen, 0, 0, 6,-5, 26,-5, 26,5, 6,5, 6,-5);
        else
            PATH(pen, 0, 0, 6,0, 8,-5, 11,5, 14,-5, 18,5, 21,-5, 24,5, 26,0);
        if(option == 2)
        {
            line(pen, 9, 9, 22, -9);
            arrow(pen, 23, -10, 1, -1, 7);
        }
        break;
    case PART_L:
        line(pen, 0, 0, 4, 0);
        line(pen, 28, 0, 32, 0);
        for(int i = 0; i < 4; i++)
            PATH(pen, 4 + 6 * i, 0, 0,0, 0,-3, 2,-5, 4,-5, 6,-3, 6,0);
        if(option == 1) line(pen, 5, -9, 27, -9);
        break;
    case PART_C:
        line(pen, 0, 0, 13, 0);
        line(pen, 19, 0, 32, 0);
        line(pen, 13, -7, 13, 7);
        if(option == 1)
        {
            PATH(pen, 0, 0, 21,-7, 19,-3, 19,3, 21,7);
            sign(pen, 7, -6, 1);
        }
        else line(pen, 19, -7, 19, 7);
        break;
    case PART_V:
    case PART_I:
        if(p->kind == PART_V && option == 3)
        {
            line(pen, 0, 0, 13, 0);
            line(pen, 18, 0, 32, 0);
            line(pen, 13, -9, 13, 9);
            line(pen, 18, -4, 18, 4);
            sign(pen, 7, -6, 1);
            break;
        }
        line(pen, 0, 0, 6, 0);
        line(pen, 26, 0, 32, 0);
        circle(pen, 16, 0, 10);
        if(p->kind == PART_I && !option)
        {
            line(pen, 10, 0, 18, 0);
            arrow(pen, 22, 0, 1, 0, 7);
        }
        else if(!option)
        {
            sign(pen, 11, 0, 1);
            sign(pen, 21, 0, 0);
        }
        else
        {
            /* These don't turn either */
            pen_t flat = *pen;
            part_t part = *p;
            int x, y;
            turn(p, 16, 0, &x, &y);
            flat.x += x;
            flat.y += y;
            part.x = part.y = part.direction = part.flip = 0;
            flat.p = &part;
            if(option == 1)
                PATH(&flat, 0, 0, -6,0, -5,-3, -3,-4, -1,-3, 1,3, 3,4, 5,3, 6,0);
            else
                PATH(&flat, 0, 0, -6,4, -3,4, -3,-4, 3,-4, 3,4, 6,4);
        }
        break;
    case PART_D:
        line(pen, 0, 0, 10, 0);
        line(pen, 22, 0, 32, 0);
        for(int i = 0; i <= 11; i++)
            line(pen, 10 + i, -(11 - i) * 6 / 11, 10 + i, (11 - i) * 6 / 11);
        line(pen, 22, -6, 22, 6);
        if(option == 2)
        {
            line(pen, 22, -6, 19, -6);
            line(pen, 22, 6, 25, 6);
        }
        if(option == 3)
        {
            PATH(pen, 0, 0, 22,-6, 25,-6, 25,-4);
            PATH(pen, 0, 0, 22,6, 19,6, 19,4);
        }
        if(option == 1) for(int i = 0; i < 2; i++)
        {
            line(pen, 14 + 7 * i, -8, 17 + 7 * i, -11);
            arrow(pen, 19 + 7 * i, -14, 1, -1, 6);
        }
        break;
    case PART_Q:
        line(pen, 0, 0, 6, 0);
        line(pen, 6, -9, 6, 9);
        for(int side = -1; side <= 1; side += 2)
        {
            line(pen, 7, 4 * side, 16, 12 * side);
            line(pen, 16, 12 * side, 16, 16 * side);
        }
        /* The emitter is under the collector in npn, and over it in pnp */
        if(option) arrow(pen, 9, -6, -1, 1, 7);
        else arrow(pen, 15, 11, 1, 1, 7);
        break;
    case PART_J:
        line(pen, 0, 0, 8, 0);
        line(pen, 9, -9, 9, 9);
        for(int side = -1; side <= 1; side += 2)
        {
            line(pen, 9, 6 * side, 16, 6 * side);
            line(pen, 16, 6 * side, 16, 16 * side);
        }
        if(option) arrow(pen, 0, 0, -1, 0, 7);
        else arrow(pen, 7, 0, 1, 0, 7);
        break;
    case PART_M:
        line(pen, 0, 0, 12, 0);
        line(pen, 12, -8, 12, 8);
        for(int side = -1; side <= 1; side++)
            line(pen, 17, 8 * side - 2, 17, 8 * side + 2);
        line(pen, 17, -8, 32, -8);
        line(pen, 17, 8, 32, 8);
        line(pen, 17, 0, 32, 0);
        /* The source is under the drain in nmos, and over it in pmos */
        line(pen, 32, -16, 32, option ? 0 : -8);
        line(pen, 32, 16, 32, option ? 8 : 0);
        if(option) arrow(pen, 29, 0, 1, 0, 8);
        else arrow(pen, 19, 0, -1, 0, 8);
        break;
    case PART_U:
        line(pen, 0, 0, 8, 0);
        line(pen, 0, 32, 8, 32);
        line(pen, 44, 16, 48, 16);
        PATH(pen, 0, 0, 8,-4, 8,36, 44,16, 8,-4);
        sign(pen, 14, 6, 0);
        sign(pen, 14, 26, 1);
        break;
    case PART_S:
        line(pen, 0, 0, 5, 0);
        line(pen, 27, 0, 32, 0);
        circle(pen, 7, 0, 2);
        circle(pen, 25, 0, 2);
        if(option) line(pen, 9, 0, 23, 0);
        else line(pen, 9, -1, 23, -8);
        break;
    case PART_T:
        for(int side = 0; side < 2; side++)
        {
            int u = side ? 36 : 12, d = side ? -1 : 1;
            line(pen, side ? 48 : 0, 0, u, 0);
            line(pen, side ? 48 : 0, 32, u, 32);
            for(int i = 0; i < 4; i++)
            {
                int v = 8 * i;
                line(pen, u, v, u + 4 * d, v + 1);
                line(pen, u + 4 * d, v + 1, u + 6 * d, v + 3);
                line(pen, u + 6 * d, v + 3, u + 6 * d, v + 5);
                line(pen, u + 6 * d, v + 5, u + 4 * d, v + 7);
                line(pen, u + 4 * d, v + 7, u, v + 8);
            }
        }
        line(pen, 22, 0, 22, 32);
        line(pen, 26, 0, 26, 32);
        break;
    case PART_GND:
        line(pen, 0, 0, 0, 3);
        line(pen, -7, 3, 7, 3);
        line(pen, -4, 6, 4, 6);
        line(pen, -1, 9, 1, 9);
        break;
    case PART_VCC:
        line(pen, 0, 0, 0, -8);
        line(pen, -7, -8, 7, -8);
        break;
    }
}

/* Is something connected here? Lines that only cross aren't. */
static int is_joint(circuit_t const *c, int x, int y)
{
    int ends = 0, through = 0;
    for(int i = 0; i < c->parts; i++)
    {
        int8_t const (*list)[2];
        for(int k = 0, n = terminals(&c->part[i], &list); k < n; k++)
            ends += same(&c->part[i], list[k], x, y);
    }
    for(int i = 0; i < c->wires; i++)
    {
        wire_t const *w = &c->wire[i];
        if(x == w->x1 && y == w->y1) w->first ? ends++ : through++;
        else if(x == w->x2 && y == w->y2) w->last ? ends++ : through++;
        else if((w->x1 == w->x2 && x == w->x1 && (y > w->y1) != (y > w->y2))
            || (w->y1 == w->y2 && y == w->y1 && (x > w->x1) != (x > w->x2)))
            through += 2;
    }
    return ends && ends + through >= 3;
}

static void joint(circuit_t const *c, pen_t const *pen, int x, int y)
{
    if(!is_joint(c, x, y)) return;
    int px = pen->x + x * CELL, py = pen->y + y * CELL;
    box(pen, px - 2, py - 1, px + 3, py + 2);
    box(pen, px - 1, py - 2, px + 2, py + 3);
}

/* Labels are only drawn when all of it is visible */
static void label(pen_t const *pen, rect_t const *at, char const *text)
{
    rect_t const *a = pen->area;
    int x = pen->x + at->x1, y = pen->y + at->y1;
    if(is_empty(at) || x < a->x1 || y < a->y1 || pen->x + at->x2 > a->x2
        || pen->y + at->y2 > a->y2) return;
    ui_text(UI_SMALL, x, y, 0, pen->color, text);
}

void circuit_draw(circuit_t const *c, int x, int y, int color, int selected,
    rect_t const *area)
{
    pen_t pen = { NULL, x, y, color, area };
    for(int i = 0; i < c->wires; i++)
    {
        wire_t const *w = &c->wire[i];
        pen.color = i >= c->marked ? SELECTED : color;
        grid_line(&pen, w->x1 * CELL, w->y1 * CELL, w->x2 * CELL, w->y2 * CELL);
    }
    for(int i = 0; i < c->parts; i++)
    {
        part_t const *p = &c->part[i];
        pen.p = p;
        pen.color = i == selected ? SELECTED : color;
        draw_part(&pen);
        label(&pen, &p->name_at, p->name);
        label(&pen, &p->value_at, p->value);
    }
    pen.color = color;
    for(int i = 0; i < c->wires; i++)
    {
        joint(c, &pen, c->wire[i].x1, c->wire[i].y1);
        joint(c, &pen, c->wire[i].x2, c->wire[i].y2);
    }
    for(int i = 0; i < c->parts; i++)
    {
        part_t const *p = &c->part[i];
        int8_t const (*list)[2];
        for(int k = 0, n = terminals(p, &list); k < n; k++)
        {
            int tx, ty;
            turn(p, list[k][0] * CELL, list[k][1] * CELL, &tx, &ty);
            joint(c, &pen, tx / CELL, ty / CELL);
        }
        if(p->kind != PART_NODE) continue;
        /* An open circle over the end of a wire */
        int px = x + p->x * CELL, py = y + p->y * CELL;
        box(&pen, px - 2, py - 3, px + 3, py + 4);
        box(&pen, px - 3, py - 2, px + 4, py + 3);
        pen.color = WHITE;
        box(&pen, px - 1, py - 1, px + 2, py + 2);
        pen.color = color;
    }
}
