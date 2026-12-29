/* What the files with functions for Python share */
#pragma once
#include "py/dynruntime.h"
#include "core/screen.h"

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
    /* Row, icon or field, for selected() */
    int selected;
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
extern mp_obj_t type_str, type_int;
static inline int is_type(mp_obj_t obj, mp_obj_t type)
{
    return MP_OBJ_FROM_PTR(mp_obj_get_type(obj)) == type;
}

/* Add the functions of form.c, dialog.c, files.c, graph.c and eng.c, when the module is imported */
void form_init(void);
void dialog_init(void);
void files_init(void);
void graph_init(void);
void eng_init(void);
mp_obj_t eng_parse(void);
