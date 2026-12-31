/* circuit_editor(): draw a circuit with the arrows. The circuit is a text in a
   dictionary, the same as for circuit(). */
#include "schema.h"
#include <string.h>

/* MOVE is the cursor, and PLACE a part that isn't in the circuit yet */
enum { MOVE, MENU, PLACE, WIRE };

typedef struct {
    py_screen_t py;
    mp_obj_t title, values, key, changed, message;
    mp_obj_t undo;                      /* list with the texts from before */
    mp_obj_t laid_out, laid_text;       /* bytes of a circuit_t, for this text */
    int x, y;                           /* cursor, on the grid */
    int left, top;                      /* first place that's visible */
    int mode, page;
    int tile;                           /* selected in the menu */
    part_t part;                        /* that is being placed */
    int moved;                          /* it was this one before, or -1 */
    int dx, dy;                         /* from the cursor to the part */
    int from_x, from_y, horizontal;     /* of a wire */
    int editing, index, is_new;         /* typing the value of this part */
    ui_edit_t edit;
} editor_t;

/* Places on the grid that are visible, and the pixels of the first one */
#define COLUMNS 23
#define ROWS 9
#define X0 16
#define Y0 (UI_TOP + 9)
/* Over the line with the value */
#define BOTTOM 166
#define LIMIT 99

/*** Changing the text ***/

static mp_obj_t get_text(editor_t const *s)
{
    return mp_obj_subscr(s->values, s->key, MP_OBJ_SENTINEL);
}

static void call_method(mp_obj_t obj, qstr name, size_t n, mp_obj_t const *args)
{
    mp_call_function_n_kw(mp_load_attr(obj, name), n, 0, args);
}

static void show(editor_t *s, char const *text)
{
    s->message = mp_obj_new_str(text, strlen(text));
}

/* Store a changed circuit. The screen may be closed after this. */
static void store(editor_t *s, circuit_t const *c)
{
    int max = 8000;
    char *text = m_malloc(max);
    int n = text ? circuit_write(c, text, max) : -1;
    if(n < 0) {
        show(s, "Too large");
        return;
    }
    mp_obj_t before = get_text(s), after = mp_obj_new_str(text, n);
    m_free(text);
    size_t count;
    mp_obj_t *items, first = mp_obj_new_int(0);
    if(mp_obj_is_true(mp_binary_op(MP_BINARY_OP_EQUAL, before, after)))
        return;
    call_method(s->undo, MP_QSTR_append, 1, &before);
    mp_obj_get_array(s->undo, &count, &items);
    if(count > 30)
        call_method(s->undo, MP_QSTR_pop, 1, &first);
    mp_obj_t changed = s->changed;
    mp_obj_subscr(s->values, s->key, after);
    if(changed != mp_const_none)
        mp_call_function_n_kw(changed, 0, 0, &first);
}

static void undo(editor_t *s)
{
    size_t count;
    mp_obj_t *items, none = mp_const_none, changed = s->changed;
    mp_obj_get_array(s->undo, &count, &items);
    if(!count)
        return;
    mp_obj_t text = items[count - 1];
    call_method(s->undo, MP_QSTR_pop, 0, &none);
    mp_obj_subscr(s->values, s->key, text);
    if(changed != mp_const_none)
        mp_call_function_n_kw(changed, 0, 0, &none);
}

void editor_store(unsigned int editor, circuit_t const *c)
{
    editor_t *s = (editor_t *)ui_find(editor);
    if(s)
        store(s, c);
}

/*** Drawing ***/

/* The parts in the menu, on pages of 5x3 */
#define PAGE 15
static struct { uint8_t kind, option; char name[10]; } const tiles[] = {
    { PART_R, 0, "Resistor" }, { PART_L, 0, "Inductor" }, { PART_C, 0, "Capacitor" },
    { PART_V, 0, "Voltage" }, { PART_I, 0, "Current" },
    { PART_D, 0, "Diode" }, { PART_D, 1, "LED" }, { PART_D, 2, "Zener" },
    { PART_S, 0, "Switch" }, { PART_GND, 0, "Ground" },
    { PART_Q, 0, "NPN" }, { PART_Q, 1, "PNP" }, { PART_M, 0, "NMOS" },
    { PART_M, 1, "PMOS" }, { PART_U, 0, "Op amp" },

