/* Choosing files, and saving and loading Python values */
#include "module.h"
#include <string.h>

/*** Folders ***/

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

/* Python's globals() */
static mp_obj_t get_globals;
/* exec(), the functions for tables, and a dictionary that Python doesn't free */
static mp_obj_t exec, tables, kept;

/* Paths that don't start with "/" are in the folder of the program that called
   kui. This looks at the caller's variables, so only use it in functions that
   programs call directly, and not in the Python code below. */
static mp_obj_t full_path(mp_obj_t path)
{
    char const *str = mp_obj_str_get_str(path);
    if(str[0] == '/')
        return path;

    mp_obj_t none = mp_const_none;
    mp_obj_t globals = mp_call_function_n_kw(get_globals, 0, 0, &none);
    mp_obj_t file = call1(mp_load_attr(globals, MP_QSTR_get),
        MP_OBJ_NEW_QSTR(MP_QSTR___file__));
    /* In the shell there's no file */
    char const *name = file == mp_const_none ? "" : mp_obj_str_get_str(file);
    /* PythonExtra+ writes "folder/name.py" for "/folder/name.py" */
    while(*name == '/')
        name++;
    size_t n = strlen(name);
    while(n && name[n - 1] != '/')
        n--;
    while(n && name[n - 1] == '/')
        n--;
    if(!n)
        return join("/", 1, str);
    mp_obj_t folder = join("/", 1, name);
    folder = join(mp_obj_str_get_str(folder), n + 1, "/");
    return join(mp_obj_str_get_str(folder), n + 2, str);
}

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
    if(!port_delete(mp_obj_str_get_str(full_path(path))))
        mp_raise_OSError(2); /* ENOENT */
    return mp_const_none;
}
static MP_DEFINE_CONST_FUN_OBJ_1(delete_obj, delete);

/*** Choosing a file ***/

/* From the Python code below */
static mp_obj_t files, py_files, py_save, py_load, py_new_file;

typedef struct {
    pick_t pick;                /* the title is the folder */
    mp_obj_t ends, result;
} chooser_t;

/* What's in a folder, which starts and ends with "/". "../" is the first one. If
   the folder can't be read, it's empty when [open] is 1, and otherwise there's
   an exception. */
