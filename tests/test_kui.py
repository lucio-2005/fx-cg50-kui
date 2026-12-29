# Copy kui.mpy, scenes.py, expected.py and this file to the
# calculator, then open this one. It takes less than a minute. EXIT: quit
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
  for i in range(8): draw()
  return (time.monotonic() - t) / 8
drawing = measure(scenes.formulas(scenes.PAGES[2]))
form = measure(scenes.FORMS[0])
kui.table("SPEED", scenes.LARGE, None, float)
grid = measure(kui._draw)
kui.back()
matrix = [[1 / (i + j + 1) + (i == j) for j in range(30)] for i in range(30)]
t = time.monotonic()
kui.mat_inv(matrix)
inverse = time.monotonic() - t
# A graph with 2 curves of 1000 points: all of it, and only with another cursor
from array import array
from gint import KEY_LEFT, KEY_F2
x = array("d", bytes(8000))
y = array("d", bytes(8000))
for i in range(1000): x[i] = i * 1e-5; y[i] = i * (1000 - i) * 1e-5
kui.plot("SPEED", x, (("a", y, "V"), ("b", x, "A")), "t", "s")
def graph(key):
  kui._press(key)
  kui._draw()
curves = measure(lambda: graph(KEY_F2))
cursor = measure(lambda: graph(KEY_LEFT))
kui.back()
kui.smith("SPEED", scenes.LINE, scenes.FREQUENCIES)
smith = measure(lambda: graph(KEY_F2))
kui.back()
# A key in a formula with a fraction and a root
kui.form("SPEED", (("Value", "v", kui.number("ohm")),), {"v": 1.0})
scenes.press(scenes.FRACTION)
typing = measure(lambda: scenes.press("1") or graph(KEY_LEFT))
kui.back()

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
  levels.append(kui._stack())
  if len(levels) == 6:
    while kui._blocks(): kui.back()
    return
  kui.screen(wait)
  kui.timer(1, deeper)
  kui.run()
deeper()

# A file next to this one: write, find, read and delete it
VALUE = {"a": [1, -2.5, None, True], (1, 2): "caff\u00e8\n'\"", 3: ()}
t = time.monotonic()
kui.save("kuitest.txt", VALUE)
saving = time.monotonic() - t
files = "kuitest.txt" in kui.files("", ".TXT") and kui.load("kuitest.txt") == VALUE
kui.delete("kuitest.txt")
files = files and "kuitest.txt" not in kui.files() and kui.load("kuitest.txt", 5) == 5

# Memory, after drawing everything many times
# A leak would lose some every time
lost = 1000000
for i in range(3):
  gc.collect()
  free = gc.mem_free()
  for draw in scenes.SCENES: draw()
  gc.collect()
  lost = min(lost, free - gc.mem_free())

ok = not wrong and files and len(levels) == 6 and not kui._blocks() and lost < 32 and 0.45 < timer < 0.7
kui.status(("Test",))
kui.line(0, "Screens     :%d of %d right" % (len(EXPECTED) - len(wrong), len(EXPECTED)))
kui.line(1, "Memory      :%d kB, %d lost, stack %d" % (used // 1024, max(lost, 0),
  (levels[-1] - levels[0]) // 5))
kui.line(2, "Loading     :%d, saving %d ms" % (load * 1000, saving * 1000))
kui.line(3, "Drawing     :%d, form %d, typing %d ms" % (drawing * 1000, form * 1000,
  typing * 1000))
kui.line(4, "Graph       :%d, move %d, smith %d ms" % (curves * 1000,
  cursor * 1000, smith * 1000))
kui.line(5, "Table       :%d, 30x30 inverse %d ms" % (grid * 1000, inverse * 1000))
kui.line(6, "all passed" if ok else "FAILED %s, files %s" % (wrong or int(timer * 1000), files), False,
  0x0480 if ok else 0xf800)
kui.fkeys(("", "", "", "", "", "EXIT"))
kui.show()
from gint import KEY_F6
while kui.getkey() not in (KEY_EXIT, KEY_F6): pass
