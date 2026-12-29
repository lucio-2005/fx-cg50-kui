/* Circuits: circuit() draws one, and schematic() is a screen where the values of
   its parts can be changed */
#include "module.h"
#include <string.h>
#include "circuit/circuit.h"

/* Read a circuit, or raise an exception with the line of the mistake. Python
   frees the memory when the function that called this has ended. */
static circuit_t *get_circuit(mp_obj_t text)
{
    char const *str = mp_obj_str_get_str(text);
    circuit_t *c = m_malloc(sizeof *c);
    int line;
    if(!c)
        mp_raise_msg((mp_obj_type_t *)mp_load_global(MP_QSTR_MemoryError), NULL);
    char const *mistake = circuit_read(c, str, &line);
    if(!mistake)
        return c;

    char message[80] = "line ", digits[12];
    int n = 5, k = 0;
    do digits[k++] = '0' + line % 10, line /= 10; while(line);
    while(k) message[n++] = digits[--k];
    message[n++] = ':';
    message[n++] = ' ';
    strcpy(message + n, mistake);
    nlr_raise(call1(mp_load_global(MP_QSTR_ValueError),
        mp_obj_new_str(message, strlen(message))));
}

/* circuit(x, y, text, color=BLACK, align=0) -> (width, height): draw a circuit
   with its top at y */
static mp_obj_t circuit(size_t n_args, mp_obj_t const *args)
{
    int x = get_int(args[0]), y = get_int(args[1]);
    int color = n_args > 3 ? get_int(args[3]) : BLACK;
    int align = n_args > 4 ? get_int(args[4]) : 0;
    if(align < 0 || align > 2)
        mp_raise_ValueError(MP_ERROR_TEXT("align must be from 0 to 2"));
    circuit_t *c = get_circuit(args[2]);
    circuit_layout(c);
    rect_t all = c->all, area = { -UI_X, -UI_Y, SCREEN_W - UI_X, SCREEN_H - UI_Y };
    int w = all.x2 - all.x1 + 1, h = all.y2 - all.y1 + 1;
    port_draw();
    circuit_draw(c, x - UI_X - w * align / 2 - all.x1, y - UI_Y - all.y1, color, -1,
        &area);
    mp_obj_t size[2] = { mp_obj_new_int(w), mp_obj_new_int(h) };
    return mp_obj_new_tuple(2, size);
}
static MP_DEFINE_CONST_FUN_OBJ_VAR_BETWEEN(circuit_obj, 3, 5, circuit);

/*** Screen ***/

typedef struct {
    py_screen_t py;                     /* selected is a part, or -1 */
    mp_obj_t title, text, values, changed, message;
    int x, y;                           /* scrolled by this */
    int editing, old;
    ui_edit_t edit;
} schematic_t;

/* The circuit is over the line with the value */
#define BOTTOM 166

/* The value of a part, or 0 if it can't be changed */
static mp_obj_t get_value(mp_obj_t values, part_t const *p)
{
    if(values == mp_const_none || !p->name[0])
        return 0;
    mp_obj_t name = mp_obj_new_str(p->name, strlen(p->name));
    mp_obj_t value = call1(mp_load_attr(values, MP_QSTR_get), name);
    return value == mp_const_none ? 0 : value;
}

static void get_type(field_t *f, part_t const *p)
{
    char const *unit = circuit_unit(p);
    type_read(f, eng_number(mp_obj_new_str(unit, strlen(unit))));
}

/* The next part in a direction, or the same one */
static int next_part(mp_obj_t values, circuit_t const *c, int from, int key)
{
    rect_t const *a = &c->part[from].body;
    int best = -1, found = from;
    for(int i = 0; i < c->parts; i++)
    {
        rect_t const *b = &c->part[i].body;
        int dx = b->x1 + b->x2 - a->x1 - a->x2, dy = b->y1 + b->y2 - a->y1 - a->y2;
        int along = key == PORT_KEY_RIGHT ? dx : key == PORT_KEY_LEFT ? -dx :
            key == PORT_KEY_DOWN ? dy : -dy;
        int across = key == PORT_KEY_RIGHT || key == PORT_KEY_LEFT ? dy : dx;
        if(across < 0) across = -across;
        int distance = along + 2 * across;
        if(i == from || along <= 0 || (best >= 0 && distance >= best)
            || !get_value(values, &c->part[i])) continue;
        best = distance;
        found = i;
    }
    return found;
}