    { PART_VCC, 0, "Supply" }, { PART_NODE, 0, "Node" }, { PART_TEXT, 0, "Text" },
    { PART_V, 1, "AC volt." }, { PART_V, 2, "Pulse" },
    { PART_V, 3, "Battery" }, { PART_I, 1, "AC curr." }, { PART_C, 1, "Polar C" },
    { PART_R, 2, "Var. R" }, { PART_L, 1, "Core L" },
    { PART_J, 0, "N-JFET" }, { PART_J, 1, "P-JFET" }, { PART_D, 3, "Schottky" },
    { PART_T, 0, "Transf." }, { PART_S, 1, "Closed S" },
};
#define TILES ((int)(sizeof tiles / sizeof *tiles))

/* What a part is */
static char const *part_name(part_t const *p)
{
    int i = 0;
    while(i < TILES && (tiles[i].kind != p->kind || tiles[i].option != p->option)) i++;
    /* A resistor that's a box isn't in the menu */
    if(i == TILES)
        for(i = 0; tiles[i].kind != p->kind; i++) {}
    return tiles[i].name;
}

static void menu_draw(editor_t const *s, circuit_t *c)
{
    int first = s->tile / PAGE * PAGE;
    ui_title(first ? "PARTS 2/2" : "PARTS 1/2");
    for(int i = 0; i < PAGE && first + i < TILES; i++) {
        int x = 5 + 75 * (i % 5), y = 26 + 55 * (i / 5);
        rect_t area = { x, y, x + 73, y + 53 };
        if(first + i == s->tile)
            ui_box(x, y, x + 73, y + 53, RGB(18, 27, 31));
        c->parts = 1;
        c->wires = 0;
        memset(&c->part[0], 0, sizeof c->part[0]);
        c->part[0].kind = tiles[first + i].kind;
        c->part[0].option = tiles[first + i].option;
        circuit_layout(c);
        rect_t all = c->all;
        if(tiles[first + i].kind == PART_TEXT)
            ui_text(UI_LARGE, x + 37, y + 15, 1, BLACK, "Abc");
        else
            circuit_draw(c, x + (74 - (all.x2 - all.x1 + 1)) / 2 - all.x1,
                y + (42 - (all.y2 - all.y1 + 1)) / 2 - all.y1, BLACK, -1, &area);
        ui_text(UI_SMALL, x + 37, y + 42, 1, BLACK, tiles[first + i].name);
    }
}

/* Move what's visible, so that the cursor is there */
static void scroll(editor_t *s)
{
    if(s->x < s->left + 1) s->left = s->x - 1;
    if(s->x > s->left + COLUMNS - 2) s->left = s->x - COLUMNS + 2;
    if(s->y < s->top + 1) s->top = s->y - 1;
    if(s->y > s->top + ROWS - 2) s->top = s->y - ROWS + 2;
}

/* What the cursor is on: a part, or a wire from CIRCUIT_PARTS on, or -1 */
static int at_cursor(editor_t const *s, circuit_t const *c)
{
    int i = circuit_part_at(c, s->x, s->y);
    if(i >= 0)
        return i;
    i = circuit_wire_at(c, s->x, s->y);
    return i < 0 ? -1 : CIRCUIT_PARTS + i;
}

/* Put the part that's being placed at the end of the circuit */
static void add_part(editor_t const *s, circuit_t *c)
{
    if(s->moved >= 0 && s->moved < c->parts)
        circuit_remove_part(c, s->moved);
    if(c->parts == CIRCUIT_PARTS)
        return;
    part_t *p = &c->part[c->parts++];
    *p = s->part;
    p->x = s->x + s->dx;
    p->y = s->y + s->dy;
}

/* The circuit with its labels. Finding their places takes long, so it's kept while
   only the cursor moves. */
static circuit_t *get_laid_out(editor_t *s)
{
    mp_obj_t text = get_text(s);
    if(s->laid_out && s->laid_text == text) {
        circuit_t *c = m_malloc(sizeof *c);
        size_t size;
        if(c) {
            memcpy(c, mp_obj_str_get_data(s->laid_out, &size), sizeof *c);
            return c;
        }
    }
    circuit_t *c = get_circuit(text);
    circuit_layout(c);
    s->laid_out = mp_obj_new_bytes((byte const *)c, sizeof *c);
    s->laid_text = text;
    return c;
}

