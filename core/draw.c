#include "core/draw.h"

void draw_rect(int x1, int y1, int x2, int y2, int color)
{
    if(x1 < 0) x1 = 0;
    if(y1 < 0) y1 = 0;
    if(x2 >= SCREEN_W) x2 = SCREEN_W - 1;
    if(y2 >= SCREEN_H) y2 = SCREEN_H - 1;

    for(int y = y1; y <= y2; y++) {
        uint16_t *row = port_screen + SCREEN_W * y;
        for(int x = x1; x <= x2; x++)
            row[x] = color;
    }
}

void draw_line(int x1, int y1, int x2, int y2, int color)
{
    int dx = x2 > x1 ? x2 - x1 : x1 - x2, sx = x1 < x2 ? 1 : -1;
    int dy = y2 > y1 ? y1 - y2 : y2 - y1, sy = y1 < y2 ? 1 : -1;
    int error = dx + dy;

    while(1) {
        draw_pixel(x1, y1, color);
        if(x1 == x2 && y1 == y2)
            return;
        int e = 2 * error;
        if(e >= dy) { error += dy; x1 += sx; }
        if(e <= dx) { error += dx; y1 += sy; }
    }
}
