/* Drawings of electric circuits from a text with one line for each part, such as
   "R1 3,1 right 4.7k" or "Q1 5,3 right pnp BC557 bf=200". Positions are on a grid
   of 16 pixels. */
#pragma once
#include "core/ui.h"

#define CELL 16
#define CIRCUIT_PARTS 64
#define CIRCUIT_WIRES 128
#define CIRCUIT_NAME 8
#define CIRCUIT_VALUE 16
#define CIRCUIT_PARAMS 88

enum { PART_R, PART_L, PART_C, PART_V, PART_I, PART_D, PART_Q, PART_M, PART_U,
    PART_S, PART_T, PART_J, PART_GND, PART_VCC, PART_NODE, PART_TEXT, PART_KINDS };

typedef struct { short x1, y1, x2, y2; } rect_t;

typedef struct {
    uint8_t kind, option, flip;
    uint8_t direction;                  /* 0 right, 1 down, 2 left, 3 up */
    int8_t x, y;                        /* first terminal */
    char name[CIRCUIT_NAME], value[CIRCUIT_VALUE];
    char params[CIRCUIT_PARAMS];        /* such as bf=200 is=1e-14 */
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
    int marked;                         /* wires from this one are selected */
} circuit_t;

/* Read a text. Returns NULL, or a message about the mistake in *line. */
char const *circuit_read(circuit_t *c, char const *text, int *line);
/* The opposite. Returns the length, or -1 if it's longer than [max]. */
int circuit_write(circuit_t const *c, char *text, int max);
/* Find places for the names and values, and the size */
void circuit_layout(circuit_t *c);
/* Draw it with the start of the grid at (x, y), and one of the parts, or -1, in
   another color. Nothing is drawn outside of [area]. */
void circuit_draw(circuit_t const *c, int x, int y, int color, int selected,
    rect_t const *area);
/* The part or wire at a place on the grid, or -1. The layout must be done. */
int circuit_part_at(circuit_t const *c, int x, int y);
int circuit_wire_at(circuit_t const *c, int x, int y);
/* Is something connected at a place? */
int circuit_touches(circuit_t const *c, int x, int y);
void circuit_remove_part(circuit_t *c, int i);
void circuit_remove_wire(circuit_t *c, int i);
/* Add lines between two places, first horizontal or first vertical. Returns 0
   if there's no space left. */
int circuit_connect(circuit_t *c, int x1, int y1, int x2, int y2, int horizontal);
/* Go from the start of a part with two ends to the other one */
void circuit_other_end(part_t const *p, int *x, int *y);
/* Letter of a kind with names, or 0 */
char circuit_letter(int kind);
/* What's connected. net[i][k] is the number of the net at terminal k of part i.
   Net 0 is the ground, and the others are from 1 to the number that's returned.
   place[n] is where net n has a terminal. */
#define CIRCUIT_TERMINALS 4
#define CIRCUIT_NETS (CIRCUIT_PARTS * CIRCUIT_TERMINALS + CIRCUIT_WIRES + 1)
typedef struct { int8_t x, y; } place_t;
int circuit_nets(circuit_t const *c, short net[][CIRCUIT_TERMINALS], place_t *place);
/* Number of terminals of a part */
int circuit_terminals(part_t const *p);
/* Give a part the first name that's free, such as R3 */
void circuit_name(circuit_t const *c, part_t *p);
/* Number of options that a kind has, and the word of one of them */
int circuit_options(int kind);
char const *circuit_option(int kind, int option);
/* Unit of the value of a part, or "" if it's a text */
char const *circuit_unit(part_t const *p);
