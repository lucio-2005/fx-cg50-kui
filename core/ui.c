#include "core/ui.h"
#include <string.h>
#include "core/formula.h"
#include "core/ui_fonts.h"

static struct ui_font const *const fonts[] = { &font_small, &font_medium,
    &font_large };

/* ---- text ---- */

/* Bytes after the first one of a letter, in UTF-8. Letters that aren't in the
   fonts appear as one "?". */
static int inside(char c)
{
    return ((unsigned char)c & 0xc0) == 0x80;
}

static int index_of(char c)
{
    return (c >= 32 && c < 127) ? c - 32 : '?' - 32;
}

struct ui_font const *ui_font(int font)
{
    return fonts[font];
}

int ui_text_width(int font, char const *str)
{
    struct ui_font const *f = fonts[font];
    int n = 0;
    for(; *str; str++) n += !inside(*str);
    return n ? n * (f->width + f->gap) - f->gap : 0;
}

static void text(int font, int x, int y, int color, char const *str)
{
    struct ui_font const *f = fonts[font];
    for(; *str; str++)
    {
        if(inside(*str)) continue;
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

void ui_box(int x1, int y1, int x2, int y2, int color)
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
        ui_box(x + 1, 2, x + w - 2, 19, BLACK);
        ui_box(x, 3, x + w - 1, 18, BLACK);
        ui_box(x + 2, 4, x + w - 3, 17, WHITE);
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

        ui_box(x + 1, 193, x + 60, 193, BLACK);
        ui_box(x, 194, x + 61, 212, BLACK);
        ui_box(x, 213, x + 61, 213, BLACK);
        ui_box(x + 1, 214, x + 61, 214, BLACK);
        /* Cut corner */
        for(int k = 0; k < 6; k++)
            ui_box(x + 61 - k, 209 + k, x + 61, 209 + k, WHITE);

        int center = x + 30, arrow = s[0] == UI_ARROW_UP || s[0] == UI_ARROW_DOWN;
        if(arrow)
        {
            /* 7 pixels, and 4 to the label */
            int up = *s++ == UI_ARROW_UP;
            int letters = ui_text_width(UI_SMALL, s) / 8;
            int left = center - (8 * (letters > 5 ? 5 : letters) + 11) / 2;
            for(int k = 0; k < 4; k++)
                ui_box(left + k, up ? 205 - k : 202 + k, left + 6 - k,
                    up ? 205 - k : 202 + k, WHITE);
            center += 6;
        }
        if(s[0] == '>')
        {
            for(int k = 0; k < 5; k++)
                ui_box(x + 2 + k, 199 + k, x + 2 + k, 207 - k, WHITE);
            center += 4;
            s++;
        }
        /* 7 letters fit */
        char label[8];
        int n = 0;
        for(; *s && n < (arrow ? 5 : center > x + 30 ? 6 : 7); s++)
            if(!inside(*s)) label[n++] = *s;
        label[n] = 0;
        ui_text(UI_SMALL, center, 199, 1, WHITE, label);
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
    if(h < 8) h = 8;
    int y = UI_TOP + (area - h) * first / (total - shown);
    ui_box(379, y, 383, y + h, BLACK);
    ui_box(380, y + 1, 380, y + h - 1, RGB(13, 25, 31));
    ui_box(381, y + 1, 382, y + h - 1, RGB(0, 1, 26));
}

/* Row with the same space over and under the capital letters, if it's selected */
static void selection(int y, int h)
{
    ui_box(0, y + 1, 377, y + h, BLACK);
}

void ui_line(int row, char const *str, int selected, int color)
{
    int y = UI_TOP + 24 * row;
    if(selected) selection(y, UI_FIELD);
    ui_text(UI_LARGE, 4, y + 6, 0, selected ? WHITE : color, str);
}

void ui_button(int y, char const *str, int selected)
{
    int color = selected ? WHITE : BLACK;
    if(selected) selection(y, UI_FIELD);
    for(int k = 0; k < 6; k++)
        ui_box(6 + k, y + 7 + k, 6 + k, y + 17 - k, color);
    ui_text(UI_LARGE, 16, y + 6, 0, color, str);
}

/* Copy up to [max] letters */
static void copy(char *part, char const *str, int max)
{
    int n = 0;
    for(; *str && n < max; str++)
        if(!inside(*str)) part[n++] = *str;
    part[n] = 0;
}

/* Draws the label and returns where the value starts */
static int label_draw(int y, char const *label, int column, char mark, int color)
{
    char part[40], colon[2] = { mark, 0 };
    copy(part, label, column);
    ui_text(UI_LARGE, 4, y, 0, color, part);
    ui_text(UI_LARGE, 4 + 10 * column, y, 0, color, colon);
    return 4 + 10 * (column + 1);
}

void ui_field(int y, char const *label, int column, char const *value,
    char mark, int selected, int formula)
{
    char part[64];
    int color = selected ? WHITE : BLACK;

    if(selected) selection(y, UI_FIELD);
    int x = label_draw(y + 6, label, column, mark, color);
    copy(part, value, formula ? 60 : 36 - column);
    if(formula)
    {
        char text[80];
        ui_area_t area = { x, y, UI_BOX_X2, y + 23 };
        if(ui_formula_read(text, sizeof text, part, strlen(part)) >= 0)
            ui_formula_draw(text, x + 1, y + 19, color, color, &area);
        return;
    }
    ui_text(UI_LARGE, x, y + 6, 0, color, part);
}

void ui_field_box(int y, int h, char const *label, int column, char mark, int *x)
{
    selection(y, h);
    *x = label_draw(y + 1 + (h - 13) / 2, label, column, mark, WHITE) - 1;
    ui_box(*x, y + 3, UI_BOX_X2, y + h - 2, WHITE);
}

/* ---- windows ---- */

void ui_window(int x1, int y1, int x2, int y2)
{
    ui_box(x1 + 3, y1 + 3, x2 + 3, y2 + 3, UI_GRAY);
    ui_box(x1, y1, x2, y2, BLACK);
    ui_box(x1 + 2, y1 + 2, x2 - 2, y2 - 2, WHITE);
}

/* Copy the next line of up to 32 letters, and return what comes after it */
static char const *next_line(char const *str, char line[33])
{
    char const *end = str, *space = NULL;
    int n = 0;
    for(; *end && *end != '\n'; end++)
    {
        if(inside(*end)) continue;
        if(*end == ' ') space = end;
        if(n++ == 32) break;
    }
    /* Too long: split at the last space, if there's one */
    if(*end && *end != '\n' && space) end = space;
    n = 0;
    for(; str < end; str++)
        if(!inside(*str) && n < 32) line[n++] = *str;
    line[n] = 0;
    while(*end == ' ') end++;
    return *end == '\n' ? end + 1 : end;
}

int ui_dialog_lines(char const *str)
{
    char line[33];
    int lines = 0;
    do str = next_line(str, line), lines++; while(*str && lines < 5);
    return lines;
}

int ui_dialog(char const *str, int space)
{
    char line[33];
    int lines = ui_dialog_lines(str);
    char const *s;

    int h = 24 * lines + space + 12, y = (UI_H - h) / 2;
    /* The F-keys of the screen below don't work */
    draw_rect(0, UI_Y + 192, SCREEN_W - 1, SCREEN_H - 1, WHITE);
    ui_window(18, y, 365, y + h);
    y += 12;
    for(s = str; lines; lines--, y += 24)
    {
        s = next_line(s, line);
        ui_text(UI_LARGE, UI_W / 2, y, 1, BLACK, line);
    }
    return y;
}

void ui_message(char const *str)
{
    int y = ui_dialog(str, 24);
    ui_text(UI_LARGE, UI_W / 2, y, 1, BLACK, "Press:[EXIT]");
}

void ui_progress(int percent, char const *str)
{
    int y = ui_dialog(str, percent < 0 ? 24 : 48);
    if(percent > 100) percent = 100;
    if(percent >= 0)
    {
        ui_box(40, y - 2, 343, y + 15, BLACK);
        ui_box(42, y, 341, y + 13, WHITE);
        if(percent) ui_box(42, y, 41 + 3 * percent, y + 13, RGB(5, 21, 31));
        y += 24;
    }
    ui_text(UI_LARGE, UI_W / 2, y, 1, BLACK, "Cancel:[EXIT]");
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
        ui_box(x, y + i, x + 91, y + i,
            ui_mix(RGB(14, 27, 31), RGB(5, 21, 31), i * 4));

    /* Rounded tile, darker at the right and with light edges */
    for(int i = 0; i < 82; i++)
    {
        int c = ui_mix(icon->from, icon->to, i * 256 / 81);
        int in = i == 0 || i == 81 ? 2 : i == 1 || i == 80 ? 1 : 0;
        ui_box(x + 5 + i, y + 5 + in, x + 5 + i, y + 41 - in, c);
        ui_box(x + 5 + i, y + 5 + in, x + 5 + i, y + 5 + in,
            ui_mix(c, WHITE, 96));
        ui_box(x + 5 + i, y + 41 - in, x + 5 + i, y + 41 - in,
            ui_mix(c, BLACK, 72));
    }
    icon->draw(UI_X + x + 37, UI_Y + y + 23, icon->data);

    /* Shortcut, up to L. M, N and O are on the keys 7, 8 and 9. */
    char str[2] = { number < 9 ? '1' + number : 'A' + number - 9, 0 };
    if(number < 21)
    {
        ui_box(x + 72, y + 5, x + 85, y + 19, RGB(12, 12, 12));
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
    ui_box(370, 26, 381, 213, RGB(29, 29, 29));
    for(int k = 0; k < 8; k++)
    {
        if(first > 0) ui_box(376 - k / 2, 28 + k, 376 + k / 2, 28 + k, UI_GRAY);
        if(count > first * 4 + 12)
            ui_box(376 - k / 2, 211 - k, 376 + k / 2, 211 - k, UI_GRAY);
    }
}
