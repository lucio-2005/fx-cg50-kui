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

/* How much of the stack is used, in bytes, compared to port_init(). There are
   about 16 kB, and nothing stops a program that uses more. */
int port_stack(void);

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

/* Wait for a key, for up to [ms] milliseconds or forever if it's negative.
   Returns its code or one of these. AC/ON is the same as for port_getkey().
   If [typing] is 1, SHIFT and ALPHA are keys like the others, and DEL repeats
   too. */
#define PORT_NO_KEY 0
#define PORT_REDRAW -1      /* back from the main menu */
int port_wait(int ms, int typing);

/* Clock in milliseconds. It starts again at midnight. */
uint32_t port_ms(void);

/* The codes of the keys that kui uses, the same as gint's */
enum {
    PORT_KEY_F1 = 0x91, PORT_KEY_F2, PORT_KEY_F3, PORT_KEY_F4, PORT_KEY_F5,
    PORT_KEY_F6,
    PORT_KEY_SHIFT = 0x81, PORT_KEY_OPTN, PORT_KEY_ALPHA = 0x71, PORT_KEY_DEL = 0x44,
    PORT_KEY_SQUARE = 0x72, PORT_KEY_POWER = 0x73,
    PORT_KEY_LEFT = 0x85, PORT_KEY_UP = 0x86,
    PORT_KEY_DOWN = 0x75, PORT_KEY_RIGHT = 0x76,
    PORT_KEY_EXIT = 0x74, PORT_KEY_EXE = 0x15,
    PORT_KEY_XOT = 0x61, PORT_KEY_LOG, PORT_KEY_LN, PORT_KEY_SIN, PORT_KEY_COS,
    PORT_KEY_TAN,
    PORT_KEY_FRAC = 0x51, PORT_KEY_FD, PORT_KEY_LEFTP, PORT_KEY_RIGHTP,
    PORT_KEY_COMMA, PORT_KEY_ARROW,
    PORT_KEY_7 = 0x41, PORT_KEY_8, PORT_KEY_9,
    PORT_KEY_4 = 0x31, PORT_KEY_5, PORT_KEY_6,
    PORT_KEY_EXP = 0x13,
    PORT_KEY_1 = 0x21, PORT_KEY_2, PORT_KEY_3, PORT_KEY_ADD, PORT_KEY_SUB,
};

/* Read the names in a folder. Call port_folder_next() until it returns NULL, with
   nothing in between that raises an exception, and then port_folder_close().
   port_folder_open() returns 0 if there's no such folder. */
int port_folder_open(char const *path);
char const *port_folder_next(int *is_folder);
void port_folder_close(void);
/* Delete a file. Returns 0 if it isn't possible. */
int port_delete(char const *path);

/* Memory from the Python heap, which stays there until it's freed. These return
   NULL if there isn't enough, and the new memory is full of zeros. */
void *port_calloc(size_t count, size_t size);
void *port_realloc(void *ptr, size_t size);
void port_free(void *ptr);

#endif
