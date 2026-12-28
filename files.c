/* Choosing files, and saving and loading Python values */
#include "module.h"
#include <string.h>

/*** Folders ***/

/* The names in a folder, as a Python list. Folders end with "/". */
static mp_obj_t names(mp_obj_t path)
{
    char const *str = mp_obj_str_get_str(path), *name;
    char *all = NULL;
    size_t size = 0;
    int is_folder, full = 0;

    if(!port_folder_open(str))
        mp_raise_OSError(2); /* ENOENT */
    /* First copy them all, as making Python objects can raise an exception */
    while((name = port_folder_next(&is_folder))) {
        size_t n = strlen(name);
        if(name[0] == '.' || !n)
            continue;
        char *more = port_realloc(all, size + n + 2);
        if(!more) {
            full = 1;
            break;
        }
        all = more;
        memcpy(all + size, name, n);
        size += n;
        if(is_folder)
            all[size++] = '/';
        all[size++] = 0;
    }
    port_folder_close();

    /* This is freed by Python, also if there's an exception */
    char *copy = full ? NULL : m_malloc(size + 1);
    if(copy && size)
        memcpy(copy, all, size);
    port_free(all);
    if(!copy)
        mp_raise_msg((mp_obj_type_t *)mp_load_global(MP_QSTR_MemoryError), NULL);

    mp_obj_t list = mp_obj_new_list(0, NULL);
    for(size_t i = 0; i < size; i += strlen(copy + i) + 1)
        mp_obj_list_append(list, mp_obj_new_str(copy + i, strlen(copy + i)));
    m_free(copy);
    return list;
}
static MP_DEFINE_CONST_FUN_OBJ_1(names_obj, names);

/* delete(path): delete a file */
static mp_obj_t delete(mp_obj_t path)
{
    if(!port_delete(mp_obj_str_get_str(path)))
        mp_raise_OSError(2); /* ENOENT */
    return mp_const_none;
}
static MP_DEFINE_CONST_FUN_OBJ_1(delete_obj, delete);

/*** Choosing a file ***/

/* files(folder, ends), from the Python code below */
static mp_obj_t files;

typedef struct {
    pick_t pick;                /* the title is the folder */
    mp_obj_t ends, result;
} chooser_t;

static mp_obj_t join(char const *a, size_t n, char const *b)
{
    size_t m = strlen(b);
    char *str = m_malloc(n + m + 1);
    if(!str)
        mp_raise_msg((mp_obj_type_t *)mp_load_global(MP_QSTR_MemoryError), NULL);
    memcpy(str, a, n);
    memcpy(str + n, b, m);
    mp_obj_t obj = mp_obj_new_str(str, n + m);
    m_free(str);
    return obj;
}

/* What's in a folder, which starts and ends with "/". "../" is the first one. */
static mp_obj_t get_files(mp_obj_t folder, mp_obj_t ends)
{
    mp_obj_t args[2] = { folder, ends };
    return mp_call_function_n_kw(files, 2, 0, args);
}

static int chooser_key(ui_screen_t *base, int key)
{
    chooser_t *s = (chooser_t *)base;
    size_t n, length;
    mp_obj_t *items;

    if(key == PORT_KEY_EXIT) {
        base->done = 1;
        return 1;
    }
    if(key != PORT_KEY_EXE)
        return pick_key(base, key);

    mp_obj_get_array(s->pick.items, &n, &items);
    if(s->pick.py.selected >= (int)n)
        return 1;
    char const *name = mp_obj_str_get_str(items[s->pick.py.selected]);
    char const *folder = mp_obj_str_get_data(s->pick.title, &length);
    mp_obj_t path;
    if(!strcmp(name, "../")) {
        for(length--; length && folder[length - 1] != '/'; length--) {}
        path = join(folder, length, "");
    }
    else
        path = join(folder, length, name);
    if(name[strlen(name) - 1] != '/') {
        s->result = path;
        base->done = 1;
        return 1;
    }
    s->pick.items = get_files(path, s->ends);
    s->pick.title = path;
    s->pick.py.selected = s->pick.first = 0;
    return 1;
}

/* choose_file(folder="/", ends="") -> path: choose a file, or None for EXIT.
   With ends=".txt", or with a list of endings, only these files appear. */
