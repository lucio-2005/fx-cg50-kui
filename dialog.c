/* Lists of any length, messages, questions and progress */
#include "module.h"
#include <string.h>

/* Raises Cancel. A module can't make an exception of its own class. */
static mp_obj_t cancel;

/*** Lists ***/

typedef struct {
    py_screen_t py;
    mp_obj_t title, items, chosen;
    int first;
} pick_t;

/* Number of items, which are a list of strings or a tuple (number, function).
   If [i] is one of them, *text is its text. This can call the app's function. */
static int get_item(mp_obj_t obj, int i, mp_obj_t *text)
{
    size_t n;
    mp_obj_t *items;

    mp_obj_get_array(obj, &n, &items);
    if(n == 2 && is_type(items[0], type_int)) {
        int count = get_int(items[0]);
        if(i >= 0 && i < count)
            *text = call1(items[1], mp_obj_new_int(i));
        return count < 0 ? 0 : count > 9999999 ? 9999999 : count;
    }
    if(i >= 0 && i < (int)n)
        *text = items[i];
    return n;
}

static void pick_draw(ui_screen_t *base)
{
    pick_t *s = (pick_t *)base;
    unsigned int id = base->id;
    mp_obj_t text = mp_const_none, items = s->items;

    int n = get_item(items, -1, &text);
    if(s->py.selected >= n)
        s->py.selected = n ? n - 1 : 0;
    if(s->first > n - UI_ROWS)
        s->first = n > UI_ROWS ? n - UI_ROWS : 0;
    if(s->first < s->py.selected - UI_ROWS + 1)
        s->first = s->py.selected - UI_ROWS + 1;
    if(s->first > s->py.selected)
        s->first = s->py.selected;
    int first = s->first, selected = s->py.selected;

    ui_title(mp_obj_str_get_str(s->title));
    if(!n)
        ui_text(UI_LARGE, UI_W / 2, 98, 1, UI_GRAY, "Empty");
    for(int row = 0; row < UI_ROWS && first + row < n; row++) {
        text = mp_const_none;
        get_item(items, first + row, &text);
        if(!ui_exists(id))
            return;
        if(!is_type(text, type_str))
            text = call1(type_str, text);
        port_draw();
        ui_line(row, mp_obj_str_get_str(text), first + row == selected, BLACK);
    }
    /* Long lines stop before the scroll bar */
    draw_rect(UI_X + 378, UI_Y + UI_TOP, SCREEN_W - 1, UI_Y + UI_BOTTOM, WHITE);
    ui_scrollbar(first, UI_ROWS, n);
    fkeys_draw(s->py.fkeys);
}

static int pick_key(ui_screen_t *base, int key)
{
    pick_t *s = (pick_t *)base;
    mp_obj_t text;
    int n = get_item(s->items, -1, &text), i = s->py.selected;

    if(fkeys_key(s->py.fkeys, key))
        return 1;
    if(!n)
        return 0;
    if(i >= n)
        i = n - 1;
    if(key == PORT_KEY_DOWN)
        i = i + 1 < n ? i + 1 : 0;
    else if(key == PORT_KEY_UP)
        i = i ? i - 1 : n - 1;
    else if(key == PORT_KEY_RIGHT) {
        i = i + UI_ROWS < n ? i + UI_ROWS : n - 1;
        s->first += UI_ROWS;
    }
    else if(key == PORT_KEY_LEFT) {
        i = i > UI_ROWS ? i - UI_ROWS : 0;
        s->first = s->first > UI_ROWS ? s->first - UI_ROWS : 0;
    }
    else if(key == PORT_KEY_EXE) {
        s->py.selected = i;
        if(s->chosen == mp_const_none)
            return 0;
        call1(s->chosen, mp_obj_new_int(i));
        return 1;
    }
    else
        return 0;
    s->py.selected = i;
    return 1;
}

/* pick(title, items, chosen=None, fkeys=()): open a list. chosen(i) is called
   for EXE. Instead of a list, items can be (number, function), where
   function(i) returns the text of an item. */
static mp_obj_t pick(size_t n_args, mp_obj_t const *args, mp_map_t *kw_args)
{
    mp_arg_t const allowed[4] = {
        { MP_QSTR_title, MP_ARG_REQUIRED | MP_ARG_OBJ, { 0 } },
        { MP_QSTR_items, MP_ARG_REQUIRED | MP_ARG_OBJ, { 0 } },
        { MP_QSTR_chosen, MP_ARG_OBJ, { .u_obj = mp_const_none } },
        { MP_QSTR_fkeys, MP_ARG_OBJ, { .u_obj = mp_const_empty_tuple } },
    };
    mp_arg_val_t arg[4];
    mp_obj_t text;
    mp_arg_parse_all(n_args, args, kw_args, 4, allowed, arg);
    mp_obj_str_get_str(arg[0].u_obj);
    get_item(arg[1].u_obj, -1, &text);
    fkeys_check(arg[3].u_obj);

    pick_t s;
    memset(&s, 0, sizeof s);
    s.py.base.draw = pick_draw;
    s.py.base.key = pick_key;
    s.py.base.timer = screen_timer;
    s.title = arg[0].u_obj;
    s.items = arg[1].u_obj;
    s.chosen = arg[2].u_obj;
    s.py.fkeys = arg[3].u_obj;
    screen_open(&s, sizeof s);
    return mp_const_none;
}
static MP_DEFINE_CONST_FUN_OBJ_KW(pick_obj, 2, pick);

