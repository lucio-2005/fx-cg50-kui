/* form(): fields that read and change a Python dictionary, and ask(): a question
   with one field */
#include "module.h"
#include <string.h>

typedef struct {
    py_screen_t py;
    mp_obj_t title, fields, values, changed;
    /* Function that calculates one of the values, and its key, or 0 */
    mp_obj_t find, unknown;
    /* Shown over the form until a key is pressed, or 0 */
    mp_obj_t message;
    int first;
    int editing;
    int old;                    /* editing started from the current value */
    ui_edit_t edit;
} form_t;

/* Python's types, and a function that catches errors, as C can't. They're also
   in the module's globals or in the firmware, so that they aren't freed. */
mp_obj_t type_str, type_int, type_float, type_bool;
static mp_obj_t type_list, type_tuple, callable, try, result, value_of;

void type_read(field_t *f, mp_obj_t type)
{
    size_t options;
    mp_obj_t *option;

    f->type = type;
    f->unit = type == type_float ? "" : NULL;
    f->matrix = 0;
    f->kind = type == type_str ? TEXT : type == type_int ? INT :
        type == type_float ? DECIMAL : type == type_bool ? SWITCH : CUSTOM;
    if(f->kind != CUSTOM)
        return;
    mp_obj_get_array(type, &options, &option);
    if(!options)
        mp_raise_ValueError(MP_ERROR_TEXT("choice without options"));
    if(is_type(option[0], type_str)) {
        f->kind = CHOICE;
        for(size_t k = 0; k < options; k++)
            mp_obj_str_get_str(option[k]);
    }
    else if(options == 1 && is_type(type, type_list)) {
        field_t cell;
        type_read(&cell, option[0]);
        if(cell.matrix)
            mp_raise_ValueError(MP_ERROR_TEXT("matrix inside of a matrix"));
        f->kind = MATRIX;
        f->matrix = 1;
    }
    else if(options != 2 && options != 3)
        mp_raise_ValueError(MP_ERROR_TEXT("need functions format and parse"));
    /* A third value is for typing numbers with this unit */
    else if(options == 3)
        f->unit = mp_obj_str_get_str(option[2]);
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

    int calculated = mp_obj_is_true(call1(callable, f->key));
    type_read(f, field[2]);
    if(calculated)
        f->kind = RESULT;
    return n;
}

static mp_obj_t get_value(mp_obj_t values, field_t const *f)
{
    return mp_obj_subscr(values, f->key, MP_OBJ_SENTINEL);
}

static int is_list(mp_obj_t obj)
{
    return is_type(obj, type_list) || is_type(obj, type_tuple);
}

/* Rows and columns, or 0 if it isn't a matrix */
static int matrix_size(mp_obj_t obj, int *columns)
{
    size_t rows, n;
    mp_obj_t *items, *row;

    *columns = 0;
    if(!is_list(obj))
        return 0;
    mp_obj_get_array(obj, &rows, &items);
    for(size_t i = 0; i < rows; i++) {
        if(!is_list(items[i]))
            return 0;
        mp_obj_get_array(items[i], &n, &row);
        if(!i)
            *columns = n;
    }
    return rows;
}

/* Text such as 3x3, or NULL */
static char const *matrix_text(mp_obj_t obj, char text[24])
{
    int columns, rows = matrix_size(obj, &columns), n = 0;
    if(!rows && (!is_list(obj) || mp_obj_is_true(obj)))
        return NULL;
    for(int part = 0; part < 2; part++) {
        char digits[12];
        int v = part ? columns : rows, k = 0;
        do digits[k++] = '0' + v % 10, v /= 10; while(v);
        if(part) text[n++] = 'x';
        while(k) text[n++] = digits[--k];
    }
    text[n] = 0;
    return text;
}

mp_obj_t type_text(field_t const *f, mp_obj_t value)
{
    mp_obj_t *functions;
    size_t n;

    if(f->kind == MATRIX) {
        char text[24];
        if(!matrix_text(value, text))
            mp_raise_ValueError(MP_ERROR_TEXT("a matrix is a list of rows"));
        return mp_obj_new_str(text, strlen(text));
    }
    if(f->kind == SWITCH) {
        int on = mp_obj_is_true(value);
        return mp_obj_new_str(on ? "On" : "Off", on ? 2 : 3);
    }
    if(f->kind == CUSTOM) {
        mp_obj_get_array(f->type, &n, &functions);
        value = call1(functions[0], value);
    }
    return is_type(value, type_str) ? value : call1(type_str, value);
}

