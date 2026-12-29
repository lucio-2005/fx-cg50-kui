/* plot(), smith() and polar(): screens with graphs. The graphs themselves are in
   the folder plot. */
#include "module.h"
#include <string.h>
#include "plot/plot.h"
#include "port/memory.h"

/* Points of a curve that comes from a function */
#define SAMPLES 321

/* From the Python code below */
static mp_obj_t sample, show_curves, show_window;

enum { NORMAL, SMITH, POLAR };

static uint16_t const colors[PLOT_CURVES] = { RGB(2, 8, 28), RGB(28, 4, 4),
    RGB(0, 17, 6), RGB(26, 14, 0), RGB(20, 2, 24), RGB(0, 19, 23),
    RGB(12, 8, 4), RGB(12, 12, 12) };

typedef struct {
    py_screen_t py;                     /* selected: the curve with the cursor */
    mp_obj_t title, name, unit;
    /* A tuple (name, x, y, unit, function) for each curve. x and y are arrays, or
       x is None for equal steps from x0 to x1. */
    mp_obj_t curves;
    int count;
    uint8_t hidden[PLOT_CURVES];
    curve_t curve[PLOT_CURVES];
    plot_t plot;
    /* All the x values, as they're on the axis. With a function there's no
       limit. */
    double lo, hi;
    int limited;
    int fixed;                          /* y doesn't follow the curves */
    int trace, index;                   /* cursor: on or off, and its point */
    double cursor;                      /* its x value */
    int changed;                        /* the pixels have to be calculated */
    /* For moving faster while a key is held */
    int last_key, repeat;
    uint32_t last_time;

    /* For the Smith chart and polar graphs. Their curves go from -1 to 1. */
    int kind;
    mp_obj_t info;                      /* gives the text on the right */
    double center_x, center_y, zoom;
    curve_t grid[2];                    /* impedance and admittance, or polar */
    int grids;                          /* which ones: bits 0 and 1 */
    int circle;                         /* circle through the cursor */
    num_ticks_t rings;
} graph_t;

void *plot_memory(void *old, int size)
{
    /* Python finds this in the screen, so it isn't from port_calloc() */
    return old ? m_realloc(old, size) : m_malloc(size);
}

/* Get the addresses of the arrays. They can move when the app changes them. */
static void read_numbers(mp_obj_t obj, numbers_t *numbers, int *n)
{
    mp_buffer_info_t buf;
    if(obj == mp_const_none) {
        numbers->data = NULL;
        return;
    }
    mp_get_buffer_raise(obj, &buf, MP_BUFFER_READ);
    if(buf.typecode != 'd' && buf.typecode != 'f')
        mp_raise_TypeError(MP_ERROR_TEXT("need an array of floats"));
    numbers->is_float = buf.typecode == 'f';
    numbers->data = buf.buf;
    int count = buf.len / (numbers->is_float ? 4 : 8);
    if(count < *n)
        *n = count;
}

/* Returns the curve's function, or None */
static mp_obj_t read_curve(graph_t *s, int i)
{
    size_t n;
    mp_obj_t *curves, *values;
    curve_t *c = &s->curve[i];
    mp_obj_get_array(s->curves, &n, &curves);
    mp_obj_get_array(curves[i], &n, &values);
    c->n = 1 << 30;
    read_numbers(values[1], &c->x, &c->n);
    read_numbers(values[2], &c->y, &c->n);
    if(c->axis == AXIS_LEFT || s->plot.axis[AXIS_RIGHT].unit == NULL)
        s->plot.axis[c->axis].unit = mp_obj_str_get_str(values[3]);
    return values[4];
}

static char const *curve_name(graph_t *s, int i)
{
    size_t n;
    mp_obj_t *curves, *values;
    mp_obj_get_array(s->curves, &n, &curves);
    mp_obj_get_array(curves[i], &n, &values);
    return mp_obj_str_get_str(values[0]);
}

static void read_all(graph_t *s)
{
    s->plot.axis[AXIS_X].unit = mp_obj_str_get_str(s->unit);
    s->plot.axis[AXIS_RIGHT].unit = NULL;
    for(int i = 0; i < s->count; i++)
        read_curve(s, i);
}

/* Point of a curve that's closest to the cursor */
static void find_cursor(graph_t *s)
{
    curve_t *c = &s->curve[s->py.selected];
    double best = 1e300;
    if(s->kind != NORMAL) {
        /* Curves of a chart are compared point by point */
        if(s->index >= c->n)
            s->index = c->n ? c->n - 1 : 0;
        return;
    }
    s->index = 0;
    for(int i = 0; i < c->n; i++) {
        double d = num_abs(plot_x(&s->plot, c, i) - s->cursor);
        if(d < best) {
            best = d;
            s->index = i;
        }
    }
}

/* Choose what the y axes show */
static void fit(graph_t *s)
{
    s->plot.right = 0;
    for(int side = AXIS_LEFT; side <= AXIS_RIGHT; side++) {
        axis_t *a = &s->plot.axis[side];
        double lo = 1e300, hi = -1e300;
        int bars = 0;
        for(int i = 0; i < s->count; i++) {
            curve_t *c = &s->curve[i];
            if(c->axis != side || s->hidden[i])
                continue;
            if(side == AXIS_RIGHT)
                s->plot.right = 1;
            if(!s->fixed)
                plot_range(&s->plot, c, &lo, &hi);
            bars |= c->style == STYLE_BARS;
        }
        if(s->fixed)
            continue;
        if(lo > hi) {
            lo = 0;
            hi = 1;
        }
        if(bars && !a->log) {
            if(lo > 0) lo = 0;
            if(hi < 0) hi = 0;
        }
        double size = num_abs(lo) > num_abs(hi) ? num_abs(lo) : num_abs(hi);
        double d = (hi - lo) * 0.05;
        /* Something constant, except for rounding */
        if(hi - lo <= size * 1e-9)
            d = a->log ? 0.5 : size > 1e-290 ? size * 0.05 : 1;
        if(!bars || lo < 0 || a->log) lo -= d;
        /* Bars start at 0, without space under them. If all are 0, there still
           has to be some space. */
        if(!bars || hi > 0 || a->log || hi == lo) hi += d;
        a->lo = lo;
        a->hi = hi;
    }
}

static void no_memory(void)
{
    mp_raise_msg((mp_obj_type_t *)mp_load_global(MP_QSTR_MemoryError), NULL);
}

