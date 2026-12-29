/* table(): a grid with cells that can be changed */
#include "module.h"
#include <string.h>

/* The font of the cells has 8x10 pixels. With 4 pixels on both sides and a line,
   a row has 19. */
#define ROW 19
#define ROWS 6
#define RIGHT 377
/* The selected value is under the grid, or what's being typed */
#define BOTTOM (UI_BOTTOM + 1)
#define LINE_COLOR RGB(22, 22, 22)

enum { NO_MENU, ROW_MENU, COLUMN_MENU };

typedef struct {
    py_screen_t py;             /* selected and column are the cell */
    mp_obj_t title, rows, columns, type, changed, message;
    unsigned int form;          /* with this matrix, or 0, and its key there */
    mp_obj_t key;
    int width;                  /* in letters, or 0 */
    int resize;
    int first, left;            /* first visible row and column */
    int menu, editing, old;
    ui_edit_t edit;
} table_t;

/*** Cells ***/

/* Number of rows and columns */
static int get_size(mp_obj_t rows, mp_obj_t columns, int *width)
{
    size_t n, m = 0;
    mp_obj_t *items, *cells;

    mp_obj_get_array(rows, &n, &items);
    if(columns != mp_const_none)
        mp_obj_get_array(columns, &m, &cells);
    else if(n)
        mp_obj_get_array(items[0], &m, &cells);
    *width = m;
    return n;
}

/* None if the row is too short */
static mp_obj_t get_cell(mp_obj_t rows, int row, int column)
{
    size_t n, m;
    mp_obj_t *items, *cells;
    mp_obj_get_array(rows, &n, &items);
    if(row >= (int)n)
        return mp_const_none;
    mp_obj_get_array(items[row], &m, &cells);
    return column < (int)m ? cells[column] : mp_const_none;
}

static void call_method(mp_obj_t obj, qstr name, size_t n, mp_obj_t const *args)
{
    mp_call_function_n_kw(mp_load_attr(obj, name), n, 0, args);
}

static void set_cell(mp_obj_t rows, int row, int column, mp_obj_t value)
{
    size_t n, m;
    mp_obj_t *items, *cells;
    mp_obj_get_array(rows, &n, &items);
    if(row >= (int)n)
        return;
    mp_obj_t list = items[row];
    mp_obj_get_array(list, &m, &cells);
    mp_obj_t none = mp_const_none;
    for(; (int)m < column; m++)
        call_method(list, MP_QSTR_append, 1, &none);
    if((int)m == column)
        call_method(list, MP_QSTR_append, 1, &value);
    else
        mp_obj_subscr(list, mp_obj_new_int(column), value);
}

/* Name of a column or NULL, its type in *f, and its width in letters. The kind
   is BUTTON if it can't be changed. */
static char const *get_column(mp_obj_t columns, mp_obj_t type, int width, int i,
    field_t *f, int *letters)
{
    char const *name = NULL;
    size_t n, m;
    mp_obj_t *items, *column;

    *letters = 0;
    if(columns != mp_const_none) {
        mp_obj_get_array(columns, &n, &items);
        if(is_type(items[i], type_str))
            name = mp_obj_str_get_str(items[i]);
        else {
            mp_obj_get_array(items[i], &m, &column);
            if(m != 2 && m != 3)
                mp_raise_ValueError(MP_ERROR_TEXT("columns need 2 or 3 values"));
            name = mp_obj_str_get_str(column[0]);
            type = column[1];
            *letters = m == 3 ? get_int(column[2]) : 0;
        }
    }
    f->kind = BUTTON;
    f->type = type;
    f->unit = NULL;
    if(type != mp_const_none)
        type_read(f, type);
    if(!*letters)
        *letters = width;
    if(!*letters) {
        *letters = f->kind == TEXT ? 12 : 8;
        if(f->unit && (int)strlen(f->unit) + 6 > *letters)
            *letters = strlen(f->unit) + 6;
        int w = name ? ui_text_width(UI_SMALL, name) / 8 : 0;
        if(w > *letters)
            *letters = w;
    }
    if(*letters < 2) *letters = 2;
    if(*letters > 40) *letters = 40;
    return name;
}

