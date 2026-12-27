/* form(): fields that read and change a Python dictionary */
#include "module.h"
#include <string.h>
#include "core/edit.h"

enum { BUTTON, TEXT, INT, DECIMAL, SWITCH, CHOICE, CUSTOM };

typedef struct {
    int kind;
    mp_obj_t label;
    mp_obj_t key;               /* or the button's function */
    mp_obj_t type;
} field_t;

typedef struct {
    py_screen_t py;
    mp_obj_t title, fields, values, changed;
    /* Shown over the form until a key is pressed, or 0 */
    mp_obj_t message;
    int selected, first;
    int editing;
    ui_edit_t edit;
} form_t;

/* Python's types, and a function that catches errors, as C can't. They're also
   in the module's globals or in the firmware, so that they aren't freed. */
static mp_obj_t type_str, type_int, type_float, type_bool, try;

void form_init(void)
{
    static char const code[] =
        "def t(f,x):\n"
        " try:return True,f(x)\n"
        " except Exception as e:return False,str(e)\n";
    type_str = mp_load_global(MP_QSTR_str);
    type_int = mp_load_global(MP_QSTR_int);
    type_float = mp_load_global(MP_QSTR_float);
    type_bool = mp_load_global(MP_QSTR_bool);

    mp_obj_t dict = mp_obj_new_dict(1);
    mp_obj_t args[2] = { mp_obj_new_str(code, sizeof code - 1), dict };
    mp_call_function_n_kw(mp_load_global(MP_QSTR_exec), 2, 0, args);
    try = mp_obj_subscr(dict, mp_obj_new_str("t", 1), MP_OBJ_SENTINEL);
    mp_store_global(MP_QSTR__try, try);
}

static int is_str(mp_obj_t obj)
{
    return MP_OBJ_FROM_PTR(mp_obj_get_type(obj)) == type_str;
}

static mp_obj_t call1(mp_obj_t function, mp_obj_t arg)
{
    return mp_call_function_n_kw(function, 1, 0, &arg);
}

/* Read one of the fields and return how many there are */
static int get_field(mp_obj_t fields, int i, field_t *f)
{
    size_t n, values;
    mp_obj_t *items, *field;

    mp_obj_get_array(fields, &n, &items);
    if(i < 0 || i >= (int)n)
        return n;
    mp_obj_get_array(items[i], &values, &field);
    if(values != 2 && values != 3)
        mp_raise_ValueError(MP_ERROR_TEXT("fields need 2 or 3 values"));
    mp_obj_str_get_str(field[0]);
    f->label = field[0];
    f->key = field[1];
    f->kind = BUTTON;
    if(values == 2)
        return n;

    f->type = field[2];
    if(f->type == type_str) f->kind = TEXT;
    else if(f->type == type_int) f->kind = INT;
    else if(f->type == type_float) f->kind = DECIMAL;
    else if(f->type == type_bool) f->kind = SWITCH;
    else {
        size_t options;
        mp_obj_t *option;
        mp_obj_get_array(f->type, &options, &option);
        if(!options)
            mp_raise_ValueError(MP_ERROR_TEXT("choice without options"));
        f->kind = is_str(option[0]) ? CHOICE : CUSTOM;
        if(f->kind == CUSTOM && options != 2)
            mp_raise_ValueError(MP_ERROR_TEXT("need functions format and parse"));
        for(size_t k = 0; f->kind == CHOICE && k < options; k++)
            mp_obj_str_get_str(option[k]);
    }
    return n;
}

static mp_obj_t get_value(mp_obj_t values, field_t const *f)
{
    return mp_obj_subscr(values, f->key, MP_OBJ_SENTINEL);
}

/* The value as a Python string. This can call a function of the app. */
static mp_obj_t get_text(mp_obj_t values, field_t const *f)
{
    mp_obj_t value = get_value(values, f), *functions;
    size_t n;

    if(f->kind == SWITCH) {
        int on = mp_obj_is_true(value);
        return mp_obj_new_str(on ? "On" : "Off", on ? 2 : 3);
    }
    if(f->kind == CUSTOM) {
        mp_obj_get_array(f->type, &n, &functions);
        value = call1(functions[0], value);
    }
    return is_str(value) ? value : call1(type_str, value);
}

