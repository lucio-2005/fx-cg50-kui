/* Checks that labels don't cover anything in the example circuits, which are in a
   file with an empty line between them. Then it reads random texts. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "circuit/circuit.h"

static uint16_t pixels[SCREEN_W * SCREEN_H];
uint16_t *port_screen = pixels;
static circuit_t c;

static int cover(rect_t const *a, rect_t const *b)
{
    return a->x1 <= a->x2 && b->x1 <= b->x2 && a->x1 <= b->x2 && b->x1 <= a->x2
        && a->y1 <= b->y2 && b->y1 <= a->y2;
}

static int check(void)
{
    int wrong = 0;
    for(int i = 0; i < 2 * c.parts; i++)
    {
        rect_t *a = i & 1 ? &c.part[i / 2].value_at : &c.part[i / 2].name_at;
        for(int k = 0; k < 2 * c.parts; k++)
        {
            rect_t *b = k & 1 ? &c.part[k / 2].value_at : &c.part[k / 2].name_at;
            if((i != k && cover(a, b)) || cover(a, &c.part[k / 2].body)) wrong++;
        }
        for(int k = 0; k < c.wires; k++)
        {
            wire_t *w = &c.wire[k];
            rect_t b = { (w->x1 < w->x2 ? w->x1 : w->x2) * CELL,
                (w->y1 < w->y2 ? w->y1 : w->y2) * CELL,
                (w->x1 > w->x2 ? w->x1 : w->x2) * CELL + 1,
                (w->y1 > w->y2 ? w->y1 : w->y2) * CELL + 1 };
            if(cover(a, &b)) wrong++;
        }
    }
    return wrong;
}

int main(int argc, char **argv)
{
    static char text[100000];
    static char const *words[] = { "R1", "wire", "gnd", "vcc", "node", "text", "L", "C1",
        "Vlongname123456789", "I", "D", "Q", "M", "U", "T", "S", "J", "3,1", "0,0", "-5,99", "100,100",
        "1000,1", "3,", "right", "up", "left", "down", "flip", "led", "box", "ac", "pnp",
        "pulse", "battery", "zener", "schottky", "J1", "bf=100", "is=1e-14", "a", "=", "closed", "var", "polar", "core", "#", "\n", "\n", "\n",
        "\xc3\xa8", "4.7kohm and much more text", "\r\n", "\t" };
    rect_t area = { 0, 24, 383, 190 };
    int line, count = 0;
    FILE *f = fopen(argc > 1 ? argv[1] : "", "r");
    if(!f) return 1;
    text[fread(text, 1, sizeof text - 1, f)] = 0;
    fclose(f);
    for(char *s = text, *end; *s; s = end)
    {
        end = strstr(s, "\n\n");
        if(end) *end = 0, end += 2;
        else end = s + strlen(s);
        char const *mistake = circuit_read(&c, s, &line);
        if(mistake) return printf("line %d: %s\n%s\n", line, mistake, s), 1;
        circuit_layout(&c);
        if(check()) return printf("labels cover something in:\n%s\n", s), 1;
        count++;
    }
    for(int i = 0; i < 60000; i++)
    {
        int n = 0;
        text[0] = 0;
        for(int k = rand() % (i % 100 ? 40 : 900); k; k--)
            n += sprintf(text + n, "%s ", words[rand() % (sizeof words / sizeof *words)]);
        /* Mostly right lines */
        if(i & 1) for(n = 0, line = rand() % (i % 100 == 1 ? 90 : 12); line; line--)
            n += sprintf(text + n, "%s %d,%d %s %s\n", words[rand() % 17], rand() % 24,
                rand() % 10, words[23 + rand() % 5], words[23 + rand() % 21]);
        circuit_read(&c, text, &line);
        circuit_layout(&c);
        /* Terminals at the same place are connected, and all nets are used */
        static short net[CIRCUIT_PARTS][CIRCUIT_TERMINALS];
        static place_t place[CIRCUIT_NETS];
        int nets = circuit_nets(&c, net, place), used = 0;
        for(int k = 0; k < c.parts; k++)
            for(int t = 0; t < circuit_terminals(&c.part[k])
                    + (c.part[k].kind == PART_NODE); t++) {
                if(net[k][t] < 0 || net[k][t] > nets) return printf("wrong net\n"), 1;
                if(net[k][t] > used + 1) return printf("missing net\n"), 1;
                if(net[k][t] == used + 1) used++;
                for(int m = 0; m < k; m++)
                    if(c.part[m].x == c.part[k].x && c.part[m].y == c.part[k].y && !t
                        && c.part[m].kind < PART_NODE && net[m][0] != net[k][0])
                        return printf("not connected\n"), 1;
            }
        /* Written and read again, it's the same */
        static char first[20000], second[20000];
        static circuit_t copy;
        if(circuit_write(&c, first, sizeof first) < 0) return printf("too long\n"), 1;
        char const *mistake = circuit_read(&copy, first, &line);
        circuit_write(&copy, second, sizeof second);
        if(mistake || strcmp(first, second)) return printf("%s\nis read as\n%s\n", first, second), 1;
        if(i % 20 < 2) circuit_draw(&c, rand() % 400 - 200, rand() % 200 - 100, BLACK, rand() % 9, &area);
    }
    for(int i = 0; i < SCREEN_W * (24 + UI_Y); i++)
        if(pixels[i]) return printf("drawn outside of the area\n"), 1;
    printf("circuits ok: %d\n", count);
    return count < 4;
}
