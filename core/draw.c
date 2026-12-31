#include "core/draw.h"

void draw_rect(int x1, int y1, int x2, int y2, int color)
{
    if(x1 < 0) x1 = 0;
    if(y1 < 0) y1 = 0;
    if(x2 >= SCREEN_W) x2 = SCREEN_W - 1;
    if(y2 >= SCREEN_H) y2 = SCREEN_H - 1;

    if(x1 > x2)
        return;
    /* Two pixels at a time, as this fills the whole screen for every picture */
    typedef uint32_t __attribute__((may_alias)) pair_t;
    uint32_t pair = (uint32_t)(color & 0xffff) * 0x10001;
    for(int y = y1; y <= y2; y++) {
        uint16_t *p = port_screen + SCREEN_W * y + x1;
        int n = x2 - x1 + 1;
        if((uintptr_t)p & 2)
            *p++ = color, n--;
        pair_t *q = (pair_t *)p;
        for(; n >= 16; n -= 16, q += 8) {
            q[0] = q[1] = q[2] = q[3] = pair;
            q[4] = q[5] = q[6] = q[7] = pair;
        }
        for(; n >= 2; n -= 2)
            *q++ = pair;
        if(n)
            *(uint16_t *)q = color;
    }
}

void draw_steps(int x1, int y1, int x2, int y2, int color, int size)
{
    int dx = x2 > x1 ? x2 - x1 : x1 - x2, sx = x1 < x2 ? 1 : -1;
    int dy = y2 > y1 ? y1 - y2 : y2 - y1, sy = y1 < y2 ? 1 : -1;
    int error = dx + dy;
    sx *= size;
    sy *= size;

    while(1) {
        if(size == 1)
            draw_pixel(x1, y1, color);
        else
            draw_rect(x1, y1, x1 + size - 1, y1 + size - 1, color);
        if(x1 == x2 && y1 == y2)
            return;
        int e = 2 * error;
        if(e >= dy) { error += dy; x1 += sx; }
        if(e <= dx) { error += dx; y1 += sy; }
    }
}

void draw_line(int x1, int y1, int x2, int y2, int color)
{
    draw_steps(x1, y1, x2, y2, color, 1);
}