/* Position of the value in the list of options, or -1 */
static int get_option(mp_obj_t values, field_t const *f, int *count)
{
    size_t n, length, length2;
    mp_obj_t *options;
    char const *text = mp_obj_str_get_data(get_text(values, f), &length);

    mp_obj_get_array(f->type, &n, &options);
    *count = n;
    for(size_t i = 0; i < n; i++) {
        char const *option = mp_obj_str_get_data(options[i], &length2);
        if(length == length2 && !memcmp(text, option, length))
            return i;
    }
    return -1;
}

/*** Drawing ***/

static void form_draw(ui_screen_t *base)
{
    form_t *s = (form_t *)base;
    mp_obj_t fields = s->fields, values = s->values;
    unsigned int before = ui_changes();
    field_t f = { 0 };
    int column = 0, x, y;

    int n = get_field(fields, -1, &f);
    if(s->selected >= n) {
        s->selected = n ? n - 1 : 0;
        s->editing = 0;
    }
    if(s->first < s->selected - UI_ROWS + 1)
        s->first = s->selected - UI_ROWS + 1;
    if(s->first > s->selected)
        s->first = s->selected;
    int first = s->first, selected = s->selected;

    ui_title(mp_obj_str_get_str(s->title));
    /* Colons are after the longest label, up to 20 letters */
    for(int i = 0; i < n; i++) {
        get_field(fields, i, &f);
        int w = ui_text_width(UI_SMALL, mp_obj_str_get_str(f.label));
        if(f.kind != BUTTON && w > column)
            column = w;
    }
    column = (column + 7) / 8;
    if(column > 20)
        column = 20;

    for(int row = 0; row < UI_ROWS && first + row < n; row++) {
        int i = first + row, editing = i == selected && s->editing;
        get_field(fields, i, &f);
        char const *label = mp_obj_str_get_str(f.label), *text = "";
        if(f.kind == BUTTON) {
            port_draw();
            ui_button(row, label, i == selected);
            continue;
        }
        if(!editing) {
            text = mp_obj_str_get_str(get_text(values, &f));
            /* The app's function may have closed the form or changed the list */
            if(ui_changes() != before)
                return;
            n = get_field(fields, -1, &f);
        }
        port_draw();
        int letters = ui_field(row, label, column, text, i == selected, editing,
            &x, &y);
        if(editing)
            ui_edit_draw(&s->edit, x, y, letters);
    }
    ui_scrollbar(first, UI_ROWS, n);

    if(selected >= n)
        return;
    get_field(fields, selected, &f);
    char const *labels[7] = { NULL };
    size_t options;
    mp_obj_t *option;
    if(s->editing)
        ui_edit_extras(&s->edit);
    else if(f.kind == SWITCH) {
        labels[0] = "On";
        labels[1] = "Off";
        ui_fkeys(labels);
    }
    else if(f.kind == CHOICE
        && (mp_obj_get_array(f.type, &options, &option), options <= 6)) {
        for(size_t i = 0; i < options; i++)
            labels[i] = mp_obj_str_get_str(option[i]);
        ui_fkeys(labels);
    }
    else
        fkeys_draw(s->py.fkeys);
    if(s->message)
        ui_message(mp_obj_str_get_str(s->message));
}

/*** Keys ***/

/* Change a value and tell the app. The form may not exist after this. */
static void store(form_t *s, field_t const *f, mp_obj_t value)
{
    mp_obj_t changed = s->changed, key = f->key;
    mp_obj_subscr(s->values, key, value);
    if(changed != mp_const_none)
        call1(changed, key);
}

static void message(form_t *s, char const *str)
{
    s->message = mp_obj_new_str(str, strlen(str));
}

