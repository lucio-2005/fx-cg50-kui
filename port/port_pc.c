/* kui on a computer, for tests. The Python module in tests/pc/kui_pc.py gets
   the pictures and gives the keys. */
#include <dirent.h>
#include <unistd.h>
#include "py/dynruntime.h"
#include <string.h>
#include "port/port.h"

static uint16_t screen[SCREEN_W * SCREEN_H];
uint16_t *port_screen;
static mp_obj_t pc;

static mp_obj_t call(char const *name, size_t n_args, mp_obj_t const *args)
{
    mp_obj_t get[2] = { pc, mp_obj_new_str(name, strlen(name)) };
    mp_obj_t fun = mp_call_function_n_kw(mp_load_global(MP_QSTR_getattr), 2, 0,
        get);
    return mp_call_function_n_kw(fun, n_args, 0, args);
}

/* It has much more than the calculator */
int port_stack(void)
{
    return 0;
}

void port_init(void)
{
    port_screen = screen;
    /* Also in the module's globals, so that it isn't freed */
    pc = mp_import_name(MP_QSTR_kui_pc, mp_const_none, MP_OBJ_NEW_SMALL_INT(0));
    mp_store_global(MP_QSTR__pc, pc);
}

void port_draw(void)
{
}

void port_show(void)
{
    mp_obj_t picture = mp_obj_new_bytearray_by_ref(sizeof screen, screen);
    call("show", 1, &picture);
    /* On the calculator, the next picture doesn't start from this one */
    memset(screen, 0x5a, sizeof screen);
}

int port_getkey(void)
{
    return (int)mp_obj_get_int(call("getkey", 0, NULL));
}

int port_wait(int ms, int typing)
{
    (void)typing;
    mp_obj_t arg = MP_OBJ_NEW_SMALL_INT(ms);
    return (int)mp_obj_get_int(call("wait", 1, &arg));
}

uint32_t port_ms(void)
{
    return mp_obj_get_int(call("ms", 0, NULL));
}

static DIR *folder;

int port_folder_open(char const *path)
{
    folder = opendir(path);
    return folder != NULL;
}

char const *port_folder_next(int *is_folder)
{
    struct dirent *entry = readdir(folder);
    if(!entry)
        return NULL;
    *is_folder = entry->d_type == DT_DIR;
    return entry->d_name;
}

void port_folder_close(void)
{
    closedir(folder);
}

int port_delete(char const *path)
{
    return unlink(path) == 0;
}
