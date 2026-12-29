/* kui on the calculator, through PythonExtra+'s table of gint functions */

/* This has to come before any gint header */
#include "ports/sh/native_api.h"
#include "port/port.h"

_Static_assert(DWIDTH == SCREEN_W && DHEIGHT == SCREEN_H, "wrong screen size");

#define SAME(name) _Static_assert((int)PORT_##name == (int)name, "wrong key")
SAME(KEY_F1); SAME(KEY_F6); SAME(KEY_LEFT); SAME(KEY_UP); SAME(KEY_DOWN);
SAME(KEY_RIGHT); SAME(KEY_EXIT); SAME(KEY_EXE); SAME(KEY_XOT); SAME(KEY_TAN);
SAME(KEY_FRAC); SAME(KEY_ARROW); SAME(KEY_7); SAME(KEY_9); SAME(KEY_4);
SAME(KEY_6); SAME(KEY_1); SAME(KEY_3); SAME(KEY_F5); SAME(KEY_SHIFT);
SAME(KEY_ALPHA); SAME(KEY_DEL); SAME(KEY_SQUARE); SAME(KEY_POWER);
SAME(KEY_ADD); SAME(KEY_SUB); SAME(KEY_EXP);

static pe_native_api_t const *api;
uint16_t *port_screen;

static char *stack;

int port_stack(void)
{
    char here;
    char *volatile address = &here;
    return stack - address;
}

void port_init(void)
{
    char here;
    char *volatile address = &here;
    stack = address;
    api = pe_native_api_get();
    port_screen = *api->gint_vram;
}

void port_draw(void)
{
    api->enter_graphics_mode();
    port_screen = *api->gint_vram;
}

void port_show(void)
{
    api->dupdate();
    port_screen = *api->gint_vram;
}

int port_getkey(void)
{
    return api->getkey().key;
}

int port_wait(int ms, int typing)
{
    int options = GETKEY_DEFAULT | GETKEY_MENU_EVENT;
    if(typing)
        options = (options & ~(GETKEY_MOD_SHIFT | GETKEY_MOD_ALPHA))
            | GETKEY_REP_ALL;
    key_event_t e = api->getkey_opt(options, ms);
    if(typing && e.type == KEYEV_HOLD && e.key != KEY_DEL && e.key != KEY_LEFT
        && e.key != KEY_RIGHT && e.key != KEY_UP && e.key != KEY_DOWN)
        return PORT_NO_KEY;
    if(e.type == KEYEV_OSMENU)
        return PORT_REDRAW;
    return e.type == KEYEV_NONE ? PORT_NO_KEY : e.key;
}

uint32_t port_ms(void)
{
    /* There are 128 ticks in a second */
    return api->rtc_ticks() * 125 / 16;
}

static DIR *folder;

int port_folder_open(char const *path)
{
    folder = api->opendir(path);
    return folder != NULL;
}

char const *port_folder_next(int *is_folder)
{
    struct dirent *entry = api->readdir(folder);
    if(!entry)
        return NULL;
    *is_folder = entry->d_type == DT_DIR;
    return entry->d_name;
}

void port_folder_close(void)
{
    api->closedir(folder);
}

int port_delete(char const *path)
{
    return api->unlink(path) == 0;
}