/* Start typing, from the current value or from nothing */
static int start(form_t *s, field_t const *f, int empty)
{
    unsigned int before = ui_changes();
    size_t length = 0;
    char const *text = "";
    int kind = f->kind == INT ? UI_EDIT_INT : f->kind == DECIMAL ?
        UI_EDIT_DECIMAL : UI_EDIT_TEXT;

    if(!empty) {
        text = mp_obj_str_get_data(get_text(s->values, f), &length);
        if(ui_changes() != before)
            return 0;
    }
    if(!ui_edit_start(&s->edit, text, length, kind)) {
        message(s, "Too long to change here");
        return 0;
    }
    return 1;
}

/* Read what was typed. Then move the selection by [move]. */
static void finish(form_t *s, field_t const *f, int move, int n)
{
    unsigned int before = ui_changes();
    mp_obj_t text = mp_obj_new_str(s->edit.text, s->edit.len);
    mp_obj_t value = text, *result, *functions;
    size_t size;

    if(f->kind != TEXT) {
        mp_obj_t args[2] = { f->type, text };
        if(f->kind == CUSTOM) {
            mp_obj_get_array(f->type, &size, &functions);
            args[0] = functions[1];
        }
        mp_obj_get_array(mp_call_function_n_kw(try, 2, 0, args), &size, &result);
        if(ui_changes() != before)
            return;
        value = result[1];
        if(!mp_obj_is_true(result[0])) {
            if(f->kind == INT)
                message(s, "This isn't a whole number");
            else if(f->kind == DECIMAL)
                message(s, "This isn't a number");
            else if(mp_obj_is_true(value))
                s->message = value;
            else
                message(s, "This isn't valid");
            return;
        }
    }
    s->editing = 0;
    if(s->selected + move >= 0 && s->selected + move < n)
        s->selected += move;
    store(s, f, value);
}

static int form_key(ui_screen_t *base, int key)
{
    form_t *s = (form_t *)base;
    unsigned int before = ui_changes();
    field_t f = { 0 };
    int n = get_field(s->fields, s->selected, &f), count;

    if(s->message) {
        if(key == PORT_KEY_SHIFT || key == PORT_KEY_ALPHA)
            return 0;
        s->message = 0;
        return 1;
    }
    if(s->selected >= n) {
        s->editing = 0;
        return n ? 1 : fkeys_key(s->py.fkeys, key);
    }

    if(s->editing) {
        if(s->edit.symbols)
            return ui_edit_key(&s->edit, key);
        if(key == PORT_KEY_EXE || key == PORT_KEY_DOWN)
            finish(s, &f, 1, n);
        else if(key == PORT_KEY_UP)
            finish(s, &f, -1, n);
        else if(key == PORT_KEY_EXIT)
            s->editing = 0;
        else
            return ui_edit_key(&s->edit, key);
        return 1;
    }

    if(key == PORT_KEY_DOWN || key == PORT_KEY_UP) {
        s->selected = (s->selected + (key == PORT_KEY_DOWN ? 1 : n - 1)) % n;
        return 1;
    }
    int fkey = key >= PORT_KEY_F1 && key <= PORT_KEY_F6 ? key - PORT_KEY_F1 : -1;
    int next = key == PORT_KEY_EXE || key == PORT_KEY_RIGHT ? 1 :
        key == PORT_KEY_LEFT ? -1 : 0;

    if(f.kind == BUTTON) {
        if(key != PORT_KEY_EXE)
            return fkeys_key(s->py.fkeys, key);
        mp_obj_t none = mp_const_none;
        mp_call_function_n_kw(f.key, 0, 0, &none);
        return 1;
    }
    if(f.kind == SWITCH) {
        if(next) {
            int on = mp_obj_is_true(get_value(s->values, &f));
            store(s, &f, mp_obj_new_bool(!on));
        }
        else if(fkey == 0 || fkey == 1)
            store(s, &f, mp_obj_new_bool(!fkey));
        return next || fkey == 0 || fkey == 1;
    }
    if(f.kind == CHOICE) {
        size_t options;
        mp_obj_t *option;
        int i = get_option(s->values, &f, &count);
        if(ui_changes() != before)
            return 1;
        if(count > 6 && fkey >= 0)
            return fkeys_key(s->py.fkeys, key);
        if(next)
            i = i < 0 ? 0 : (i + next + count) % count;
        else if(fkey >= 0 && fkey < count)
            i = fkey;
        else
            return 0;
        mp_obj_get_array(f.type, &options, &option);
        if(i < (int)options)
            store(s, &f, option[i]);
        return 1;
    }

    /* Text and numbers: EXE and the arrows change the value, and other keys
       replace it */
    if(next) {
        if(!start(s, &f, 0))
            return 1;
        s->editing = 1;
        /* Names are mostly letters */
        if(f.kind == TEXT && key == PORT_KEY_EXE)
            s->edit.alpha = 2;
        if(key == PORT_KEY_LEFT)
            s->edit.cursor = 0;
        return 1;
    }
    if(fkey >= 0)
        return fkeys_key(s->py.fkeys, key);
    start(s, &f, 1);
    return s->editing = ui_edit_key(&s->edit, key);
}

