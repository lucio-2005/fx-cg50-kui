/* kui on the calculator, through PythonExtra+'s table of gint functions */

/* This has to come before any gint header */
#include "ports/sh/native_api.h"
#include "port/port.h"

_Static_assert(DWIDTH == SCREEN_W && DHEIGHT == SCREEN_H, "wrong screen size");

#define SAME(name) _Static_assert((int)PORT_##name == (int)name, "wrong key")
SAME(KEY_F1); SAME(KEY_F6); SAME(KEY_LEFT); SAME(KEY_UP); SAME(KEY_DOWN);
SAME(KEY_RIGHT); SAME(KEY_EXIT); SAME(KEY_EXE); SAME(KEY_XOT); SAME(KEY_TAN);
SAME(KEY_FRAC); SAME(KEY_ARROW); SAME(KEY_7); SAME(KEY_9); SAME(KEY_4);
SAME(KEY_6); SAME(KEY_1); SAME(KEY_3);

static pe_native_api_t const *api;
uint16_t *port_screen;

void port_init(void)
{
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

int port_wait(int ms)
{
    key_event_t e = api->getkey_opt(GETKEY_DEFAULT | GETKEY_MENU_EVENT, ms);
    if(e.type == KEYEV_OSMENU)
        return PORT_REDRAW;
    return e.type == KEYEV_NONE ? PORT_NO_KEY : e.key;
}

uint32_t port_ms(void)
{
    /* There are 128 ticks in a second */
    return api->rtc_ticks() * 125 / 16;
}
