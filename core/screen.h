/* Screens on top of each other. The one on top is visible and gets the keys. */
#pragma once
#include "core/ui.h"

#define UI_SCREENS 8
/* Windows can still appear over 8 screens */
#define UI_WINDOWS 4

typedef struct ui_screen
{
    void (*draw)(struct ui_screen *s);
    /* Returns 1 if it used the key, or 0 for what the key normally does */
    int (*key)(struct ui_screen *s, int key);
    void (*timer)(struct ui_screen *s);
    /* Milliseconds between calls to timer(), or 0. It only runs when the screen
       is on top. Set it with ui_timer(). */
    int period;
    uint32_t last;
    /* 1 to get SHIFT and ALPHA as keys */
    int typing;
    /* 1 for a window: the screen below is still visible */
    int window;
    /* A window sets this to 1 to be closed after a key */
    int done;
    /* 1 if a function is waiting for the answer */
    int waited;
    /* Different for every screen, and never 0. Set by ui_open(). */
    unsigned int id;
} ui_screen_t;

/* These functions of a screen can open and close screens, also their own. They
   can also not return, because of a Python exception. */

/* Add a screen on top. [s] comes from port_calloc() and is freed when the
   screen is closed. Check ui_full() first. */
void ui_open(ui_screen_t *s);
/* 1 if there isn't space for one more screen or window */
int ui_full(int window);
/* Close the screen on top, if there's one */
void ui_back(void);
/* The screen with an id, or NULL */
ui_screen_t *ui_find(unsigned int id);
/* The screen on top, or NULL */
ui_screen_t *ui_top(void);
void ui_timer(ui_screen_t *s, int period);
/* 1 if a screen is still open. Check it after calling a function from outside,
   with the id from before. */
int ui_exists(unsigned int id);

/* Draw the screen on top, and the ones below if it's a window, without showing
   it. Returns 0 if there's a different screen on top after that. */
int ui_draw(void);
/* Send a key to the screen on top. Returns 0 if it did nothing. */
int ui_key(int key);

/* Draw, wait for keys and timers and send them to the screen on top, until all
   screens are closed */
void ui_run(void);
/* The same, until the window with this id is done or closed. It can be called by
   a screen's functions. Returns 1 if the window is done; read its result and
   then close it. */
int ui_wait(unsigned int id);
/* Call this after an exception left ui_wait(). It closes the windows, as nobody
   waits for their answers any more. If the exception came from draw() or
   timer(), it also closes the screen or stops the timer, as it would happen
   again. Returns how many screens are left. */
int ui_failed(void);

/* Icon that is selected in a menu of [count] after pressing a key. Sets *open
   to 1 if the key opens it. Returns -1 if the key does nothing. */
int ui_icon_key(int selected, int count, int key, int *open);
