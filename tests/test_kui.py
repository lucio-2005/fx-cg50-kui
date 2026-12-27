# Copy kui.mpy, first.py, scenes.py, expected.py and this file to the
# calculator, then open this one. It takes a few seconds. EXIT: quit
import gc
import time
gc.collect()
free = gc.mem_free()
t = time.monotonic()
import kui
load = time.monotonic() - t
gc.collect()
used = free - gc.mem_free()

import scenes
from expected import EXPECTED
from gint import KEY_EXIT

# The same pixels as on the computer
wrong = []
for i, draw in enumerate(scenes.SCENES):
  draw()
  if kui._checksum() != EXPECTED[i]: wrong.append(i)

# Speed
draw = scenes.SCENES[-1]
t = time.monotonic()
for i in range(20): draw()
drawing = (time.monotonic() - t) / 20
t = time.monotonic()
for i in range(20): kui.show()
showing = (time.monotonic() - t) / 20

# Memory, after drawing everything many times
gc.collect()
free = gc.mem_free()
for i in range(20):
  for draw in scenes.SCENES: draw()
gc.collect()
lost = free - gc.mem_free()

ok = not wrong and not kui._blocks() and lost < 256
kui.status(("Test",))
kui.line(0, "Screens     :%d of %d right" % (len(EXPECTED) - len(wrong), len(EXPECTED)))
kui.line(1, "Memory used :%d kB" % (used // 1024))
kui.line(2, "Memory lost :%d bytes" % lost)
kui.line(3, "Loading     :%d ms" % (load * 1000))
kui.line(4, "Drawing     :%d ms" % (drawing * 1000))
kui.line(5, "Showing     :%d ms" % (showing * 1000))
kui.line(6, "all passed" if ok else "FAILED: screens %s" % wrong, False,
  0x0480 if ok else 0xf800)
kui.fkeys(("", "", "", "", "", "EXIT"))
kui.show()
from gint import KEY_F6
while kui.getkey() not in (KEY_EXIT, KEY_F6): pass
