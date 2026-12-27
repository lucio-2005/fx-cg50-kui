# Tests on a computer: see run.sh
import gc, sys, random
import kui_pc
import kui, scenes
from gint import *

if len(sys.argv) > 2 and sys.argv[1] == "expected":
  with open(sys.argv[2], "w") as f:
    f.write("# Made by tests/pc/run.sh expected\nEXPECTED = (\n")
    for draw in scenes.SCENES:
      draw()
      f.write("  %d,\n" % kui._checksum())
    f.write(")\n")
  sys.exit()
if len(sys.argv) > 2 and sys.argv[1] == "pictures":
  kui_pc.save = sys.argv[2]
  for draw in scenes.SCENES:
    draw()
    kui.show()
  kui_pc.keys = [KEY_1, KEY_DOWN, KEY_F2, KEY_DOWN, KEY_EXIT, KEY_LEFT, KEY_EXE,
    KEY_F1, 0, 0, KEY_F1, KEY_EXIT, KEY_EXIT]
  import first
  sys.exit()

from expected import EXPECTED
for draw, want in zip(scenes.SCENES, EXPECTED):
  draw()
  assert kui._checksum() == want, "a screen has changed: run.sh expected"
print("screens ok")

# Formulas made of random pieces, with memory cleaned up all the time
random.seed(1)
PIECES = (r"\frac", r"\sqrt", "[", "]", "{", "}", "{", "}", "^", "_", r"\left(",
  r"\right)", r"\left.", r"\right\}", r"\begin{matrix}", r"\end{matrix}",
  r"\begin{cases}", r"\end{cases}", "&", r"\\", r"\sum", r"\int", r"\lim",
  r"\vec", r"\hat", r"\omega", r"\foo", "a", "1", "+", "-", " ", "\\",
  r"\text{", "x^2", "ω", r"\binom", r"\oint")
gc.threshold(2000)
for i in range(20000):
  s = "".join(random.choice(PIECES) for _ in range(random.randrange(40)))
  kui.formula(random.randrange(-50, 400), random.randrange(-50, 230), s)
assert kui._blocks() == 0
print("random formulas ok")

# Opening the example, like on the calculator, shows its menu and waits for keys
def open_example(keys):
  sys.modules.pop("first", None)
  kui_pc.keys = keys
  import first
  return first
first = open_example([KEY_1, KEY_EXIT, KEY_EXIT])
assert kui_pc.keys == [], "the example didn't start"
print("example ok")

# The example, with random keys. None is AC/ON.
KEYS = (KEY_UP, KEY_DOWN, KEY_LEFT, KEY_RIGHT, KEY_EXE, KEY_F1, KEY_F2, KEY_F6,
  KEY_1, KEY_2, KEY_3, KEY_EXIT, 0x31, 0x41, 0, 0, 0, -1)
presses = 0
while presses < 100000:
  # It ends with EXIT, or with AC/ON in the middle of something
  keys = [random.choice(KEYS) for _ in range(random.randrange(1000))] + [None]
  n = len(keys)
  try: open_example(keys)
  except KeyboardInterrupt: pass
  presses += n - len(kui_pc.keys)
  while kui._blocks(): kui.back()
print("random keys ok")

# Screens on top of each other
log = []
def shot(name): return lambda: log.append(name)
def test(keys, *screens):
  log.clear()
  kui_pc.keys = keys
  for s in screens: s()
  kui.run()
  assert kui_pc.keys == [] and kui._blocks() == 0, (kui_pc.keys, log)
  return log

a = lambda: kui.screen(shot("a"))
b = lambda: kui.screen(shot("b"), fkeys=(("BACK", kui.back), None, ("C", c)))
c = lambda: kui.screen(shot("c"), lambda k: log.append(k))
# Only the one on top is drawn; keys that do nothing don't draw it again
assert test([KEY_F1, KEY_UP, KEY_F2, KEY_EXIT], a, b) == ["b", "a"]
assert test([KEY_F3, KEY_UP, KEY_EXIT, KEY_EXIT], b) == ["b", "c", KEY_UP, "c",
  KEY_EXIT, "b"]
# Back from the main menu
assert test([-1, KEY_EXIT], a) == ["a", "a"]
# key() can keep EXIT, close the screen itself, replace it or close everything
stay = [True, True, False]
test([KEY_EXIT] * 3, lambda: kui.screen(shot("x"), lambda k: stay.pop(0)))
assert test([KEY_EXIT, KEY_EXIT], a, lambda: kui.screen(shot("x"),
  lambda k: kui.back())) == ["x", "a"]
def swap(k): kui.back(); b()
assert test([KEY_EXIT, KEY_F1, KEY_EXIT], a, lambda: kui.screen(shot("x"),
  swap)) == ["x", "b", "a"]
def close(): kui.back(); kui.back(); kui.back(); kui.back()
test([KEY_F1], a, a, lambda: kui.screen(shot("x"), fkeys=[("END", close)]))
# Closing in draw()
assert test([KEY_EXIT], a, lambda: kui.screen(kui.back)) == ["a"]

