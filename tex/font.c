//---
//	font: Built-in font with Greek letters and symbols, in two sizes
//
//	Only needs the pixel function, so it works everywhere. Programs that
//	don't call TeX_use_builtin_font() don't include it.
//---

#include <TeX/TeX.h>
#include <TeX/interface.h>
#include <TeX/defs.h>
#include <stdint.h>

#include "font_data.h"

#define EXTRA ((int)(sizeof extra / sizeof *extra))

static int small_font = 0;

/* next(): Read a UTF-8 character and return its position in the fonts */
static int next(char const **str)
{
	uint8_t const *s = (void *)*str;
	int c = *s++;

	if(c >= 0x80)
	{
		int more = c >= 0xf0 ? 3 : c >= 0xe0 ? 2 : 1;
		c &= 0x3f >> more;
		while(more-- && (*s & 0xc0) == 0x80) c = (c << 6) | (*s++ & 0x3f);
	}
	*str = (void *)s;

	if(c >= 32 && c < 127) return c - 32;
	for(int i = 0; i < EXTRA; i++) if(extra[i] == c) return 95 + i;
	return '?' - 32;
}

static void font_level(int level)
{
	small_font = level;
}

static void font_size(char const *str, int *width, int *height)
{
	int n = 0;
	while(*str) { next(&str); n++; }
	*width = max(n * (small_font ? 5 : 6) - 1, 0);
	*height = small_font ? 7 : 12;
}

static void font_text(char const *str, int x, int y, int color)
{
	while(*str)
	{
		int i = next(&str);
		uint8_t const *glyph = small_font ? small[i] : normal[i];
		int height = small_font ? 7 : 12;

		for(int dy = 0; dy < height; dy++)
			for(int dx = 0, bits = glyph[dy]; bits; dx++, bits >>= 1)
				if(bits & 1) TeX_pixel(x + dx, y + dy, color);
		x += small_font ? 5 : 6;
	}
}

void TeX_use_builtin_font(void)
{
	TeX_intf_level(font_level);
	TeX_intf_size(font_size);
	TeX_intf_text(font_text);
}
