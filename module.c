/* The functions of kui that Python programs can use */
#include "py/dynruntime.h"
#include "port/port.h"
#include "port/memory.h"
#include "core/draw.h"
#include "core/ui.h"
#include <TeX/TeX.h>

/* mp_obj_get_int() is unsigned in native modules */
static int get_int(mp_obj_t obj)
{
    return (int)mp_obj_get_int(obj);
}

/* Read a list or tuple of strings. The array ends with NULL. */
static void get_strings(mp_obj_t obj, char const **strings, size_t max)
{
    size_t n;
    mp_obj_t *items;
    mp_obj_get_array(obj, &n, &items);
    if(n > max)
        mp_raise_ValueError(MP_ERROR_TEXT("too many labels"));
    for(size_t i = 0; i <= max; i++)
        strings[i] = NULL;
    for(size_t i = 0; i < n; i++)
        strings[i] = mp_obj_str_get_str(items[i]);
}

/*** Parts of the screen ***/

/* title(text): clear the screen and draw a title */
static mp_obj_t title(mp_obj_t text)
{
    char const *str = mp_obj_str_get_str(text);
    port_draw();
    ui_title(str);
    return mp_const_none;
}
static MP_DEFINE_CONST_FUN_OBJ_1(title_obj, title);

/* status(tags): clear the screen and draw boxes with text in the status bar */
static mp_obj_t status(mp_obj_t tags_obj)
{
    char const *tags[9];
    get_strings(tags_obj, tags, 8);
    port_draw();
    ui_status(tags);
    return mp_const_none;
}
static MP_DEFINE_CONST_FUN_OBJ_1(status_obj, status);

/* fkeys(labels): up to 6 labels, above F1 to F6. "" leaves one out, and a ">"
   at the start shows that the key opens something */
static mp_obj_t fkeys(mp_obj_t labels_obj)
{
    char const *labels[7];
    get_strings(labels_obj, labels, 6);
    port_draw();
    ui_fkeys(labels);
    return mp_const_none;
}
static MP_DEFINE_CONST_FUN_OBJ_1(fkeys_obj, fkeys);

/* line(row, text, selected=False, color=BLACK): text in one of the 7 rows */
static mp_obj_t line(size_t n_args, mp_obj_t const *args)
{
    int row = get_int(args[0]);
    char const *str = mp_obj_str_get_str(args[1]);
    int selected = n_args > 2 && mp_obj_is_true(args[2]);
    int color = n_args > 3 ? get_int(args[3]) : BLACK;

    if(row < 0 || row >= UI_ROWS)
        mp_raise_ValueError(MP_ERROR_TEXT("row must be from 0 to 6"));
    port_draw();
    ui_line(row, str, selected, color);
    return mp_const_none;
}
static MP_DEFINE_CONST_FUN_OBJ_VAR_BETWEEN(line_obj, 2, 4, line);

/* scrollbar(first, total): for a list of `total` rows starting at `first` */
static mp_obj_t scrollbar(mp_obj_t first, mp_obj_t total)
{
    port_draw();
    ui_scrollbar(get_int(first), UI_ROWS, get_int(total));
    return mp_const_none;
}
static MP_DEFINE_CONST_FUN_OBJ_2(scrollbar_obj, scrollbar);

/*** Formulas ***/

/* formula(x, y, text, color=BLACK) -> (width, height): draw a formula written
   in LaTeX, with its top left corner at (x, y) */
static mp_obj_t formula(size_t n_args, mp_obj_t const *args)
{
    int x = get_int(args[0]), y = get_int(args[1]);
    char const *str = mp_obj_str_get_str(args[2]);
    int color = n_args > 3 ? get_int(args[3]) : BLACK;

    port_draw();
    struct TeX_Env *e = TeX_parse(str, 1);
    mp_obj_t size[2] = { mp_obj_new_int(TeX_width(e)),
        mp_obj_new_int(TeX_height(e)) };
    TeX_draw(e, x, y, color);
    TeX_free(e);
    return mp_obj_new_tuple(2, size);
}
static MP_DEFINE_CONST_FUN_OBJ_VAR_BETWEEN(formula_obj, 3, 4, formula);

/*** Icon menu ***/

static void icon_formula(int cx, int cy, void const *str)
{
    struct TeX_Env *e = TeX_parse(str, 1);
    TeX_draw(e, cx - TeX_width(e) / 2, cy - TeX_height(e) / 2, WHITE);
    TeX_free(e);
}

