/* The functions of kui that Python programs can use */
#include "module.h"
#include <string.h>
#include "port/memory.h"
#include <TeX/TeX.h>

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

static void raise_MemoryError(void)
{
    mp_raise_msg((mp_obj_type_t *)mp_load_global(MP_QSTR_MemoryError), NULL);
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

/* Where the large formula that's being drawn is. Each of its pixels is 2x2. */
static int large_x, large_y;

static void large_pixel(int x, int y, int color)
{
    x = large_x + 2 * x;
    y = large_y + 2 * y;
    draw_rect(x, y, x + 1, y + 1, color);
}

static void large_line(int x1, int y1, int x2, int y2, int color)
{
    draw_steps(large_x + 2 * x1, large_y + 2 * y1, large_x + 2 * x2,
        large_y + 2 * y2, color, 2);
}

/* formula(x, y, text, color=BLACK, align=0, size=0) -> (width, height): draw a
   formula written in LaTeX, with its top left corner at (x, y). Size 1 is twice
   as large. */
static mp_obj_t formula(size_t n_args, mp_obj_t const *args)
{
    int x = get_int(args[0]), y = get_int(args[1]);
    char const *str = mp_obj_str_get_str(args[2]);
    int color = n_args > 3 ? get_int(args[3]) : BLACK;
    int align = n_args > 4 ? get_int(args[4]) : 0;
    int large = n_args > 5 ? get_int(args[5]) : 0;

    if(align < 0 || align > 2)
        mp_raise_ValueError(MP_ERROR_TEXT("align must be from 0 to 2"));
    if(large < 0 || large > 1)
        mp_raise_ValueError(MP_ERROR_TEXT("size must be 0 or 1"));
    port_draw();
    memory_failed();
    struct TeX_Env *e = TeX_parse(str, 1);
    if(memory_failed()) {
        /* Parts of the formula are missing */
        TeX_free(e);
        raise_MemoryError();
    }
    int w = TeX_width(e) << large, h = TeX_height(e) << large;
    mp_obj_t size[2] = { mp_obj_new_int(w), mp_obj_new_int(h) };
    x -= w * align / 2;
    if(large) {
        large_x = x;
        large_y = y;
        TeX_intf_pixel(large_pixel);
        TeX_intf_line(large_line);
        TeX_draw(e, 0, 0, color);
        TeX_intf_pixel(draw_pixel);
        TeX_intf_line(draw_line);
    }
    else
        TeX_draw(e, x, y, color);
    TeX_free(e);
    return mp_obj_new_tuple(2, size);
}
static MP_DEFINE_CONST_FUN_OBJ_VAR_BETWEEN(formula_obj, 3, 6, formula);

void formula_between(char const *latex, int y1, int y2)
{
    memory_failed();
    struct TeX_Env *e = TeX_parse(latex, 1);
    int w = 0, h = 0;
    if(!memory_failed()) {
        w = TeX_width(e);
        h = TeX_height(e);
    }
    if(w && w <= 370 && h <= y2 - y1 + 1)
        TeX_draw(e, (SCREEN_W - w) / 2, UI_Y + y1 + (y2 - y1 + 1 - h) / 2, BLACK);
    TeX_free(e);
}

/*** Free drawing ***/

/* text(x, y, text, color=BLACK, size=2, align=0) -> width: draw text anywhere.
   The size goes from 0 to 2, and align is 0 for left, 1 for center and 2 for
   right. */
static mp_obj_t text(size_t n_args, mp_obj_t const *args)
{
    int x = get_int(args[0]), y = get_int(args[1]);
    char const *str = mp_obj_str_get_str(args[2]);
    int color = n_args > 3 ? get_int(args[3]) : BLACK;
    int size = n_args > 4 ? get_int(args[4]) : UI_LARGE;
    int align = n_args > 5 ? get_int(args[5]) : 0;

    if(size < 0 || size > 2 || align < 0 || align > 2)
        mp_raise_ValueError(MP_ERROR_TEXT("size and align must be from 0 to 2"));
    port_draw();
    /* These are positions on the whole screen, like for formulas */
    ui_text(size, x - UI_X, y - UI_Y, align, color, str);
    return mp_obj_new_int(ui_text_width(size, str));
}
static MP_DEFINE_CONST_FUN_OBJ_VAR_BETWEEN(text_obj, 3, 6, text);

/* rect(x1, y1, x2, y2, color): filled rectangle, including both corners */
static mp_obj_t rect(size_t n_args, mp_obj_t const *args)
{
    int v[5];
    (void)n_args;
    for(int i = 0; i < 5; i++)
        v[i] = get_int(args[i]);
    port_draw();
    draw_rect(v[0], v[1], v[2], v[3], v[4]);
    return mp_const_none;
}
static MP_DEFINE_CONST_FUN_OBJ_VAR_BETWEEN(rect_obj, 5, 5, rect);

/*** Icon menu ***/

static void icon_formula(int cx, int cy, void const *str)
{
    struct TeX_Env *e = TeX_parse(str, 1);
    TeX_draw(e, cx - TeX_width(e) / 2, cy - TeX_height(e) / 2, WHITE);
    TeX_free(e);
}

#define ICONS 24

/* Read a list of icons, which are tuples (name, color, formula), and return how
   many there are. In a menu they also have a function. */
static int get_icons(mp_obj_t icons_obj, struct ui_icon *list, size_t values)
{
    size_t n, fields;
    mp_obj_t *items, *icon;

    mp_obj_get_array(icons_obj, &n, &items);
    if(n > ICONS)
        mp_raise_ValueError(MP_ERROR_TEXT("too many icons"));
    for(size_t i = 0; i < n; i++) {
        mp_obj_get_array(items[i], &fields, &icon);
        if(fields != values)
            mp_raise_ValueError(MP_ERROR_TEXT("wrong number of values in icon"));
        int color = get_int(icon[1]);
        list[i].name = mp_obj_str_get_str(icon[0]);
        list[i].from = color;
        list[i].to = ui_mix(color, BLACK, 96);
        list[i].draw = icon_formula;
        list[i].data = mp_obj_str_get_str(icon[2]);
    }
    return n;
}

/* icons(title, icons, selected): menu of icons, 4 on each line. This only draws
   it. */
static mp_obj_t icons(mp_obj_t title_obj, mp_obj_t icons_obj, mp_obj_t selected)
{
    struct ui_icon list[ICONS];
    char const *str = mp_obj_str_get_str(title_obj);
    int n = get_icons(icons_obj, list, 3);
    int index = get_int(selected);
    if(index < 0 || index >= n)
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

/*** Screens ***/

/* For the tests: open windows without waiting for an answer */
static int testing;

/* Call a Python function without arguments */
static void call(mp_obj_t function)
{
    /* Not used, but it must point to something */
    mp_obj_t none = mp_const_none;
    mp_call_function_n_kw(function, 0, 0, &none);
}

void screen_open(void const *values, size_t size)
{
    /* Check this first, so that there's nothing to free */
    if(ui_full(((ui_screen_t const *)values)->window))
        mp_raise_msg(&mp_type_RuntimeError, MP_ERROR_TEXT("too many screens"));
    ui_screen_t *s = port_calloc(1, size);
    if(!s)
        raise_MemoryError();
    memcpy(s, values, size);
    ui_open(s);
}

/* Functions that wait can be called from inside each other. Stop before the
   stack is full, as that would crash the calculator. */
void stack_check(void)
{
    if(port_stack() > 8192)
        mp_raise_msg(&mp_type_RuntimeError,
            MP_ERROR_TEXT("too many windows inside each other"));
}

int screen_wait(void const *values, size_t size)
{
    stack_check();
    screen_open(values, size);
    ui_top()->waited = 1;
    return !testing && ui_wait(ui_top()->id);
}

/* Function for one of the F-keys, or None. Sets the label, "" for none. */
static mp_obj_t get_fkey(mp_obj_t fkeys, int i, char const **label)
{
    size_t n, fields;
    mp_obj_t *items, *fkey;

    *label = "";
    mp_obj_get_array(fkeys, &n, &items);
    if(n > 6)
        mp_raise_ValueError(MP_ERROR_TEXT("too many labels"));
    if(i >= (int)n || items[i] == mp_const_none)
        return mp_const_none;
    mp_obj_get_array(items[i], &fields, &fkey);
    if(fields != 2)
        mp_raise_ValueError(MP_ERROR_TEXT("F-keys need a label and a function"));
    *label = mp_obj_str_get_str(fkey[0]);
    return fkey[1];
}

void fkeys_check(mp_obj_t fkeys)
{
    char const *label;
    for(int i = 0; i < 6; i++)
        get_fkey(fkeys, i, &label);
}

void fkeys_draw(mp_obj_t fkeys)
{
    char const *labels[6];
    for(int i = 0; i < 6; i++)
        get_fkey(fkeys, i, &labels[i]);
    port_draw();
    ui_fkeys(labels);
}

int fkeys_key(mp_obj_t fkeys, int key)
{
    char const *label;
    if(key < PORT_KEY_F1 || key > PORT_KEY_F6)
        return 0;
    mp_obj_t fun = get_fkey(fkeys, key - PORT_KEY_F1, &label);
    if(fun == mp_const_none)
        return 0;
    call(fun);
    return 1;
}

static void screen_draw(ui_screen_t *base)
{
    py_screen_t *s = (py_screen_t *)base;
    mp_obj_t fkeys = s->fkeys;
    unsigned int id = base->id;

    call(s->draw);
    if(ui_exists(id))
        fkeys_draw(fkeys);
}

static int screen_key(ui_screen_t *base, int key)
{
    py_screen_t *s = (py_screen_t *)base;
    mp_obj_t fun = s->key;

    if(fkeys_key(s->fkeys, key))
        return 1;
    if(fun == mp_const_none)
        return 0;
    mp_obj_t arg = mp_obj_new_int(key);
    mp_obj_t used = mp_call_function_n_kw(fun, 1, 0, &arg);
    /* Always draw again, except that EXIT closes the screen if it returned
       nothing */
    return key != PORT_KEY_EXIT || mp_obj_is_true(used);
}

void screen_timer(ui_screen_t *base)
{
    call(((py_screen_t *)base)->timer);
}

/* screen(draw, key=None, fkeys=()): open a screen. draw() draws it, and
   key(code) gets the keys. fkeys has a tuple (label, function) or None for each
   F-key. */
static mp_obj_t screen(size_t n_args, mp_obj_t const *args, mp_map_t *kw_args)
{
    mp_arg_t const allowed[3] = {
        { MP_QSTR_draw, MP_ARG_REQUIRED | MP_ARG_OBJ, { 0 } },
        { MP_QSTR_key, MP_ARG_OBJ, { .u_obj = mp_const_none } },
        { MP_QSTR_fkeys, MP_ARG_OBJ, { .u_obj = mp_const_empty_tuple } },
    };
    mp_arg_val_t values[3];
    mp_arg_parse_all(n_args, args, kw_args, 3, allowed, values);
    /* Mistakes should appear here, not when the screen is drawn */
    fkeys_check(values[2].u_obj);

    py_screen_t s = { 0 };
    s.base.draw = screen_draw;
    s.base.key = screen_key;
    s.base.timer = screen_timer;
    s.draw = values[0].u_obj;
    s.key = values[1].u_obj;
    s.fkeys = values[2].u_obj;
    screen_open(&s, sizeof s);
    return mp_const_none;
}
static MP_DEFINE_CONST_FUN_OBJ_KW(screen_obj, 1, screen);

typedef struct {
    py_screen_t py;
    mp_obj_t title, icons;
} menu_t;

static void menu_draw(ui_screen_t *base)
{
    menu_t *s = (menu_t *)base;
    struct ui_icon list[ICONS];
    int n = get_icons(s->icons, list, 4);

    if(s->py.selected >= n)
        s->py.selected = n ? n - 1 : 0;
    ui_icon_menu(mp_obj_str_get_str(s->title), list, n, s->py.selected);
}

static int menu_key(ui_screen_t *base, int key)
{
    menu_t *s = (menu_t *)base;
    size_t n, fields;
    mp_obj_t *items, *icon;
    int open;

    mp_obj_get_array(s->icons, &n, &items);
    int selected = ui_icon_key(s->py.selected, n, key, &open);
    if(selected < 0)
        return 0;
    s->py.selected = selected;
    if(open && selected < (int)n) {
        mp_obj_get_array(items[selected], &fields, &icon);
        if(fields == 4 && icon[3] != mp_const_none)
            call(icon[3]);
    }
    return 1;
}

/* menu(title, icons): open a menu of up to 24 icons. Each one is a tuple
   (name, color, formula, function) */
static mp_obj_t menu(mp_obj_t title_obj, mp_obj_t icons_obj)
{
    struct ui_icon list[ICONS];
    mp_obj_str_get_str(title_obj);
    get_icons(icons_obj, list, 4);

    menu_t s = { 0 };
    s.py.base.draw = menu_draw;
    s.py.base.key = menu_key;
    s.py.base.timer = screen_timer;
    s.title = title_obj;
    s.icons = icons_obj;
    screen_open(&s, sizeof s);
    return mp_const_none;
}
static MP_DEFINE_CONST_FUN_OBJ_2(menu_obj, menu);

/* timer(ms, function): call a function regularly while the screen on top is
   visible, and draw it again. 0 stops it. */
static mp_obj_t timer(mp_obj_t ms_obj, mp_obj_t function)
{
    int ms = get_int(ms_obj);
    py_screen_t *s = (py_screen_t *)ui_top();
    if(ms < 0)
        mp_raise_ValueError(MP_ERROR_TEXT("the time can't be negative"));
    if(!s)
        mp_raise_msg(&mp_type_RuntimeError, MP_ERROR_TEXT("open a screen first"));
    s->timer = function;
    ui_timer(&s->base, ms);
    return mp_const_none;
}
static MP_DEFINE_CONST_FUN_OBJ_2(timer_obj, timer);

/* back(): close the screen on top */
static mp_obj_t back(void)
{
    ui_back();
    return mp_const_none;
}
static MP_DEFINE_CONST_FUN_OBJ_0(back_obj, back);

/* selected() -> int: which row, icon or field of the screen on top is selected.
   For tables, it's (row, column). */
static mp_obj_t selected(void)
{
    py_screen_t *s = (py_screen_t *)ui_top();
    if(s && s->column) {
        mp_obj_t place[2] = { mp_obj_new_int(s->selected),
            mp_obj_new_int(s->column - 1) };
        return mp_obj_new_tuple(2, place);
    }
    return mp_obj_new_int(s ? s->selected : 0);
}
static MP_DEFINE_CONST_FUN_OBJ_0(selected_obj, selected);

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

static ui_screen_t *top(void)
{
    ui_screen_t *s = ui_top();
    if(!s)
        mp_raise_msg(&mp_type_RuntimeError, MP_ERROR_TEXT("open a screen first"));
    return s;
}

/* _draw(): draw the screen on top, without showing it */
static mp_obj_t draw(void)
{
    top();
    ui_draw();
    return mp_const_none;
}
static MP_DEFINE_CONST_FUN_OBJ_0(draw_obj, draw);

/* _press(code) -> bool: act like a key was pressed. True if it did something. */
static mp_obj_t press(mp_obj_t key)
{
    int code = get_int(key);
    top();
    return mp_obj_new_bool(ui_key(code));
}
static MP_DEFINE_CONST_FUN_OBJ_1(press_obj, press);

/* _test(on): if on, windows open without waiting for an answer */
static mp_obj_t test(mp_obj_t on)
{
    testing = mp_obj_is_true(on);
    return mp_const_none;
}
static MP_DEFINE_CONST_FUN_OBJ_1(test_obj, test);

/* _stack() -> int: bytes of the stack in use */
static mp_obj_t stack(void)
{
    return mp_obj_new_int(port_stack());
}
static MP_DEFINE_CONST_FUN_OBJ_0(stack_obj, stack);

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
    form_init();
    dialog_init();
    files_init();
    graph_init();
    eng_init();
    table_init();
    matmath_init();
    schema_init();
    editor_init();
    netlist_init();
    TeX_use_builtin_font();
    TeX_intf_pixel(draw_pixel);
    TeX_intf_line(draw_line);

    mp_store_global(MP_QSTR_title, MP_OBJ_FROM_PTR(&title_obj));
    mp_store_global(MP_QSTR_status, MP_OBJ_FROM_PTR(&status_obj));
    mp_store_global(MP_QSTR_fkeys, MP_OBJ_FROM_PTR(&fkeys_obj));
    mp_store_global(MP_QSTR_line, MP_OBJ_FROM_PTR(&line_obj));
    mp_store_global(MP_QSTR_scrollbar, MP_OBJ_FROM_PTR(&scrollbar_obj));
    mp_store_global(MP_QSTR_text, MP_OBJ_FROM_PTR(&text_obj));
    mp_store_global(MP_QSTR_rect, MP_OBJ_FROM_PTR(&rect_obj));
    mp_store_global(MP_QSTR_formula, MP_OBJ_FROM_PTR(&formula_obj));
    mp_store_global(MP_QSTR_icons, MP_OBJ_FROM_PTR(&icons_obj));
    mp_store_global(MP_QSTR_screen, MP_OBJ_FROM_PTR(&screen_obj));
    mp_store_global(MP_QSTR_menu, MP_OBJ_FROM_PTR(&menu_obj));
    mp_store_global(MP_QSTR_selected, MP_OBJ_FROM_PTR(&selected_obj));
    mp_store_global(MP_QSTR_timer, MP_OBJ_FROM_PTR(&timer_obj));
    mp_store_global(MP_QSTR_back, MP_OBJ_FROM_PTR(&back_obj));
    mp_store_global(MP_QSTR_show, MP_OBJ_FROM_PTR(&show_obj));
    mp_store_global(MP_QSTR_getkey, MP_OBJ_FROM_PTR(&getkey_obj));
    mp_store_global(MP_QSTR__checksum, MP_OBJ_FROM_PTR(&checksum_obj));
    mp_store_global(MP_QSTR__draw, MP_OBJ_FROM_PTR(&draw_obj));
    mp_store_global(MP_QSTR__stack, MP_OBJ_FROM_PTR(&stack_obj));
    mp_store_global(MP_QSTR__test, MP_OBJ_FROM_PTR(&test_obj));
    mp_store_global(MP_QSTR__press, MP_OBJ_FROM_PTR(&press_obj));
    mp_store_global(MP_QSTR__blocks, MP_OBJ_FROM_PTR(&blocks_obj));
    MP_DYNRUNTIME_INIT_EXIT
}