/* Calculate what's on the screen. Returns 0 if the app's function closed it. */
static int update(graph_t *s)
{
    unsigned int id = s->py.base.id;
    axis_t *a = &s->plot.axis[AXIS_X];
    int functions = 0;

    read_all(s);
    if(!s->changed)
        return 1;
    for(int i = 0; i < s->count; i++) {
        size_t n;
        mp_obj_t *curves, *values;
        mp_obj_t function = read_curve(s, i);
        if(function == mp_const_none || s->hidden[i])
            continue;
        functions = 1;
        double *x = (double *)s->curve[i].x.data;
        for(int k = 0; k < s->curve[i].n; k++) {
            double v = a->lo + (a->hi - a->lo) * k / (SAMPLES - 1);
            x[k] = a->log ? num_pow10(v) : v;
        }
        mp_obj_get_array(s->curves, &n, &curves);
        mp_obj_get_array(curves[i], &n, &values);
        mp_obj_t args[3] = { function, values[1], values[2] };
        mp_call_function_n_kw(sample, 3, 0, args);
        if(!ui_exists(id))
            return 0;
    }
    read_all(s);
    fit(s);
    plot_layout(&s->plot);
    memory_failed();
    for(int i = 0; i < s->count; i++) {
        if(!s->hidden[i] && !plot_calculate(&s->plot, &s->curve[i]))
            no_memory();
    }
    if(functions)
        find_cursor(s);
    s->changed = 0;
    return 1;
}

/*** Drawing ***/

static int append(char *to, int n, int size, char const *text)
{
    for(; *text && n < size - 1; text++)
        to[n++] = *text;
    to[n] = 0;
    return n;
}

/* "v(out)=3.142V  time=1.200ms", instead of the title */
static void draw_values(graph_t *s)
{
    char text[72], number[NUM_TEXT];
    curve_t *c = &s->curve[s->py.selected];
    int n = append(text, 0, 24, curve_name(s, s->py.selected));
    n = append(text, n, sizeof text, "=");
    if(s->index < c->n)
        plot_text(number, &s->plot, c->axis, plot_y(&s->plot, c, s->index));
    else
        strcpy(number, "-");
    n = append(text, n, sizeof text, number);
    n = append(text, n, sizeof text, "  ");
    n = append(text, n, n + 13 < (int)sizeof text ? n + 13 : (int)sizeof text,
        mp_obj_str_get_str(s->name));
    n = append(text, n, sizeof text, "=");
    if(s->index < c->n)
        plot_text(number, &s->plot, AXIS_X, plot_x(&s->plot, c, s->index));
    append(text, n, sizeof text, number);

    int font = ui_text_width(UI_MEDIUM, text) < UI_W - 22 ? UI_MEDIUM : UI_SMALL;
    ui_box(4, 5, 14, 15, c->color);
    ui_text(font, 20, 5, 0, BLACK, text);
}

/* Names of the curves, in the corner */
static void draw_names(graph_t *s)
{
    int w = 0, rows = 0;
    for(int i = 0; i < s->count; i++) {
        if(s->hidden[i])
            continue;
        int t = ui_text_width(UI_SMALL, curve_name(s, i));
        if(t > w) w = t;
        rows++;
    }
    if(rows < 2)
        return;
    if(w > 160) w = 160;
    int x = s->plot.x + s->plot.w - w - 26 - UI_X, y = s->plot.y + 3 - UI_Y;
    ui_box(x, y, x + w + 22, y + 14 * rows + 3, UI_GRAY);
    ui_box(x + 1, y + 1, x + w + 21, y + 14 * rows + 2, WHITE);
    for(int i = 0; i < s->count; i++) {
        if(s->hidden[i])
            continue;
        char name[21];
        append(name, 0, sizeof name, curve_name(s, i));
        ui_box(x + 4, y + 7, x + 13, y + 9, s->curve[i].color);
        ui_text(UI_SMALL, x + 18, y + 4, 0, BLACK, name);
        y += 14;
    }
}

static void graph_draw(ui_screen_t *base)
{
    graph_t *s = (graph_t *)base;
    char const *labels[6] = { 0 };

    if(!update(s))
        return;
    port_draw();
    ui_title(s->trace ? "" : mp_obj_str_get_str(s->title));
    if(s->trace)
        draw_values(s);
    plot_draw_axes(&s->plot);
    for(int i = 0; i < s->count; i++)
        if(!s->hidden[i] && i != s->py.selected)
            plot_draw_curve(&s->plot, &s->curve[i]);
    curve_t *c = &s->curve[s->py.selected];
    if(!s->hidden[s->py.selected]) {
        plot_draw_curve(&s->plot, c);
        if(s->trace)
            plot_draw_cursor(&s->plot, c, s->index);
    }
    if(!s->trace)
        draw_names(s);

    labels[0] = s->trace ? "MOVE" : "TRACE";
    labels[1] = "ALL";
    labels[2] = s->count > 1 ? ">CURVES" : "";
    labels[3] = ">V-WIN";
    ui_fkeys(labels);
}

/*** Keys ***/

/* Change the part of the x axis that's visible */
static void set_x(graph_t *s, double lo, double hi)
{
    axis_t *a = &s->plot.axis[AXIS_X];
    double size = num_abs(lo) > num_abs(hi) ? num_abs(lo) : num_abs(hi);
    if(s->limited) {
        if(hi - lo >= s->hi - s->lo) {
            lo = s->lo;
            hi = s->hi;
        }
        else if(lo < s->lo) {
            hi += s->lo - lo;
            lo = s->lo;
        }
        else if(hi > s->hi) {
            lo -= hi - s->hi;
            hi = s->hi;
        }
    }
    /* More than this can't be written on the axis */
    if(hi - lo < (a->log ? 0.001 : size * 1e-5) || size > (a->log ? 300 : 1e200)
        || hi - lo < 1e-200)
        return;
    if(lo == a->lo && hi == a->hi)
        return;
    a->lo = lo;
    a->hi = hi;
    s->changed = 1;
}

/* Go to the next point that's at least [step] pixels away. Returns 0 if there
   are no more. */