/* icons(title, icons, selected): menu of icons, 4 on each line. Each one is a
   tuple (name, color, formula) */
static mp_obj_t icons(mp_obj_t title_obj, mp_obj_t icons_obj, mp_obj_t selected)
{
    struct ui_icon list[24];
    char const *str = mp_obj_str_get_str(title_obj);
    size_t n, fields;
    mp_obj_t *items, *icon;

    mp_obj_get_array(icons_obj, &n, &items);
    if(n > 24)
        mp_raise_ValueError(MP_ERROR_TEXT("too many icons"));
    for(size_t i = 0; i < n; i++) {
        mp_obj_get_array(items[i], &fields, &icon);
        if(fields != 3)
            mp_raise_ValueError(MP_ERROR_TEXT("icons need 3 values"));
        int color = get_int(icon[1]);
        list[i].name = mp_obj_str_get_str(icon[0]);
        list[i].from = color;
        list[i].to = ui_mix(color, BLACK, 96);
        list[i].draw = icon_formula;
        list[i].data = mp_obj_str_get_str(icon[2]);
    }
    int index = get_int(selected);
    if(index < 0 || index >= (int)n)
        mp_raise_ValueError(MP_ERROR_TEXT("no such icon"));
    port_draw();
    ui_icon_menu(str, list, n, index);
    return mp_const_none;
}
static MP_DEFINE_CONST_FUN_OBJ_3(icons_obj, icons);

/*** Screen and keys ***/

/* show(): show what was drawn. Draw everything again after this. */
static mp_obj_t show(void)
{
    port_draw();
    port_show();
    return mp_const_none;
}
static MP_DEFINE_CONST_FUN_OBJ_0(show_obj, show);

/* getkey() -> int: wait for a key, with the same codes as gint.KEY_EXE... */
static mp_obj_t getkey(void)
{
    return mp_obj_new_int(port_getkey());
}
static MP_DEFINE_CONST_FUN_OBJ_0(getkey_obj, getkey);

/*** For the tests ***/

/* _checksum() -> int: number that depends on every pixel that was drawn */
static mp_obj_t checksum(void)
{
    uint32_t h = 2166136261u;
    port_draw();
    for(int i = 0; i < SCREEN_W * SCREEN_H; i++)
        h = (h ^ port_screen[i]) * 16777619u;
    return mp_obj_new_int(h & 0x3fffffff);
}
static MP_DEFINE_CONST_FUN_OBJ_0(checksum_obj, checksum);

/* _blocks() -> int: blocks of memory that weren't freed */
static mp_obj_t blocks(void)
{
    return mp_obj_new_int(memory_blocks());
}
static MP_DEFINE_CONST_FUN_OBJ_0(blocks_obj, blocks);

/* Called by "import": adds the functions to the module */
mp_obj_t mpy_init(mp_obj_fun_bc_t *self, size_t n_args, size_t n_kw,
    mp_obj_t *args)
{
    MP_DYNRUNTIME_INIT_ENTRY
    port_init();
    memory_init();
    TeX_use_builtin_font();
    TeX_intf_pixel(draw_pixel);
    TeX_intf_line(draw_line);

    mp_store_global(MP_QSTR_title, MP_OBJ_FROM_PTR(&title_obj));
    mp_store_global(MP_QSTR_status, MP_OBJ_FROM_PTR(&status_obj));
    mp_store_global(MP_QSTR_fkeys, MP_OBJ_FROM_PTR(&fkeys_obj));
    mp_store_global(MP_QSTR_line, MP_OBJ_FROM_PTR(&line_obj));
    mp_store_global(MP_QSTR_scrollbar, MP_OBJ_FROM_PTR(&scrollbar_obj));
    mp_store_global(MP_QSTR_formula, MP_OBJ_FROM_PTR(&formula_obj));
    mp_store_global(MP_QSTR_icons, MP_OBJ_FROM_PTR(&icons_obj));
    mp_store_global(MP_QSTR_show, MP_OBJ_FROM_PTR(&show_obj));
    mp_store_global(MP_QSTR_getkey, MP_OBJ_FROM_PTR(&getkey_obj));
    mp_store_global(MP_QSTR__checksum, MP_OBJ_FROM_PTR(&checksum_obj));
    mp_store_global(MP_QSTR__blocks, MP_OBJ_FROM_PTR(&blocks_obj));
    MP_DYNRUNTIME_INIT_EXIT
}
