/* What kui needs from the machine it runs on. port_mpy.c is for the calculator
   and port_pc.c for a computer. Nothing else in kui calls gint. */
#ifndef KUI_PORT_H
#define KUI_PORT_H

#include <stddef.h>
#include <stdint.h>

#define SCREEN_W 396
#define SCREEN_H 224

/* Call this when the module is imported */
void port_init(void);

/* The picture being drawn, SCREEN_W * SCREEN_H pixels in RGB565. It moves after
   port_show(), so always go through this variable. */
extern uint16_t *port_screen;

/* Call this before drawing: it keeps the shell from drawing over kui, and
   updates port_screen. */
void port_draw(void);
/* Show the picture. The next one has to be drawn from the start. */
void port_show(void);

/* Wait for a key and return its gint code. This RAISES KeyboardInterrupt when
   AC/ON is pressed, and then doesn't return. */
int port_getkey(void);

/* Memory from the Python heap, which stays there until it's freed. These return
   NULL if there isn't enough, and the new memory is full of zeros. */
void *port_calloc(size_t count, size_t size);
void *port_realloc(void *ptr, size_t size);
void port_free(void *ptr);

#endif
