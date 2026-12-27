#!/usr/bin/env python3
"""Makes tex/font_data.h from the X11 "misc-fixed" fonts (public domain).
Needs Pillow and the Debian/Ubuntu package xfonts-base."""
from PIL import Image, ImageDraw, ImageFont
D = "/usr/share/fonts/X11/misc/"
CHARS = [chr(c) for c in range(32, 127)] + sorted(
    "αβγδεζηθικλμνξπρστυφχψωΓΔΘΛΞΠΣΦΨΩ·×÷±∓≤≥≠≈→←↔⇒∞∂∇√°∈′−∠∝∅∪∩⊂∀∃ℏ")
out = ["/* Made by tools/tex_fonts.py from the public domain fonts 6x12 and 5x7 */",
    "static uint16_t const extra[] = {",
    "\t" + ", ".join("0x%04x" % ord(c) for c in CHARS[95:]), "};"]
for name, (w, h), size in ("normal", (6, 12), 12), ("small", (5, 7), 7):
    f = ImageFont.truetype(D + "%dx%d.pcf.gz" % (w, h), size)
    rows = []
    for c in CHARS:
        im = Image.new("1", (w, h))
        # no hbar in the small font: h with a bar
        ImageDraw.Draw(im).text((0, 0), "h" if c == "ℏ" and w == 5 else c, 1, font=f)
        if c == "ℏ" and w == 5: im.putpixel((1, 1), 1)
        # Clearer arrows in the small font
        if w == 5 and c in "→←":
            im = Image.new("1", (w, h))
            for x, y in (0,3),(1,3),(2,3),(3,3),(4,3),(2,1),(3,2),(3,4),(2,5):
                im.putpixel((x if c == "→" else 4 - x, y), 1)
        rows.append("\t{ " + ", ".join("0x%02x" % sum((im.getpixel((x, y)) != 0) << x
            for x in range(w)) for y in range(h)) + " },")
    out += ["static uint8_t const %s[][%d] = {" % (name, h)] + rows + ["};"]
open("tex/font_data.h", "w").write("\n".join(out) + "\n")