static mp_obj_t get_files(mp_obj_t folder, mp_obj_t ends, int open)
{
    mp_obj_t args[3] = { folder, ends, mp_obj_new_bool(open) };
    return mp_call_function_n_kw(files, 3, 0, args);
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
    s->pick.items = get_files(path, s->ends, 1);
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
    s.pick.title = n_args ? full_path(args[0]) : mp_obj_new_str("/", 1);
    s.ends = n_args > 1 ? args[1] : mp_const_none;
    char const *folder = mp_obj_str_get_data(s.pick.title, &n);
    if(folder[n - 1] != '/')
        s.pick.title = join(folder, n, "/");
    s.pick.items = get_files(s.pick.title, s.ends, 0);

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

/* Call one of them, with a full path as argument number [path] */
static mp_obj_t call_py(mp_obj_t function, int path, size_t n_args,
    mp_obj_t const *args)
{
    mp_obj_t copy[4];
    for(size_t i = 0; i < n_args; i++)
        copy[i] = args[i];
    copy[path] = full_path(copy[path]);
    return mp_call_function_n_kw(function, n_args, 0, copy);
}

/* files(folder="", ends="") -> list: names in a folder. Folders are first and
   end with "/". */
static mp_obj_t files_f(size_t n_args, mp_obj_t const *args)
{
    mp_obj_t here = MP_OBJ_NEW_QSTR(MP_QSTR_);
    return call_py(py_files, 0, n_args ? n_args : 1, n_args ? args : &here);
}
static MP_DEFINE_CONST_FUN_OBJ_VAR_BETWEEN(files_obj, 0, 2, files_f);

/* save(path, value): save numbers, text, lists and dictionaries */
static mp_obj_t save(size_t n_args, mp_obj_t const *args)
{
    return call_py(py_save, 0, n_args, args);
}
static MP_DEFINE_CONST_FUN_OBJ_VAR_BETWEEN(save_obj, 2, 2, save);

/* load(path, value=None): load them, or return [value] if it isn't possible */
static mp_obj_t load(size_t n_args, mp_obj_t const *args)
{
    return call_py(py_load, 0, n_args, args);
}
static MP_DEFINE_CONST_FUN_OBJ_VAR_BETWEEN(load_obj, 1, 2, load);

/* new_file(text, name="", ends="") -> path: ask for the name of a new file */
static mp_obj_t new_file(size_t n_args, mp_obj_t const *args)
{
    mp_obj_t empty = MP_OBJ_NEW_QSTR(MP_QSTR_);
    /* The Python function gets the program's folder too */
    mp_obj_t copy[4] = { empty, args[0], n_args > 1 ? args[1] : empty,
        n_args > 2 ? args[2] : empty };
    return call_py(py_new_file, 0, 4, copy);
}
static MP_DEFINE_CONST_FUN_OBJ_VAR_BETWEEN(new_file_obj, 1, 3, new_file);

/*** Tables ***/

/* CSV files, for spreadsheets. The code is only compiled when it's needed. */
static mp_obj_t call_table(qstr name, size_t n_args, mp_obj_t const *args)
{
    static char const code[] =
        "def cell(s,c):\n"
        " s=s.strip()\n"
        " if not s:return None\n"
        " if s[-1] in'0123456789.':\n"
        "  try:return int(s)\n"
        "  except ValueError:pass\n"
        /* Where ; is between the values, decimals often have a comma */
        "  try:return float(s if c==',' else s.replace(',','.'))\n"
        "  except ValueError:pass\n"
        " return s\n"
        "def load_table(p,v=None):\n"
        " try:\n"
        "  with open(p) as f:t=f.read()\n"
        " except (OSError,ValueError):return v\n"
        " if t[:1]=='\\ufeff':t=t[1:]\n"
        " l=t.replace('\\r\\n','\\n').replace('\\r','\\n').split('\\n')\n"
        /* The first line without the texts in "" */
        " q=t.split('\"')\n"
        " q=''.join([q[i] for i in range(0,len(q),2)]).strip().split('\\n')[0]\n"
        " c=';' if ';' in q else '\\t' if '\\t' in q else ','\n"
        " a=[]\n"
        " i=0\n"
        " while i<len(l):\n"
        "  s=l[i]\n"
        "  i+=1\n"
        "  if not s.strip():continue\n"
        "  if '\"' not in s:\n"
        "   a.append([cell(x,c) for x in s.split(c)])\n"
        "   continue\n"
        /* A text in "" can have commas, new lines and "" */
        "  while s.count('\"')%2 and i<len(l):\n"
        "   s+='\\n'+l[i]\n"
        "   i+=1\n"
        "  r=[]\n"
        "  k=0\n"
        "  while k<=len(s):\n"
        "   if s[k:k+1]=='\"':\n"
        "    e=k+1\n"
        "    while e<len(s) and (s[e]!='\"' or s[e+1:e+2]=='\"'):e+=2 if s[e]=='\"' else 1\n"
        "    r.append(s[k+1:e].replace('\"\"','\"'))\n"
        "    k=s.find(c,e)\n"
        "   else:\n"
        "    e=s.find(c,k)\n"
        "    r.append(cell(s[k:] if e<0 else s[k:e],c))\n"
        "    k=e\n"
        "   if k<0:break\n"
        "   k+=1\n"
        "  a.append(r)\n"
        " return a\n"
        "def out(v):\n"
        " if v is None:return''\n"
        " s=str(v)\n"
        /* Text that looks like a number stays a text */
        " if isinstance(v,str) and (any(c in s for c in',;\\t\\n\\r\"') or cell(s,',')!=s or cell(s,';')!=s):"
            "s='\"'+s.replace('\"','\"\"')+'\"'\n"
        " return s\n"
        "def save_table(p,a):\n"
        " s=''.join([','.join([out(v) for v in r])+'\\n' for r in a])\n"
        " try:\n"
        "  with open(p) as f:\n"
        "   if f.read()==s:return\n"
        " except (OSError,ValueError):pass\n"
        " with open(p,'w') as f:f.write(s)\n";
    if(!tables) {
        mp_obj_t dict = mp_obj_new_dict(4);
        mp_obj_t arg[2] = { mp_obj_new_str(code, sizeof code - 1), dict };
        mp_call_function_n_kw(exec, 2, 0, arg);
        /* Python must not free it */
        mp_obj_dict_store(kept, MP_OBJ_NEW_QSTR(MP_QSTR__tables), dict);
        tables = dict;
    }
    return call_py(mp_obj_subscr(tables, MP_OBJ_NEW_QSTR(name), MP_OBJ_SENTINEL), 0,
        n_args, args);
}

/* load_table(path, value=None): rows of a CSV file, or value if there's none */
static mp_obj_t load_table(size_t n_args, mp_obj_t const *args)
{
    return call_table(MP_QSTR_load_table, n_args, args);
}
static MP_DEFINE_CONST_FUN_OBJ_VAR_BETWEEN(load_table_obj, 1, 2, load_table);

/* save_table(path, rows): save them as a CSV file */
static mp_obj_t save_table(size_t n_args, mp_obj_t const *args)
{
    return call_table(MP_QSTR_save_table, n_args, args);
}
static MP_DEFINE_CONST_FUN_OBJ_VAR_BETWEEN(save_table_obj, 2, 2, save_table);

void files_init(void)
{
    static char const code[] =
        "def files(d,e=None):\n"
        " if isinstance(e,str):e=[e]\n"
        " a=[n for n in names(d) if n[-1]=='/' or not e or "
            "any(n.lower().endswith(x.lower()) for x in e)]\n"
        " a.sort(key=lambda n:(n[-1]!='/',n.lower()))\n"
        " return a\n"
        "def inside(d,e,o):\n"
        " a=[] if d=='/' else['../']\n"
        " try:return a+files(d,e)\n"
        " except OSError:\n"
        "  if o:return a\n"
        "  raise\n"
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
        "def new_file(d,t,n,e):\n"
        " while 1:\n"
        "  n=ask(t,str,n)\n"
        "  if not n:return\n"
        "  p=n if n.lower().endswith(e.lower()) else n+e\n"
        "  if any(c in p for c in '\\\\:*?\"<>|') or p[-1]=='/':"
            "message('These can\\'t be in a name: \\\\ : * ? \" < > |')\n"
        "  else:\n"
        "   if p[0]!='/':p=d+p\n"
        "   try:open(p).close()\n"
        "   except OSError:return p\n"
        "   if confirm('It already exists. Replace it?\\n'+p):return p\n";
    uint16_t const uses[] = { MP_QSTR_ask, MP_QSTR_confirm,
        MP_QSTR_message };
    mp_obj_t dict = mp_obj_new_dict(12);
    mp_obj_dict_store(dict, MP_OBJ_NEW_QSTR(MP_QSTR_names),
        MP_OBJ_FROM_PTR(&names_obj));
    mp_obj_dict_store(dict, MP_OBJ_NEW_QSTR(MP_QSTR_read),
        MP_OBJ_FROM_PTR(&read_value_obj));
    for(size_t i = 0; i < sizeof uses / sizeof *uses; i++)
        mp_obj_dict_store(dict, MP_OBJ_NEW_QSTR(uses[i]),
            mp_load_global(uses[i]));
    mp_obj_t args[2] = { mp_obj_new_str(code, sizeof code - 1), dict };
    exec = mp_load_global(MP_QSTR_exec);
    kept = dict;
    mp_call_function_n_kw(exec, 2, 0, args);

    get_globals = mp_load_global(MP_QSTR_globals);
    files = mp_obj_subscr(dict, MP_OBJ_NEW_QSTR(MP_QSTR_inside),
        MP_OBJ_SENTINEL);
    py_files = mp_obj_subscr(dict, MP_OBJ_NEW_QSTR(MP_QSTR_files),
        MP_OBJ_SENTINEL);
    py_save = mp_obj_subscr(dict, MP_OBJ_NEW_QSTR(MP_QSTR_save),
        MP_OBJ_SENTINEL);
    py_load = mp_obj_subscr(dict, MP_OBJ_NEW_QSTR(MP_QSTR_load),
        MP_OBJ_SENTINEL);
    py_new_file = mp_obj_subscr(dict, MP_OBJ_NEW_QSTR(MP_QSTR_new_file),
        MP_OBJ_SENTINEL);
    /* Python must not free them */
    mp_store_global(MP_QSTR__files, dict);

    mp_store_global(MP_QSTR_files, MP_OBJ_FROM_PTR(&files_obj));
    mp_store_global(MP_QSTR_save, MP_OBJ_FROM_PTR(&save_obj));
    mp_store_global(MP_QSTR_load, MP_OBJ_FROM_PTR(&load_obj));
    mp_store_global(MP_QSTR_load_table, MP_OBJ_FROM_PTR(&load_table_obj));
    mp_store_global(MP_QSTR_save_table, MP_OBJ_FROM_PTR(&save_table_obj));
    mp_store_global(MP_QSTR_new_file, MP_OBJ_FROM_PTR(&new_file_obj));
    mp_store_global(MP_QSTR_delete, MP_OBJ_FROM_PTR(&delete_obj));
    mp_store_global(MP_QSTR_choose_file, MP_OBJ_FROM_PTR(&choose_file_obj));
}