static void schematic_draw(ui_screen_t *base)
{
    schematic_t *s = (schematic_t *)base;
    unsigned int id = base->id;
    mp_obj_t values = s->values, text;
    circuit_t *c = get_circuit(s->text);
    field_t f = { 0 };
    char full[24] = "";

    for(int i = 0; i < c->parts; i++) {
        part_t *p = &c->part[i];
        mp_obj_t value = get_value(values, p);
        if(!value)
            continue;
        get_type(&f, p);
        text = type_text(&f, value);
        char const *str = mp_obj_str_get_str(text);
        int n = strlen(str);
        if(ui_exists(id) && i == s->py.selected && n < (int)sizeof full)
            strcpy(full, str);
        /* Resistors usually have no unit in a drawing: 4.7k */
        if(p->kind == PART_R && n > 3 && !strcmp(str + n - 3, "ohm"))
            n -= 3;
        if(n > CIRCUIT_VALUE - 1)
            n = CIRCUIT_VALUE - 1;
        memcpy(p->value, str, n);
        p->value[n] = 0;
    }
    if(!ui_exists(id))
        return;
    circuit_layout(c);

    int selected = s->py.selected < c->parts ? s->py.selected : -1;
    rect_t all = c->all, area = { 0, UI_TOP + 1, 383, BOTTOM };
    if(selected < 0)
        area.y2 = UI_BOTTOM;
    int w = all.x2 - all.x1 + 1, h = all.y2 - all.y1 + 1;
    int W = area.x2 - area.x1 + 1, H = area.y2 - area.y1 + 1;
    if(selected >= 0) {
        /* In the middle, if the circuit is larger than the screen */
        rect_t const *b = &c->part[selected].body;
        s->x = (b->x1 + b->x2) / 2 - all.x1 - W / 2;
        s->y = (b->y1 + b->y2) / 2 - all.y1 - H / 2;
    }
    if(s->x > w - W) s->x = w - W;
    if(s->y > h - H) s->y = h - H;
    if(s->x < 0) s->x = 0;
    if(s->y < 0) s->y = 0;
    int x = area.x1 + (w < W ? (W - w) / 2 : -s->x) - all.x1;
    int y = area.y1 + (h < H ? (H - h) / 2 : -s->y) - all.y1;

    port_draw();
    ui_title(mp_obj_str_get_str(s->title));
    circuit_draw(c, x, y, BLACK, selected, &area);
    if(selected >= 0) {
        part_t const *p = &c->part[selected];
        int letters = ui_text_width(UI_SMALL, p->name) / 8;
        if(s->editing) {
            int height = ui_edit_height(&s->edit), left;
            int top = UI_BOTTOM - height;
            ui_box(0, top - 2, 383, UI_BOTTOM, WHITE);
            ui_field_box(top, height, p->name, letters, ':', &left);
            ui_edit_draw(&s->edit, left, top + 3, UI_BOX_X2, top + height - 2);
        }
        else
            ui_field(UI_BOTTOM - 23, p->name, letters, full, ':', 0, 1);
    }
    if(s->editing)
        ui_edit_extras(&s->edit);
    else
        fkeys_draw(s->py.fkeys);
    if(s->message)
        ui_message(mp_obj_str_get_str(s->message));
}

