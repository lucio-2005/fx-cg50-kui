/* Draws random formulas, and checks that no letter touches a line and that
   nothing is outside of the size that was calculated */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "core/formula.h"
#include "core/ui.h"

static uint16_t pixels[SCREEN_W * SCREEN_H];
uint16_t *port_screen = pixels;

#define RED 0xf800

static char text[300];
static int len;

static void add(char c)
{
    text[len++] = c;
}

static void formula(int level)
{
    int parts = 1 + rand() % 2;
    for(int i = 0; i < parts; i++)
    {
        if(i) add("+-*/<"[rand() % 5]);
        int kind = rand() % (level ? 11 : 3);
        if(kind == 0) add(F_PI + rand() % 9);
        if(kind == 1 && rand() % 2) add(F_CONSTANT + rand() % 3);
        if(kind <= 4) add("0123456789jkpg"[rand() % 14]);
        if(kind == 5 || kind == 6)
        {
            add(F_FRAC);
            if(rand() % 8) formula(level - 1);
            add(F_NEXT);
            formula(level - 1);
            add(F_END);
        }
        if(kind == 10)
        {
            add(F_NROOT);
            formula(rand() % 4 ? 0 : level - 1);
            add(F_NEXT);
            formula(level - 1);
            add(F_END);
        }
        if(kind == 7) add('('), formula(level - 1), add(')');
        if(kind == 8) add(F_ROOT), formula(level - 1), add(F_END);
        if(kind == 9 || kind == 3)
        {
            add(F_POWER + rand() % 3);
            if(level) formula(level - 1);
            else add('2');
            add(F_END);
        }
    }
}

int main(void)
{
    static ui_constant_t const constants[] = {
        { "k", "B", "1", "", "" }, { "\x80", "0", "1", "", "" },
        { "R", "\x86", "1", "", "" } };
    int checked = 0;
    ui_formula_constants(constants, 3);
    for(int i = 0; i < 40000; i++)
    {
        len = 0;
        formula(rand() % 4);
        text[len] = 0;
        ui_cursor_t c;
        ui_size_t size = ui_formula_size(text, rand() % (len + 1), &c);
        if(size.w > 360 || size.up + size.down > 200) continue;

        memset(pixels, 0xff, sizeof pixels);
        ui_area_t all = { -UI_X, -UI_Y, SCREEN_W, SCREEN_H };
        int left = 8, base = 4 + size.up;
        ui_formula_draw(text, left, base, BLACK, RED, &all);
        checked++;
        int wrong = 0;
        for(int y = 0; y < SCREEN_H; y++) for(int x = 0; x < SCREEN_W; x++)
        {
            int color = pixels[SCREEN_W * y + x], u = x - UI_X, v = y - UI_Y;
            if(color == WHITE) continue;
            /* Some letters are 1 pixel wider */
            if(u < left - 1 || u > left + size.w || v < base - size.up
                || v >= base + size.down) wrong |= 1;
            for(int dy = -2; color == BLACK && dy <= 2; dy++)
                for(int dx = -1; dx <= 1; dx++)
                    if(y + dy >= 0 && y + dy < SCREEN_H && x + dx >= 0
                        && pixels[SCREEN_W * (y + dy) + x + dx] == RED) wrong |= 2;
        }
        if(c.x < -2 || c.x > size.w + 2 || c.y < -size.up - 1
            || c.y + c.h > size.down + 1) wrong |= 4;
        if(!wrong) continue;
        printf("formula %d is wrong (%d):", i, wrong);
        for(int k = 0; k < len; k++) printf(text[k] < 32 ? " \\%d " : "%c", text[k]);
        printf("\n");
        for(int y = 0; y < size.up + size.down + 10; y++, printf("\n"))
            for(int x = 0; x < size.w + 20; x++)
                putchar(" #|"[pixels[SCREEN_W * y + x] == WHITE ? 0 :
                    pixels[SCREEN_W * y + x] == BLACK ? 1 : 2]);
        return 1;
    }
    printf("formulas ok: %d\n", checked);
    return checked < 20000;
}
