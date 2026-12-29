#include "plot/plot.h"
#include <string.h>

#define GRID RGB(26, 26, 26)
#define NOTHING 1e300
#define FAR 1000000

/*** Values ***/

static double read(numbers_t const *n, int i)
{
    return n->is_float ? (double)((float const *)n->data)[i] :
        ((double const *)n->data)[i];
}

static double on_axis(axis_t const *a, double v)
{
    /* Also infinity and "not a number". Decimals are slow, so look at the
       exponent: this is 2^830, about 1e250. */
    union { double v; uint64_t bits; } b = { .v = v };
    if((b.bits >> 52 & 0x7ff) > 1023 + 830) return NOTHING;
    if(!a->log) return v;
    return v > 0 ? num_log10(v) : NOTHING;
}

double plot_x(plot_t const *p, curve_t const *c, int i)
{
    if(c->x.data) return on_axis(&p->axis[AXIS_X], read(&c->x, i));
    return c->n < 2 ? c->x0 : c->x0 + (c->x1 - c->x0) * i / (c->n - 1);
}

double plot_y(plot_t const *p, curve_t const *c, int i)
{
    return on_axis(&p->axis[c->axis], read(&c->y, i));
}

void plot_range(plot_t const *p, curve_t const *c, double *lo, double *hi)
{
    axis_t const *a = &p->axis[AXIS_X];
    for(int i = 0; i < c->n; i++)
    {
        double x = plot_x(p, c, i);
        if(x < a->lo || x > a->hi) continue;
        double y = plot_y(p, c, i);
        if(y == NOTHING) continue;
        if(y < *lo) *lo = y;
        if(y > *hi) *hi = y;
    }
}

/*** Axes ***/

/* The next value with a line on an axis, or 0 if there are no more. [state]
   starts at 0. *text is empty for lines without one. */
typedef struct {
    int started, decades, every, n, digit;
    num_ticks_t t;
} lines_t;

static int next_line(axis_t const *a, int max, lines_t *s, double *v,
    char text[NUM_TEXT])
{
    if(!s->started)
    {
        s->started = 1;
        s->decades = a->log && a->hi - a->lo >= 0.9;
        if(s->decades)
        {
            int count = num_floor(a->hi) - num_floor(a->lo) + 1;
            s->every = (count + max - 1) / max;
            s->n = num_floor(a->lo);
            s->digit = 1;
        }
        else
        {
            /* A small part of a logarithmic axis has round values too */
            num_ticks(&s->t, a->log ? num_pow10(a->lo) : a->lo,
                a->log ? num_pow10(a->hi) : a->hi, max);
            s->n = s->t.first;
        }
    }
    text[0] = 0;
    if(!s->decades)
    {
        if(s->n > s->t.last) return 0;
        *v = s->n * s->t.size;
        if(a->log) *v = on_axis(a, *v);
        num_tick_text(text, &s->t, s->n, a->unit);
        s->n++;
        return 1;
    }
    while(1)
    {
        /* The logarithms of 1 to 9 */
        static float const logs[] = { 0, 0.30103f, 0.477121f, 0.60206f, 0.69897f,
            0.778151f, 0.845098f, 0.90309f, 0.954243f };
        int digit = s->digit, n = s->n;
        *v = n + (double)logs[digit - 1];
        if(*v > a->hi + 1e-6) return 0;
        /* Lines between the decades, if there's space */
        if(++s->digit > (s->every == 1 && a->hi - a->lo < 5 ? 9 : 1))
        {
            s->digit = 1;
            s->n++;
        }
        if(*v < a->lo - 1e-6) continue;
        int few = a->hi - a->lo < 2 && (digit == 2 || digit == 5);
        if((digit == 1 && n % s->every == 0) || few)
        {
            num_ticks_t t = { .first = digit, .last = digit, .step = 1,
                .exp = n };
            num_tick_text(text, &t, digit, a->unit);
        }
        return 1;
    }
}

/* Most texts that fit on an axis */
static int most(plot_t const *p, int axis)
{
    if(axis != AXIS_X) return p->h / 26;
    return p->w / (p->axis[AXIS_X].log ? 46 : 64);
}