static mp_obj_t choose_file(size_t n_args, mp_obj_t const *args)
{
    chooser_t s;
    size_t n;
    memset(&s, 0, sizeof s);
    s.pick.title = n_args ? args[0] : mp_obj_new_str("/", 1);
    s.ends = n_args > 1 ? args[1] : mp_const_none;
    char const *folder = mp_obj_str_get_data(s.pick.title, &n);
    if(!n || folder[0] != '/')
        mp_raise_ValueError(MP_ERROR_TEXT("the folder must start with /"));
    if(folder[n - 1] != '/')
        s.pick.title = join(folder, n, "/");
    s.pick.items = get_files(s.pick.title, s.ends);

    s.pick.py.base.draw = pick_draw;
    s.pick.py.base.key = chooser_key;
    s.pick.py.base.timer = screen_timer;
    s.pick.py.fkeys = mp_const_empty_tuple;
    s.pick.chosen = s.result = mp_const_none;
    mp_obj_t result = mp_const_none;
    if(screen_wait(&s, sizeof s)) {
        result = ((chooser_t *)ui_top())->result;
        ui_back();
    }
    return result;
}
static MP_DEFINE_CONST_FUN_OBJ_VAR_BETWEEN(choose_file_obj, 0, 2, choose_file);

/*** Reading values ***/

/* Numbers, text, lists, tuples, dictionaries, True, False and None, written like
   in Python. This doesn't use eval(), as a file shouldn't run code. */

static void bad(void)
{
    mp_raise_ValueError(MP_ERROR_TEXT("not a value"));
}

static int is_space(char c)
{
    return c == ' ' || c == '\n' || c == '\r' || c == '\t';
}

static void skip(char const **p)
{
    while(is_space(**p))
        (*p)++;
}

/* Add a letter in UTF-8 */
static char *put(char *to, uint32_t c)
{
    if(c < 0x80)
        *to++ = c;
    else if(c < 0x800) {
        *to++ = 0xc0 | c >> 6;
        *to++ = 0x80 | (c & 63);
    }
    else if(c < 0x10000) {
        *to++ = 0xe0 | c >> 12;
        *to++ = 0x80 | (c >> 6 & 63);
        *to++ = 0x80 | (c & 63);
    }
    else {
        if(c > 0x10ffff)
            bad();
        *to++ = 0xf0 | c >> 18;
        *to++ = 0x80 | (c >> 12 & 63);
        *to++ = 0x80 | (c >> 6 & 63);
        *to++ = 0x80 | (c & 63);
    }
    return to;
}

static mp_obj_t parse_text(char const **p)
{
    char const *s = *p, *end = s + 1;
    while(*end && *end != *s)
        end += *end == '\\' && end[1] ? 2 : 1;
    if(!*end)
        bad();
    *p = end + 1;

    /* It never gets longer than it was */
    char *text = m_malloc(end - s), *to = text;
    if(!text)
        mp_raise_msg((mp_obj_type_t *)mp_load_global(MP_QSTR_MemoryError), NULL);
    for(s++; s < end; s++) {
        if(*s != '\\') {
            *to++ = *s;
            continue;
        }
        char c = *++s;
        int digits = c == 'x' ? 2 : c == 'u' ? 4 : c == 'U' ? 8 : 0;
        if(digits) {
            uint32_t value = 0;
            while(digits--) {
                int d = *++s;
                d = d >= '0' && d <= '9' ? d - '0' : d >= 'a' && d <= 'f' ?
                    d - 'a' + 10 : d >= 'A' && d <= 'F' ? d - 'A' + 10 : -1;
                if(d < 0 || s >= end)
                    bad();
                value = value << 4 | d;
            }
            to = put(to, value);
        }
        else if(c == 'n')
            *to++ = '\n';
        else if(c == 'r')
            *to++ = '\r';
        else if(c == 't')
            *to++ = '\t';
        else if(c == '\\' || c == '\'' || c == '"')
            *to++ = c;
        else
            bad();
    }
    mp_obj_t obj = mp_obj_new_str(text, to - text);
    m_free(text);
    return obj;
}

static mp_obj_t parse_word(char const **p)
{
    char const *s = *p;
    size_t n = 0;
    int whole = 1;
    while((s[n] >= '0' && s[n] <= '9') || (s[n] >= 'a' && s[n] <= 'z')
        || (s[n] >= 'A' && s[n] <= 'Z') || (s[n] && strchr("+-._", s[n]))) {
        if((s[n] < '0' || s[n] > '9') && !(n == 0 && s[n] == '-'))
            whole = 0;
        n++;
    }
    *p += n;
    if(n == 4 && !memcmp(s, "True", 4))
        return mp_const_true;
    if(n == 5 && !memcmp(s, "False", 5))
        return mp_const_false;
    if(n == 4 && !memcmp(s, "None", 4))
        return mp_const_none;
    if(!n)
        bad();
    /* These raise ValueError if it isn't a number */
    return call1(whole ? type_int : mp_load_global(MP_QSTR_float),
        mp_obj_new_str(s, n));
}

