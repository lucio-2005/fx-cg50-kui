/* Lists of any length, messages, questions and progress */
#include "module.h"
#include "py/objexcept.h"
#include "py/objtype.h"
#include <string.h>

/* Raises Cancel. A module can't make an exception of its own class. */
static mp_obj_t cancel;

/*** Lists ***/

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

void pick_draw(ui_screen_t *base)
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

int pick_key(ui_screen_t *base, int key)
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
    int y = ui_dialog(text, 48);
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
    s.py.base.window = 1;
    s.py.base.key = dialog_key;
    s.py.base.timer = screen_timer;
    s.text = is_type(text, type_str) ? text : call1(type_str, text);
    s.question = question;
    if(screen_wait(&s, sizeof s)) {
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

/*** Running ***/

/* loop(): show the screens and wait for keys, until all of them are closed */
static mp_obj_t loop(void)
{
    stack_check();
    ui_run();
    return mp_const_none;
}
static MP_DEFINE_CONST_FUN_OBJ_0(loop_obj, loop);

/* failed() -> int: clean up after an exception, and return how many screens are
   left */
static mp_obj_t failed(void)
{
    return mp_obj_new_int(ui_failed());
}
static MP_DEFINE_CONST_FUN_OBJ_0(failed_obj, failed);

/* where(e) -> (file, line) of an error, in the app and not in kui, or None.
   sys.print_exception() can't be used, as PythonExtra+ always sends it to the
   shell. */
static int errors;

static mp_obj_t where(mp_obj_t e)
{
    errors++;
    /* Exceptions of a class from the app have MicroPython's own one inside */
    if(mp_obj_get_type(e)->flags & MP_TYPE_FLAG_INSTANCE_TYPE)
        e = ((mp_obj_instance_t *)MP_OBJ_TO_PTR(e))->subobj[0];
    mp_obj_exception_t *exc = MP_OBJ_TO_PTR(e);

    /* Three values for each function, from the inner one to the outer one */
    for(size_t i = 0; exc->traceback_data && i + 2 < exc->traceback_len; i += 3) {
        mp_obj_t file = MP_OBJ_NEW_QSTR(exc->traceback_data[i]);
        char const *name = mp_obj_str_get_str(file);
        /* The Python code in kui is in "<string>" */
        if(name[0] == '<')
            continue;
        mp_obj_t pair[2] = { file, mp_obj_new_int(exc->traceback_data[i + 1]) };
        return mp_obj_new_tuple(2, pair);
    }
    return mp_const_none;
}
static MP_DEFINE_CONST_FUN_OBJ_1(where_obj, where);

/* _errors() -> int: for the tests, how many errors were shown */
static mp_obj_t get_errors(void)
{
    return mp_obj_new_int(errors);
}
static MP_DEFINE_CONST_FUN_OBJ_0(errors_obj, get_errors);

void dialog_init(void)
{
    static char const code[] =
        "class Cancel(Exception):pass\n"
        "def f():raise Cancel\n"
        "def error(e):\n"
        " t=type(e).__name__\n"
        " if str(e):t+=': '+str(e)\n"
        " t=t[:110]\n"
        " w=where(e)\n"
        " if w:t+='\\n%s, line %d'%(w[0].split('/')[-1],w[1])\n"
        " return t\n"
        /* AC/ON isn't an Exception, so it always stops the program */
        "def run():\n"
        " while 1:\n"
        "  try:return loop()\n"
        "  except Cancel:\n"
        "   if not failed():return\n"
        "  except Exception as e:\n"
        "   if not failed():raise\n"
        "   message(error(e))\n";
    mp_obj_t dict = mp_obj_new_dict(12);
    mp_obj_dict_store(dict, MP_OBJ_NEW_QSTR(MP_QSTR_loop),
        MP_OBJ_FROM_PTR(&loop_obj));
    mp_obj_dict_store(dict, MP_OBJ_NEW_QSTR(MP_QSTR_where),
        MP_OBJ_FROM_PTR(&where_obj));
    mp_obj_dict_store(dict, MP_OBJ_NEW_QSTR(MP_QSTR_failed),
        MP_OBJ_FROM_PTR(&failed_obj));
    mp_obj_dict_store(dict, MP_OBJ_NEW_QSTR(MP_QSTR_message),
        MP_OBJ_FROM_PTR(&message_obj));
    mp_obj_t args[2] = { mp_obj_new_str(code, sizeof code - 1), dict };
    mp_call_function_n_kw(mp_load_global(MP_QSTR_exec), 2, 0, args);
    cancel = mp_obj_subscr(dict, mp_obj_new_str("f", 1), MP_OBJ_SENTINEL);

    mp_store_global(MP_QSTR__cancel, cancel);
    mp_store_global(MP_QSTR__where, MP_OBJ_FROM_PTR(&where_obj));
    mp_store_global(MP_QSTR__errors, MP_OBJ_FROM_PTR(&errors_obj));
    mp_store_global(MP_QSTR_Cancel, mp_obj_subscr(dict,
        MP_OBJ_NEW_QSTR(MP_QSTR_Cancel), MP_OBJ_SENTINEL));
    /* run(): show the screens and wait for keys, until all of them are closed.
       Errors appear in a message. */
    mp_store_global(MP_QSTR_run, mp_obj_subscr(dict,
        MP_OBJ_NEW_QSTR(MP_QSTR_run), MP_OBJ_SENTINEL));
    mp_store_global(MP_QSTR_pick, MP_OBJ_FROM_PTR(&pick_obj));
    mp_store_global(MP_QSTR_message, MP_OBJ_FROM_PTR(&message_obj));
    mp_store_global(MP_QSTR_confirm, MP_OBJ_FROM_PTR(&confirm_obj));
    mp_store_global(MP_QSTR_progress, MP_OBJ_FROM_PTR(&progress_obj));
}
