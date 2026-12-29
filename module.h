/* What the files with functions for Python share */
#pragma once
#include "py/dynruntime.h"
#include "core/screen.h"
#include "core/edit.h"

/* mp_obj_get_int() is unsigned in native modules */
static inline int get_int(mp_obj_t obj)
{
    return (int)mp_obj_get_int(obj);
}

/* A screen with Python functions. Python finds these objects because the screen
   is in port_calloc()'s list. The objects are always read again when they're
   used, as lists can change. Other kinds of screens start with this. */
typedef struct {
    ui_screen_t base;
    mp_obj_t draw, key, fkeys, timer;
    /* Row, icon or field, for selected(). In tables, also the column plus 1. */
    int selected, column;
} py_screen_t;

/* Call a Python function with one value */
static inline mp_obj_t call1(mp_obj_t function, mp_obj_t arg)
{
    return mp_call_function_n_kw(function, 1, 0, &arg);
}

/* Open a screen, by copying a structure that starts with py_screen_t. Raises an
   exception if it isn't possible. */
void screen_open(void const *values, size_t size);
/* Raise an exception if there's a mistake in the F-keys */
void fkeys_check(mp_obj_t fkeys);
void fkeys_draw(mp_obj_t fkeys);
/* Call the function of an F-key. Returns 0 if the key doesn't have one. */
int fkeys_key(mp_obj_t fkeys, int key);
/* The function of ui_screen_t that calls the one of py_screen_t */
void screen_timer(ui_screen_t *base);

/* Open a screen or window and wait until it's answered. Returns 1 if it was;
   read its result from ui_top() and then close it. */
int screen_wait(void const *values, size_t size);
/* Raise an exception if the stack is getting full. Call it before ui_run(). */
void stack_check(void);

/* A list, in dialog.c */
typedef struct {
    py_screen_t py;
    mp_obj_t title, items, chosen;
    int first;
} pick_t;
void pick_draw(ui_screen_t *base);
int pick_key(ui_screen_t *base, int key);

/* Call one of the functions in a dictionary, with the same arguments */
mp_obj_t forward(mp_obj_t functions, qstr name, size_t n_args,
    mp_obj_t const *args, mp_map_t *kw_args);

/* Python's types */
extern mp_obj_t type_str, type_int, type_float, type_bool;
static inline int is_type(mp_obj_t obj, mp_obj_t type)
{
    return MP_OBJ_FROM_PTR(mp_obj_get_type(obj)) == type;
}

/* A type of value that can be shown and typed, in form.c */
enum { BUTTON, TEXT, INT, DECIMAL, SWITCH, CHOICE, CUSTOM, MATRIX,
    RESULT };
typedef struct {
    int kind;
    mp_obj_t label;
    mp_obj_t key;               /* or the function of a button or result */
    mp_obj_t type;
    char const *unit;           /* NULL if it isn't shown as a formula */
    int matrix;                 /* also for a RESULT. The type is [type of cells] */
} field_t;
/* Set the kind, type and unit, or raise an exception if there's no such type */
void type_read(field_t *f, mp_obj_t type);
/* A value as a Python string. This can call a function of the app. */
mp_obj_t type_text(field_t const *f, mp_obj_t value);
/* Position of a value in the list of a CHOICE, or -1 */
int type_option(field_t const *f, mp_obj_t value, int *count);
/* Start typing. Returns 0 if the text is too long. */
int type_edit(ui_edit_t *e, char const *text, int length, field_t const *f);
/* Read what was typed. Returns 0 if it isn't possible, and then *value is a
   message. This can call a function of the app, which can free [e]. */
int type_typed(ui_edit_t *e, field_t const *f, mp_obj_t *value);

/* Open a table for a matrix of a form, which changes values[key]. If [form] is 0,
   it can't be changed. */
void table_open(mp_obj_t title, mp_obj_t rows, mp_obj_t type, unsigned int form,
    mp_obj_t key);
/* Tell a form that a matrix has changed */
void form_changed(unsigned int form, mp_obj_t key);
/* LaTeX for a matrix */
mp_obj_t matrix_latex(mp_obj_t matrix);
/* Draw a formula in the middle between two lines, if it fits */
void formula_between(char const *latex, int y1, int y2);

/* Add the functions of form.c, dialog.c, files.c, graph.c, eng.c, table.c,
   matmath.c, schema.c, editor.c and netlist.c, when the module is imported */
void form_init(void);
void dialog_init(void);
void files_init(void);
void graph_init(void);
void eng_init(void);
void table_init(void);
void matmath_init(void);
void schema_init(void);
void editor_init(void);
void netlist_init(void);
mp_obj_t eng_parse(void);
/* The type number(unit) */
mp_obj_t eng_number(mp_obj_t unit);