static mp_obj_t parse(char const **p, int depth)
{
    skip(p);
    char open = **p;
    if(open == '\'' || open == '"')
        return parse_text(p);
    if(open != '[' && open != '(' && open != '{')
        return parse_word(p);

    /* The stack is small */
    if(depth >= 16)
        bad();
    char close = open == '[' ? ']' : open == '(' ? ')' : '}';
    mp_obj_t all = open == '{' ? mp_obj_new_dict(0) : mp_obj_new_list(0, NULL);
    int commas = 0, count = 0;
    (*p)++;
    while(skip(p), **p != close) {
        mp_obj_t item = parse(p, depth + 1);
        skip(p);
        if(open == '{') {
            if(*(*p)++ != ':')
                bad();
            mp_obj_dict_store(all, item, parse(p, depth + 1));
            skip(p);
        }
        else
            mp_obj_list_append(all, item);
        count++;
        if(**p == ',') {
            commas++;
            (*p)++;
        }
        else if(**p != close)
            bad();
    }
    (*p)++;
    if(open != '(')
        return all;
    /* (1) is only a number in brackets, but (1,) is a tuple */
    size_t n;
    mp_obj_t *items;
    mp_obj_get_array(all, &n, &items);
    return count == 1 && !commas ? items[0] : mp_obj_new_tuple(n, items);
}

static mp_obj_t read_value(mp_obj_t text)
{
    char const *p = mp_obj_str_get_str(text);
    mp_obj_t value = parse(&p, 0);
    skip(&p);
    if(*p)
        bad();
    return value;
}
static MP_DEFINE_CONST_FUN_OBJ_1(read_value_obj, read_value);

/*** The parts in Python ***/

void files_init(void)
{
    static char const code[] =
        "def files(d,e=None):\n"
        " if isinstance(e,str):e=[e]\n"
        " a=[n for n in names(d) if n[-1]=='/' or not e or "
            "any(n.lower().endswith(x.lower()) for x in e)]\n"
        " a.sort(key=lambda n:(n[-1]!='/',n.lower()))\n"
        " return a\n"
        "def inside(d,e):return([] if d=='/' else['../'])+files(d,e)\n"
        "def save(p,v):\n"
        " s=repr(v)\n"
        /* This raises an exception before the old file is lost */
        " try:read(s)\n"
        " except ValueError:raise ValueError('only numbers, text, lists and "
            "dictionaries can be saved')\n"
        /* Writing wears out the flash memory, so don't write the same again */
        " try:\n"
        "  with open(p) as f:\n"
        "   if f.read()==s:return\n"
        " except (OSError,ValueError):pass\n"
        " with open(p,'w') as f:f.write(s)\n"
        "def load(p,v=None):\n"
        " try:\n"
        "  with open(p) as f:return read(f.read())\n"
        " except (OSError,ValueError,TypeError):return v\n"
        "def new_file(t,n='',e=''):\n"
        " while 1:\n"
        "  n=ask(t,str,n)\n"
        "  if not n:return\n"
        "  p=n if n.lower().endswith(e.lower()) else n+e\n"
        "  if any(c in p for c in '\\\\:*?\"<>|') or p[-1]=='/':"
            "message('These can\\'t be in a name: \\\\ : * ? \" < > |')\n"
        "  else:\n"
        "   try:open(p).close()\n"
        "   except OSError:return p\n"
        "   if confirm('It already exists. Replace it?\\n'+p):return p\n";
    uint16_t const uses[] = { MP_QSTR_ask, MP_QSTR_confirm,
        MP_QSTR_message };
    uint16_t const makes[] = { MP_QSTR_files, MP_QSTR_save, MP_QSTR_load,
        MP_QSTR_new_file };

    mp_obj_t dict = mp_obj_new_dict(12);
    mp_obj_dict_store(dict, MP_OBJ_NEW_QSTR(MP_QSTR_names),
        MP_OBJ_FROM_PTR(&names_obj));
    mp_obj_dict_store(dict, MP_OBJ_NEW_QSTR(MP_QSTR_read),
        MP_OBJ_FROM_PTR(&read_value_obj));
    for(size_t i = 0; i < sizeof uses / sizeof *uses; i++)
        mp_obj_dict_store(dict, MP_OBJ_NEW_QSTR(uses[i]),
            mp_load_global(uses[i]));
    mp_obj_t args[2] = { mp_obj_new_str(code, sizeof code - 1), dict };
    mp_call_function_n_kw(mp_load_global(MP_QSTR_exec), 2, 0, args);
    for(size_t i = 0; i < sizeof makes / sizeof *makes; i++)
        mp_store_global(makes[i], mp_obj_subscr(dict, MP_OBJ_NEW_QSTR(makes[i]),
            MP_OBJ_SENTINEL));

    /* The dictionary stays, because the functions above use it */
    files = mp_obj_subscr(dict, MP_OBJ_NEW_QSTR(MP_QSTR_inside),
        MP_OBJ_SENTINEL);
    mp_store_global(MP_QSTR_delete, MP_OBJ_FROM_PTR(&delete_obj));
    mp_store_global(MP_QSTR_choose_file, MP_OBJ_FROM_PTR(&choose_file_obj));
}