static int schematic_key(ui_screen_t *base, int key)
{
    schematic_t *s = (schematic_t *)base;
    unsigned int id = base->id;
    int selected = s->py.selected;
    field_t f = { 0 };

    if(s->message) {
        if(key == PORT_KEY_SHIFT || key == PORT_KEY_ALPHA)
            return 0;
        s->message = 0;
        return 1;
    }
    if(s->editing && s->edit.symbols)
        return ui_edit_key(&s->edit, key);
    if(!s->editing && fkeys_key(s->py.fkeys, key))
        return 1;
    if(!s->editing && key >= PORT_KEY_F1 && key <= PORT_KEY_F6)
        return 0;

    circuit_t *c = get_circuit(s->text);
    circuit_layout(c);
    if(selected >= c->parts)
        selected = -1;

    if(s->editing && selected >= 0) {
        if(key == PORT_KEY_EXIT) {
            s->editing = 0;
            return 1;
        }
        if(key != PORT_KEY_EXE) {
            ui_edit_key(&s->edit, key);
            return 1;
        }
        mp_obj_t value, values = s->values, changed = s->changed;
        part_t const *p = &c->part[selected];
        if(s->old && !s->edit.modified) {
            s->editing = 0;
            return 1;
        }
        get_type(&f, p);
        int right = type_typed(&s->edit, &f, &value);
        if(!ui_exists(id))
            return 1;
        if(!right) {
            s->message = value;
            return 1;
        }
        s->editing = 0;
        mp_obj_t name = mp_obj_new_str(p->name, strlen(p->name));
        mp_obj_subscr(values, name, value);
        if(changed != mp_const_none)
            call1(changed, name);
        return 1;
    }

    int arrow = key == PORT_KEY_LEFT || key == PORT_KEY_RIGHT || key == PORT_KEY_UP
        || key == PORT_KEY_DOWN;
    if(arrow && selected >= 0) {
        s->py.selected = next_part(s->values, c, selected, key);
        return 1;
    }
    if(arrow) {
        s->x += key == PORT_KEY_RIGHT ? CELL : key == PORT_KEY_LEFT ? -CELL : 0;
        s->y += key == PORT_KEY_DOWN ? CELL : key == PORT_KEY_UP ? -CELL : 0;
        return 1;
    }
    if(selected < 0 || key == PORT_KEY_EXIT)
        return 0;

    /* EXE changes the value, and other keys replace it */
    part_t const *p = &c->part[selected];
    size_t length = 0;
    char const *str = "";
    get_type(&f, p);
    mp_obj_t value = get_value(s->values, p);
    if(!value)
        return 0;
    if(key == PORT_KEY_EXE)
        str = mp_obj_str_get_data(type_text(&f, value), &length);
    if(!type_edit(&s->edit, str, length, &f))
        return 1;
    s->old = key == PORT_KEY_EXE;
    return s->editing = s->old || ui_edit_key(&s->edit, key);
}

/* schematic(title, circuit, values=None, changed=None, fkeys=()): screen with a
   circuit. Parts with their name in the dictionary [values] can be selected and
   changed, and then changed(name) is called. */
static mp_obj_t schematic(size_t n_args, mp_obj_t const *args, mp_map_t *kw_args)
{
    mp_arg_t const allowed[5] = {
        { MP_QSTR_title, MP_ARG_REQUIRED | MP_ARG_OBJ, { 0 } },
        { MP_QSTR_circuit, MP_ARG_REQUIRED | MP_ARG_OBJ, { 0 } },
        { MP_QSTR_values, MP_ARG_OBJ, { .u_obj = mp_const_none } },
        { MP_QSTR_changed, MP_ARG_OBJ, { .u_obj = mp_const_none } },
        { MP_QSTR_fkeys, MP_ARG_OBJ, { .u_obj = mp_const_empty_tuple } },
    };
    mp_arg_val_t arg[5];
    field_t f = { 0 };
    mp_arg_parse_all(n_args, args, kw_args, 5, allowed, arg);

    /* Mistakes should appear here */
    mp_obj_str_get_str(arg[0].u_obj);
    fkeys_check(arg[4].u_obj);
    circuit_t *c = get_circuit(arg[1].u_obj);
    int selected = -1;
    for(int i = 0; i < c->parts; i++) {
        mp_obj_t value = get_value(arg[2].u_obj, &c->part[i]);
        if(!value)
            continue;
        get_type(&f, &c->part[i]);
        type_text(&f, value);
        if(selected < 0)
            selected = i;
    }

    schematic_t s;
    memset(&s, 0, sizeof s);
    s.py.base.draw = schematic_draw;
    s.py.base.key = schematic_key;
    s.py.base.timer = screen_timer;
    s.py.base.typing = 1;
    s.py.selected = selected < 0 ? CIRCUIT_PARTS : selected;
    s.py.fkeys = arg[4].u_obj;
    s.title = arg[0].u_obj;
    s.text = arg[1].u_obj;
    s.values = arg[2].u_obj;
    s.changed = arg[3].u_obj;
    screen_open(&s, sizeof s);
    return mp_const_none;
}
static MP_DEFINE_CONST_FUN_OBJ_KW(schematic_obj, 2, schematic);

void schema_init(void)
{
    mp_store_global(MP_QSTR_circuit, MP_OBJ_FROM_PTR(&circuit_obj));
    mp_store_global(MP_QSTR_schematic, MP_OBJ_FROM_PTR(&schematic_obj));
}