/* The value as a Python string. This can call a function of the app. */
static mp_obj_t get_text(mp_obj_t values, field_t const *f)
{
    if(f->kind == RESULT && f->matrix) {
        char text[24];
        char const *str = matrix_text(call1(value_of, f->key), text);
        return mp_obj_new_str(str ? str : "-", strlen(str ? str : "-"));
    }
    if(f->kind == RESULT) {
        /* If there's an error, such as a division by 0, it's "-" */
        mp_obj_t args[2] = { f->key, f->type };
        return mp_call_function_n_kw(result, 2, 0, args);
    }
    return type_text(f, get_value(values, f));
}

int type_option(field_t const *f, mp_obj_t value, int *count)
{
    size_t n, length, length2;
    mp_obj_t *options;
    char const *text = mp_obj_str_get_data(type_text(f, value), &length);

    mp_obj_get_array(f->type, &n, &options);
    *count = n;
    for(size_t i = 0; i < n; i++) {
        char const *option = mp_obj_str_get_data(options[i], &length2);
        if(length == length2 && !memcmp(text, option, length))
            return i;
    }
    return -1;
}

/* Can the app calculate this one? */
static int can_find(form_t const *s, field_t const *f)
{
    return s->find != mp_const_none && (f->kind == INT || f->kind == DECIMAL
        || f->kind == CUSTOM);
}

static int is_unknown(form_t const *s, field_t const *f)
{
    return s->unknown && f->kind != BUTTON && f->kind != RESULT
        && mp_obj_is_true(mp_binary_op(MP_BINARY_OP_EQUAL, s->unknown, f->key));
}

/*** Drawing ***/

static void form_draw(ui_screen_t *base)
{
    form_t *s = (form_t *)base;
    mp_obj_t fields = s->fields, values = s->values;
    unsigned int id = base->id;
    field_t f = { 0 };
    int column = 0;

    int n = get_field(fields, -1, &f);
    if(s->py.selected >= n) {
        s->py.selected = n ? n - 1 : 0;
        s->editing = 0;
    }
    /* A formula needs more space, so there are less rows */
    int height = s->editing ? ui_edit_height(&s->edit) : UI_FIELD;
    int more = height - UI_FIELD, below = UI_ROWS - (more + 23) / 24;
    if(!s->editing && s->first > n - UI_ROWS)
        s->first = n > UI_ROWS ? n - UI_ROWS : 0;
    if(s->first < s->py.selected - below + 1)
        s->first = s->py.selected - below + 1;
    if(s->first > s->py.selected)
        s->first = s->py.selected;
    int first = s->first, selected = s->py.selected;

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

    int rows = 0, y = UI_TOP;
    for(int row = 0; y + 24 <= UI_BOTTOM + 1 && first + row < n; row++, rows++) {
        int i = first + row, editing = i == selected && s->editing;
        get_field(fields, i, &f);
        char const *label = mp_obj_str_get_str(f.label), *text = "";
        if(f.kind == BUTTON) {
            port_draw();
            ui_button(y, label, i == selected);
            y += 24;
            continue;
        }
        if(!editing) {
            text = mp_obj_str_get_str(get_text(values, &f));
            /* The app's function may have closed the form or changed the list */
            if(!ui_exists(id))
                return;
            n = get_field(fields, -1, &f);
        }
        port_draw();
        char mark = f.kind == RESULT || is_unknown(s, &f) ? '=' : ':';
        if(editing) {
            int x;
            ui_field_box(y, height, label, column, mark, &x);
            ui_edit_draw(&s->edit, x, y + 3, UI_BOX_X2, y + height - 2);
            y += height + 1;
        }
        else {
            ui_field(y, label, column, text, mark, i == selected, f.unit != NULL);
            y += 24;
        }
    }
    ui_scrollbar(first, rows, n);

    if(selected >= n)
        return;
    get_field(fields, selected, &f);
    if(f.matrix) {
        /* Draw a small matrix under the fields */
        int m;
        mp_obj_t value = f.kind == RESULT ? call1(value_of, f.key) :
            get_value(values, &f);
        int r = matrix_size(value, &m);
        mp_obj_t latex = r && m && r <= 8 && m <= 8 && UI_BOTTOM - y > 20 ?
            matrix_latex(value) : 0;
        if(!ui_exists(id))
            return;
        port_draw();
        if(latex)
            formula_between(mp_obj_str_get_str(latex), y + 4, UI_BOTTOM - 4);
        get_field(fields, selected, &f);
    }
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
    else {
        fkeys_draw(s->py.fkeys);
        if(can_find(s, &f)) {
            labels[0] = "FIND";
            ui_fkeys(labels);
        }
    }
    if(s->message)
        ui_message(mp_obj_str_get_str(s->message));
}

