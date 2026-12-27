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
  kui_pc.keys = [KEY_1, KEY_DOWN, KEY_F2, KEY_DOWN, KEY_EXIT, KEY_EXIT]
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
kui_pc.keys = [KEY_1, KEY_EXIT, KEY_EXIT]
import first
assert kui_pc.keys == [], "the example didn't start"
print("example ok")

# The example, with random keys. None is AC/ON.
KEYS = (KEY_UP, KEY_DOWN, KEY_LEFT, KEY_RIGHT, KEY_EXE, KEY_F1, KEY_F2, KEY_F6,
  KEY_1, KEY_2, KEY_3, KEY_EXIT, 0x31, None)
presses = 0
while presses < 100000:
  kui_pc.keys = [random.choice(KEYS) for _ in range(200)]
  try: first.main()
  except (KeyboardInterrupt, IndexError): pass
  presses += 200 - len(kui_pc.keys)
assert kui._blocks() == 0
print("random keys ok")

# Wrong arguments raise errors and leave nothing behind
for bad in (lambda: kui.line(7, "x"), lambda: kui.line(-1, "x"),
    lambda: kui.fkeys("1234567"), lambda: kui.status([1]), lambda: kui.title(3),
    lambda: kui.icons("x", [("a", 1)], 0), lambda: kui.icons("x", [], 0),
    lambda: kui.icons("x", [("a", 1, "b")], 1), lambda: kui.formula(1, 2, 3)):
  try: bad()
  except (ValueError, TypeError): pass
  else: raise AssertionError("no error")
for total in (-5, 0, 1, 7, 8, 1000): 
  for f in (-10, 0, 3, 2000): kui.scrollbar(f, total)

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