static int width(plot_t const *p, int axis)
{
    lines_t s = { 0 };
    char text[NUM_TEXT];
    double v;
    int w = 0;
    while(next_line(&p->axis[axis], most(p, axis), &s, &v, text))
    {
        int t = ui_text_width(UI_SMALL, text);
        if(t > w) w = t;
    }
    return w;
}

void plot_layout(plot_t *p)
{
    p->y = 32;
    p->h = 145;
    p->x = UI_X + width(p, AXIS_LEFT) + 5;
    int right = p->right ? width(p, AXIS_RIGHT) + 5 : 1;
    p->w = SCREEN_W - UI_X - right - p->x;
    for(int i = AXIS_X; i <= AXIS_RIGHT; i++)
    {
        axis_t *a = &p->axis[i];
        a->scale = ((i == AXIS_X ? p->w : p->h) - 1) / (a->hi - a->lo);
    }
}

static int pixel(double v, axis_t const *a)
{
    /* Positive, as that's rounded down */
    double t = (v - a->lo) * a->scale + (FAR + 0.5);
    /* The last one is also for "not a number" */
    return t > 2 * FAR ? FAR : t > 0 ? (int)t - FAR : -FAR;
}

void plot_draw_axes(plot_t const *p)
{
    char text[NUM_TEXT];
    double v;
    int bottom = p->y + p->h - 1;

    int end = 0;
    lines_t s = { 0 };
    while(next_line(&p->axis[AXIS_X], most(p, AXIS_X), &s, &v, text))
    {
        int x = p->x + pixel(v, &p->axis[AXIS_X]);
        if(x < p->x || x >= p->x + p->w) continue;
        for(int y = p->y; y <= bottom; y += 2) draw_pixel(x, y, GRID);
        if(!*text) continue;
        draw_line(x, bottom - 3, x, bottom, BLACK);

        /* Keep it on the screen, and don't write over the one before */
        int w = ui_text_width(UI_SMALL, text), left = x - w / 2;
        if(left + w > SCREEN_W - UI_X) left = SCREEN_W - UI_X - w;
        if(left < end) continue;
        end = left + w + 8;
        ui_text(UI_SMALL, left - UI_X, bottom + 5 - UI_Y, 0, BLACK, text);
    }

    for(int side = AXIS_LEFT; side <= AXIS_RIGHT; side++)
    {
        if(side == AXIS_RIGHT && !p->right) break;
        memset(&s, 0, sizeof s);
        while(next_line(&p->axis[side], most(p, side), &s, &v, text))
        {
            int y = bottom - pixel(v, &p->axis[side]);
            if(y < p->y || y > bottom) continue;
            int left = side == AXIS_LEFT;
            for(int x = p->x; left && x < p->x + p->w; x += 2)
                draw_pixel(x, y, GRID);
            if(!*text) continue;
            int x = left ? p->x : p->x + p->w - 4;
            draw_line(x, y, x + 3, y, BLACK);
            ui_text(UI_SMALL, (left ? p->x - 4 : p->x + p->w + 4) - UI_X,
                y - 4 - UI_Y, left ? 2 : 0, BLACK, text);
        }
    }

    /* Zero, if it's inside */
    for(int side = AXIS_X; side <= AXIS_LEFT; side++)
    {
        axis_t const *a = &p->axis[side];
        if(a->log || a->lo >= 0 || a->hi <= 0) continue;
        if(side == AXIS_X)
        {
            int x = p->x + pixel(0, a);
            draw_line(x, p->y, x, bottom, UI_GRAY);
        }
        else
        {
            int y = bottom - pixel(0, a);
            draw_line(p->x, y, p->x + p->w - 1, y, UI_GRAY);
        }
    }
    draw_line(p->x - 1, p->y - 1, p->x + p->w, p->y - 1, BLACK);
    draw_line(p->x - 1, bottom + 1, p->x + p->w, bottom + 1, BLACK);
    draw_line(p->x - 1, p->y - 1, p->x - 1, bottom + 1, BLACK);
    draw_line(p->x + p->w, p->y - 1, p->x + p->w, bottom + 1, BLACK);
}

/*** Curves ***/

