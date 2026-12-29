#!/usr/bin/env python3
"""Makes core/ui_fonts.h from Terminus Bold, at its natural sizes.
Needs Pillow and the Debian/Ubuntu package xfonts-terminus. See
LICENSE-Terminus.txt."""
from PIL import Image, ImageDraw, ImageFont
# After ASCII, for the symbols of constants: see F_MU in core/formula.h
EXTRA = "μεσħαΦ∞"
out = ["/* Made by tools/ui_fonts.py from Terminus Bold; see LICENSE-Terminus.txt */"]
def emit(name, size, gap=0):
    f = ImageFont.truetype("/usr/share/fonts/X11/misc/ter-u%db_unicode.pcf.gz" % size, size)
    width = round(f.getlength("H")); g = []
    for c in [chr(c) for c in range(32, 127)] + list(EXTRA):
        im = Image.new("1", (width, 40)); ImageDraw.Draw(im).text((0, 4), c, 1, font=f); g.append(im)
    boxes = [i.getbbox() for i in g[:95] if i.getbbox()]
    top, bottom = min(b[1] for b in boxes), max(b[3] for b in boxes)
    H = g[ord("H") - 32].getbbox()
    out.append("static uint32_t const %s_rows[%d * %d] = {" % (name, len(g), bottom - top))
    for im in g:
        out.append("\t" + ", ".join("0x%x" % sum((im.getpixel((x, y)) != 0) << x for x in range(width)) for y in range(top, bottom)) + ",")
    out.append("};\nstatic struct ui_font const %s = { %d, %d, %d, %d, %d, %s_rows };" %
        (name, bottom - top, H[3] - H[1], gap, H[1] - top, width, name))
emit("font_small", 16)
emit("font_medium", 18)
emit("font_large", 20)
open("core/ui_fonts.h", "w").write("\n".join(out) + "\n")