/* A decimal number that fits, such as 0.333333 or 1.2e-5 */
static mp_obj_t short_number(mp_obj_t value, int letters)
{
    char format[5] = "%.7g", text[24];
    size_t len;
    for(int digits = 7;; ) {
        format[2] = '0' + digits;
        char const *str = mp_obj_str_get_data(mp_binary_op(MP_BINARY_OP_MODULO,
            mp_obj_new_str(format, 4), value), &len);
        int n = 0;
        for(size_t i = 0; i < len && n < 23; i++) {
            text[n++] = str[i];
            if(str[i] != 'e')
                continue;
            /* e-05 is e-5 */
            if(str[i + 1] == '-') text[n++] = '-';
            i++;
            while(str[i + 1] == '0') i++;
        }
        if(n <= letters || digits == 1)
            return mp_obj_new_str(text, n);
        digits -= n - letters;
        if(digits < 1)
            digits = 1;
    }
}

/* Text of a cell in the grid or, if letters is 0, under it */
static mp_obj_t cell_text(field_t const *f, mp_obj_t value, int letters)
{
    if(value == mp_const_none)
        return mp_obj_new_str("", 0);
    if(letters && (f->kind == BUTTON || f->kind == DECIMAL)
        && is_type(value, type_float))
        return short_number(value, letters);
    if(f->kind != BUTTON && f->kind != DECIMAL)
        return type_text(f, value);
    if(is_type(value, type_str))
        return value;
    /* 2.0 is 2 */
    size_t n;
    char const *str = mp_obj_str_get_data(value = call1(type_str, value), &n);
    return n > 2 && !memcmp(str + n - 2, ".0", 2) ? mp_obj_new_str(str, n - 2) :
        value;
}

/*** Drawing ***/

/* Width of a cell without its line */
static int pixels(int letters)
{
    return 8 * letters + 8;
}

/* Text in a cell. What doesn't fit is shown with 3 points. */
static void cell_draw(int x, int y, int letters, char const *text, int align,
    int color)
{
    char part[44];
    int n = 0, w = pixels(letters);
    for(; *text; text++) {
        if((*text & 0xc0) == 0x80)
            continue;
        if(n == letters) {
            n = -1;
            break;
        }
        part[n++] = *text;
    }
    part[n < 0 ? letters - 1 : n] = 0;
    int left = x + 4, mode = 0;
    if(n >= 0 && align) {
        left = align == 1 ? x + w / 2 : x + w - 4;
        mode = align;
    }
    ui_text(UI_SMALL, left, y + 4, mode, color, part);
    if(n < 0)
        for(int i = 0; i < 3; i++)
            ui_box(x + w - 11 + 3 * i, y + 12, x + w - 10 + 3 * i, y + 13, color);
}

/* Write a number, and return its length */
static int number(char *text, int v)
{
    char digits[12];
    int n = 0, len;
    do digits[n++] = '0' + v % 10, v /= 10; while(v);
    len = n;
    while(n) *text++ = digits[--n];
    *text = 0;
    return len;
}