static void editor_draw(ui_screen_t *base)
{
    editor_t *s = (editor_t *)base;
    int is_changing = s->mode == PLACE || s->mode == MENU;
    circuit_t *c = is_changing ? get_circuit(get_text(s)) : get_laid_out(s);
    char const *title = mp_obj_str_get_str(s->title), *fkeys[6] = { NULL };
    char place[16];
    int selected = -1;

    if(s->mode == MENU) {
        port_draw();
        menu_draw(s, c);
        m_free(c);
        return;
    }
    if(s->mode == PLACE) {
        add_part(s, c);
        selected = c->parts - 1;
        circuit_layout(c);
    }
    if(s->mode == WIRE) {
        c->marked = c->wires;
        circuit_connect(c, s->from_x, s->from_y, s->x, s->y, s->horizontal);
    }
    if(s->mode == MOVE) {
        selected = s->editing ? s->index : at_cursor(s, c);
        if(selected >= CIRCUIT_PARTS) {
            /* Only for drawing, where the order doesn't matter */
            wire_t *a = &c->wire[selected - CIRCUIT_PARTS], *b = &c->wire[c->wires - 1];
            wire_t swap = *a;
            *a = *b;
            *b = swap;
            c->marked = c->wires - 1;
        }
    }
    scroll(s);

    port_draw();
    ui_title(title);
    for(int i = 0; i < COLUMNS; i++) for(int k = 0; k < ROWS; k++) {
        int x = X0 + CELL * i, y = Y0 + CELL * k;
        ui_box(x, y, x + 1, y + 1, RGB(24, 24, 24));
    }
    rect_t area = { 0, UI_TOP, 383, BOTTOM };
    circuit_draw(c, X0 - CELL * s->left, Y0 - CELL * s->top, BLACK, selected, &area);
    int x = X0 + CELL * (s->x - s->left), y = Y0 + CELL * (s->y - s->top);
    for(int k = 0; k < 2; k++) {
        /* A cross that's open in the middle */
        int d = k ? 4 : -8;
        ui_box(x + d, y, x + d + 5, y + 1, RGB(31, 4, 4));
        ui_box(x, y + d, x + 1, y + d + 5, RGB(31, 4, 4));
    }

    /* The line under the circuit */
    part_t const *p = selected >= 0 && selected < c->parts ? &c->part[selected] : NULL;
    if(s->editing && p) {
        int height = ui_edit_height(&s->edit), left, top = UI_BOTTOM - height;
        char const *label = p->name[0] ? p->name : part_name(p);
        ui_box(0, top - 2, 383, UI_BOTTOM, WHITE);
        ui_field_box(top, height, label, ui_text_width(UI_SMALL, label) / 8, ':',
            &left);
        ui_edit_draw(&s->edit, left, top + 3, UI_BOX_X2, top + height - 2);
        ui_edit_extras(&s->edit);
    }
    else {
        if(p) {
            char const *label = p->name[0] ? p->name : part_name(p);
            char const *option = p->option ? circuit_option(p->kind, p->option) : "";
            char line[32];
            strcpy(line, option);
            if(option[0] && p->value[0]) strcpy(line + strlen(line), " ");
            strcpy(line + strlen(line), p->value);
            ui_field(UI_BOTTOM - 23, label, ui_text_width(UI_SMALL, label) / 8, line,
                ':', 0, 0);
        }
        else
            ui_text(UI_LARGE, 4, UI_BOTTOM - 17, 0, UI_GRAY,
                s->mode == WIRE ? "Wire" : selected >= 0 ? "Wire" : "");
        /* Position */
        int n = 0;
        for(int k = 0; k < 2; k++) {
            int v = k ? s->y : s->x;
            if(k) place[n++] = ',';
            if(v < 0) place[n++] = '-', v = -v;
            if(v > 9) place[n++] = '0' + v / 10;
            place[n++] = '0' + v % 10;
        }
        place[n] = 0;
        ui_text(UI_SMALL, 379, UI_BOTTOM - 15, 2, UI_GRAY, place);

        size_t fields;
        mp_obj_t *fkey;
        if(s->mode == PLACE) {
            fkeys[0] = "TURN";
            fkeys[1] = "FLIP";
            fkeys[2] = circuit_options(s->part.kind) > 1 ? "TYPE" : NULL;
        }
        else if(s->mode == WIRE) {
            fkeys[0] = ">PART";
            fkeys[1] = "END";
        }
        else {
            static char const labels[2][5][8] = {
                { ">PART", "WIRE", "MOVE", "TURN", "UNDO" },
                { "TYPE", "FLIP", ">EDIT", "DELETE", "UNDO" } };
            for(int i = 0; i < 5; i++) {
                /* Only what's possible here */
                int always = i == 4 || (!s->page && i < 2);
                int remove = s->page && i == 3 && selected >= 0;
                int type = s->page && !i && p && circuit_options(p->kind) < 2;
                int edit = s->page && i == 2 && p && !p->name[0];
                if(always || remove || (p && !type && !edit))
                    fkeys[i] = labels[s->page][i];
            }
            fkeys[5] = ">";
            if(!s->page && s->py.fkeys != mp_const_none) {
                mp_obj_get_array(s->py.fkeys, &fields, &fkey);
                fkeys[4] = mp_obj_str_get_str(fkey[0]);
            }
        }
        ui_fkeys(fkeys);
    }
    if(s->message)
        ui_message(mp_obj_str_get_str(s->message));
    m_free(c);
}

