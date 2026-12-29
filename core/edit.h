/* Text being typed, with a cursor, SHIFT, ALPHA and a table of symbols */
#pragma once
#include "core/ui.h"

/* Longest text, in bytes */
#define UI_TEXT 255

/* UI_EDIT_NUMBER is for calculations with prefixes, such as sqrt(2)*4.7k */
enum { UI_EDIT_TEXT, UI_EDIT_INT, UI_EDIT_DECIMAL, UI_EDIT_NUMBER };

typedef struct
{
    char text[UI_TEXT + 1];
    uint8_t len, cursor;                /* in bytes */
    uint8_t kind;
    uint8_t shift, alpha;               /* 0: off, 1: for one key, 2: locked */
    uint8_t lower;                      /* small letters */
    uint8_t symbols, symbol;            /* table is open; selected symbol */
    uint8_t modified;                   /* since ui_edit_start() */
    char unit[9];                       /* for UI_EDIT_NUMBER */
} ui_edit_t;

/* Start with a text. Returns 0 if it's too long. Small letters stay as they
   were. */
int ui_edit_start(ui_edit_t *e, char const *text, int len, int kind);
/* Returns 1 if the key was used. Leaves out EXE, EXIT, up and down, except when
   the table of symbols is open. */
int ui_edit_key(ui_edit_t *e, int key);
/* Unit of a number. It's shown at the right, and on the two F-keys that change
   the prefix. */
void ui_edit_unit(ui_edit_t *e, char const *unit);
/* The end of the text that fits in [letters], with the cursor */
void ui_edit_draw(ui_edit_t const *e, int x, int y, int letters);
/* SHIFT and ALPHA at the right of the title, F-keys and table of symbols */
void ui_edit_extras(ui_edit_t const *e);