static int next_point(graph_t *s, int direction, int step)
{
    curve_t *c = &s->curve[s->py.selected];
    int x0 = 0, y0 = 0, x, y, found = s->index;
    int start = plot_pixel(&s->plot, c, s->index, &x0, &y0);

    for(int i = s->index + direction; i >= 0 && i < c->n; i += direction) {
        if(!plot_pixel(&s->plot, c, i, &x, &y))
            continue;
        found = i;
        int dx = x > x0 ? x - x0 : x0 - x, dy = y > y0 ? y - y0 : y0 - y;
        if(!start || dx >= step || dy >= (s->kind == NORMAL ? 8 * step : step))
            break;
    }
    if(found == s->index)
        return 0;
    s->index = found;
    return 1;
}

static void move_cursor(graph_t *s, int direction, int step)
{
    axis_t *a = &s->plot.axis[AXIS_X];
    double span = a->hi - a->lo;
    if(!next_point(s, direction, step)) {
        /* A function goes on after the border */
        if(!s->limited)
            set_x(s, a->lo + direction * span / 4, a->hi + direction * span / 4);
        return;
    }
    s->cursor = plot_x(&s->plot, &s->curve[s->py.selected], s->index);
    if(s->cursor < a->lo || s->cursor > a->hi)
        set_x(s, s->cursor - span * (direction > 0 ? 0.75 : 0.25),
            s->cursor + span * (direction > 0 ? 0.25 : 0.75));
}

/* Next curve that isn't hidden */
static void next_curve(graph_t *s, int direction)
{
    int i = s->py.selected;
    do i = (i + direction + s->count) % s->count;
    while(s->hidden[i] && i != s->py.selected);
    if(i == s->py.selected)
        return;
    s->py.selected = i;
    find_cursor(s);
}

static void call_id(mp_obj_t function, unsigned int id)
{
    call1(function, mp_obj_new_int(id));
}

/* Pixels to move the cursor. It gets faster while a key is held. */
static int get_step(graph_t *s, int key)
{
    uint32_t now = port_ms();
    s->repeat = key == s->last_key && now - s->last_time < 250 ?
        s->repeat + 1 : 0;
    s->last_key = key;
    s->last_time = now;
    return s->repeat < 8 ? 1 : s->repeat < 20 ? 3 : 8;
}

static int graph_key(ui_screen_t *base, int key)
{
    graph_t *s = (graph_t *)base;
    axis_t *a = &s->plot.axis[AXIS_X];
    double span = a->hi - a->lo;

    /* Before anything else, as the app may have changed its arrays */
    if(!update(s))
        return 1;

    int step = get_step(s, key);
    if(key == PORT_KEY_LEFT || key == PORT_KEY_RIGHT) {
        int direction = key == PORT_KEY_LEFT ? -1 : 1;
        if(s->trace)
            move_cursor(s, direction, step);
        else
            set_x(s, a->lo + direction * span / 8, a->hi + direction * span / 8);
    }
    else if(key == PORT_KEY_UP || key == PORT_KEY_DOWN) {
        int direction = key == PORT_KEY_UP ? 1 : -1;
        if(s->trace)
            next_curve(s, -direction);
        else {
            for(int side = AXIS_LEFT; side <= AXIS_RIGHT; side++) {
                axis_t *b = &s->plot.axis[side];
                double d = (b->hi - b->lo) / 8 * direction;
                if(num_abs(b->lo + d) > 1e4 * (b->hi - b->lo))
                    continue;
                b->lo += d;
                b->hi += d;
            }
            s->fixed = s->changed = 1;
        }
    }
    else if(key == PORT_KEY_ADD || key == PORT_KEY_SUB) {
        double center = (a->lo + a->hi) / 2;
        if(s->trace && s->cursor >= a->lo && s->cursor <= a->hi)
            center = s->cursor;
        double half = key == PORT_KEY_ADD ? span / 4 : span;
        set_x(s, center - half, center + half);
    }
    else if(key == PORT_KEY_F1)
        s->trace = !s->trace;
    else if(key == PORT_KEY_F2) {
        a->lo = s->lo;
        a->hi = s->hi;
        s->fixed = 0;
        s->changed = 1;
    }
    else if(key == PORT_KEY_F3 && s->count > 1)
        call_id(show_curves, base->id);
    else if(key == PORT_KEY_F4)
        call_id(show_window, base->id);
    else
        return 0;
    return 1;
}

/*** Smith chart and polar graph ***/

static void update_chart(graph_t *s)
{
    read_all(s);
    if(!s->changed)
        return;
    plot_layout_chart(&s->plot, s->center_x, s->center_y, s->zoom);
    memory_failed();
    for(int i = 0; i < 2; i++) {
        curve_t *g = &s->grid[i];
        if(!(s->grids >> i & 1))
            continue;
        if(!g->n && !(s->kind == SMITH ? plot_smith(g, i ? -1 : 1) :
            plot_polar(g, s->rings.last)))
            no_memory();
        if(!plot_calculate(&s->plot, g))
            no_memory();
    }
    for(int i = 0; i < s->count; i++)
        if(!s->hidden[i] && !plot_calculate(&s->plot, &s->curve[i]))
            no_memory();
    s->changed = 0;
}

static void draw_labels(graph_t *s)
{
    plot_t *p = &s->plot;
    char text[NUM_TEXT];
    if(s->kind == POLAR) {
        for(int i = 1; i <= s->rings.last; i++) {
            /* At 75 degrees, between the lines */
            double r = (double)i / s->rings.last;
            num_tick_text(text, &s->rings, i, "");
            plot_draw_label(p, r * 0.258819, r * 0.965926, text);
        }
        plot_draw_label(p, 1.09, 0, "0");
        plot_draw_label(p, 0, 1.09, "90");
        plot_draw_label(p, -1.12, 0, "180");
        plot_draw_label(p, 0, -1.09, "270");
        return;
    }
    /* With both grids, these are for the impedance */
    double sign = s->grids == 2 ? -1 : 1;
    plot_draw_label(p, sign * -1 / 3.0, -0.09, "0.5");
    plot_draw_label(p, 0, -0.09, "1");
    plot_draw_label(p, sign / 3.0, -0.09, "2");
    plot_draw_label(p, sign * -0.72, sign * 0.88, "j0.5");
    plot_draw_label(p, sign * -0.72, sign * -0.88, "-j0.5");
    plot_draw_label(p, 0, sign * 1.09, "j1");
    plot_draw_label(p, 0, sign * -1.09, "-j1");
    plot_draw_label(p, sign * 0.68, sign * 0.88, "j2");
    plot_draw_label(p, sign * 0.68, sign * -0.88, "-j2");
}

