#include "plot/plot.h"

/* Cosines of 0, 5, 10... 90 degrees */
static float const cosines[] = { 1, 0.9961947f, 0.98480775f, 0.96592583f,
    0.93969262f, 0.90630779f, 0.8660254f, 0.81915204f, 0.76604444f, 0.70710678f,
    0.64278761f, 0.57357644f, 0.5f, 0.42261826f, 0.34202014f, 0.25881905f,
    0.17364818f, 0.08715574f, 0 };
#define STEPS 72                        /* of 5 degrees, in a circle */

static float cosine(int step)
{
    step %= STEPS;
    if(step > STEPS / 2) step = STEPS - step;
    return step <= STEPS / 4 ? cosines[step] : -cosines[STEPS / 2 - step];
}

static float sine(int step)
{
    return cosine(step + STEPS * 3 / 4);
}

void plot_layout_chart(plot_t *p, double x, double y, double zoom)
{
    p->x = UI_X;
    p->y = 28;
    p->w = 185;
    p->h = 165;
    p->right = 0;
    /* Some space around the circle for its labels */
    double scale = p->h / (2 * 1.16) * zoom;
    for(int i = AXIS_X; i <= AXIS_LEFT; i++)
    {
        axis_t *a = &p->axis[i];
        double half = (i == AXIS_X ? p->w - 1 : p->h - 1) / (2 * scale);
        double center = i == AXIS_X ? x : y;
        a->log = 0;
        a->lo = center - half;
        a->hi = center + half;
        a->scale = scale;
    }
}

/*** Lines ***/

typedef struct { float *x, *y; int n; } points_t;

static void add(points_t *p, float x, float y)
{
    p->x[p->n] = x;
    p->y[p->n++] = y;
}

static int start(curve_t *grid, points_t *p, int space)
{
    float *data = plot_memory((void *)grid->x.data, space * 2 * sizeof *data);
    if(!data) return 0;
    grid->x.data = p->x = data;
    grid->y.data = p->y = data + space;
    grid->x.is_float = grid->y.is_float = 1;
    grid->axis = AXIS_LEFT;
    grid->style = STYLE_LINE;
    p->n = 0;
    return 1;
}

static void add_circle(points_t *p, float x, float radius)
{
    for(int i = 0; i <= STEPS; i++)
        add(p, x + radius * cosine(i), radius * sine(i));
    add(p, __builtin_inff(), 0);
}

int plot_smith(curve_t *grid, int sign)
{
    static float const values[] = { 0.2f, 0.5f, 1, 2, 5 };
    enum { PARTS = 32 };
    points_t p;
    if(!start(grid, &p, 5 * (STEPS + 2) + 10 * (PARTS + 2) + 3)) return 0;

    for(int i = 0; i < 5; i++)
    {
        /* Resistance: a circle through the right end */
        float r = values[i];
        add_circle(&p, sign * r / (1 + r), 1 / (1 + r));
    }
    for(int i = 0; i < 10; i++)
    {
        /* Reactance x: the reflection coefficient (z - 1) / (z + 1) for
           z = r + jx, where r = (1 - u) / u goes from 0 to infinity */
        float x = values[i % 5];
        if(i >= 5) x = -x;
        for(int k = 0; k <= PARTS; k++)
        {
            float s = (float)k / PARTS, u2 = (1 - s) * (1 - s);
            float d = 1 / (1 + x * x * u2);
            add(&p, sign * (s * s + (x * x - 1) * u2) * d, sign * 2 * x * u2 * d);
        }
        add(&p, __builtin_inff(), 0);
    }
    add(&p, -1, 0);
    add(&p, 1, 0);
    grid->n = p.n;
    return 1;
}

int plot_polar(curve_t *grid, int rings)
{
    points_t p;
    if(!start(grid, &p, rings * (STEPS + 2) + 18)) return 0;
    for(int i = 1; i < rings; i++) add_circle(&p, 0, (float)i / rings);
    for(int i = 0; i < 6; i++)
    {
        /* Every 30 degrees */
        add(&p, cosine(6 * i), sine(6 * i));
        add(&p, -cosine(6 * i), -sine(6 * i));
        add(&p, __builtin_inff(), 0);
    }
    grid->n = p.n;
    return 1;
}

/*** Drawing ***/

void plot_draw_circle(plot_t const *p, double radius, int color)
{
    float x[STEPS + 1], y[STEPS + 1];
    curve_t c = { .n = STEPS + 1, .axis = AXIS_LEFT, .color = color };
    float r = (float)radius;
    for(int i = 0; i <= STEPS; i++)
    {
        x[i] = r * cosine(i);
        y[i] = r * sine(i);
    }
    c.x.data = x;
    c.y.data = y;
    c.x.is_float = c.y.is_float = 1;
    plot_draw_lines(p, &c);
}

void plot_draw_label(plot_t const *p, double x, double y, char const *text)
{
    float px = (float)x, py = (float)y;
    curve_t c = { .x = { &px, 1 }, .y = { &py, 1 }, .n = 1, .axis = AXIS_LEFT };
    int a, b, w = ui_text_width(UI_SMALL, text);
    if(!plot_pixel(p, &c, 0, &a, &b)) return;
    a -= w / 2;
    b -= 4;
    if(a < p->x || b < p->y || a + w > p->x + p->w || b + 9 > p->y + p->h) return;
    draw_rect(a - 1, b - 1, a + w, b + 9, WHITE);
    ui_text(UI_SMALL, a - UI_X, b - UI_Y, 0, UI_GRAY, text);
}
