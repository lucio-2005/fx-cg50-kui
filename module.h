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
} py_screen_t;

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

/* Prepare the forms, when the module is imported */
void form_init(void);
extern mp_obj_fun_builtin_var_t const form_obj;