static void draw_row(graph_t *s, int y, int curve, char const *text)
{
    char part[21];
    int x = s->plot.x + s->plot.w + 10 - UI_X;
    append(part, 0, sizeof part, text);
    if(curve >= 0)
        ui_box(x, y + 2, x + 10, y + 12, s->curve[curve].color);
    ui_text(UI_MEDIUM, curve >= 0 ? x + 16 : x, y, 0, BLACK, part);
}

static void chart_draw(ui_screen_t *base)
{
    graph_t *s = (graph_t *)base;
    unsigned int id = base->id;
    plot_t *p = &s->plot;
    curve_t *c = &s->curve[s->py.selected];
    char const *labels[6] = { 0 };
    mp_obj_t *rows = NULL;
    size_t n = 0;

    update_chart(s);
    int cursor = s->trace && !s->hidden[s->py.selected] && s->index < c->n;
    if(cursor) {
        mp_obj_t args[2] = { mp_obj_new_int(s->py.selected),
            mp_obj_new_int(s->index) };
        mp_obj_t list = mp_call_function_n_kw(s->info, 2, 0, args);
        if(!ui_exists(id))
            return;
        /* Not in the screen, so Python finds it on the stack */
        mp_obj_get_array(list, &n, &rows);
    }

    port_draw();
    ui_title(mp_obj_str_get_str(s->title));
    for(int i = 1; i >= 0; i--) {
        s->grid[i].color = i ? RGB(19, 27, 31) : RGB(24, 24, 24);
        if(s->grids >> i & 1)
            plot_draw_curve(p, &s->grid[i]);
    }
    plot_draw_circle(p, 1, BLACK);
    draw_labels(s);
    if(cursor && s->circle) {
        double x = plot_x(p, c, s->index), y = plot_y(p, c, s->index);
        if(num_abs(x) < 10 && num_abs(y) < 10)
            plot_draw_circle(p, num_sqrt(x * x + y * y), RGB(31, 18, 0));
    }
    for(int i = 0; i < s->count; i++)
        if(!s->hidden[i] && i != s->py.selected)
            plot_draw_curve(p, &s->curve[i]);
    if(!s->hidden[s->py.selected])
        plot_draw_curve(p, c);
    /* A curve of only one point has to be easy to see */
    for(int i = 0; i < s->count; i++)
        if(!s->hidden[i] && s->curve[i].n == 1)
            plot_draw_point(p, &s->curve[i], 0);

    int y = 26;
    if(cursor) {
        plot_draw_point(p, c, s->index);
        draw_row(s, y, s->py.selected, curve_name(s, s->py.selected));
        for(size_t i = 0; i < n && i < 8; i++)
            draw_row(s, y += 18, -1, mp_obj_str_get_str(rows[i]));
    }
    else for(int i = 0; i < s->count; i++) {
        if(s->hidden[i])
            continue;
        draw_row(s, y, i, curve_name(s, i));
        y += 18;
    }

    labels[0] = s->trace ? "MOVE" : "TRACE";
    labels[1] = "ALL";
    if(s->kind == SMITH) {
        labels[2] = "Z/Y";
        labels[3] = "SWR";
    }
    if(s->count > 1)
        labels[s->kind == SMITH ? 4 : 2] = ">CURVES";
    ui_fkeys(labels);
}

static void set_view(graph_t *s, double x, double y, double zoom)
{
    if(zoom > 16) zoom = 16;
    if(zoom <= 1) {
        zoom = 1;
        x = y = 0;
    }
    s->center_x = x > 1 ? 1 : x < -1 ? -1 : x;
    s->center_y = y > 1 ? 1 : y < -1 ? -1 : y;
    s->zoom = zoom;
    s->changed = 1;
}

static int chart_key(ui_screen_t *base, int key)
{
    graph_t *s = (graph_t *)base;
    curve_t *c = &s->curve[s->py.selected];
    int curves = s->kind == SMITH ? PORT_KEY_F5 : PORT_KEY_F3;

    update_chart(s);
    int step = get_step(s, key), x, y;

    if(key == PORT_KEY_LEFT || key == PORT_KEY_RIGHT || key == PORT_KEY_UP
        || key == PORT_KEY_DOWN) {
        int dx = key == PORT_KEY_LEFT ? -1 : key == PORT_KEY_RIGHT;
        int dy = key == PORT_KEY_DOWN ? -1 : key == PORT_KEY_UP;
        if(!s->trace) {
            if(s->zoom > 1)
                set_view(s, s->center_x + dx * 0.25 / s->zoom,
                    s->center_y + dy * 0.25 / s->zoom, s->zoom);
            return 1;
        }
        if(dy)
            next_curve(s, -dy);
        else
            next_point(s, dx, step);
        /* Follow the cursor */
        c = &s->curve[s->py.selected];
        plot_t *p = &s->plot;
        if(s->zoom > 1 && plot_pixel(p, c, s->index, &x, &y) && (x < p->x
            || y < p->y || x >= p->x + p->w || y >= p->y + p->h))
            set_view(s, plot_x(p, c, s->index), plot_y(p, c, s->index), s->zoom);
    }
    else if(key == PORT_KEY_ADD || key == PORT_KEY_SUB) {
        double zoom = key == PORT_KEY_ADD ? s->zoom * 2 : s->zoom * 0.5;
        if(s->trace && plot_pixel(&s->plot, c, s->index, &x, &y))
            set_view(s, plot_x(&s->plot, c, s->index),
                plot_y(&s->plot, c, s->index), zoom);
        else
            set_view(s, s->center_x, s->center_y, zoom);
    }
    else if(key == PORT_KEY_F1)
        s->trace = !s->trace;
    else if(key == PORT_KEY_F2)
        set_view(s, 0, 0, 1);
    else if(key == PORT_KEY_F3 && s->kind == SMITH) {
        /* Impedance, admittance, both */
        s->grids = s->grids % 3 + 1;
        s->changed = 1;
    }
    else if(key == PORT_KEY_F4 && s->kind == SMITH)
        s->circle = !s->circle;
    else if(key == curves && s->count > 1)
        call_id(show_curves, base->id);
    else
        return 0;
    return 1;
}

/* chart(title, curves, kind, limit, info): open the screen. x and y of the curves
   are from -1 to 1. limit is the value at the border of a polar graph, and
   info(curve, point) returns a list of texts. */
