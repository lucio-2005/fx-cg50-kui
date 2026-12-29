/* Drawings of electric circuits from a text with one line for each part, such as
   "R1 3,1 right 4.7k". Positions are on a grid of 16 pixels. */
#pragma once
#include "core/ui.h"

#define CELL 16
#define CIRCUIT_PARTS 64
#define CIRCUIT_WIRES 128
#define CIRCUIT_NAME 8
#define CIRCUIT_VALUE 16

enum { PART_R, PART_L, PART_C, PART_V, PART_I, PART_D, PART_Q, PART_M, PART_U,
    PART_S, PART_T, PART_GND, PART_VCC, PART_NODE, PART_TEXT };

typedef struct { short x1, y1, x2, y2; } rect_t;

typedef struct {
    uint8_t kind, option, flip;
    uint8_t direction;                  /* 0 right, 1 down, 2 left, 3 up */
    int8_t x, y;                        /* first terminal */
    char name[CIRCUIT_NAME], value[CIRCUIT_VALUE];
    /* Set by circuit_layout(), in pixels from the start of the grid */
    rect_t body, name_at, value_at;
} part_t;

typedef struct {
    int8_t x1, y1, x2, y2;
    uint8_t first, last;                /* the wire starts or ends here */
} wire_t;

typedef struct {
    int parts, wires;
    part_t part[CIRCUIT_PARTS];
    wire_t wire[CIRCUIT_WIRES];
    rect_t all;                         /* with the labels */
} circuit_t;

/* Read a text. Returns NULL, or a message about the mistake in *line. */
char const *circuit_read(circuit_t *c, char const *text, int *line);
/* Find places for the names and values, and the size */
void circuit_layout(circuit_t *c);
/* Draw it with the start of the grid at (x, y), and one of the parts, or -1, in
   another color. Nothing is drawn outside of [area]. */
void circuit_draw(circuit_t const *c, int x, int y, int color, int selected,
    rect_t const *area);
/* Unit of the value of a part */
char const *circuit_unit(part_t const *p);