static void table_draw(ui_screen_t *base)
{
    table_t *s = (table_t *)base;
    unsigned int id = base->id;
    mp_obj_t rows = s->rows, columns = s->columns, type = s->type;
    field_t f = { 0 };
    int m, n = get_size(rows, columns, &m), letters, width = s->width;
    char text[24];

    if(s->py.selected >= n || s->py.column > m)
        s->editing = 0;
    if(s->py.selected >= n) s->py.selected = n ? n - 1 : 0;
    if(s->py.column > m) s->py.column = m ? m : 1;
    int selected = s->py.selected, column = s->py.column - 1;

    /* Scroll to the selected cell */
    if(s->first > n - ROWS) s->first = n > ROWS ? n - ROWS : 0;
    if(s->first < selected - ROWS + 1) s->first = selected - ROWS + 1;
    if(s->first > selected) s->first = selected;
    int start = pixels(number(text, n) < 2 ? 2 : number(text, n)) + 1;
    if(s->left > column) s->left = column;
    int space = RIGHT - start, i = column;
    for(; i >= s->left && i < m; i--) {
        get_column(columns, type, width, i, &f, &letters);
        space -= pixels(letters) + 1;
        if(space < 0 && i < column)
            break;
    }
    if(i >= s->left && m) s->left = i + 1;
    int first = s->first, left = s->left, editing = s->editing;

    ui_title(mp_obj_str_get_str(s->title));
    if(!n || !m)
        ui_text(UI_LARGE, UI_W / 2, 98, 1, UI_GRAY, "Empty");

    /* One column after the other, as each one has its type */
    int bottom = UI_TOP + ROW * (1 + (n - first < ROWS ? n - first : ROWS));
    int x = 0;
    for(i = left - 1; n && i < m && x < RIGHT; i++) {
        int w = start - 1;
        char const *name = NULL;
        if(i >= left) {
            name = get_column(columns, type, width, i, &f, &letters);
            w = pixels(letters);
            /* The last one can be cut, but not the selected one */
            if(x + w > RIGHT) {
                if(i > left) break;
                letters = (RIGHT - x - 8) / 8;
                w = pixels(letters);
            }
            port_draw();
            if(!name) number(text, i + 1);
            cell_draw(x + 1, UI_TOP, letters, name ? name : text, 1, UI_GRAY);
        }
        for(int row = 0; row < ROWS && first + row < n; row++) {
            int y = UI_TOP + ROW * (row + 1), here = 0, align = 1;
            char const *str = text;
            if(i < left) {
                number(text, first + row + 1);
                letters = (w - 8) / 8;
            }
            else {
                mp_obj_t value = get_cell(rows, first + row, i);
                mp_obj_t cell = cell_text(&f, value, letters);
                /* The app's function may have closed it or changed the lists */
                if(!ui_exists(id))
                    return;
                str = mp_obj_str_get_str(cell);
                here = first + row == selected && i == column;
                /* Numbers are at the right */
                align = f.kind == TEXT || is_type(value, type_str) ? 0 :
                    f.kind == SWITCH || f.kind == CHOICE ? 1 : 2;
            }
            port_draw();
            if(here) ui_box(x + 1, y + 1, x + w, y + ROW - 1, BLACK);
            cell_draw(x + 1, y + 1, letters, str, align, here ? WHITE :
                i < left ? UI_GRAY : BLACK);
        }
        ui_box(x + w + 1, UI_TOP, x + w + 1, bottom, LINE_COLOR);
        x += w + 1;
        n = get_size(rows, columns, &m);
    }
    for(int y = UI_TOP + ROW; n && y <= bottom; y += ROW)
        ui_box(0, y, x, y, LINE_COLOR);
    /* More columns at the left or right */
    for(int k = 0; n && k < 5; k++) {
        if(left)
            ui_box(10 + k, UI_TOP + 10 - k, 10 + k, UI_TOP + 10 + k, UI_GRAY);
        if(i < m)
            ui_box(383 - k, UI_TOP + 10 - k, 383 - k, UI_TOP + 10 + k, UI_GRAY);
    }
    if(n > ROWS) {
        /* Next to the rows, without the space under them */
        int area = ROW * ROWS, h = area * ROWS / n;
        if(h < 8) h = 8;
        int y = UI_TOP + ROW + (area - h) * first / (n - ROWS);
        ui_box(380, y, 382, y + h, RGB(0, 1, 26));
    }

    /* The selected cell */
    if(column < m && selected < n) {
        char const *name = get_column(columns, type, width, column, &f, &letters);
        int at = 0, len;
        mp_obj_t value = mp_const_none;
        if(!editing) {
            value = cell_text(&f, get_cell(rows, selected, column), 0);
            if(!ui_exists(id))
                return;
        }
        if(!name) {
            /* 2,3 */
            at = number(text, selected + 1);
            text[at++] = ',';
            number(text + at, column + 1);
            name = text;
        }
        len = ui_text_width(UI_SMALL, name) / 8;
        if(len > 12) len = 12;
        port_draw();
        if(editing) {
            int h = ui_edit_height(&s->edit), left_x;
            int y = BOTTOM - h - 1;
            /* It can cover the grid */
            ui_box(0, y - 2, 383, BOTTOM - 1, WHITE);
            ui_field_box(y, h, name, len, ':', &left_x);
            ui_edit_draw(&s->edit, left_x, y + 3, UI_BOX_X2, y + h - 2);
        }
        else
            ui_field(BOTTOM - 24, name, len, mp_obj_str_get_str(value), ':', 0,
                f.unit != NULL || f.kind == BUTTON);
    }

    static char const labels[][8] = { ">ROW", ">COL", "DELETE", "INSERT", "ADD" };
    char const *fkeys[6] = { NULL };
    if(editing)
        ui_edit_extras(&s->edit);
    else if(s->menu) {
        for(int k = 0; k < 3; k++) fkeys[k] = labels[2 + k];
        ui_fkeys(fkeys);
    }
    else {
        fkeys_draw(s->py.fkeys);
        fkeys[0] = s->resize ? labels[0] : NULL;
        fkeys[1] = s->resize && columns == mp_const_none ? labels[1] : NULL;
        ui_fkeys(fkeys);
    }
    if(s->message)
        ui_message(mp_obj_str_get_str(s->message));
}