static mp_obj_t chart(size_t n_args, mp_obj_t const *args)
{
    graph_t s;
    size_t n;
    mp_obj_t *items, *values;
    (void)n_args;

    memset(&s, 0, sizeof s);
    s.title = args[0];
    s.curves = args[1];
    s.kind = get_int(args[2]);
    s.info = args[4];
    s.name = s.unit = MP_OBJ_NEW_QSTR(MP_QSTR_);
    mp_obj_str_get_str(s.title);
    mp_obj_get_array(s.curves, &n, &items);
    s.count = n;
    for(int i = 0; i < s.count; i++) {
        mp_obj_get_array(items[i], &n, &values);
        mp_obj_str_get_str(values[0]);
        read_curve(&s, i);
        s.curve[i].axis = AXIS_LEFT;
        s.curve[i].style = get_int(values[5]);
        s.curve[i].color = colors[i];
    }
    num_ticks(&s.rings, 0, mp_obj_get_float_to_d(args[3]), 4);
    s.py.base.draw = chart_draw;
    s.py.base.key = chart_key;
    s.py.base.timer = screen_timer;
    s.zoom = s.grids = s.trace = s.changed = 1;
    screen_open(&s, sizeof s);
    return mp_const_none;
}
static MP_DEFINE_CONST_FUN_OBJ_VAR_BETWEEN(chart_obj, 5, 5, chart);

/* _info(curve, point) -> list: for the tests, the texts of the chart on top */
static mp_obj_t info(mp_obj_t curve, mp_obj_t point)
{
    graph_t *s = (graph_t *)ui_top();
    mp_obj_t args[2] = { curve, point };
    if(!s || s->py.base.draw != chart_draw)
        return mp_const_none;
    return mp_call_function_n_kw(s->info, 2, 0, args);
}
static MP_DEFINE_CONST_FUN_OBJ_2(info_obj, info);

/* limit(value) -> float: round value for the border of a polar graph */
static mp_obj_t limit(mp_obj_t value)
{
    num_ticks_t t;
    double v = mp_obj_get_float_to_d(value);
    if(!(v > 1e-200 && v < 1e200))
        v = 1;
    num_ticks(&t, 0, v, 4);
    /* One more, unless the value is on the last line */
    int n = t.last * t.size < v * (1 - 1e-5) ? t.last + 1 : t.last;
    return mp_obj_new_float_from_d(n * t.size);
}
static MP_DEFINE_CONST_FUN_OBJ_1(limit_obj, limit);

/* si(value, digits=4, unit="", short=False) -> str: text such as "3.142kV". If
   it's short, zeros at the end are left out. */
static mp_obj_t si(size_t n_args, mp_obj_t const *args)
{
    char text[NUM_TEXT];
    double v = mp_obj_get_float_to_d(args[0]);
    int digits = n_args > 1 ? get_int(args[1]) : 4;
    char const *unit = n_args > 2 ? mp_obj_str_get_str(args[2]) : "";
    if(digits < 1 || digits > 8)
        mp_raise_ValueError(MP_ERROR_TEXT("digits must be from 1 to 8"));
    num_format(text, v, digits, n_args > 3 && mp_obj_is_true(args[3]), unit);
    return mp_obj_new_str(text, strlen(text));
}
static MP_DEFINE_CONST_FUN_OBJ_VAR_BETWEEN(si_obj, 1, 4, si);

/*** For the Python code ***/

static graph_t *get_graph(mp_obj_t id)
{
    ui_screen_t *s = ui_find(mp_obj_get_int(id));
    if(!s || (s->draw != graph_draw && s->draw != chart_draw))
        mp_raise_ValueError(MP_ERROR_TEXT("the graph is closed"));
    return (graph_t *)s;
}

/* names(id) -> list of (name, visible) */
static mp_obj_t names(mp_obj_t id)
{
    graph_t *s = get_graph(id);
    mp_obj_t list = mp_obj_new_list(0, NULL);
    for(int i = 0; i < s->count; i++) {
        char const *name = curve_name(s, i);
        mp_obj_t pair[2] = { mp_obj_new_str(name, strlen(name)),
            mp_obj_new_bool(!s->hidden[i]) };
        mp_obj_list_append(list, mp_obj_new_tuple(2, pair));
    }
    return list;
}
static MP_DEFINE_CONST_FUN_OBJ_1(names_obj, names);

/* show(id, curve, visible). The last one can't be hidden. */
static mp_obj_t show(mp_obj_t id, mp_obj_t curve, mp_obj_t visible)
{
    graph_t *s = get_graph(id);
    int i = get_int(curve), others = 0;
    if(i < 0 || i >= s->count)
        return mp_const_none;
    for(int k = 0; k < s->count; k++)
        others += k != i && !s->hidden[k];
    s->hidden[i] = !mp_obj_is_true(visible) && others;
    if(s->hidden[s->py.selected]) {
        read_all(s);
        next_curve(s, 1);
    }
    s->changed = 1;
    return mp_const_none;
}
static MP_DEFINE_CONST_FUN_OBJ_3(show_obj, show);

/* window(id) -> [xmin, xmax, ymin, ymax], and window(id, list) to change it.
   Nothing changes if it isn't possible. */
static mp_obj_t window(size_t n_args, mp_obj_t const *args)
{
    graph_t *s = get_graph(args[0]);
    mp_obj_t *items;
    double v[4];
    size_t n;

    if(n_args < 2) {
        mp_obj_t list = mp_obj_new_list(0, NULL);
        for(int i = 0; i < 4; i++) {
            axis_t *a = &s->plot.axis[i / 2];
            double value = i & 1 ? a->hi : a->lo;
            mp_obj_list_append(list, mp_obj_new_float_from_d(
                a->log ? num_pow10(value) : value));
        }
        return list;
    }
    mp_obj_get_array(args[1], &n, &items);
    for(int i = 0; i < 4; i++) {
        v[i] = i < (int)n ? mp_obj_get_float_to_d(items[i]) : 0;
        if(!num_finite(v[i]))
            return mp_const_none;
        if(s->plot.axis[i / 2].log) {
            if(!(v[i] > 0))
                return mp_const_none;
            v[i] = num_log10(v[i]);
        }
    }
    axis_t *y = &s->plot.axis[AXIS_LEFT];
    double size = num_abs(v[2]) > num_abs(v[3]) ? num_abs(v[2]) : num_abs(v[3]);
    if(v[0] < v[1])
        set_x(s, v[0], v[1]);
    if(v[3] - v[2] > size * 1e-5 && size < 1e200 && v[3] - v[2] > 1e-200
        && (num_abs(v[2] - y->lo) > size * 1e-9
            || num_abs(v[3] - y->hi) > size * 1e-9)) {
        y->lo = v[2];
        y->hi = v[3];
        s->fixed = s->changed = 1;
    }
    return mp_const_none;
}
static MP_DEFINE_CONST_FUN_OBJ_VAR_BETWEEN(window_obj, 1, 2, window);

