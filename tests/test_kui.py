# Copy kui.mpy, scenes.py, expected.py and this file to the
# calculator, then open this one. It takes about 10 seconds. EXIT: quit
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
def measure(draw):
  t = time.monotonic()
  for i in range(20): draw()
  return (time.monotonic() - t) / 20
drawing = measure(scenes.formulas(scenes.PAGES[2]))
form = measure(scenes.FORMS[0])
t = time.monotonic()
for i in range(20): kui.show()
showing = (time.monotonic() - t) / 20

# Timer: 10 times, every 50 ms
ticks = []
def tick():
  ticks.append(time.monotonic())
  if len(ticks) == 10: kui.back()
def wait(): kui.title("PLEASE WAIT")
kui.screen(wait)
t = time.monotonic()
kui.timer(50, tick)
kui.run()
timer = time.monotonic() - t

# Memory, after drawing everything many times
gc.collect()
free = gc.mem_free()
for i in range(10):
  for draw in scenes.SCENES: draw()
gc.collect()
lost = free - gc.mem_free()

ok = not wrong and not kui._blocks() and lost < 256 and 0.45 < timer < 0.7
kui.status(("Test",))
kui.line(0, "Screens     :%d of %d right" % (len(EXPECTED) - len(wrong), len(EXPECTED)))
kui.line(1, "Memory      :%d kB, %d lost" % (used // 1024, lost))
kui.line(2, "Loading     :%d ms" % (load * 1000))
kui.line(3, "Drawing     :%d ms, form %d ms" % (drawing * 1000, form * 1000))
kui.line(4, "Showing     :%d ms" % (showing * 1000))
kui.line(5, "Timer       :%d ms, should be 500" % (timer * 1000))
kui.line(6, "all passed" if ok else "FAILED %s" % wrong, False,
  0x0480 if ok else 0xf800)
kui.fkeys(("", "", "", "", "", "EXIT"))
kui.show()
from gint import KEY_F6
while kui.getkey() not in (KEY_EXIT, KEY_F6): pass