int plot_pixel(plot_t const *p, curve_t const *c, int i, int *x, int *y)
{
    if(i < 0 || i >= c->n) return 0;
    double vx = plot_x(p, c, i), vy = plot_y(p, c, i);
    if(vx == NOTHING || vy == NOTHING) return 0;
    *x = p->x + pixel(vx, &p->axis[AXIS_X]);
    *y = p->y + p->h - 1 - pixel(vy, &p->axis[c->axis]);
    return 1;
}

static int add(curve_t *c, int x, int y)
{
    if(c->size + 2 > c->space)
    {
        int space = c->space ? c->space * 2 : 256;
        int16_t *larger = plot_memory(c->pixels, space * sizeof *larger);
        if(!larger) return 0;
        c->pixels = larger;
        c->space = space;
    }
    c->pixels[c->size++] = x;
    c->pixels[c->size++] = y;
    return 1;
}

/* Move the start of a line to a border, if it's outside. Returns 0 if the line
   doesn't get there. */
static int cut(int *x1, int *y1, int x2, int y2, int x_lo, int y_lo, int x_hi,
    int y_hi)
{
    for(int i = 0; i < 2; i++)
    {
        int x = *x1 < x_lo ? x_lo : *x1 > x_hi ? x_hi : *x1;
        int y = *y1 < y_lo ? y_lo : *y1 > y_hi ? y_hi : *y1;
        if(x != *x1)
        {
            if(x2 == *x1) return 0;
            *y1 += (int64_t)(y2 - *y1) * (x - *x1) / (x2 - *x1);
            *x1 = x;
        }
        else if(y != *y1)
        {
            if(y2 == *y1) return 0;
            *x1 += (int64_t)(x2 - *x1) * (y - *y1) / (y2 - *y1);
            *y1 = y;
        }
    }
    return *x1 >= x_lo && *x1 <= x_hi && *y1 >= y_lo && *y1 <= y_hi;
}

static int add_line(plot_t const *p, curve_t *c, int x1, int y1, int x2, int y2)
{
    int l = p->x, t = p->y, r = p->x + p->w - 1, b = p->y + p->h - 1;
    if((x1 < l && x2 < l) || (x1 > r && x2 > r) || (y1 < t && y2 < t)
        || (y1 > b && y2 > b)) return 1;
    if(!cut(&x1, &y1, x2, y2, l, t, r, b)
        || !cut(&x2, &y2, x1, y1, l, t, r, b)) return 1;
    if(c->size < 2 || c->pixels[c->size - 2] != x1
        || c->pixels[c->size - 1] != y1)
        if(!add(c, -1, 0) || !add(c, x1, y1)) return 0;
    return (x1 == x2 && y1 == y2) || add(c, x2, y2);
}

int plot_calculate(plot_t const *p, curve_t *c)
{
    /* Points in the same column become one vertical line */
    int column = 0, first = 0, last = 0, lo = 0, hi = 0, started = 0;
    c->size = 0;
    for(int i = 0; i <= c->n; i++)
    {
        int x = 0, y = 0;
        int visible = i < c->n && plot_pixel(p, c, i, &x, &y);
        if(c->style != STYLE_LINE)
        {
            if(!visible || x < p->x || x >= p->x + p->w) continue;
            if(c->style == STYLE_POINTS && (y < p->y || y >= p->y + p->h))
                continue;
            if(y < p->y) y = p->y - 1;
            if(y > p->y + p->h) y = p->y + p->h;
            if(c->size && c->pixels[c->size - 2] == x
                && c->pixels[c->size - 1] == y) continue;
            if(!add(c, x, y)) return 0;
            continue;
        }

        if(visible && started && x == column)
        {
            if(y < lo) lo = y;
            if(y > hi) hi = y;
            last = y;
            continue;
        }
        if(started)
        {
            /* A single point is a line to itself */
            if(!add_line(p, c, column, first, column, lo)
                || !add_line(p, c, column, lo, column, hi)
                || !add_line(p, c, column, hi, column, last)
                || (visible && !add_line(p, c, column, last, x, y))) return 0;
        }
        started = visible;
        column = x;
        first = last = lo = hi = y;
    }
    return 1;
}