/* is_num(array) -> bool: is it an array of floats? */
static mp_obj_t is_num(mp_obj_t obj)
{
    mp_buffer_info_t buf;
    mp_get_buffer_raise(obj, &buf, MP_BUFFER_READ);
    return mp_obj_new_bool(buf.typecode == 'd' || buf.typecode == 'f');
}
static MP_DEFINE_CONST_FUN_OBJ_1(is_num_obj, is_num);

/* graph(title, curves, name, unit, logs, x, y): open the screen. x and y are
   None or the ends of the axis. */
static mp_obj_t graph(size_t n_args, mp_obj_t const *args)
{
    graph_t s;
    size_t n;
    mp_obj_t *items, *values;
    int logs = get_int(args[4]);
    (void)n_args;

    memset(&s, 0, sizeof s);
    s.title = args[0];
    s.curves = args[1];
    s.name = args[2];
    s.unit = args[3];
    mp_obj_str_get_str(s.title);
    mp_obj_str_get_str(s.name);
    mp_obj_str_get_str(s.unit);
    s.plot.axis[AXIS_X].log = logs & 1;
    s.plot.axis[AXIS_LEFT].log = s.plot.axis[AXIS_RIGHT].log = logs >> 1 & 1;

    mp_obj_get_array(s.curves, &n, &items);
    s.count = n;
    s.limited = 1;
    char const *first = NULL;
    for(int i = 0; i < s.count; i++) {
        curve_t *c = &s.curve[i];
        size_t length;
        mp_obj_get_array(items[i], &length, &values);
        char const *unit = mp_obj_str_get_str(values[3]);
        if(!first)
            first = unit;
        /* Curves with another unit than the first one use the right axis */
        c->axis = strcmp(unit, first) ? AXIS_RIGHT : AXIS_LEFT;
        c->style = get_int(values[5]);
        c->color = colors[i];
        mp_obj_str_get_str(values[0]);
        if(read_curve(&s, i) != mp_const_none)
            s.limited = 0;
    }
    read_all(&s);

    /* All the x values */
    axis_t *x = &s.plot.axis[AXIS_X];
    if(args[5] != mp_const_none) {
        mp_obj_get_array(args[5], &n, &items);
        double a = mp_obj_get_float_to_d(items[0]);
        double b = mp_obj_get_float_to_d(items[1]);
        if(!num_finite(a) || !num_finite(b) || (x->log && !(a > 0 && b > 0)))
            mp_raise_ValueError(MP_ERROR_TEXT("wrong ends of the x axis"));
        s.lo = x->log ? num_log10(a) : a;
        s.hi = x->log ? num_log10(b) : b;
    }
    else {
        s.lo = 1e300;
        s.hi = -1e300;
    }
    for(int i = 0; i < s.count; i++) {
        curve_t *c = &s.curve[i];
        c->x0 = s.lo;
        c->x1 = s.hi;
        if(args[5] != mp_const_none && !s.limited)
            continue;
        for(int k = 0; c->x.data && k < c->n; k++) {
            double v = plot_x(&s.plot, c, k);
            if(v > 1e299)
                continue;
            if(v < s.lo) s.lo = v;
            if(v > s.hi) s.hi = v;
        }
    }
    if(s.lo > s.hi && args[5] == mp_const_none) {
        s.lo = 0;
        s.hi = 1;
    }
    /* Half a bar on each side */
    double half = 0;
    for(int i = 0; i < s.count; i++)
        if(s.curve[i].style == STYLE_BARS && s.curve[i].n > 1 && !x->log)
            half = (s.hi - s.lo) / (s.curve[i].n - 1) / 2;
    s.lo -= half;
    s.hi += half;
    double size = num_abs(s.lo) > num_abs(s.hi) ? num_abs(s.lo) : num_abs(s.hi);
    if(s.lo > s.hi || size > 1e200)
        mp_raise_ValueError(MP_ERROR_TEXT("wrong ends of the x axis"));
    if(s.hi - s.lo <= size * 1e-5 || s.hi - s.lo < 1e-200) {
        double d = x->log ? 0.5 : size > 1e-190 ? size * 0.05 : 1;
        s.lo -= d;
        s.hi += d;
    }
    x->lo = s.lo;
    x->hi = s.hi;
    s.cursor = (s.lo + s.hi) / 2;

    if(args[6] != mp_const_none) {
        mp_obj_get_array(args[6], &n, &items);
        for(int side = AXIS_LEFT; side <= AXIS_RIGHT; side++) {
            axis_t *y = &s.plot.axis[side];
            y->lo = mp_obj_get_float_to_d(items[0]);
            y->hi = mp_obj_get_float_to_d(items[1]);
            if(y->log && y->lo > 0 && y->hi > 0) {
                y->lo = num_log10(y->lo);
                y->hi = num_log10(y->hi);
            }
            else if(y->log)
                y->hi = y->lo;
            size = num_abs(y->lo) > num_abs(y->hi) ? num_abs(y->lo) :
                num_abs(y->hi);
            if(!(y->hi - y->lo > size * 1e-5) || !(size < 1e200)
                || y->hi - y->lo < 1e-200)
                mp_raise_ValueError(MP_ERROR_TEXT("wrong ends of the y axis"));
        }
        s.fixed = 1;
    }

    s.py.base.draw = graph_draw;
    s.py.base.key = graph_key;
    s.py.base.timer = screen_timer;
    s.trace = s.changed = 1;
    find_cursor(&s);
    if(s.index < s.curve[0].n && s.limited)
        s.cursor = plot_x(&s.plot, &s.curve[0], s.index);
    screen_open(&s, sizeof s);
    return mp_const_none;
}
static MP_DEFINE_CONST_FUN_OBJ_VAR_BETWEEN(graph_obj, 7, 7, graph);

/* The module's own variables. The Python code is only compiled when the first
   graph opens, as that takes a while. */