# At most 8 screens
for i in range(8): a()
for f in (a, lambda: kui.menu("x", ())):
  try: f()
  except RuntimeError: pass
  else: raise AssertionError("9 screens")
test([KEY_EXIT] * 8)
kui.back()

# An error leaves the screens as they are
def oops(k): raise OSError
kui.screen(shot("x"), oops)
kui_pc.keys = [KEY_UP]
try: kui.run()
except OSError: pass
else: raise AssertionError("no error")
assert kui._blocks() == 1
kui.back()

# Timers, also over midnight, with keys in between and under another screen
for start in (0, kui_pc.DAY - 60):
  kui_pc.clock = start
  times = []
  def tick():
    times.append((kui_pc.clock - start) % kui_pc.DAY)
    if len(times) == 4: kui.back()
  a()
  kui.timer(50, tick)
  kui_pc.keys = ([KEY_UP] + [0] * 3) * 10
  kui.run()
  assert len(times) == 4 and 200 <= times[-1] < (300 if start else 230), times
ticks = []
def count(): ticks.append(1)
test([KEY_F3] + [0] * 5 + [KEY_EXIT, 0, 0, KEY_F1], b, lambda: kui.timer(50, count))
assert len(ticks) == 1, ticks
# A timer that's shorter than drawing: keys and timer take turns
def slow(): kui_pc.clock += 100
ticks.clear()
kui.screen(slow, lambda k: None)
kui.timer(50, count)
kui_pc.keys = [KEY_UP] * 10 + [KEY_EXIT]
kui.run()
assert len(ticks) == 10, ticks

# Menus: every icon can be reached, and keys open the right one
for n in range(1, 25):
  opened = []
  items = [("I%d" % i, 0, "x", (lambda i: lambda: opened.append(i))(i))
    for i in range(n)]
  for move in ((KEY_RIGHT,), (KEY_LEFT,), (KEY_DOWN, KEY_RIGHT), (KEY_UP, KEY_LEFT)):
    opened.clear()
    keys = []
    for i in range(6 * n + 6): keys += [KEY_EXE, move[i % len(move)]]
    test(keys + [KEY_EXIT], lambda: kui.menu("M", items))
    assert len(move) > 1 or set(opened) == set(range(n)), (n, move, opened)
  opened.clear()
  test([KEY_1, KEY_XOT, KEY_ARROW, KEY_EXIT], lambda: kui.menu("M", items))
  assert opened == [0] + ([9] if n > 9 else []) + ([20] if n > 20 else []), opened
# A menu whose list changes while it's open
items = [("A", 0, "x", None)] * 5
items[4] = ("B", 0, "x", lambda: items.clear())
test([KEY_LEFT, KEY_EXE, KEY_EXE, KEY_UP, KEY_1, KEY_EXIT], lambda: kui.menu("M", items))
print("screens and timers ok")

# Wrong arguments raise errors and leave nothing behind
for bad in (lambda: kui.line(7, "x"), lambda: kui.line(-1, "x"),
    lambda: kui.fkeys("1234567"), lambda: kui.status([1]), lambda: kui.title(3),
    lambda: kui.icons("x", [("a", 1)], 0), lambda: kui.icons("x", [], 0),
    lambda: kui.icons("x", [("a", 1, "b")], 1), lambda: kui.formula(1, 2, 3),
    lambda: kui.screen(), lambda: kui.screen(1, foo=2), lambda: kui.menu(1, ()),
    lambda: kui.screen(print, fkeys=[1]), lambda: kui.screen(print, None, 5),
    lambda: kui.screen(print, fkeys=[None] * 7), lambda: kui.timer("a", print),
    lambda: kui.screen(print, fkeys=[("A",)]), lambda: kui.timer(-1, print),
    lambda: kui.menu("x", [("a", 0, "b")]), lambda: kui.icons("x", (), 0)):
  try: bad()
  except (ValueError, TypeError): pass
  else: raise AssertionError("no error")
assert kui._blocks() == 0
for total in (-5, 0, 1, 7, 8, 1000): 
  for f in (-10, 0, 3, 2000): kui.scrollbar(f, total)

# The calculator's test, without looking at the times
kui_pc.keys = [0] * 40 + [KEY_EXIT]
import test_kui
assert test_kui.ok and kui_pc.keys == [], (test_kui.wrong, test_kui.lost, test_kui.timer)
print("calculator test ok")

# Running out of memory in the middle of a formula
gc.threshold(-1)
hog = []
try:
  while True: hog.append(bytearray(4096))
except MemoryError: pass
try:
  while True: hog.append(bytearray(64))
except MemoryError: pass
failed = 0
for n in range(200):
  if hog: hog.pop()
  try: kui.formula(0, 0, first.PAGES[n % 3][0][1])
  except MemoryError: failed += 1
hog = None
assert kui._blocks() == 0
print("low memory ok")
print("all passed")
