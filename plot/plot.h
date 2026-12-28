/* Graphs: axes, curves and a cursor. This knows nothing about Python. */
#pragma once
#include "plot/num.h"
#include "core/ui.h"

#define PLOT_CURVES 8

enum { AXIS_X, AXIS_LEFT, AXIS_RIGHT };
enum { STYLE_LINE, STYLE_POINTS, STYLE_BARS };

/* What the axis shows. On logarithmic axes these are the logarithms. */
typedef struct {
    double lo, hi;
    int log;
    char const *unit;
    double scale;                       /* pixels, from plot_layout() */
} axis_t;

/* Numbers of a curve, in the app's memory */
typedef struct {
    void const *data;                   /* NULL: from x0 to x1 */
    int is_float;                       /* 0: double */
} numbers_t;

typedef struct {
    numbers_t x, y;
    double x0, x1;                      /* also logarithms */
    int n;
    int axis;                           /* AXIS_LEFT or AXIS_RIGHT */
    int style;
    int color;
    /* What's visible, in pixels: pairs (x, y). For lines, x = -1 starts a new
       one. From plot_memory(). */
    int16_t *pixels;
    int size, space;
} curve_t;

typedef struct {
    /* The graph on the screen, without its border */
    int x, y, w, h;
    axis_t axis[3];
    int right;                          /* is the right axis used? */
} plot_t;

/* Memory that's freed when nothing points to it any more. Returns NULL if
   there's not enough, and then [old] stays. */
void *plot_memory(void *old, int size);

/* A value as it's on the axis, or infinity if it can't be there */
double plot_x(plot_t const *p, curve_t const *c, int i);
double plot_y(plot_t const *p, curve_t const *c, int i);

/* Leave space for the text of the axes. Call it when the axes change. */
void plot_layout(plot_t *p);
/* Add the values of a curve that are visible to lo and hi */
void plot_range(plot_t const *p, curve_t const *c, double *lo, double *hi);
/* Calculate the pixels of a curve, after plot_layout(). Returns 0 if there
   isn't enough memory. */
int plot_calculate(plot_t const *p, curve_t *c);

void plot_draw_axes(plot_t const *p);
void plot_draw_curve(plot_t const *p, curve_t const *c);
/* Lines of a curve that isn't calculated before, for a few points */
void plot_draw_lines(plot_t const *p, curve_t const *c);
/* Cursor at a point of a curve */
void plot_draw_cursor(plot_t const *p, curve_t const *c, int i);
/* Only the point */
void plot_draw_point(plot_t const *p, curve_t const *c, int i);
/* Pixel of a point. It can be far outside. Returns 0 if there's none. */
int plot_pixel(plot_t const *p, curve_t const *c, int i, int *x, int *y);

/*** Charts: a Smith chart or polar graph ***/

/* These have the same scale in both directions, and x and y from -1 to 1 fill
   the circle. [zoom] is 1 for all of it. */
void plot_layout_chart(plot_t *p, double x, double y, double zoom);
/* Lines of a chart, as a curve of floats from plot_memory(). Lines are separated
   by infinity. Return 0 if there isn't enough memory. */
int plot_smith(curve_t *grid, int sign);
int plot_polar(curve_t *grid, int rings);
/* Circle around the center */
void plot_draw_circle(plot_t const *p, double radius, int color);
/* Text at a position of the chart, if it's visible */
void plot_draw_label(plot_t const *p, double x, double y, char const *text);

/* A value on an axis as text, with enough digits to see the difference between
   two pixels */
void plot_text(char text[NUM_TEXT], plot_t const *p, int axis, double value);
