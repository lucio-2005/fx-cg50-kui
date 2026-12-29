/* Text being typed, with a cursor, SHIFT, ALPHA and a table of symbols */
#pragma once
#include "core/ui.h"

/* Longest text, in bytes */
#define UI_TEXT 255

/* UI_EDIT_NUMBER is for formulas, as in core/formula.h */
enum { UI_EDIT_TEXT, UI_EDIT_INT, UI_EDIT_NUMBER };

typedef struct
{
    char text[UI_TEXT + 1];
    uint8_t len, cursor;                /* in bytes */
    uint8_t kind;
    uint8_t shift, alpha;               /* 0: off, 1: for one key, 2: locked */
    uint8_t lower;                      /* small letters */
    uint8_t symbols;                    /* a list is open */
    uint8_t symbol, constant;           /* selected ones */
    uint8_t modified;                   /* since ui_edit_start() */
    /* For UI_EDIT_NUMBER: unit, if it can have a prefix, and which one */
    char unit[9];
    uint8_t prefixes, prefix;
} ui_edit_t;

/* Unit of a number, for ui_edit_start(). It's shown at the right with its prefix,
   which F5 and F6 change. */
void ui_edit_unit(ui_edit_t *e, char const *unit, int with_prefixes);
/* Start with a text. Returns 0 if it's too long. Small letters stay as they
   were. */
int ui_edit_start(ui_edit_t *e, char const *text, int len, int kind);
/* Returns 1 if the key was used. Leaves out EXE and EXIT, except when the table
   of symbols is open. Up and down are only used in fractions. */
int ui_edit_key(ui_edit_t *e, int key);
/* Text of a formula for calculations. Returns its length, or -1. */
int ui_edit_calculation(ui_edit_t const *e, char *text, int max);
/* Go to a part of a formula where nothing was typed, if there's one */
int ui_edit_empty(ui_edit_t *e);
/* Height of the field, from UI_FIELD to UI_FIELD_MAX */
int ui_edit_height(ui_edit_t const *e);
/* Draw inside of an empty box. If it doesn't fit, it follows the cursor. */
void ui_edit_draw(ui_edit_t const *e, int x1, int y1, int x2, int y2);
/* SHIFT and ALPHA at the right of the title, F-keys and table of symbols */
void ui_edit_extras(ui_edit_t const *e);
