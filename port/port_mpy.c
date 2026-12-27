/* kui on the calculator, through PythonExtra+'s table of gint functions */

/* This has to come before any gint header */
#include "ports/sh/native_api.h"
#include "port/port.h"

_Static_assert(DWIDTH == SCREEN_W && DHEIGHT == SCREEN_H, "wrong screen size");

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