/*** Keys ***/

static void message(form_t *s, char const *str)
{
    s->message = mp_obj_new_str(str, strlen(str));
}

/* Let the app calculate the unknown. Returns 0 if the form was closed. */
static int calculate(form_t *s)
{
    unsigned int id = s->py.base.id;
    mp_obj_t args[2] = { s->find, s->unknown }, *values;
    size_t n;

    if(!s->unknown)
        return 1;
    mp_obj_get_array(mp_call_function_n_kw(try, 2, 0, args), &n, &values);
    if(!ui_exists(id))
        return 0;
    if(mp_obj_is_true(values[0]))
        mp_obj_subscr(s->values, s->unknown, values[1]);
    else if(mp_obj_is_true(values[1]))
        s->message = values[1];
    else
        message(s, "This isn't possible");
    return 1;
}

/* Change a value and tell the app. The form may not exist after this. */
void form_changed(unsigned int form, mp_obj_t key)
{
    form_t *s = (form_t *)ui_find(form);
    if(!s)
        return;
    mp_obj_t changed = s->changed;
    if(!calculate(s))
        return;
    if(changed != mp_const_none)
        call1(changed, key);
}

static void store(form_t *s, field_t const *f, mp_obj_t value)
{
    mp_obj_t key = f->key;
    mp_obj_subscr(s->values, key, value);
    /* A value that was typed isn't the unknown any more */
    if(is_unknown(s, f))
        s->unknown = 0;
    form_changed(s->py.base.id, key);
}

static int edit_kind(field_t const *f)
{
    return f->kind == INT ? UI_EDIT_INT : f->unit ? UI_EDIT_NUMBER : UI_EDIT_TEXT;
}

/* The unit of a number is separate from its text */
int type_edit(ui_edit_t *e, char const *text, int length, field_t const *f)
{
    if(f->unit) {
        int n = strlen(f->unit);
        if(n && length >= n && !memcmp(text + length - n, f->unit, n))
            length -= n;
        while(length && text[length - 1] == ' ')
            length--;
        ui_edit_unit(e, f->unit, f->kind == CUSTOM);
    }
    return ui_edit_start(e, text, length, edit_kind(f));
}

/* Start typing, from the current value or from nothing */
static int start(form_t *s, field_t const *f, int empty)
{
    unsigned int id = s->py.base.id;
    size_t length = 0;
    char const *text = "";

    if(!empty) {
        text = mp_obj_str_get_data(get_text(s->values, f), &length);
        if(!ui_exists(id))
            return 0;
    }
    if(!type_edit(&s->edit, text, length, f)) {
        message(s, "Too long to change here");
        return 0;
    }
    s->old = !empty;
    return 1;
}

static mp_obj_t text_object(char const *str)
{
    return mp_obj_new_str(str, strlen(str));
}

/* What was typed as a Python string. Returns 0 if it isn't possible, and then
   *text is a message. */
static int typed(ui_edit_t *e, mp_obj_t *text)
{
    char str[1400];
    int length = e->len;
    if(e->kind != UI_EDIT_NUMBER) {
        *text = mp_obj_new_str(e->text, length);
        return 1;
    }
    if(ui_edit_empty(e)) {
        *text = text_object("Something is missing");
        return 0;
    }
    length = ui_edit_calculation(e, str, sizeof str);
    *text = length < 0 ? text_object("This is too long") :
        mp_obj_new_str(str, length);
    return length >= 0;
}