/*** Keys ***/

/* The screen may be closed after this */
static void tell(table_t *s, mp_obj_t row, mp_obj_t column)
{
    mp_obj_t args[2] = { row, column };
    if(s->form)
        form_changed(s->form, s->key);
    else if(s->changed != mp_const_none)
        mp_call_function_n_kw(s->changed, 2, 0, args);
}

/* What new cells have */
static mp_obj_t empty_value(field_t const *f)
{
    size_t n;
    mp_obj_t *options, none = mp_const_none;
    if(f->kind == CHOICE) {
        mp_obj_get_array(f->type, &n, &options);
        return options[0];
    }
    if(f->kind == CUSTOM && f->unit)
        return mp_obj_new_float_from_d(0);
    if(f->kind == BUTTON || f->kind == CUSTOM || f->kind == MATRIX)
        return none;
    return mp_call_function_n_kw(f->type, 0, 0, &none);
}

/* Delete, insert before or add after the selected row or column */
static void change_size(table_t *s, int action)
{
    mp_obj_t rows = s->rows, columns = s->columns, *items;
    int m, n = get_size(rows, columns, &m), letters;
    int is_row = s->menu == ROW_MENU, count = is_row ? n : m;
    int at = is_row ? s->py.selected : s->py.column - 1;
    size_t size;
    field_t f = { 0 };

    /* There's always a column, and a row if there are no names for them */
    if(action == 0 && count <= (is_row && columns != mp_const_none ? 0 : 1))
        return;
    if(action == 2 && count)
        at++;
    mp_obj_t args[2] = { mp_obj_new_int(at), mp_const_none };
    if(is_row) {
        if(action == 0)
            call_method(rows, MP_QSTR_pop, 1, args);
        else {
            mp_obj_t row = mp_obj_new_list(0, NULL);
            for(int i = 0; i < m; i++) {
                get_column(columns, s->type, s->width, i, &f, &letters);
                mp_obj_list_append(row, empty_value(&f));
            }
            args[1] = row;
            call_method(rows, MP_QSTR_insert, 2, args);
        }
        if(action == 2) s->py.selected = at;
    }
    else {
        get_column(columns, s->type, s->width, 0, &f, &letters);
        mp_obj_get_array(rows, &size, &items);
        for(size_t i = 0; i < size; i++) {
            args[1] = empty_value(&f);
            if(action == 0) call_method(items[i], MP_QSTR_pop, 1, args);
            else call_method(items[i], MP_QSTR_insert, 2, args);
        }
        if(action == 2) s->py.column = at + 1;
    }
    tell(s, mp_const_none, mp_const_none);
}

static void move(table_t *s, int down, int right, int n, int m)
{
    int row = s->py.selected + down, column = s->py.column - 1 + right;
    if(row >= 0 && row < n) s->py.selected = row;
    if(column >= 0 && column < m) s->py.column = column + 1;
}

/* EXE goes to the next cell, like in CASIO's own matrices */
static void move_next(table_t *s, int n, int m)
{
    if(s->py.column < m) s->py.column++;
    else if(s->py.selected < n - 1) {
        s->py.selected++;
        s->py.column = 1;
    }
}