/* Limited to the graph */
static void box(plot_t const *p, int x1, int y1, int x2, int y2, int color)
{
    if(x1 < p->x) x1 = p->x;
    if(y1 < p->y) y1 = p->y;
    if(x2 >= p->x + p->w) x2 = p->x + p->w - 1;
    if(y2 >= p->y + p->h) y2 = p->y + p->h - 1;
    draw_rect(x1, y1, x2, y2, color);
}

void plot_draw_curve(plot_t const *p, curve_t const *c)
{
    int16_t const *v = c->pixels;
    int wide = 1, zero = 0;

    if(c->style == STYLE_BARS)
    {
        axis_t const *a = &p->axis[c->axis];
        zero = a->log ? p->y + p->h : p->y + p->h - 1 - pixel(0, a);
        /* Bars fill 3/4 of the space between them */
        int space = p->w;
        for(int i = 2; i < c->size; i += 2)
        {
            int d = v[i] - v[i - 2];
            if(d < 0) d = -d;
            if(d && d < space) space = d;
        }
        wide = space * 3 / 8;
        if(wide > 20) wide = 20;
    }
    for(int i = 0; i < c->size; i += 2)
    {
        int x = v[i], y = v[i + 1];
        if(c->style == STYLE_POINTS) box(p, x - 1, y - 1, x + 1, y + 1, c->color);
        else if(c->style == STYLE_BARS)
            box(p, x - wide, y < zero ? y : zero, x + wide, y < zero ? zero : y,
                c->color);
        else if(x >= 0)
        {
            int start = v[i - 2] < 0;
            draw_line(start ? x : v[i - 2], start ? y : v[i - 1], x, y, c->color);
        }
    }
}

void plot_draw_lines(plot_t const *p, curve_t const *c)
{
    int l = p->x, t = p->y, r = p->x + p->w - 1, b = p->y + p->h - 1;
    int x0 = 0, y0 = 0, x, y, started = 0;
    for(int i = 0; i < c->n; i++)
    {
        int visible = plot_pixel(p, c, i, &x, &y);
        if(visible && started)
        {
            int x1 = x0, y1 = y0, x2 = x, y2 = y;
            if(cut(&x1, &y1, x2, y2, l, t, r, b)
                && cut(&x2, &y2, x1, y1, l, t, r, b))
                draw_line(x1, y1, x2, y2, c->color);
        }
        started = visible;
        x0 = x;
        y0 = y;
    }
}

void plot_draw_point(plot_t const *p, curve_t const *c, int i)
{
    int x, y;
    if(!plot_pixel(p, c, i, &x, &y) || x < p->x || x >= p->x + p->w
        || y < p->y || y >= p->y + p->h) return;
    box(p, x - 3, y - 3, x + 3, y + 3, BLACK);
    box(p, x - 2, y - 2, x + 2, y + 2, c->color);
}

void plot_draw_cursor(plot_t const *p, curve_t const *c, int i)
{
    int x, y;
    if(!plot_pixel(p, c, i, &x, &y)) return;
    if(x < p->x || x >= p->x + p->w) return;
    for(int k = p->y; k < p->y + p->h; k += 3) draw_pixel(x, k, BLACK);
    if(y < p->y || y >= p->y + p->h) return;
    for(int k = p->x; k < p->x + p->w; k += 3) draw_pixel(k, y, BLACK);
    plot_draw_point(p, c, i);
}

void plot_text(char text[NUM_TEXT], plot_t const *p, int axis, double value)
{
    axis_t const *a = &p->axis[axis];
    int digits = 4;
    if(value == NOTHING)
    {
        strcpy(text, "-");
        return;
    }
    if(!a->log)
    {
        double size = num_abs(a->lo) > num_abs(a->hi) ? num_abs(a->lo) :
            num_abs(a->hi);
        double ratio = size / (a->hi - a->lo);
        for(; ratio >= 10 && digits < 8; ratio /= 10) digits++;
    }
    else
    {
        value = num_pow10(value);
        for(double span = a->hi - a->lo; span < 0.1 && digits < 8; span *= 10)
            digits++;
    }
    num_format(text, value, digits, 0, a->unit);
}