/*** Keys ***/

/* The type of a value */
static void get_field(field_t *f, part_t const *p)
{
    if(circuit_unit(p)[0])
        value_type(f, p);
    else
        type_read(f, type_str);
}

/* Type the value of a part, from the current one or from nothing */
static void start_typing(editor_t *s, part_t const *p, int index, int empty)
{
    char const *text = empty ? "" : p->value;
    field_t f = { 0 };
    get_field(&f, p);
    s->index = index;
    s->editing = type_edit(&s->edit, text, strlen(text), &f);
    if(f.kind == TEXT && p->kind != PART_T)
        s->edit.alpha = 2;
}

static void finish_typing(editor_t *s, circuit_t *c)
{
    part_t *p = &c->part[s->index];
    unsigned int id = s->py.base.id;
    field_t f = { 0 };
    mp_obj_t value;

    if(!s->edit.len)
        p->value[0] = 0;
    else if(!s->edit.modified && !s->is_new) {
        s->editing = 0;
        return;
    }
    else {
        get_field(&f, p);
        int right = type_typed(&s->edit, &f, &value);
        if(!ui_exists(id))
            return;
        if(!right) {
            s->message = value;
            return;
        }
        char const *text = mp_obj_str_get_str(type_text(&f, value));
        while(*text == ' ') text++;
        set_value(p, text);
    }
    if(s->is_new)
        circuit_other_end(p, &s->x, &s->y);
    /* A text without letters would be invisible */
    if(p->kind == PART_TEXT && !p->value[0])
        circuit_remove_part(c, s->index);
    s->editing = s->is_new = 0;
    store(s, c);
}

static int menu_key(editor_t *s, circuit_t *c, int key)
{
    int i = s->tile;
    if(key == PORT_KEY_EXIT)
        s->mode = MOVE;
    else if(key == PORT_KEY_LEFT) i = i ? i - 1 : TILES - 1;
    else if(key == PORT_KEY_RIGHT) i = (i + 1) % TILES;
    else if(key == PORT_KEY_UP) i = (i + TILES - 5) % TILES;
    else if(key == PORT_KEY_DOWN) i = (i + 5) % TILES;
    else if(key == PORT_KEY_EXE) {
        s->mode = PLACE;
        s->moved = -1;
        s->dx = s->dy = 0;
        memset(&s->part, 0, sizeof s->part);
        s->part.kind = tiles[i].kind;
        s->part.option = tiles[i].option;
        circuit_name(c, &s->part);
        if(s->part.kind == PART_TEXT)
            strcpy(s->part.value, "Abc");
    }
    else
        return 0;
    s->tile = i;
    return 1;
}

static void turn(part_t *p)
{
    p->direction = (p->direction + 1) & 3;
}

static void next_option(part_t *p)
{
    p->option = (p->option + 1) % circuit_options(p->kind);
}

static int place_key(editor_t *s, circuit_t *c, int key)
{
    if(key == PORT_KEY_EXIT)
        s->mode = MOVE;
    else if(key == PORT_KEY_F1) turn(&s->part);
    else if(key == PORT_KEY_F2) s->part.flip = !s->part.flip;
    else if(key == PORT_KEY_F3) next_option(&s->part);
    else if(key == PORT_KEY_EXE) {
        int is_new = s->moved < 0;
        if(is_new && c->parts == CIRCUIT_PARTS) {
            show(s, "There are too many parts");
            return 1;
        }
        if(is_new && s->part.kind == PART_TEXT)
            s->part.value[0] = 0;
        add_part(s, c);
        s->mode = MOVE;
        part_t const *p = &c->part[c->parts - 1];
        unsigned int id = s->py.base.id;
        store(s, c);
        if(!is_new || !ui_exists(id))
            return 1;
        /* Its value is next, if it needs one to work */
        if(circuit_unit(p)[0] || p->kind == PART_T || p->kind > PART_GND) {
            s->is_new = 1;
            start_typing(s, p, c->parts - 1, 0);
        }
        else
            circuit_other_end(p, &s->x, &s->y);
    }
    else
        return 0;
    return 1;
}