int type_typed(ui_edit_t *e, field_t const *f, mp_obj_t *value)
{
    mp_obj_t args[2] = { f->type, 0 }, *answer, *functions;
    size_t size;

    if(!typed(e, value))
        return 0;
    if(f->kind == TEXT)
        return 1;
    args[1] = *value;
    if(f->kind == DECIMAL)
        args[0] = eng_parse();
    if(f->kind == CUSTOM) {
        mp_obj_get_array(f->type, &size, &functions);
        args[0] = functions[1];
    }
    mp_obj_get_array(mp_call_function_n_kw(try, 2, 0, args), &size, &answer);
    *value = answer[1];
    if(mp_obj_is_true(answer[0]))
        return 1;
    if(f->kind == INT)
        *value = text_object("This isn't a whole number");
    else if(!mp_obj_is_true(*value))
        *value = text_object("This isn't valid");
    return 0;
}

/* Read what was typed. Then move the selection by [move]. */
static void finish(form_t *s, field_t const *f, int move, int n)
{
    unsigned int id = s->py.base.id;
    mp_obj_t value;

    /* If nothing changed, keep the value: its text may be rounded */
    if(s->old && !s->edit.modified) {
        s->editing = 0;
        if(s->py.selected + move >= 0 && s->py.selected + move < n)
            s->py.selected += move;
        return;
    }
    int right = type_typed(&s->edit, f, &value);
    if(!ui_exists(id))
        return;
    if(!right) {
        s->message = value;
        return;
    }
    s->editing = 0;
    if(s->py.selected + move >= 0 && s->py.selected + move < n)
        s->py.selected += move;
    store(s, f, value);
}