static mp_obj_t module, exec, code_dict;

static void start_code(void)
{
    if(code_dict)
        return;
    static char const code[] =
        "from array import array\n"
        "import math\n"
        "N=(int,float,complex)\n"
        "nan=float('nan')\n"
        /* Arrays of floats are used directly. For complex numbers it's the
           absolute value. */
        "def num(v):\n"
        " if isinstance(v,array) and is_num(v):return v\n"
        " return array('d',[abs(i) if isinstance(i,complex)else i for i in v])\n"
        "def pair(v):return isinstance(v,tuple)and len(v)==2\n"
        "def plot(title,x,curves,name='x',unit='',log='',y=None):\n"
        " e=None\n"
        " if pair(x) and isinstance(x[0],N):e=x;x=None\n"
        " elif x is not None:x=num(x)\n"
        " a=[]\n"
        " m=1\n"
        " for c in curves:\n"
        "  n,v=c[:2]\n"
        "  X=x\n"
        "  f=None\n"
        "  if callable(v):\n"
        "   if not e:raise ValueError('x must be (first, last) for functions')\n"
        "   f=v\n"
        "   X=array('d',bytes(2568))\n"
        "   v=array('d',bytes(2568))\n"
        "  else:\n"
        "   if pair(v) and not isinstance(v[0],N):X=num(v[0]);v=v[1]\n"
        "   v=num(v)\n"
        "   if X is not None and len(X)!=len(v):"
            "raise ValueError('x and y have different lengths')\n"
        "  m=max(m,len(v))\n"
        "  a.append((n,X,v,c[2] if len(c)>2 else '',f,"
            "('line','points','bars').index(c[3]) if len(c)>3 else 0))\n"
        " if not 0<len(a)<9:raise ValueError('need 1 to 8 curves')\n"
        " if not e and any(c[1] is None for c in a):e=0,m-1\n"
        " graph(title,a,name,unit,('x' in log)+2*('y' in log),e,y)\n"
        /* The app's function, where it exists */
        "def sample(f,x,y):\n"
        " for i in range(len(x)):\n"
        "  try:v=f(x[i])\n"
        "  except (ValueError,ZeroDivisionError,OverflowError):v=nan\n"
        "  y[i]=nan if isinstance(v,complex) else v\n"
        "def curves(g):\n"
        " n=names(g)\n"
        " d={i:v for i,(_,v) in enumerate(n)}\n"
        " def f(i):\n"
        "  show(g,i,d[i])\n"
        "  d.update({i:v for i,(_,v) in enumerate(names(g))})\n"
        " form('CURVES',[(v[0],i,bool) for i,v in enumerate(n)],d,f)\n"
        "def view(g):\n"
        " w=window(g)\n"
        /* Short numbers, but keep the exact ones where nothing changed */
        " r=[float('%.5g'%v) for v in w]\n"
        " d=dict(enumerate(r))\n"
        " form('V-WINDOW',[(v,i,float) for i,v in "
            "enumerate(('X min','X max','Y min','Y max'))],d,"
            "lambda i:window(g,[w[k] if d[k]==r[k] else d[k] for k in range(4)]))\n"
        /* Smith chart and polar graph. Open one with the points of each curve as
           complex numbers. */
        "def points(title,curves,p,kind,m,info):\n"
        " a=[]\n"
        " for c,q in zip(curves,p):\n"
        "  s=c[2] if len(c)>2 else 'points' if len(q)==1 else 'line'\n"
        "  a.append((c[0],array('d',[v.real/m for v in q]),"
            "array('d',[v.imag/m for v in q]),'',None,('line','points').index(s)))\n"
        " if not 0<len(a)<9:raise ValueError('need 1 to 8 curves')\n"
        " chart(title,a,kind,m,info)\n"
        "def many(v):return [v] if isinstance(v,N) else v\n"
        "def smith(title,curves,x=None,name='f',unit='Hz',z0=50,kind='z'):\n"
        " if kind not in('z','y','s'):raise ValueError(\"kind must be 'z', 'y' or 's'\")\n"
        /* Reflection coefficient */
        " def s(v):\n"
        "  if kind=='s':return complex(v)\n"
        "  v=v/z0 if kind=='z' else v*z0\n"
        "  try:g=1 if abs(v)>1e99 else (v-1)/(v+1)\n"
        "  except ZeroDivisionError:g=nan\n"
        "  return complex(g if kind=='z' else -g)\n"
        " p=[[s(v) for v in many(c[1])] for c in curves]\n"
        " def info(c,i):\n"
        "  g=p[c][i]\n"
        "  l=[]\n"
        "  f=x[i] if x is not None and i<len(x) else 0\n"
        "  if f:l.append(name+'='+si(f,5,unit))\n"
        "  if abs(1-g)<1e-9:l.append('Z=open')\n"
        "  else:\n"
        "   z=z0*(1+g)/(1-g)\n"
        "   r=z.real\n"
        "   X=z.imag\n"
        "   e=1e-9*(abs(z)+abs(z0))\n"
        "   if abs(r)<e:r=0\n"
        "   if abs(X)<e:X=0\n"
        "   l+=['Z='+si(r),' %sj%s ohm'%('-' if X<0 else '+',si(abs(X)))]\n"
        "   if f and unit=='Hz' and X:\n"
        "    w=2*math.pi*f\n"
        "    l.append('L='+si(X/w,4,'H') if X>0 else 'C='+si(-1/w/X,4,'F'))\n"
        "  m=abs(g)\n"
        "  l+=['S='+si(m),'angle=%.1fdeg'%math.degrees(math.atan2(g.imag,g.real)),"
            "'SWR='+(si((1+m)/(1-m)) if m<.999999 else 'inf' if m<1.000001 else '-'),"
            "'RL='+(si(-20*math.log(m,10),4,'dB') if m>1e-9 else 'inf')]\n"
        "  return l\n"
        " points(title,curves,p,1,1,info)\n"
        "def polar(title,curves,x=None,name='x',unit='',top=None):\n"
        " p=[]\n"
        " t=[]\n"
        " for c in curves:\n"
        "  v=many(c[1])\n"
        "  a=None\n"
        "  if callable(v):\n"
        "   a=range(0,361,2)\n"
        "   r=array('d',bytes(1448))\n"
        "   sample(v,a,r)\n"
        "  elif pair(v) and not isinstance(v[0],N):a,r=v\n"
        "  if a:v=[r[i]*complex(math.cos(math.radians(a[i])),"
            "math.sin(math.radians(a[i]))) for i in range(min(len(a),len(r)))]\n"
        "  p.append([complex(i) for i in v])\n"
        "  t.append(a and (a,r))\n"
        " m=limit(top or max([0]+[abs(v) for q in p for v in q if abs(v)<1e200]))\n"
        " def info(c,i):\n"
        "  v=p[c][i]\n"
        "  l=[]\n"
        "  if x is not None and i<len(x):l.append(name+'='+si(x[i],5,unit))\n"
        "  if t[c]:return l+['r='+si(t[c][1][i]),'angle=%.1fdeg'%t[c][0][i]]\n"
        "  return l+['r='+si(abs(v)),"
            "'angle=%.1fdeg'%math.degrees(math.atan2(v.imag,v.real)),"
            "'re='+si(v.real),'im='+si(v.imag)]\n"
        " points(title,curves,p,2,m,info)\n";
    mp_obj_t dict = mp_obj_new_dict(32);
    mp_obj_dict_store(dict, MP_OBJ_NEW_QSTR(MP_QSTR_chart),
        MP_OBJ_FROM_PTR(&chart_obj));
    mp_obj_dict_store(dict, MP_OBJ_NEW_QSTR(MP_QSTR_limit),
        MP_OBJ_FROM_PTR(&limit_obj));
    mp_obj_dict_store(dict, MP_OBJ_NEW_QSTR(MP_QSTR_si),
        MP_OBJ_FROM_PTR(&si_obj));
    mp_obj_dict_store(dict, MP_OBJ_NEW_QSTR(MP_QSTR_is_num),
        MP_OBJ_FROM_PTR(&is_num_obj));
    mp_obj_dict_store(dict, MP_OBJ_NEW_QSTR(MP_QSTR_graph),
        MP_OBJ_FROM_PTR(&graph_obj));
    mp_obj_dict_store(dict, MP_OBJ_NEW_QSTR(MP_QSTR_names),
        MP_OBJ_FROM_PTR(&names_obj));
    mp_obj_dict_store(dict, MP_OBJ_NEW_QSTR(MP_QSTR_show),
        MP_OBJ_FROM_PTR(&show_obj));
    mp_obj_dict_store(dict, MP_OBJ_NEW_QSTR(MP_QSTR_window),
        MP_OBJ_FROM_PTR(&window_obj));
    mp_obj_dict_store(dict, MP_OBJ_NEW_QSTR(MP_QSTR_form),
        mp_obj_subscr(module, MP_OBJ_NEW_QSTR(MP_QSTR_form), MP_OBJ_SENTINEL));
    mp_obj_t args[2] = { mp_obj_new_str(code, sizeof code - 1), dict };
    mp_call_function_n_kw(exec, 2, 0, args);

    sample = mp_obj_subscr(dict, MP_OBJ_NEW_QSTR(MP_QSTR_sample),
        MP_OBJ_SENTINEL);
    show_curves = mp_obj_subscr(dict, MP_OBJ_NEW_QSTR(MP_QSTR_curves),
        MP_OBJ_SENTINEL);
    show_window = mp_obj_subscr(dict, MP_OBJ_NEW_QSTR(MP_QSTR_view),
        MP_OBJ_SENTINEL);
    /* Python must not free them */
    mp_obj_dict_store(module, MP_OBJ_NEW_QSTR(MP_QSTR__graph), dict);
    code_dict = dict;
}