static int wire_key(editor_t *s, circuit_t *c, int key)
{
    if(key == PORT_KEY_F1) {
        s->mode = MENU;
        return 1;
    }
    if(key == PORT_KEY_EXIT || key == PORT_KEY_F2) {
        s->mode = MOVE;
        return 1;
    }
    if(key != PORT_KEY_EXE)
        return 0;
    if(s->x == s->from_x && s->y == s->from_y) {
        s->mode = MOVE;
        return 1;
    }
    int end = circuit_touches(c, s->x, s->y);
    if(!circuit_connect(c, s->from_x, s->from_y, s->x, s->y, s->horizontal)) {
        show(s, "There are too many wires");
        return 1;
    }
    /* Go on from here, unless something was reached */
    s->from_x = s->x;
    s->from_y = s->y;
    if(end)
        s->mode = MOVE;
    store(s, c);
    return 1;
}

static int cursor_key(editor_t *s, circuit_t *c, int key)
{
    circuit_layout(c);
    int i = at_cursor(s, c);
    part_t *p = i >= 0 && i < CIRCUIT_PARTS ? &c->part[i] : NULL;
    int f = key >= PORT_KEY_F1 && key <= PORT_KEY_F6 ? key - PORT_KEY_F1 : -1;
    if(f == 5) {
        s->page = !s->page;
        return 1;
    }
    if(f == 4) {
        size_t n;
        mp_obj_t *fkey, none = mp_const_none;
        if(s->page || s->py.fkeys == mp_const_none)
            undo(s);
        else {
            mp_obj_get_array(s->py.fkeys, &n, &fkey);
            mp_call_function_n_kw(fkey[1], 0, 0, &none);
        }
        return 1;
    }
    if(f == 0 && !s->page) {
        s->mode = MENU;
        return 1;
    }
    if(f == 1 && !s->page) {
        s->mode = WIRE;
        s->from_x = s->x;
        s->from_y = s->y;
        return 1;
    }
    if(key == PORT_KEY_EXE && !p) {
        s->mode = MENU;
        return 1;
    }
    if(i >= 0 && (key == PORT_KEY_DEL || (f == 3 && s->page))) {
        if(p) circuit_remove_part(c, i);
        else circuit_remove_wire(c, i - CIRCUIT_PARTS);
        store(s, c);
        return 1;
    }
    if(!p)
        return 0;
    if(f == 2 && !s->page) {
        s->mode = PLACE;
        s->moved = i;
        s->part = *p;
        s->dx = p->x - s->x;
        s->dy = p->y - s->y;
        return 1;
    }
    if(f == 2 || key == PORT_KEY_EXE) {
        if(p->name[0])
            part_open(s->py.base.id, get_text(s), i);
        else if(p->kind != PART_GND)
            start_typing(s, p, i, 0);
        return 1;
    }
    if(f < 0) {
        /* A number replaces the value */
        if(key == PORT_KEY_EXIT || !circuit_unit(p)[0])
            return 0;
        start_typing(s, p, i, 1);
        return s->editing = ui_edit_key(&s->edit, key);
    }
    if(f == 3 && !s->page) turn(p);
    else if(f == 0) next_option(p);
    else if(f == 1) p->flip = !p->flip;
    else return 0;
    store(s, c);
    return 1;
}