/* form(title, fields, values, changed=None, fkeys=()): open a screen with
   fields. Each one is (label, key, type) for values[key], or (label, function)
   for a button. */
static mp_obj_t form(size_t n_args, mp_obj_t const *args, mp_map_t *kw_args)
{
    mp_arg_t const allowed[5] = {
        { MP_QSTR_title, MP_ARG_REQUIRED | MP_ARG_OBJ, { 0 } },
        { MP_QSTR_fields, MP_ARG_REQUIRED | MP_ARG_OBJ, { 0 } },
        { MP_QSTR_values, MP_ARG_REQUIRED | MP_ARG_OBJ, { 0 } },
        { MP_QSTR_changed, MP_ARG_OBJ, { .u_obj = mp_const_none } },
        { MP_QSTR_fkeys, MP_ARG_OBJ, { .u_obj = mp_const_empty_tuple } },
    };
    mp_arg_val_t arg[5];
    field_t f = { 0 };
    size_t length;

    mp_arg_parse_all(n_args, args, kw_args, 5, allowed, arg);
    mp_obj_str_get_str(arg[0].u_obj);
    fkeys_check(arg[4].u_obj);

    /* Mistakes should appear here. Values that aren't there get an empty one. */
    mp_obj_t values = arg[2].u_obj, get = mp_load_attr(values, MP_QSTR_get);
    int n = get_field(arg[1].u_obj, -1, &f);
    for(int i = 0; i < n; i++) {
        get_field(arg[1].u_obj, i, &f);
        if(f.kind == BUTTON || f.kind == CUSTOM
            || call1(get, f.key) != mp_const_none)
            continue;
        mp_obj_t value, *options;
        if(f.kind == CHOICE) {
            mp_obj_get_array(f.type, &length, &options);
            value = options[0];
        }
        else {
            mp_obj_t none = mp_const_none;
            value = mp_call_function_n_kw(f.type, 0, 0, &none);
        }
        mp_obj_subscr(values, f.key, value);
    }
    for(int i = 0; i < n; i++) {
        get_field(arg[1].u_obj, i, &f);
        if(f.kind != BUTTON)
            mp_obj_str_get_str(get_text(values, &f));
    }

    form_t s;
    memset(&s, 0, sizeof s);
    s.py.base.draw = form_draw;
    s.py.base.key = form_key;
    s.py.base.timer = screen_timer;
    s.py.base.typing = 1;
    s.py.fkeys = arg[4].u_obj;
    s.title = arg[0].u_obj;
    s.fields = arg[1].u_obj;
    s.values = values;
    s.changed = arg[3].u_obj;
    screen_open(&s, sizeof s);
    return mp_const_none;
}
MP_DEFINE_CONST_FUN_OBJ_KW(form_obj, 3, form);