static void finish(table_t *s, field_t const *f, int key, int n, int m)
{
    unsigned int id = s->py.base.id;
    int row = s->py.selected, column = s->py.column - 1;
    mp_obj_t value;
    int same = s->old && !s->edit.modified;

    if(!same) {
        int right = type_typed(&s->edit, f, &value);
        if(!ui_exists(id))
            return;
        if(!right) {
            s->message = value;
            return;
        }
    }
    s->editing = 0;
    if(key == PORT_KEY_EXE) move_next(s, n, m);
    else move(s, key == PORT_KEY_DOWN ? 1 : -1, 0, n, m);
    if(same)
        return;
    set_cell(s->rows, row, column, value);
    tell(s, mp_obj_new_int(row), mp_obj_new_int(column));
}

static int table_key(ui_screen_t *base, int key)
{
    table_t *s = (table_t *)base;
    unsigned int id = base->id;
    int m, n = get_size(s->rows, s->columns, &m), letters;
    int row = s->py.selected, column = s->py.column - 1;
    field_t f = { 0 };

    if(s->message) {
        if(key == PORT_KEY_SHIFT || key == PORT_KEY_ALPHA)
            return 0;
        s->message = 0;
        return 1;
    }
    if(row >= n || column >= m)
        s->editing = 0;
    else
        get_column(s->columns, s->type, s->width, column, &f, &letters);

    if(s->editing) {
        if(s->edit.symbols)
            return ui_edit_key(&s->edit, key);
        if((key == PORT_KEY_DOWN || key == PORT_KEY_UP)
            && ui_edit_key(&s->edit, key))
            return 1;
        if(key == PORT_KEY_EXE || key == PORT_KEY_DOWN || key == PORT_KEY_UP)
            finish(s, &f, key, n, m);
        else if(key == PORT_KEY_EXIT)
            s->editing = 0;
        else
            return ui_edit_key(&s->edit, key);
        return 1;
    }

    /* Rows and columns, in the same order as in CASIO's own matrices */
    if(s->menu) {
        if(key == PORT_KEY_EXIT) {
            s->menu = NO_MENU;
            return 1;
        }
        if(key >= PORT_KEY_F1 && key <= PORT_KEY_F3) {
            change_size(s, key - PORT_KEY_F1);
            return 1;
        }
        if(key >= PORT_KEY_F4 && key <= PORT_KEY_F6)
            return 0;
    }
    else if(s->resize && (key == PORT_KEY_F1
        || (key == PORT_KEY_F2 && s->columns == mp_const_none))) {
        s->menu = key == PORT_KEY_F1 ? ROW_MENU : COLUMN_MENU;
        return 1;
    }
    else if(key >= PORT_KEY_F1 && key <= PORT_KEY_F6)
        return fkeys_key(s->py.fkeys, key);

    if(key == PORT_KEY_UP || key == PORT_KEY_DOWN) {
        move(s, key == PORT_KEY_DOWN ? 1 : -1, 0, n, m);
        return 1;
    }
    if(key == PORT_KEY_LEFT || key == PORT_KEY_RIGHT) {
        move(s, 0, key == PORT_KEY_RIGHT ? 1 : -1, n, m);
        return 1;
    }
    if(row >= n || column >= m || key == PORT_KEY_EXIT)
        return 0;
    if(f.kind == BUTTON || f.kind == MATRIX)
        return 0;

    mp_obj_t value = get_cell(s->rows, row, column);
    if(f.kind == SWITCH || f.kind == CHOICE) {
        if(key != PORT_KEY_EXE)
            return 0;
        if(f.kind == SWITCH)
            value = mp_obj_new_bool(!mp_obj_is_true(value));
        else {
            size_t size;
            mp_obj_t *options;
            int count, i = type_option(&f, value, &count);
            mp_obj_get_array(f.type, &size, &options);
            value = options[(i + 1) % count];
        }
        set_cell(s->rows, row, column, value);
        tell(s, mp_obj_new_int(row), mp_obj_new_int(column));
        return 1;
    }

    /* EXE changes the value, and other keys replace it */
    size_t length = 0;
    char const *text = "";
    int change = key == PORT_KEY_EXE;
    if(change && value != mp_const_none) {
        text = mp_obj_str_get_data(type_text(&f, value), &length);
        if(!ui_exists(id))
            return 1;
    }
    if(!type_edit(&s->edit, text, length, &f)) {
        char const str[] = "Too long to change here";
        s->message = mp_obj_new_str(str, strlen(str));
        return 1;
    }
    s->old = change;
    if(change && f.kind == TEXT)
        s->edit.alpha = 2;
    return s->editing = change || ui_edit_key(&s->edit, key);
}