/* Call one of the Python functions with the same arguments */
mp_obj_t forward(mp_obj_t functions, qstr name, size_t n_args,
    mp_obj_t const *args, mp_map_t *kw_args)
{
    mp_obj_t all[24];
    size_t n = n_args, names = 0;
    if(n_args + 2 * kw_args->used > 24)
        mp_raise_TypeError(MP_ERROR_TEXT("too many arguments"));
    for(size_t i = 0; i < n_args; i++)
        all[i] = args[i];
    for(size_t i = 0; i < kw_args->alloc; i++) {
        mp_map_elem_t *e = &kw_args->table[i];
        if(e->key == MP_OBJ_NULL || e->key == MP_OBJ_SENTINEL)
            continue;
        all[n++] = e->key;
        all[n++] = e->value;
        names++;
    }
    return mp_call_function_n_kw(mp_obj_subscr(functions, MP_OBJ_NEW_QSTR(name),
        MP_OBJ_SENTINEL), n_args, names, all);
}

/* plot(title, x, curves, name="x", unit="", log="", y=None) */
static mp_obj_t plot(size_t n_args, mp_obj_t const *args, mp_map_t *kw_args)
{
    start_code();
    return forward(code_dict, MP_QSTR_plot, n_args, args, kw_args);
}
static MP_DEFINE_CONST_FUN_OBJ_KW(plot_obj, 0, plot);

/* smith(title, curves, x=None, name="f", unit="Hz", z0=50, kind="z") */
static mp_obj_t smith(size_t n_args, mp_obj_t const *args, mp_map_t *kw_args)
{
    start_code();
    return forward(code_dict, MP_QSTR_smith, n_args, args, kw_args);
}
static MP_DEFINE_CONST_FUN_OBJ_KW(smith_obj, 0, smith);

/* polar(title, curves, x=None, name="x", unit="", top=None) */
static mp_obj_t polar(size_t n_args, mp_obj_t const *args, mp_map_t *kw_args)
{
    start_code();
    return forward(code_dict, MP_QSTR_polar, n_args, args, kw_args);
}
static MP_DEFINE_CONST_FUN_OBJ_KW(polar_obj, 0, polar);

void graph_init(void)
{
    mp_obj_t none = mp_const_none;
    module = mp_call_function_n_kw(mp_load_global(MP_QSTR_globals), 0, 0, &none);
    exec = mp_load_global(MP_QSTR_exec);
    mp_store_global(MP_QSTR__info, MP_OBJ_FROM_PTR(&info_obj));
    mp_store_global(MP_QSTR_si, MP_OBJ_FROM_PTR(&si_obj));
    mp_store_global(MP_QSTR_plot, MP_OBJ_FROM_PTR(&plot_obj));
    mp_store_global(MP_QSTR_smith, MP_OBJ_FROM_PTR(&smith_obj));
    mp_store_global(MP_QSTR_polar, MP_OBJ_FROM_PTR(&polar_obj));
}
