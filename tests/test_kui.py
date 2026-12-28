# Copy kui.mpy, scenes.py, expected.py and this file to the
# calculator, then open this one. It takes about 15 seconds. EXIT: quit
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

# Screens that open other ones and wait for them, to check the stack
levels = []
def deeper():
  levels.append(1)
  if len(levels) == 7:
    while kui._blocks(): kui.back()
    return
  kui.screen(wait)
  kui.timer(1, deeper)
  kui.run()
deeper()

# A file: write, find, read and delete it. A computer may not allow it in "/".
FOLDER = "/"
try:
  import kui_pc
  FOLDER = "./"
except ImportError: pass
VALUE = {"a": [1, -2.5, None, True], (1, 2): "caff\u00e8\n'\"", 3: ()}
t = time.monotonic()
kui.save(FOLDER + "kuitest.txt", VALUE)
saving = time.monotonic() - t
files = "kuitest.txt" in kui.files(FOLDER, ".TXT") and kui.load(FOLDER + "kuitest.txt") == VALUE
kui.delete(FOLDER + "kuitest.txt")
files = files and "kuitest.txt" not in kui.files(FOLDER) and kui.load(FOLDER + "kuitest.txt", 5) == 5

# Memory, after drawing everything many times
# A leak would lose some every time
lost = 1000000
for i in range(3):
  gc.collect()
  free = gc.mem_free()
  for j in range(3):
    for draw in scenes.SCENES: draw()
  gc.collect()
  lost = min(lost, free - gc.mem_free())

ok = not wrong and files and len(levels) == 7 and not kui._blocks() and lost < 32 and 0.45 < timer < 0.7
kui.status(("Test",))
kui.line(0, "Screens     :%d of %d right" % (len(EXPECTED) - len(wrong), len(EXPECTED)))
kui.line(1, "Memory      :%d kB, %d lost" % (used // 1024, max(lost, 0)))
kui.line(2, "Loading     :%d ms" % (load * 1000))
kui.line(3, "Drawing     :%d ms, form %d ms" % (drawing * 1000, form * 1000))
kui.line(4, "Showing     :%d ms, saving %d ms" % (showing * 1000, saving * 1000))
kui.line(5, "Timer       :%d ms, should be 500" % (timer * 1000))
kui.line(6, "all passed" if ok else "FAILED %s, files %s" % (wrong, files), False,
  0x0480 if ok else 0xf800)
kui.fkeys(("", "", "", "", "", "EXIT"))
kui.show()
from gint import KEY_F6
while kui.getkey() not in (KEY_EXIT, KEY_F6): pass
