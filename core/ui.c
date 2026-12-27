#include "core/ui.h"
#include <string.h>
#include "core/ui_fonts.h"

static struct ui_font const *const fonts[] = { &font_small, &font_medium,
    &font_large };

/* ---- text ---- */

static int index_of(char c)
{
    return (c >= 32 && c < 127) ? c - 32 : '?' - 32;
}

int ui_text_width(int font, char const *str)
{
    struct ui_font const *f = fonts[font];
    int n = strlen(str);
    return n ? n * (f->width + f->gap) - f->gap : 0;
}

static void text(int font, int x, int y, int color, char const *str)
{
    struct ui_font const *f = fonts[font];
    for(; *str; str++)
    {
        int c = index_of(*str);
        for(int dy = 0; dy < f->height; dy++)
        {
            uint32_t bits = f->rows[c * f->height + dy];
            for(int dx = 0; bits; dx++, bits >>= 1)
                if(bits & 1) draw_pixel(x + dx, y + dy, color);
        }
        x += f->width + f->gap;
    }
}

void ui_text(int font, int x, int y, int align, int color, char const *str)
{
    if(align) x -= ui_text_width(font, str) / (align == 1 ? 2 : 1);
    text(font, x + UI_X, y + UI_Y - fonts[font]->up, color, str);
}

static void box(int x1, int y1, int x2, int y2, int color)
{
    draw_rect(x1 + UI_X, y1 + UI_Y, x2 + UI_X, y2 + UI_Y, color);
}

/* ---- status bar ---- */

static void bar(void)
{
    draw_rect(0, 0, SCREEN_W - 1, SCREEN_H - 1, WHITE);
    /* The line goes from one side of the screen to the other */
    draw_rect(0, UI_Y + 22, SCREEN_W - 1, UI_Y + 22, BLACK);
}

void ui_title(char const *title)
{
    bar();
    ui_text(UI_LARGE, UI_W / 2, 4, 1, UI_GRAY, title);
}

void ui_status(char const *const *tags)
{
    int x = 4;
    bar();
    for(; *tags; tags++)
    {
        int w = ui_text_width(UI_SMALL, *tags) + 8;
        box(x + 1, 2, x + w - 2, 19, BLACK);
        box(x, 3, x + w - 1, 18, BLACK);
        box(x + 2, 4, x + w - 3, 17, WHITE);
        ui_text(UI_SMALL, x + 4, 6, 0, BLACK, *tags);
        x += w + 2;
    }
}

/* ---- function keys ---- */

void ui_fkeys(char const *const labels[6])
{
    for(int i = 0; i < 6; i++)
    {
        char const *s = labels[i];
        int x = 64 * i + 1;
        if(!s || !s[0]) continue;

        box(x + 1, 193, x + 60, 193, BLACK);
        box(x, 194, x + 61, 212, BLACK);
        box(x, 213, x + 61, 213, BLACK);
        box(x + 1, 214, x + 61, 214, BLACK);
        /* Cut corner */
        for(int k = 0; k < 6; k++)
            box(x + 61 - k, 209 + k, x + 61, 209 + k, WHITE);

        int center = x + 30;
        if(s[0] == '>')
        {
            for(int k = 0; k < 5; k++)
                box(x + 2 + k, 199 + k, x + 2 + k, 207 - k, WHITE);
            center += 4;
            s++;
        }
        /* 7 letters fit */
        ui_text(UI_SMALL, center, 199, 1, WHITE, s);
    }
}

/* ---- lists ---- */

void ui_scrollbar(int first, int shown, int total)
{
    int area = UI_BOTTOM - UI_TOP - 4;
    if(total <= shown) return;
    if(first < 0) first = 0;
    if(first > total - shown) first = total - shown;
    int h = area * shown / total;
    int y = UI_TOP + (area - h) * first / (total - shown);
    box(379, y, 383, y + h, BLACK);
    box(380, y + 1, 380, y + h - 1, RGB(13, 25, 31));
    box(381, y + 1, 382, y + h - 1, RGB(0, 1, 26));
}

void ui_line(int row, char const *str, int selected, int color)
{
    int y = UI_TOP + 24 * row;
    if(selected) box(0, y, 377, y + 23, BLACK);
    ui_text(UI_LARGE, 4, y + 6, 0, selected ? WHITE : color, str);
}

/* ---- icon menu ---- */

/* Color between [a] and [b], for t from 0 to 256 */
int ui_mix(int a, int b, int t)
{
    int r = ((a >> 11) * (256 - t) + (b >> 11) * t) >> 8;
    int g = (((a >> 5) & 63) * (256 - t) + ((b >> 5) & 63) * t) >> 8;
    int c = ((a & 31) * (256 - t) + (b & 31) * t) >> 8;
    return r << 11 | g << 5 | c;
}

static void icon(int x, int y, struct ui_icon const *icon, int number,
    int selected)
{
    if(selected) for(int i = 0; i < 64; i++)
        box(x, y + i, x + 91, y + i,
            ui_mix(RGB(14, 27, 31), RGB(5, 21, 31), i * 4));

    /* Rounded tile, darker at the right and with light edges */
    for(int i = 0; i < 82; i++)
    {
        int c = ui_mix(icon->from, icon->to, i * 256 / 81);
        int in = i == 0 || i == 81 ? 2 : i == 1 || i == 80 ? 1 : 0;
        box(x + 5 + i, y + 5 + in, x + 5 + i, y + 41 - in, c);
        box(x + 5 + i, y + 5 + in, x + 5 + i, y + 5 + in,
            ui_mix(c, WHITE, 96));
        box(x + 5 + i, y + 41 - in, x + 5 + i, y + 41 - in,
            ui_mix(c, BLACK, 72));
    }
    icon->draw(UI_X + x + 37, UI_Y + y + 23, icon->data);

    /* Shortcut, up to L. M, N and O are on the keys 7, 8 and 9. */
    char str[2] = { number < 9 ? '1' + number : 'A' + number - 9, 0 };
    if(number < 21)
    {
        box(x + 72, y + 5, x + 85, y + 19, RGB(12, 12, 12));
        ui_text(UI_SMALL, x + 79, y + 7, 1, WHITE, str);
    }

    /* 9 letters fit, or 11 in the small font */
    int font = ui_text_width(UI_MEDIUM, icon->name) > 90 ? UI_SMALL : UI_MEDIUM;
    ui_text(font, x + 46, y + 46, 1, selected ? BLACK : UI_GRAY,
        icon->name);
}

void ui_icon_menu(char const *title, struct ui_icon const *icons, int count,
    int selected)
{
    int first = selected / 4 > 2 ? selected / 4 - 2 : 0;

    ui_title(title);
    for(int i = first * 4; i < count && i < first * 4 + 12; i++)
        icon(92 * (i % 4), 24 + 64 * (i / 4 - first), &icons[i], i,
            i == selected);

    /* Scroll arrows, only when there is something to scroll to */
    if(count <= 12) return;
    box(370, 26, 381, 213, RGB(29, 29, 29));
    for(int k = 0; k < 8; k++)
    {
        if(first > 0) box(376 - k / 2, 28 + k, 376 + k / 2, 28 + k, UI_GRAY);
        if(count > first * 4 + 12)
            box(376 - k / 2, 211 - k, 376 + k / 2, 211 - k, UI_GRAY);
    }
}