static void start(table_t *s, mp_obj_t title, mp_obj_t rows, mp_obj_t type)
{
    memset(s, 0, sizeof *s);
    s->py.base.draw = table_draw;
    s->py.base.key = table_key;
    s->py.base.timer = screen_timer;
    s->py.base.typing = 1;
    s->py.column = 1;
    s->py.fkeys = mp_const_empty_tuple;
    s->title = title;
    s->rows = rows;
    s->type = type;
    s->columns = s->changed = mp_const_none;
}

void table_open(mp_obj_t title, mp_obj_t rows, mp_obj_t type, unsigned int form,
    mp_obj_t key)
{
    table_t s;
    start(&s, title, rows, form ? type : mp_const_none);
    s.form = form;
    s.key = key;
    s.resize = form != 0;
    screen_open(&s, sizeof s);
}

/* table(title, rows, columns=None, type=None, changed=None, fkeys=(),
   resize=False, width=0): open a screen with a list of rows, which are lists.
   Each column is a name, or (name, type, width). Without a type, cells can't be
   changed. changed(row, column) is called after each change. */
static mp_obj_t table(size_t n_args, mp_obj_t const *args, mp_map_t *kw_args)
{
    mp_arg_t const allowed[8] = {
        { MP_QSTR_title, MP_ARG_REQUIRED | MP_ARG_OBJ, { 0 } },
        { MP_QSTR_rows, MP_ARG_REQUIRED | MP_ARG_OBJ, { 0 } },
        { MP_QSTR_columns, MP_ARG_OBJ, { .u_obj = mp_const_none } },
        { MP_QSTR_type, MP_ARG_OBJ, { .u_obj = mp_const_none } },
        { MP_QSTR_changed, MP_ARG_OBJ, { .u_obj = mp_const_none } },
        { MP_QSTR_fkeys, MP_ARG_OBJ, { .u_obj = mp_const_empty_tuple } },
        { MP_QSTR_resize, MP_ARG_OBJ, { .u_obj = mp_const_false } },
        { MP_QSTR_width, MP_ARG_OBJ, { .u_obj = MP_OBJ_NEW_SMALL_INT(0) } },
    };
    mp_arg_val_t arg[8];
    field_t f = { 0 };
    int m, letters;
    size_t size;
    mp_obj_t *cells;

    mp_arg_parse_all(n_args, args, kw_args, 8, allowed, arg);
    mp_obj_t rows = arg[1].u_obj, columns = arg[2].u_obj;
    int width = get_int(arg[7].u_obj), resize = mp_obj_is_true(arg[6].u_obj);

    /* Mistakes should appear here */
    mp_obj_str_get_str(arg[0].u_obj);
    fkeys_check(arg[5].u_obj);
    int n = get_size(rows, columns, &m);
    for(int i = 0; i < m; i++)
        get_column(columns, arg[3].u_obj, width, i, &f, &letters);
    mp_obj_get_array(rows, &size, &cells);
    for(int i = 0; i < n; i++) {
        size_t length;
        mp_obj_t *row;
        mp_obj_get_array(cells[i], &length, &row);
    }

    table_t s;
    start(&s, arg[0].u_obj, rows, arg[3].u_obj);
    s.py.fkeys = arg[5].u_obj;
    s.columns = columns;
    s.changed = arg[4].u_obj;
    s.resize = resize;
    s.width = width;
    screen_open(&s, sizeof s);
    return mp_const_none;
}
static MP_DEFINE_CONST_FUN_OBJ_KW(table_obj, 2, table);

void table_init(void)
{
    mp_store_global(MP_QSTR_table, MP_OBJ_FROM_PTR(&table_obj));
}
