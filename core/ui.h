/* Interface in the style of the fx-CG 50's own applications.

   The calculator's software uses 384x216 pixels of the 396x224 screen. All
   positions here are relative to that area (UI_X, UI_Y), so that the function
   key labels sit exactly above F1 to F6, like in Casio's applications. */
#pragma once
#include "core/draw.h"

#define UI_X 6
#define UI_Y 4
#define UI_W 384
#define UI_H 216
/* Free area between the status bar and the function key labels */
#define UI_TOP 24
#define UI_BOTTOM 191
#define UI_ROWS 7
/* Height of a field. Rows are 24 pixels, so 1 is left out. */
#define UI_FIELD 23
#define UI_FIELD_MAX (24 * UI_ROWS - 1)

#define UI_GRAY RGB(17, 17, 17)

struct ui_font
{
    /* [up]: lines above the capital letters; [width]: of every letter */
    uint8_t height, cap, gap, up, width;
    uint32_t const *rows;
};
/* Terminus Bold: 47, 42 or 38 letters per line */
enum { UI_SMALL, UI_MEDIUM, UI_LARGE };

struct ui_font const *ui_font(int font);
int ui_text_width(int font, char const *str);
/* align: 0 left, 1 center, 2 right. y is the top of the capital letters */
void ui_text(int font, int x, int y, int align, int color, char const *str);

/* Rectangle, including both corners */
void ui_box(int x1, int y1, int x2, int y2, int color);
/* Empty window with a border and a shadow */
void ui_window(int x1, int y1, int x2, int y2);
/* Window with a text of up to 5 lines with 32 letters, over the screen. The text
   is split at spaces and at "\n". Leaves out [space] pixels under it, and returns
   where they start. */
int ui_dialog_lines(char const *str);
int ui_dialog(char const *str, int space);
/* Dialog that ends with "Press:[EXIT]" */
void ui_message(char const *str);
/* Dialog with a bar, for 0 to 100, or without it if percent is negative */
void ui_progress(int percent, char const *str);

/* Clear the screen and draw the status bar with a title or with tags; [tags]
   ends with NULL */
void ui_title(char const *title);
void ui_status(char const *const *tags);

#define UI_ARROW_UP 1
#define UI_ARROW_DOWN 2
/* Labels above F1..F6. NULL or "" for none; ">NAME" opens something else, and
   an arrow can be the first letter */
void ui_fkeys(char const *const labels[6]);

/* Scroll bar; [first] of [total] lines is at the top, [shown] are visible */
void ui_scrollbar(int first, int shown, int total);

/* One line of text, from 0 to 6, with an optional black cursor */
void ui_line(int row, char const *str, int selected, int color);
/* Line that does something when it's opened. y is where the row starts. */
void ui_button(int y, char const *str, int selected);
/* Line with "label  :value", where [mark] is the colon after [column] letters. y
   is where the row starts. [formula] is for numbers such as 2e-9. */
void ui_field(int y, char const *label, int column, char const *value,
    char mark, int selected, int formula);
/* The same with an empty box from *x to UI_BOX_X2, 2 pixels smaller than [h] */
#define UI_BOX_X2 375
void ui_field_box(int y, int h, char const *label, int column, char mark, int *x);

/* Icon menu, 4 icons per line */
struct ui_icon
{
    char const *name;
    uint16_t from, to;                  /* colors of the gradient */
    /* Draws in white around a point, up to 60x28 pixels */
    void (*draw)(int cx, int cy, void const *data);
    void const *data;
};
void ui_icon_menu(char const *title, struct ui_icon const *icons, int count,
    int selected);

/* Color between two others, for t from 0 to 256 */
int ui_mix(int a, int b, int t);