/*** Messages and questions ***/

typedef struct {
    py_screen_t py;
    mp_obj_t text;
    int question, yes;
} dialog_t;

static void dialog_draw(ui_screen_t *base)
{
    dialog_t *s = (dialog_t *)base;
    char const *text = mp_obj_str_get_str(s->text);
    if(!s->question) {
        ui_message(text);
        return;
    }
    int y = ui_dialog(text, 2);
    ui_text(UI_LARGE, UI_W / 2, y, 1, BLACK, "Yes:[F1]");
    ui_text(UI_LARGE, UI_W / 2, y + 24, 1, BLACK, "No :[F6]");
}

static int dialog_key(ui_screen_t *base, int key)
{
    dialog_t *s = (dialog_t *)base;
    if(s->question)
        s->yes = key == PORT_KEY_F1;
    if(key == PORT_KEY_EXIT || (s->question ? key == PORT_KEY_F1
        || key == PORT_KEY_F6 : key == PORT_KEY_EXE))
        base->done = 1;
    /* EXIT must not close it, as that would lose the answer */
    return 1;
}

static int dialog(mp_obj_t text, int question)
{
    dialog_t s;
    int yes = 0;
    memset(&s, 0, sizeof s);
    s.py.base.draw = dialog_draw;
    s.py.base.key = dialog_key;
    s.py.base.timer = screen_timer;
    s.text = is_type(text, type_str) ? text : call1(type_str, text);
    s.question = question;
    if(window_wait(&s, sizeof s)) {
        yes = ((dialog_t *)ui_top())->yes;
        ui_back();
    }
    return yes;
}

/* message(text): show a message, and wait for EXIT or EXE */
static mp_obj_t message(mp_obj_t text)
{
    dialog(text, 0);
    return mp_const_none;
}
static MP_DEFINE_CONST_FUN_OBJ_1(message_obj, message);

/* confirm(text) -> bool: ask a question, and return True for yes */
static mp_obj_t confirm(mp_obj_t text)
{
    return mp_obj_new_bool(dialog(text, 1));
}
static MP_DEFINE_CONST_FUN_OBJ_1(confirm_obj, confirm);

/*** Progress ***/

static int last_percent;
static uint32_t last_time;

/* progress(percent, text=""): show how far something is, or -1 if that's not
   known. EXIT raises kui.Cancel. spice.run() and spice.load() can call it. */
static mp_obj_t progress(size_t n_args, mp_obj_t const *args)
{
    int percent = get_int(args[0]), key;
    char const *text = n_args > 1 ? mp_obj_str_get_str(args[1]) : "";

    /* This is also where AC/ON stops it. Don't stay here if a key is held. */
    for(int i = 0; i < 8 && (key = port_wait(1, 0)) != PORT_NO_KEY; i++) {
        if(key != PORT_KEY_EXIT)
            continue;
        last_time = 0;
        mp_obj_t none = mp_const_none;
        mp_call_function_n_kw(cancel, 0, 0, &none);
    }

    /* Showing it takes time, so only do it 5 times a second */
    uint32_t now = port_ms();
    if(last_time && now >= last_time && now - last_time < 200
        && percent >= last_percent && percent < 100)
        return mp_const_none;
    last_percent = percent;
    port_draw();
    draw_rect(0, 0, SCREEN_W - 1, SCREEN_H - 1, WHITE);
    ui_progress(percent, *text ? text : "Please wait");
    port_show();
    last_time = port_ms();
    return mp_const_none;
}
static MP_DEFINE_CONST_FUN_OBJ_VAR_BETWEEN(progress_obj, 1, 2, progress);

void dialog_init(void)
{
    static char const code[] =
        "class Cancel(Exception):pass\n"
        "def f():raise Cancel\n";
    mp_obj_t dict = mp_obj_new_dict(2);
    mp_obj_t args[2] = { mp_obj_new_str(code, sizeof code - 1), dict };
    mp_call_function_n_kw(mp_load_global(MP_QSTR_exec), 2, 0, args);
    cancel = mp_obj_subscr(dict, mp_obj_new_str("f", 1), MP_OBJ_SENTINEL);

    mp_store_global(MP_QSTR__cancel, cancel);
    mp_store_global(MP_QSTR_Cancel, mp_obj_subscr(dict,
        MP_OBJ_NEW_QSTR(MP_QSTR_Cancel), MP_OBJ_SENTINEL));
    mp_store_global(MP_QSTR_pick, MP_OBJ_FROM_PTR(&pick_obj));
    mp_store_global(MP_QSTR_message, MP_OBJ_FROM_PTR(&message_obj));
    mp_store_global(MP_QSTR_confirm, MP_OBJ_FROM_PTR(&confirm_obj));
    mp_store_global(MP_QSTR_progress, MP_OBJ_FROM_PTR(&progress_obj));
}