static int editor_key(ui_screen_t *base, int key)
{
    editor_t *s = (editor_t *)base;

    if(s->message) {
        if(key == PORT_KEY_SHIFT || key == PORT_KEY_ALPHA)
            return 0;
        s->message = 0;
        return 1;
    }
    if(s->editing && (s->edit.symbols
        || (key != PORT_KEY_EXE && key != PORT_KEY_EXIT))) {
        ui_edit_key(&s->edit, key);
        return 1;
    }
    int right = (key == PORT_KEY_RIGHT) - (key == PORT_KEY_LEFT);
    int down = (key == PORT_KEY_DOWN) - (key == PORT_KEY_UP);
    if((right || down) && !s->editing && s->mode != MENU) {
        /* The first arrow says in which direction a wire starts */
        if(s->x == s->from_x && s->y == s->from_y)
            s->horizontal = right != 0;
        if(s->x + right >= -LIMIT && s->x + right <= LIMIT) s->x += right;
        if(s->y + down >= -LIMIT && s->y + down <= LIMIT) s->y += down;
        return 1;
    }
    circuit_t *c = get_circuit(get_text(s));
    if(s->editing) {
        /* The app may have changed the circuit */
        if(s->index >= c->parts)
            s->editing = s->is_new = 0;
        else if(key == PORT_KEY_EXE)
            finish_typing(s, c);
        else {
            int empty = s->is_new && c->part[s->index].kind == PART_TEXT;
            if(s->is_new)
                circuit_other_end(&c->part[s->index], &s->x, &s->y);
            s->editing = s->is_new = 0;
            if(empty) {
                circuit_remove_part(c, s->index);
                store(s, c);
            }
        }
        return 1;
    }
    if(s->mode == MENU)
        return menu_key(s, c, key);

    return s->mode == PLACE ? place_key(s, c, key) :
        s->mode == WIRE ? wire_key(s, c, key) : cursor_key(s, c, key);
}

/* circuit_editor(title, values, key="circuit", changed=None, fkey=None): screen
   that changes the circuit in values[key]. changed() is called after each change.
   fkey is (label, function) for F5. */
static mp_obj_t circuit_editor(size_t n_args, mp_obj_t const *args, mp_map_t *kw_args)
{
    mp_arg_t const allowed[5] = {
        { MP_QSTR_title, MP_ARG_REQUIRED | MP_ARG_OBJ, { 0 } },
        { MP_QSTR_values, MP_ARG_REQUIRED | MP_ARG_OBJ, { 0 } },
        { MP_QSTR_key, MP_ARG_OBJ, { .u_obj = MP_OBJ_NEW_QSTR(MP_QSTR_circuit) } },
        { MP_QSTR_changed, MP_ARG_OBJ, { .u_obj = mp_const_none } },
        { MP_QSTR_fkey, MP_ARG_OBJ, { .u_obj = mp_const_none } },
    };
    mp_arg_val_t arg[5];
    mp_arg_parse_all(n_args, args, kw_args, 5, allowed, arg);

    editor_t s;
    memset(&s, 0, sizeof s);
    s.title = arg[0].u_obj;
    s.values = arg[1].u_obj;
    s.key = arg[2].u_obj;
    s.changed = arg[3].u_obj;
    s.py.fkeys = arg[4].u_obj;
    s.undo = mp_obj_new_list(0, NULL);
    s.moved = -1;

    /* Mistakes should appear here. A circuit that isn't there is empty. */
    mp_obj_str_get_str(s.title);
    if(s.py.fkeys != mp_const_none)
        fkeys_check(mp_obj_new_tuple(1, &s.py.fkeys));
    mp_obj_t get[2] = { s.key, mp_const_none };
    if(mp_call_function_n_kw(mp_load_attr(s.values, MP_QSTR_get), 2, 0, get)
        == mp_const_none)
        mp_obj_subscr(s.values, s.key, mp_obj_new_str("", 0));
    circuit_t *c = get_circuit(get_text(&s));
    circuit_layout(c);

    /* In the middle of what's visible */
    int w = (c->all.x2 - c->all.x1) / CELL, h = (c->all.y2 - c->all.y1) / CELL;
    s.left = -(COLUMNS - w) / 2;
    s.top = -(ROWS - h) / 2;
    if(c->parts || c->wires) {
        s.left += c->all.x1 / CELL;
        s.top += c->all.y1 / CELL;
        s.x = c->parts ? c->part[0].x : c->wire[0].x1;
        s.y = c->parts ? c->part[0].y : c->wire[0].y1;
    }
    else {
        /* Positions start at 0,0, so leave space for a circuit */
        s.left = s.top = -1;
        s.x = 2;
        s.y = 2;
    }

    s.py.base.draw = editor_draw;
    s.py.base.key = editor_key;
    s.py.base.timer = screen_timer;
    s.py.base.typing = 1;
    screen_open(&s, sizeof s);
    return mp_const_none;
}
static MP_DEFINE_CONST_FUN_OBJ_KW(circuit_editor_obj, 2, circuit_editor);

void editor_init(void)
{
    mp_store_global(MP_QSTR_circuit_editor, MP_OBJ_FROM_PTR(&circuit_editor_obj));
}
