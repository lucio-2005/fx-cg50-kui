#include "core/screen.h"

/* Python doesn't look for its memory here, but it's also in port_calloc()'s
   list */
static ui_screen_t *screens[UI_SCREENS + UI_WINDOWS];
static int count;
static unsigned int last_id;
/* Ids of the screens whose functions are running, or 0 */
static unsigned int drawing, timing;

int ui_full(int window)
{
    return count >= UI_SCREENS + (window ? UI_WINDOWS : 0);
}

void ui_open(ui_screen_t *s)
{
    if(!++last_id) last_id++;
    s->id = last_id;
    screens[count++] = s;
}

void ui_back(void)
{
    if(!count) return;
    ui_screen_t *s = screens[--count];
    screens[count] = NULL;
    port_free(s);
    /* The time under another screen doesn't count */
    if(count) screens[count - 1]->last = port_ms();
}

ui_screen_t *ui_top(void)
{
    return count ? screens[count - 1] : NULL;
}

void ui_timer(ui_screen_t *s, int period)
{
    s->period = period;
    s->last = port_ms();
}

/* Milliseconds until the timer of a screen, or -1 if it doesn't have one */
static int remaining(ui_screen_t *s)
{
    if(!s->period) return -1;
    uint32_t now = port_ms();
    /* The clock starts again at midnight */
    if(now < s->last) s->last = now;
    uint32_t passed = now - s->last;
    return passed >= (uint32_t)s->period ? 0 : s->period - (int)passed;
}

ui_screen_t *ui_find(unsigned int id)
{
    for(int i = 0; i < count; i++)
        if(screens[i]->id == id) return screens[i];
    return NULL;
}

int ui_exists(unsigned int id)
{
    return ui_find(id) != NULL;
}

static int on_top(unsigned int id)
{
    return count && screens[count - 1]->id == id;
}

int ui_draw(void)
{
    unsigned int id = ui_top()->id;
    int i = count - 1;
    while(i && screens[i]->window) i--;
    port_draw();
    draw_rect(0, 0, SCREEN_W - 1, SCREEN_H - 1, WHITE);
    for(; i < count; i++)
    {
        unsigned int before = drawing;
        drawing = screens[i]->id;
        screens[i]->draw(screens[i]);
        drawing = before;
        if(!on_top(id)) return 0;
    }
    return 1;
}

int ui_key(int key)
{
    ui_screen_t *s = ui_top();
    unsigned int id = s->id;
    if(s->key(s, key)) return 1;
    /* [s] may not exist any more */
    if(!on_top(id)) return 1;
    if(key != PORT_KEY_EXIT) return 0;
    ui_back();
    return 1;
}

int ui_wait(unsigned int id)
{
    int redraw = 1, had_key = 0;
    while(count && (!id || ui_exists(id)))
    {
        ui_screen_t *s = ui_top();
        if(s->done)
        {
            if(s->id == id) return 1;
            /* Nobody waits for it any more, because of an exception */
            ui_back();
            redraw = 1;
            continue;
        }

        if(redraw)
        {
            /* draw() should only draw, but it can open or close screens */
            if(!ui_draw()) continue;
            port_show();
        }

        int ms = remaining(s);
        /* If drawing is slower than the timer, take turns: keys must still work,
           and holding one must not stop the timer */
        int key = ms || !had_key ? port_wait(ms ? ms : 1, s->typing) : PORT_NO_KEY;
        had_key = key != PORT_NO_KEY;
        redraw = 1;
        if(key == PORT_NO_KEY)
        {
            /* The wait can end a bit early */
            if(remaining(s)) { redraw = 0; continue; }
            s->last = port_ms();
            unsigned int before = timing;
            timing = s->id;
            s->timer(s);
            timing = before;
        }
        else if(key != PORT_REDRAW) redraw = ui_key(key);
    }
    return 0;
}

void ui_run(void)
{
    ui_wait(0);
}

int ui_failed(void)
{
    while(count && screens[count - 1]->waited) ui_back();
    if(count && screens[count - 1]->id == timing)
        ui_timer(screens[count - 1], 0);
    if(count && screens[count - 1]->id == drawing) ui_back();
    drawing = timing = 0;
    return count;
}

int ui_icon_key(int selected, int count, int key, int *open)
{
    /* The numbers and letters on the icons: 1 to 9, then A to L */
    static uint8_t const shortcuts[] = {
        PORT_KEY_1, PORT_KEY_2, PORT_KEY_3, PORT_KEY_4, PORT_KEY_5, PORT_KEY_6,
        PORT_KEY_7, PORT_KEY_8, PORT_KEY_9,
        PORT_KEY_XOT, PORT_KEY_LOG, PORT_KEY_LN, PORT_KEY_SIN, PORT_KEY_COS,
        PORT_KEY_TAN, PORT_KEY_FRAC, PORT_KEY_FD, PORT_KEY_LEFTP,
        PORT_KEY_RIGHTP, PORT_KEY_COMMA, PORT_KEY_ARROW,
        /* That's L. M, N and O are on 7, 8 and 9, which are other icons. */
    };
    *open = 0;
    if(count <= 0) return -1;
    if(key == PORT_KEY_RIGHT) return (selected + 1) % count;
    if(key == PORT_KEY_LEFT) return (selected + count - 1) % count;
    if(key == PORT_KEY_DOWN)
    {
        if(selected + 4 < count) return selected + 4;
        /* From above an empty place to the last icon, or back to the top */
        return selected / 4 < (count - 1) / 4 ? count - 1 : selected % 4;
    }
    if(key == PORT_KEY_UP)
    {
        if(selected >= 4) return selected - 4;
        int last = (count - 1) / 4 * 4 + selected;
        return last < count ? last : count - 1;
    }
    if(key == PORT_KEY_EXE)
    {
        *open = 1;
        return selected;
    }
    for(int i = 0; i < (int)sizeof shortcuts && i < count; i++)
    {
        if(key != shortcuts[i]) continue;
        *open = 1;
        return i;
    }
    return -1;
}