static int form_key(ui_screen_t *base, int key)
{
    form_t *s = (form_t *)base;
    unsigned int id = base->id;
    field_t f = { 0 };
    int n = get_field(s->fields, s->py.selected, &f), count;

    if(s->message) {
        if(key == PORT_KEY_SHIFT || key == PORT_KEY_ALPHA)
            return 0;
        s->message = 0;
        return 1;
    }
    if(s->py.selected >= n) {
        s->editing = 0;
        return n ? 1 : fkeys_key(s->py.fkeys, key);
    }

    if(s->editing) {
        if(s->edit.symbols)
            return ui_edit_key(&s->edit, key);
        /* Up and down move in fractions first */
        if((key == PORT_KEY_DOWN || key == PORT_KEY_UP)
            && ui_edit_key(&s->edit, key))
            return 1;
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
        s->py.selected = (s->py.selected + (key == PORT_KEY_DOWN ? 1 : n - 1)) % n;
        return 1;
    }
    int fkey = key >= PORT_KEY_F1 && key <= PORT_KEY_F6 ? key - PORT_KEY_F1 : -1;
    int next = key == PORT_KEY_EXE || key == PORT_KEY_RIGHT ? 1 :
        key == PORT_KEY_LEFT ? -1 : 0;

    if(f.matrix && key == PORT_KEY_EXE) {
        size_t size;
        mp_obj_t *cell, zero = mp_obj_new_float_from_d(0);
        mp_obj_t value = f.kind == RESULT ? call1(value_of, f.key) :
            get_value(s->values, &f);
        if(!ui_exists(id))
            return 1;
        if(f.kind == MATRIX && !mp_obj_is_true(value)) {
            zero = mp_obj_new_list(1, &zero);
            value = mp_obj_new_list(1, &zero);
            mp_obj_subscr(s->values, f.key, value);
        }
        if(!matrix_size(value, &count))
            return 1;
        mp_obj_get_array(f.type, &size, &cell);
        table_open(f.label, value, cell[0], f.kind == RESULT ? 0 : id, f.key);
        return 1;
    }
    if(f.kind == RESULT || f.kind == MATRIX)
        return fkeys_key(s->py.fkeys, key);
    if(fkey == 0 && can_find(s, &f)) {
        mp_obj_t before = s->unknown;
        s->unknown = f.key;
        /* If it isn't possible for this one, nothing changes */
        if(calculate(s) && s->message)
            s->unknown = before;
        return 1;
    }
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
        int i = type_option(&f, get_value(s->values, &f), &count);
        if(!ui_exists(id))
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

/* form(title, fields, values, changed=None, fkeys=(), find=None): open a screen
   with fields. Each one is (label, key, type) for values[key], (label, function,
   type) for a result or (label, function) for a button. find(key) calculates one
   of the values from the others. */
static mp_obj_t form(size_t n_args, mp_obj_t const *args, mp_map_t *kw_args)
{
    mp_arg_t const allowed[6] = {
        { MP_QSTR_title, MP_ARG_REQUIRED | MP_ARG_OBJ, { 0 } },
        { MP_QSTR_fields, MP_ARG_REQUIRED | MP_ARG_OBJ, { 0 } },
        { MP_QSTR_values, MP_ARG_REQUIRED | MP_ARG_OBJ, { 0 } },
        { MP_QSTR_changed, MP_ARG_OBJ, { .u_obj = mp_const_none } },
        { MP_QSTR_fkeys, MP_ARG_OBJ, { .u_obj = mp_const_empty_tuple } },
        { MP_QSTR_find, MP_ARG_OBJ, { .u_obj = mp_const_none } },
    };
    mp_arg_val_t arg[6];
    field_t f = { 0 };
    size_t length;

    mp_arg_parse_all(n_args, args, kw_args, 6, allowed, arg);
    mp_obj_str_get_str(arg[0].u_obj);
    fkeys_check(arg[4].u_obj);

    /* Mistakes should appear here. Values that aren't there get an empty one. */
    mp_obj_t values = arg[2].u_obj, get = mp_load_attr(values, MP_QSTR_get);
    int n = get_field(arg[1].u_obj, -1, &f);
    for(int i = 0; i < n; i++) {
        get_field(arg[1].u_obj, i, &f);
        if(f.kind == BUTTON || f.kind == CUSTOM || f.kind == RESULT
            || call1(get, f.key) != mp_const_none)
            continue;
        mp_obj_t value, *options;
        if(f.kind == CHOICE) {
            mp_obj_get_array(f.type, &length, &options);
            value = options[0];
        }
        else if(f.kind == MATRIX) {
            /* 2x2 */
            mp_obj_t zero[2], rows[2];
            zero[0] = zero[1] = mp_obj_new_float_from_d(0);
            rows[0] = mp_obj_new_list(2, zero);
            rows[1] = mp_obj_new_list(2, zero);
            value = mp_obj_new_list(2, rows);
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
    s.find = arg[5].u_obj;
    screen_open(&s, sizeof s);
    return mp_const_none;
}
static MP_DEFINE_CONST_FUN_OBJ_KW(form_obj, 3, form);

/*** One question ***/

/* This is a form with one field, "v", that looks different */
typedef struct {
    form_t form;
    mp_obj_t text, result;
} ask_t;

static void ask_draw(ui_screen_t *base)
{
    ask_t *s = (ask_t *)base;
    int height = ui_edit_height(&s->form.edit);
    char const *text = mp_obj_str_get_str(s->text);
    /* It must stay over the F-keys */
    int room = 147 - 24 * ui_dialog_lines(text);
    if(height > room)
        height = room;
    int y = ui_dialog(text, height + 7) - 4;
    ui_box(28, y, 355, y + height - 1, BLACK);
    ui_box(30, y + 2, 353, y + height - 3, WHITE);
    ui_edit_draw(&s->form.edit, 30, y + 2, 353, y + height - 3);
    ui_edit_extras(&s->form.edit);
    if(s->form.message)
        ui_message(mp_obj_str_get_str(s->form.message));
}

static int ask_key(ui_screen_t *base, int key)
{
    ask_t *s = (ask_t *)base;
    unsigned int id = base->id;
    field_t f = { 0 };

    if(s->form.message)
        return form_key(base, key);
    if(s->form.edit.symbols || (key != PORT_KEY_EXE && key != PORT_KEY_EXIT)) {
        ui_edit_key(&s->form.edit, key);
        return 1;
    }
    if(key == PORT_KEY_EXE) {
        get_field(s->form.fields, 0, &f);
        finish(&s->form, &f, 0, 1);
        if(!ui_exists(id) || s->form.editing)
            return 1;
        s->result = get_value(s->form.values, &f);
    }
    base->done = 1;
    return 1;
}

/* ask(text, type=str, value=None): ask for a text or a number, with the same
   types as form(). Returns None if it was cancelled. */
static mp_obj_t ask(size_t n_args, mp_obj_t const *args)
{
    ask_t s;
    field_t f = { 0 };
    mp_obj_t field[3] = { args[0], mp_obj_new_str("v", 1),
        n_args > 1 ? args[1] : type_str };
    int empty = n_args < 3 || args[2] == mp_const_none;

    memset(&s, 0, sizeof s);
    s.form.py.base.draw = ask_draw;
    s.form.py.base.key = ask_key;
    s.form.py.base.timer = screen_timer;
    s.form.py.base.typing = 1;
    s.form.py.base.window = 1;
    s.form.changed = s.form.find = mp_const_none;
    s.form.old = !empty;
    s.text = args[0];
    s.result = mp_const_none;
    field[0] = mp_obj_new_tuple(3, field);
    s.form.fields = mp_obj_new_tuple(1, field);
    s.form.values = mp_obj_new_dict(1);
    get_field(s.form.fields, 0, &f);
    if(f.kind == SWITCH || f.kind == CHOICE || f.kind == RESULT
        || f.kind == MATRIX)
        mp_raise_ValueError(MP_ERROR_TEXT("use confirm() or pick() for this"));

    /* The text to start with. This may call a function of the app. */
    mp_obj_t text = mp_obj_new_str("", 0);
    size_t length;
    if(!empty) {
        mp_obj_subscr(s.form.values, f.key, args[2]);
        text = get_text(s.form.values, &f);
    }
    char const *str = mp_obj_str_get_data(text, &length);
    if(!type_edit(&s.form.edit, str, length, &f))
        mp_raise_ValueError(MP_ERROR_TEXT("too long"));
    if(f.kind == TEXT)
        s.form.edit.alpha = 2;
    s.form.editing = 1;

    mp_obj_t answer = mp_const_none;
    if(screen_wait(&s, sizeof s)) {
        answer = ((ask_t *)ui_top())->result;
        ui_back();
    }
    return answer;
}
static MP_DEFINE_CONST_FUN_OBJ_VAR_BETWEEN(ask_obj, 1, 3, ask);

void form_init(void)
{
    static char const code[] =
        "def t(f,x):\n"
        " try:return True,f(x)\n"
        " except Exception as e:return False,str(e)\n"
        "def r(f,t):\n"
        " try:\n"
        "  v=f()\n"
        "  return t[0](v) if isinstance(t,(tuple,list)) and callable(t[0]) else str(v)\n"
        " except Exception:return '-'\n"
        "def v(f):\n"
        " try:return f()\n"
        " except Exception:return\n";
    type_str = mp_load_global(MP_QSTR_str);
    type_int = mp_load_global(MP_QSTR_int);
    type_float = mp_load_global(MP_QSTR_float);
    type_bool = mp_load_global(MP_QSTR_bool);
    type_list = mp_load_global(MP_QSTR_list);
    type_tuple = mp_load_global(MP_QSTR_tuple);
    callable = mp_load_global(MP_QSTR_callable);

    mp_obj_t dict = mp_obj_new_dict(1);
    mp_obj_t args[2] = { mp_obj_new_str(code, sizeof code - 1), dict };
    mp_call_function_n_kw(mp_load_global(MP_QSTR_exec), 2, 0, args);
    try = mp_obj_subscr(dict, mp_obj_new_str("t", 1), MP_OBJ_SENTINEL);
    result = mp_obj_subscr(dict, mp_obj_new_str("r", 1), MP_OBJ_SENTINEL);
    value_of = mp_obj_subscr(dict, mp_obj_new_str("v", 1), MP_OBJ_SENTINEL);
    mp_store_global(MP_QSTR__try, dict);

    mp_store_global(MP_QSTR_form, MP_OBJ_FROM_PTR(&form_obj));
    mp_store_global(MP_QSTR_ask, MP_OBJ_FROM_PTR(&ask_obj));
}
