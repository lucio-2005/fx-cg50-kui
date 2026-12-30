/* Drawing on the screen. Everything outside of it is ignored. */
#pragma once
#include "port/port.h"

/* Red and blue go from 0 to 31, and so does green here */
#define RGB(r, g, b) (((r) << 11) | ((g) << 6) | (b))
#define WHITE 0xffff
#define BLACK 0x0000

static inline void draw_pixel(int x, int y, int color)
{
    if((unsigned)x < SCREEN_W && (unsigned)y < SCREEN_H)
        port_screen[SCREEN_W * y + x] = color;
}
/* Rectangle, including both corners */
void draw_rect(int x1, int y1, int x2, int y2, int color);
void draw_line(int x1, int y1, int x2, int y2, int color);
/* The same line made of larger squares. Both distances are multiples of size. */
void draw_steps(int x1, int y1, int x2, int y2, int color, int size);
