# Tests on a computer: see run.sh
import gc, sys, random
import kui_pc
import kui, scenes, toolbox_test as toolbox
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
  def broken(): return [1][len(PAGES) + 9] / 0
  PAGES = ()
  kui_pc.keys = [KEY_EXE, KEY_EXIT, KEY_EXIT]
  kui.pick("LIST", ["Broken"], lambda i: broken())
  kui.run()
  for keys in toolbox.TOOLS:
    kui_pc.keys = toolbox.codes(keys)
    toolbox.open()
  toolbox.clean()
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
  small = kui.formula(random.randrange(-50, 400), random.randrange(-50, 230), s)
  assert kui.formula(random.randrange(-50, 400), random.randrange(-50, 230), s, 0, random.randrange(3), 1) == (2 * small[0], 2 * small[1]), s
assert kui._blocks() == 0
print("random formulas ok")

# The toolbox opens like on the calculator: it shows its menu and waits for keys
toolbox.clean()
toolbox.run("1 EXIT EXIT")
print("example ok")

# With random keys. None is AC/ON.
KEYS = (KEY_UP, KEY_DOWN, KEY_LEFT, KEY_RIGHT, KEY_EXE, KEY_F1, KEY_F2, KEY_F6,
  KEY_1, KEY_2, KEY_3, KEY_6, KEY_7, KEY_9, KEY_EXIT, 0x31, 0x41, 0, 0, 0, -1)
presses = 0
while presses < 100000:
  # It ends with EXIT, or with AC/ON in the middle of something
  keys = [random.choice(KEYS) for _ in range(random.randrange(1000))] + [None]
  n = len(keys)
  toolbox.random_keys(keys)
  presses += n - len(kui_pc.keys)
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

# An error appears in a message, and then the program goes on
def oops(k=None): raise OSError("oops")
assert test([KEY_UP, KEY_EXIT, KEY_EXIT, KEY_EXIT], a, lambda: kui.screen(shot("x"), lambda k:
  oops() if k == KEY_UP else None)) == ["x", "x", "x", "a"]
# In draw() it also closes the screen, and in a timer it stops it
assert test([KEY_EXIT, KEY_EXIT], a, lambda: kui.screen(oops)) == ["a", "a"]
assert test([0, 0, KEY_EXIT, 0, 0, KEY_EXIT], a, lambda: kui.timer(50, oops)) == ["a"] * 3
# If no screens are left, the shell shows it
def no_error(f, error):
  try: f()
  except error: return
  raise AssertionError("no error")
no_error(lambda: test([], lambda: kui.screen(oops)), OSError)
assert kui._blocks() == 0
# Windows that were open are closed, and the message appears over 8 screens. Cancel does the same without a message.
def later(s):
  kui.timer(50, oops)
  raise ValueError("no")
kui_pc.keys = [KEY_UP, KEY_1, KEY_EXE, 0, 0] + [KEY_EXIT] * 9
for i in range(7): a()
kui.screen(shot("x"), lambda k: kui.ask("?", (str, later)) if k == KEY_UP else None)
kui.run()
assert kui_pc.keys == [] and kui._blocks() == 0, (kui_pc.keys, kui._blocks())
def cancel(k):
  if k == KEY_UP: raise kui.Cancel
assert test([KEY_UP, KEY_EXIT, KEY_EXIT], a, lambda: kui.screen(shot("x"), cancel)
  ) == ["x", "x", "a"]
assert test([], lambda: kui.screen(lambda: cancel(KEY_UP))) == []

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

# Forms. type_in() presses keys and returns the values.
def type_in(field, value, keys):
  values = {} if value is None else {"v": value}
  log.clear()
  kui.form("F", (("Label", "v", field), ("Other", "o", int)), values, log.append)
  scenes.press(keys)
  kui._draw()
  kui.back()
  assert kui._blocks() == 0
  return values["v"]

def raises(function, error=Exception):
  try: function()
  except error: return
  raise AssertionError("no error")

# The letters written on the keys
LETTERS = ("XOT LOG LN SIN COS TAN FRAC FD LEFTP RIGHTP COMMA ARROW 7 8 9 4 5 6 "
  "MUL DIV 1 2 3 ADD SUB 0")
assert type_in(str, "", "EXE " + LETTERS + " EXE") == "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
assert type_in(str, "", "EXE F5 " + LETTERS + " EXE") == "abcdefghijklmnopqrstuvwxyz"
assert type_in(str, "x", "7 8 9 4 5 6 1 2 3 0 EXE") == "7894561230"
assert log == ["v"]
assert type_in(str, "", "DOT ADD SUB MUL DIV LEFTP RIGHTP COMMA POWER EXP NEG XOT EXE"
  ) == ".+-*/(),^e-x"
assert type_in(str, "", "SHIFT MUL SHIFT DIV SHIFT ADD SHIFT SUB SHIFT DOT EXE") == "{}[]="
# ALPHA for one letter, locked, unlocked; SHIFT twice; SHIFT when it's locked
assert type_in(str, "", "ALPHA LOG LOG 1 EXE") == "B1"
assert type_in(str, "", "SHIFT ALPHA LOG LN ALPHA 1 EXE") == "BC1"
assert type_in(str, "", "ALPHA ALPHA 1 SHIFT SHIFT 2 ALPHA SHIFT MUL EXE") == "12{"
assert type_in(str, "", "EXE LOG SHIFT MUL LOG DOT EXP EXE") == 'B{B "'
# Moving, deleting and symbols
assert type_in(str, "abc", "RIGHT LEFT DEL 1 EXE") == "a1c"
assert type_in(str, "abc", "LEFT 1 SHIFT RIGHT 2 SHIFT LEFT 3 DEL DEL EXE") == "1abc2"
assert type_in(str, "abc", "DEL EXE") == ""
assert type_in(str, "\u00e8\u4e2d!", "RIGHT LEFT DEL LEFT DEL RIGHT 1 EXE") == "\u00e81!"
assert type_in(str, "", "ALPHA F6 EXE F6 LEFT EXE F6 F6 F6 EXIT EXE")[0] == "!"
SYMBOLS = "".join(c for c in map(chr, range(33, 127)) if not (c.isalpha() or c.isdigit()))
assert type_in(str, "", "1 DEL F6 EXE " + "F6 RIGHT EXE " * 31 + "EXE") == SYMBOLS
# Cancel, and leaving with the arrows
assert type_in(str, "abc", "1 2 EXIT") == "abc" and log == []
assert type_in(str, "abc", "1 DOWN") == "1"
assert type_in(str, "abc", "1 UP") == "1"
# The longest text, and one that's longer
assert type_in(str, "a" * 254, "RIGHT 1 2 3 EXE") == "a" * 254 + "1"
assert type_in(str, "a" * 256, "EXE 1") == "a" * 256
# Numbers
assert type_in(int, 5, "NEG 1 DOT EXP LOG F5 2 EXE") == -12
assert type_in(int, 5, "RIGHT 1 2 EXE") == 512
assert type_in(int, 5, "1 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 EXE") == 10 ** 23
assert type_in(int, 5, "NEG NEG EXE") == 5 and log == []
assert type_in(int, 5, "NEG NEG EXE EXIT DEL 3 EXE") == -3
assert type_in(int, 5, "DEL EXE") == 5
assert type_in(float, 1.0, "2 DOT 5 EXP NEG 3 EXE") == 2.5e-3
assert type_in(float, 1.0, "2 DOT DOT EXE") == 1.0
assert type_in(float, 1e-7, "EXE DEL DEL 6 EXE") == 1e-6 and type_in(float, 0, "1 FRAC 4 EXE") == .25
# On and off, and choices
assert type_in(bool, None, "") is False
assert type_in(bool, None, "EXE") is True and type_in(bool, True, "LEFT") is False
assert type_in(bool, False, "F1") is True and type_in(bool, True, "F2 F3") is False
abc = ("a", "b", "c")
assert type_in(abc, None, "") == "a" and type_in(abc, None, "LEFT") == "c"
assert type_in(abc, "c", "EXE") == "a" and type_in(abc, "c", "F2 F6") == "b"
assert type_in(list(abc) * 3, "x", "EXE") == "a"
# Other types, with errors from Python
def bad(s): raise ValueError("no" if s == "1" else "")
assert type_in((str, len), 0, "4 5 6 EXE") == 3
assert type_in((str, bad), 0, "1 EXE EXIT 2 EXE EXIT EXIT") == 0
def stop(s): raise KeyboardInterrupt
raises(lambda: type_in((str, stop), 0, "1 EXE"), KeyboardInterrupt)
kui.back()
# Missing values get an empty one
values = {}
kui.form("F", (("a", 1, str), ("b", 2, int), ("c", 3, float), ("d", 4, bool),
  ("e", 5, ["x"])), values)
assert values == {1: "", 2: 0, 3: 0.0, 4: False, 5: "x"}
scenes.press("EXIT")
assert kui._blocks() == 0

# The app's functions close the form, or change its fields
def end(x=None): kui.back(); a(); kui.back(); return "1"
for field, keys in ((int, "1 EXE"), (bool, "EXE"), (abc, "F2"), ((str, end), "1 EXE")):
  kui.form("F", (("L", "v", field),), {"v": 0} if field not in (abc,) else {}, end)
  scenes.press(keys)
  while kui._blocks(): kui.back()
armed = []
def closing(v):
  if armed: end()
  return "1"
for keys in ("", "EXE"):
  armed.clear()
  kui.form("F", (("L", "v", (closing, int)), ("M", "v", int)), {"v": 0})
  armed.append(1)
  if keys: scenes.press(keys)
  else: kui._draw()
  assert kui._blocks() == 0
fields = [("L", "v", int)] * 9
values = {"v": 1}
kui.form("F", fields, values, lambda k: fields.clear(), [("END", kui.back)])
scenes.press("UP 1 EXE")
kui._draw()
scenes.press("EXE UP 1")
kui._draw()
scenes.press("F1")
assert kui._blocks() == 0
fields = [("L", "v", int)] * 9
kui.form("F", fields, values)
scenes.press("UP 1")
fields.pop()
kui._draw()
scenes.press("2 EXE EXIT")
assert values == {"v": 2} and kui._blocks() == 0

# Random keys on a form and on the example
ALL = [getattr(sys.modules["gint"], k) for k in dir(sys.modules["gint"])
  if k[:4] == "KEY_" and k != "KEY_EXIT"] + [0, -1, 0x7f, 0xff]
for i in range(150):
  values = {"name": "", "long": "x", "t": 1, "many": "zzz"}
  kui.form("F", scenes.FIELDS[:4] + (("Go", print),) + scenes.FIELDS[5:], values, None)
  gc.threshold(500 if i % 2 else 20000)
  for j in range(200):
    k = random.choice(ALL)
    kui._press(KEY_EXIT if random.random() < .02 and kui._blocks() else k)
    if not kui._blocks(): break
    if j % 5 == 0: kui._draw()
  while kui._blocks(): kui.back()
gc.threshold(20000)
print("forms ok")
errors = kui._errors()

# Lists
def pick(items, keys, chosen=None, fkeys=()):
  kui.pick("L", items, chosen, fkeys)
  for k in keys.split(): scenes.press(k); kui._draw()
  i = kui.selected()
  kui.back()
  return i
for n in (1, 2, 6, 7, 8, 50):
  for items in (["x"] * n, (n, str)):
    assert pick(items, "DOWN") == 1 % n and pick(items, "UP") == n - 1
    assert pick(items, "DOWN " * n) == 0 and pick(items, "UP " * n) == 0
    assert pick(items, "RIGHT") == min(7, n - 1)
    assert pick(items, "RIGHT " * n) == n - 1 and pick(items, "UP " + "LEFT " * n) == 0
assert pick([], "DOWN UP LEFT RIGHT EXE") == 0
assert pick((-5, str), "DOWN EXE") == 0
assert pick((10 ** 7, str), "UP") == 9999998
chosen = []
pick(list("abc"), "DOWN EXE UP EXE", chosen.append)
assert chosen == [1, 0]
# Lists that change while they're open
items = list("abcdefghij")
pick(items, "UP EXE EXE EXE", lambda i: items.pop())
assert len(items) == 7
pick(items, "F1 DOWN EXE F1", None, (("X", items.clear),))
pick(["a"], "", None, (("X", kui.back),))
def closes(i): kui.back(); return "x"
kui.pick("L", (5, closes))
kui._draw()
assert kui._blocks() == 0
kui.pick("L", ["a"], closes)
scenes.press("EXE")
assert kui._blocks() == 0

# Windows: the answers
def answer(keys, f):
  kui_pc.keys = list(keys)
  r = f()
  assert kui_pc.keys == [] and kui._blocks() == 0, kui_pc.keys
  return r
yes = lambda: kui.confirm("Sure?")
assert answer([KEY_F1], yes) is True and answer([KEY_F6], yes) is False
assert answer([KEY_EXIT], yes) is False and answer([KEY_EXE, 0, -1, KEY_F1], yes) is True
assert answer([KEY_F1, KEY_EXE], lambda: kui.message(12)) is None
assert answer([KEY_LOG, KEY_EXE], lambda: kui.ask("?")) == "B"
assert answer([KEY_EXE], lambda: kui.ask("?")) == ""
assert answer([KEY_EXIT], lambda: kui.ask("?", str, "x")) is None
assert answer([KEY_1, KEY_EXE], lambda: kui.ask("?", int, 4)) == 41
assert answer([KEY_NEG, KEY_EXE, KEY_EXE, KEY_2, KEY_EXE], lambda: kui.ask("?", int)) == -2
assert answer([KEY_1, KEY_DOT, KEY_EXE], lambda: kui.ask("?", float)) == 1.0
assert answer([KEY_1, KEY_EXE], lambda: kui.ask("?", (str, len))) == 1
assert answer([KEY_F6, KEY_EXE, KEY_F6, KEY_EXIT, KEY_EXE], lambda: kui.ask("?")) == "!"
# Closed by the app's own function, which can also open other windows
assert answer([KEY_1, KEY_EXE], lambda: kui.ask("?", (str, closes))) is None
def nested(s): return int(s) if kui.confirm(s) else kui.ask("Again", (str, nested))
assert answer([KEY_1, KEY_EXE, KEY_F6, KEY_2, KEY_EXE, KEY_F1],
  lambda: kui.ask("?", (str, nested))) == 2
# From a screen: it stays, and is drawn below the window
assert test([KEY_UP, KEY_F1, KEY_EXIT], lambda: kui.screen(shot("x"),
  lambda k: log.append(kui.confirm("?")) if k == KEY_UP else None)) == ["x", "x",
  True, "x"], log
def quit(k):
  if k == KEY_EXIT: return not kui.confirm("Quit?")
kui_pc.keys = [KEY_EXIT, KEY_F6, KEY_EXIT, KEY_F1]
kui.screen(shot("x"), quit)
kui.run()
assert kui_pc.keys == [] and kui._blocks() == 0
# A form's types can use windows too
values = {"v": 1}
kui.form("F", (("V", "v", (str, nested)),), values)
kui_pc.keys = [KEY_5, KEY_EXE, KEY_F1, KEY_EXIT]
kui.run()
assert values["v"] == 5 and kui._blocks() == 0
# AC/ON leaves the window open; it can still be closed later
kui_pc.keys = [None]
raises(yes, KeyboardInterrupt)
kui_pc.keys = [KEY_F1]
kui.run()
assert kui._blocks() == 0
# Too many
for i in range(8): kui.screen(shot("x"))
kui._test(True)
for i in range(4): kui.message("x")
for f in (yes, lambda: kui.message("x"), lambda: kui.ask("x"), a): raises(f, RuntimeError)
kui._test(False)
for i in range(12): kui.back()

# Progress: at most 5 pictures each second, but always the first and the last
def work():
  for i in range(101):
    kui.progress(i, "Work")
    kui_pc.clock += 10
kui_pc.clock = 100000
kui_pc.keys = [0] * 101
before = kui_pc.shown
work()
assert 5 <= kui_pc.shown - before <= 12, kui_pc.shown - before
kui_pc.keys = [0, 0, KEY_UP, 0, KEY_EXIT]
raises(work, kui.Cancel)
assert kui_pc.keys == []
kui_pc.keys = [0, None]
raises(work, KeyboardInterrupt)
kui_pc.keys = [0] * 4
for p in (-1, 1000, 0): kui.progress(p)
kui.progress(5, "x" * 300)
assert not issubclass(kui.Cancel, KeyboardInterrupt)

gc.threshold(20000)

assert kui._errors() == errors

# The toolbox with SPICE: a run and its graphs, cancelling, and a mistake
class Plot(dict):
  xlog = False
class spice:
  drawing = 0
  def run(text, progress):
    if spice.drawing:
      # The circuit of the editor
      p = Plot({"v(a,b)": 1})
      p.sweep = {".tran": "time", ".ac": "frequency", ".dc": "sweep", ".op": ""}[text.split("\n")[-2].split(" ")[0]]
      for s in spice.signals: p[s] = p[s[0] + "db" + s[1:]] = p[s[0] + "p" + s[1:]] = [1, 2, 3] if p.sweep else 5.0
      p[p.sweep] = [1, 2, 3]
      return [p]
    assert "l1 a out 0.01\n" in text and "c1 out 0 1e-06\n" in text
    for i in range(3): progress(i, "Transient")
    if spice.fails: raise RuntimeError("no convergence")
    x = [i + 1 for i in range(9)]
    # The same order as the real one, which isn't the one in the netlist
    tr, ac = Plot({"time": x, "v(out)": x, "v(in)": x, "i(v1)": x}), Plot(
      {"frequency": x, "vdb(out)": x, "vp(out)": x})
    tr.sweep, ac.sweep, ac.xlog = "time", "frequency", True
    return ac, tr
toolbox.run("5 EXE F1 EXIT EXIT EXIT EXIT")   # a message, without it
sys.modules["spice"] = spice
graphs = " EXE LEFT EXIT DOWN EXE ADD EXIT EXIT"
for spice.fails, keys, shown_errors in ((0, "NO NO NO" + graphs, 0), (0, "EXIT", 0), (1, "NO NO NO EXE", 1)):
  toolbox.run("5 EXE F1 " + keys + " EXIT EXIT EXIT", shown_errors)
spice.drawing = 1
import tbox.shared
spice.signals = [s[1] for s in kui.netlist(tbox.shared.drawing["circuit"])[1]]
for keys in ("UP EXE EXE EXIT F1 EXIT DOWN DOWN DOWN DOWN DOWN EXE EXIT DOWN DOWN EXE EXIT EXIT", "F2 DOWN DOWN 5 EXE EXE EXE EXIT F1 EXIT UP EXE EXIT EXIT",
    "F3 UP EXE EXE EXIT F1 EXIT EXIT", "F4 DOWN EXE F1 EXIT EXIT", "DOWN 2 EXE UP EXE F1 EXIT EXIT"):
  toolbox.run("5 DOWN EXE F5 " + keys + " EXIT EXIT EXIT EXIT")
spice.drawing = 0
toolbox.clean()
del sys.modules["spice"]
print("lists and windows ok")

# An error in a program: the message has its file and line
import os
sys.path.append(os.getcwd() + "/build/pc")
with open("build/pc/kuierr.py", "w") as f: f.write("""import kui
class Mine(Exception): pass
def inner(): raise Mine("own")
def outer(i):
  if i: inner()
  [][1]
""")
import kuierr
for i, line in ((0, 6), (1, 3)):
  try: kuierr.outer(i)
  except Exception as e: file, n = kui._where(e)
  assert file.endswith("kuierr.py") and n == line, (file, n)
assert kui._where(ValueError()) is None

# Graphs
from array import array
import math
nan, inf = float("nan"), float("inf")
kui_pc.last = bytearray(396 * 224 * 2)
def picture(*args, keys="", **options):
  kui.plot(*args, **options)
  scenes.press(keys)
  kui._draw()
  kui.show()
  kui.back()
BLUE = 2 << 11 | 8 << 6 | 28

# Points are on the right pixels: with these ends, the frame is around the first
# and the last ones
def frame():
  y = 100
  left = min(x for x in range(200) if kui_pc.pixel(x, 176) == 0 and kui_pc.pixel(x, 60) == 0
    and kui_pc.pixel(x, 170) == 0)
  right = max(x for x in range(300, 396) if kui_pc.pixel(x, 60) == 0 and kui_pc.pixel(x, 170) == 0
    and kui_pc.pixel(x, 32) == 0)
  return left + 1, right - 1
def blue(x0, y0, x1, y1): return sorted((x, y) for x in range(x0, x1 + 1) for y in range(y0, y1 + 1)
  if kui_pc.pixel(x, y) == BLUE)
for log, xs, ys, ends in (("", [0, 1, 2, 4], [0, 1, 3, 4], (0, 4)),
    ("xy", [1, 10, 100, 10000], [1, 10, 1000, 10000], (1, 10000))):
  picture("P", None, [("p", (xs, ys), "", "points")], log=log, y=ends, keys="F1")
  left, right = frame()
  found = blue(left, 32, right, 176)
  for (a, b) in ((0, 0), (1, 1), (2, 3), (4, 4)):
    x, y = left + ((right - left) * a * 2 + 4) // 8, 176 - (144 * b * 2 + 4) // 8
    assert (x, y) in found, (log, a, b, x, y)
    found = [(u, v) for u, v in found if abs(u - x) > 1 or abs(v - y) > 1]
  assert found == [], found

# Dense curves: each column goes from the lowest to the highest value
random.seed(5)
for n in (3000, 20000):
  v = array("d", bytes(8 * n))
  for i in range(n): v[i] = random.random() * (1 + math.sin(i * 9 / n)) - 1
  picture("D", None, [("d", v)], y=(-1.2, 1.2), keys="F1")
  left, right = frame()
  columns = {}
  for i in range(n):
    x = left + int(i * (right - left) / (n - 1) + .5)
    y = 176 - math.floor((v[i] + 1.2) * 144 / 2.4 + .5)
    a, b = columns.get(x, (999, 0))
    columns[x] = min(a, y), max(b, y)
  for x, (a, b) in columns.items():
    assert all(kui_pc.pixel(x, y) == BLUE for y in range(a, b + 1)), (x, a, b)

# Lines to points far outside are cut, and don't touch the rest
picture("F", None, [("f", ([0, 1, 2], [0, 1e9, 0]))], y=(-1, 1), keys="F1")
left, right = frame()
assert all(x <= left + 1 or x >= right - 1 for x, y in blue(left, 32, right, 176))
kui_pc.last = None
# Zoom, move and back; the value at the cursor stays
kui.plot("Z", scenes.T, [("d", scenes.DECAY), ("p", scenes.PARABOLA)])
kui._draw()
before = kui._checksum()
scenes.press("ADD ADD ADD F1 LEFT RIGHT UP DOWN F1 SUB F2")
kui._draw()
assert kui._checksum() == before
scenes.press("DOWN")
assert kui.selected() == 1
kui.back()
# Hidden curves, but not all of them, and the window
kui_pc.keys = [KEY_F3, KEY_F2, KEY_DOWN, KEY_F2, KEY_EXIT, KEY_DOWN, KEY_F4, KEY_1, KEY_EXE, KEY_2, KEY_EXE,
  KEY_3, KEY_EXE, KEY_1, KEY_EXE, KEY_EXIT, KEY_EXIT]
kui.plot("H", (0, 5), [("a", math.sin), ("b", math.cos)])
kui.run()
assert kui_pc.keys == [] and kui._blocks() == 0

# Strange values and mistakes
ODD = [nan, inf, -inf, 0, -0.0, 1e308, -1e308, 5e-324, 1e-300, 1, -1, 1 + 1e-15, 1e200, 1e249, 3]
for i in range(1500):
  n = random.choice((0, 1, 2, 3, 10, 400))
  pool = random.choice((ODD, [5], [0], [nan], ODD[3:4] + ODD[7:13], None))
  def values(n):
    if pool: return [random.choice(pool) for _ in range(n)]
    e = 10 ** random.randrange(-200, 200)
    return [random.uniform(-e, e) for _ in range(n)]
  xs = random.choice((None, values(n), array("f", [1] * n), sorted(values(n)), (0, 1), (-1e-9, 1e9)))
  curves = [("c%d" % k, array("d", values(n)) if k % 2 else values(n), random.choice(("", "V", "dB")),
    random.choice(("line", "points", "bars"))) for k in range(random.randrange(1, 9))]
  try: kui.plot("O", xs, curves, log=random.choice(("", "x", "y", "xy")), y=random.choice((None, None,
    (0, 1), (1e-9, 1e9))))
  except ValueError: continue
  for k in range(8):
    kui._draw()
    kui._press(random.choice((KEY_F1, KEY_F2, KEY_LEFT, KEY_RIGHT, KEY_UP, KEY_DOWN, KEY_ADD, KEY_ADD, KEY_SUB)))
  kui._draw()
  while kui._blocks(): kui.back()
# Arrays that change while they're shown, and functions that close the screen
x, y = array("d", range(500)), array("d", range(500))
kui.plot("C", x, [("y", y)])
kui._draw()
for i in range(9): x.append(5000 + i); y.append(i)
scenes.press("RIGHT ADD")
kui._draw()
kui.back()
def closes(x): kui.back(); return x
kui.plot("C", (0, 1), [("c", closes)])
kui._draw()
assert kui._blocks() == 0
def wrong(x): return "a"
kui.plot("C", (0, 1), [("c", wrong)])
raises(kui._draw, TypeError)
kui.back()
for f in (lambda: kui.plot("x", None, []), lambda: kui.plot("x", None, [("a", [1])] * 9),
    lambda: kui.plot("x", [1, 2], [("a", [1])]), lambda: kui.plot("x", None, [("a", math.sin)]),
    lambda: kui.plot("x", (1, 0), [("a", math.sin)]), lambda: kui.plot("x", (0, 1), [("a", [1], "", "z")]),
    lambda: kui.plot("x", (0, 1), [("a", math.sin)], log="x"), lambda: kui.plot("x", (nan, 1), [("a", [1])]),
    lambda: kui.plot("x", (0, 1), [("a", [1])], y=(1, 1)), lambda: kui.plot("x", (0, 1), [("a", [1])], y=(nan, 1)),
    lambda: kui.plot("x", (0, 1), [("a", [1])], y=(-1, 1), log="y")):
  raises(f, ValueError)
for f in (lambda: kui.plot("x", None, [("a", ["b"])]), lambda: kui.plot(1, None, [("a", [1])]),
    lambda: kui.plot("x", None, [(1, [1])]), lambda: kui.plot("x", None, [("a", [1], 2)]),
    lambda: kui.plot("x", None, 5)):
  raises(f, TypeError)
assert kui._blocks() == 0


# Smith chart: known impedances are on the right pixels. The center is at (98, 110)
# and the radius is 71 pixels.
import cmath
def marks(color):
  p = [(x, y) for x in range(6, 191) for y in range(28, 193) if kui_pc.pixel(x, y) == color]
  assert p, "point not found"
  return (min(x for x, _ in p) + max(x for x, _ in p)) / 2, (min(y for _, y in p) + max(y for _, y in p)) / 2
kui_pc.last = b""
for kind, v, g in (("z", 0, -1), ("z", inf, 1), ("z", 50, 0), ("z", 50j, 1j), ("z", -50j, -1j), ("z", 25, -1 / 3),
    ("z", 25 + 50j, (25 + 50j - 50) / (25 + 50j + 50)), ("y", .02, 0), ("y", 0, 1), ("y", inf, -1), ("y", .02j, -1j),
    ("s", .5 - .5j, .5 - .5j), ("z", 100, 1 / 3)):
  kui.smith("S", [("P", v)], kind=kind)
  scenes.press("F1")
  kui._draw(); kui.show(); kui.back()
  g = complex(g)
  x, y = marks(BLUE)
  assert abs(x - 98 - 71.1 * g.real) <= 1.5 and abs(y - 110 + 71.1 * g.imag) <= 1.5, (kind, v, x, y)
# Polar: the outer circle has a round value
for v, top in ((1, 1), (.7, .8), (30, 30), (3j, 3), (-2.2 - 2j, 3)):
  kui.polar("P", [("P", v)])
  scenes.press("F1")
  kui._draw(); kui.show(); kui.back()
  g = complex(v) / top
  x, y = marks(BLUE)
  assert abs(x - 98 - 71.1 * g.real) <= 1.5 and abs(y - 110 + 71.1 * g.imag) <= 1.5, (v, x, y)
kui_pc.last = None

# The texts
def texts(f, *args, **options):
  kui.smith("S", [("P", args[0])], *args[1:], **options) if f == "smith" else kui.polar("P", [("P", args[0])], *args[1:])
  t = kui._info(0, 0)
  kui.back()
  return t
assert texts("smith", 25 + 50j, [1e9]) == ["f=1.0000GHz", "Z=25.00", " +j50.00 ohm", "L=7.958nH", "S=0.6202",
  "angle=82.9deg", "SWR=4.266", "RL=4.150dB"], texts("smith", 25 + 50j, [1e9])
assert texts("smith", 50 - 50j, [1e6])[3] == "C=3.183nF"
assert texts("smith", 50) == ["Z=50.00", " +j0 ohm", "S=0", "angle=0.0deg", "SWR=1.000", "RL=inf"]
assert texts("smith", inf)[0] == "Z=open" and texts("smith", 0)[-2:] == ["SWR=inf", "RL=0dB"]
assert texts("polar", 3 + 4j) == ["r=5.000", "angle=53.1deg", "re=3.000", "im=4.000"]
assert texts("polar", ([30, 60], [2, 1])) == ["r=2.000", "angle=30.0deg"]
assert [kui.si(1234), kui.si(1234, 3, "V"), kui.si(-4.7e-9, 2, "F"), kui.si(0), kui.si(nan)] == [
  "1234", "1.23kV", "-4.7nF", "0", "-"], kui.si(1234)

# Strange values, and random keys
for i in range(600):
  n = random.choice((0, 1, 2, 5, 60))
  one = lambda: random.choice((nan, inf, -inf, 0, 1, -50, 1e300, 1e-300, 50j, complex(nan, 1), complex(inf, inf),
    complex(random.uniform(-99, 200), random.uniform(-150, 150)))) if i % 3 else complex(random.random() * 200, random.random() * 200 - 100)
  curves = [("c%d" % k, [one() for _ in range(n)]) for k in range(random.randrange(1, 9))]
  if i % 2: kui.smith("S", curves, random.choice((None, range(n), [1e9] * 3)), z0=random.choice((50, 75 + 1j)),
    kind=random.choice("zys"))
  else: kui.polar("P", curves, random.choice((None, range(n))))
  for k in range(10):
    kui._draw()
    kui._press(random.choice((KEY_F1, KEY_F2, KEY_F3, KEY_F4, KEY_LEFT, KEY_RIGHT, KEY_UP, KEY_DOWN, KEY_ADD, KEY_SUB)))
  kui._draw()
  while kui._blocks(): kui.back()
for f in (lambda: kui.smith("x", []), lambda: kui.smith("x", [("a", 1)], kind="q"), lambda: kui.polar("x", [("a", 1)] * 9),
    lambda: kui.smith("x", [("a", 1, "z")]), lambda: kui.si(1, 9)):
  raises(f, ValueError)
for f in (lambda: kui.smith("x", 5), lambda: kui.smith("x", [("a", ["b"])]), lambda: kui.smith("x", [(1, 1)]),
    lambda: kui.smith(), lambda: kui.polar("x", [("a", 1)], foo=1), lambda: kui.plot(*([1] * 30))):
  raises(f, TypeError)
assert kui._blocks() == 0
print("graphs ok")

# Numbers with prefixes and calculations
E = kui.evaluate
for s, v in (("4.7k", 4700.0), ("4k7", 4700.0), ("100n", 1e-7), ("100nF", 1e-7), ("2*pi*50", 2 * math.pi * 50),
    ("sqrt(2)", math.sqrt(2)), ("-2^2", -4), ("2^-1", .5), ("2^3^2", 512), ("2^-1*3", 1.5), ("1/2pi", 1 / 2 / math.pi),
    ("2(3+4)", 14), ("(1)(2)(3)", 6), ("10-4-3", 3), ("100/10/5", 2), ("1e3k", 1e6), ("1.5e-3", .0015), ("2E3", 2000),
    ("5V", 5), ("50Hz", 50), ("3Mohm", 3e6), ("1m", .001), ("1M", 1e6), ("33P", 33e-12), ("10N", 1e-8), ("22K", 22000),
    ("3+4j", 3 + 4j), ("3+j4", 3 + 4j), ("3-4i", 3 - 4j), ("j", 1j), ("1/j50", -.02j), ("5mj", .005j), ("2e", 2 * math.e),
    ("sin(30deg)", .5), ("abs(3+4j)", 5), ("log(1000)", 3), ("ln(e)", 1), ("10^(2)", 100), ("--3", 3), ("+3", 3),
    ("2 * ( 3 )", 6), (".5", .5), ("5.", 5), ("SQRT(4)", 2), ("sqrt (4)", 2), ("sqrt(-4)", 2j), ("1.2k+j340 ohm", 1200 + 340j),
    ("exp(0)", 1), ("2sqrt(4)", 4), ("tan(45deg)", 1), ("-3k", -3000), ("1<90", 1j),
    ("5+5<180", -10), ("2*(1<90)", 2j), ("exp(pi*j)", -1), ("4k7ohm", 4700), ("pi2", 2 * math.pi), ("(3)2", 6)):
  r = E(s)
  assert abs(r - v) <= 1e-12 * (1 + abs(v)), (s, r, v)
# Exactly the same as Python reads it
for s, v in (("0.1u", 1e-7), ("4.7n", 4.7e-9), ("2.2k", 2200.0), ("6.8p", 6.8e-12), ("33.2M", 33.2e6)): assert E(s) == v, s
for s in ("", " ", "+", "1+", "*2", "(1", "1)", "()", "sin", "sin 3", "foo", "5q", "1..2", ".", "1/0", "1e999", "0^-1",
    "ln(0)", "asin(2)", "2<j", "3,4", "sin()", "1 2 +", "((((((((((", ")" * 50, "9^9^9", "4\u00e8", "10%", "sqrt(", "1kk", "1 2", "4.7k5", "(2)k", "sqrt(4)k", "1V2"):
  raises(lambda: E(s), Exception)
assert E("(" * 120 + "1" + ")" * 120) == 1 and E("-" * 250 + "1") == 1 and E("2^" * 3 + "1") == 16
assert E("5Nm", "Nm") == 5 and E("5kNm", "Nm") == 5000

for s, v in (("3root(8)", 2), ("3root(-8)", -2), ("(4)root(81)", 3), ("2root(-4)", 2j), ("2*3root(27)^2", 18)):
  assert abs(E(s) - v) < 1e-12, (s, E(s))
assert E("3root(64)") == 4 and E("10root(1024)") == 2 and abs(E("3root(1j)") - (.75 ** .5 + .5j)) < 1e-12
for s in ("0root(2)", "root(2)", "3root", "3root()"): raises(lambda: E(s), Exception)

# Random calculations, compared with Python
def expression(depth):
  k = random.randrange(8) if depth else 0
  if k < 2:
    e = random.randrange(-12, 10)
    m = "%d.%03d" % (random.randrange(1, 1000), random.randrange(1000))
    p = random.randrange(7)
    return (m + "pnumkMG"[p], "%se%d" % (m, (-12, -9, -6, -3, 3, 6, 9)[p])) if k else (m, m)
  a, b = expression(depth - 1), expression(depth - 1)
  if k == 7: return "sqrt(%s)" % a[0], "abs(%s)**.5" % a[1]
  if k == 6: return "(-%s)" % a[0], "(-%s)" % a[1]
  c = "+-*/"[k - 2]
  return "(%s%s%s)" % (a[0], c, b[0]), "(%s%s%s)" % (a[1], c, b[1])
different = 0
for i in range(4000):
  a, b = expression(4)
  try: want = eval(b)
  except (ZeroDivisionError, OverflowError): continue
  try: got = E(a)
  except ValueError: continue
  if "sqrt" in a: got, want = abs(got), abs(want)
  if abs(got - want) > 1e-9 * abs(want): different += "sqrt" not in a
assert different == 0, different
# Any text gives a number or a normal error
for i in range(20000):
  s = "".join(random.choice("0123456789.+-*/^<()  jkmunpMeE sinqrtlogabxpVFH") for _ in range(random.randrange(1, 14)))
  try: E(s)
  except (ValueError, ZeroDivisionError, OverflowError, TypeError): pass

# Texts, and back
show, read, _ = kui.number("ohm")
for v, s in ((4700, "4.7kohm"), (0, "0ohm"), (1e-9, "1nohm"), (-1234.56, "-1.235kohm"), (1e30, "1e30ohm")):
  assert show(v) == s and abs(read(s) - v) <= 1e-3 * abs(v), (v, show(v))
raises(lambda: read("3+4j"), ValueError)
assert read("(1+j)*(1-j)") == 2
for polar in (False, True):
  show, read, _ = kui.phasor("ohm", 5, polar)
  for v in (0, 1, -1, 1j, -1j, 3 + 4j, -1200 + 340j, 1e-9 - 5e-9j, 1e6 + 1j):
    assert abs(read(show(v)) - v) <= 1e-3 * abs(v), (polar, v, show(v))
assert [kui.phasor("V")[0](v) for v in (3 - 4j, 1200 + 340j, 2, -5j)] == ["3-j4 V", "1200+j340 V", "2 V", "-j5 V"]
assert kui.phasor("V", polar=True)[0](3 + 4j) == "5<53.13 V", kui.phasor("V", polar=True)[0](3 + 4j)
for i in range(3000):
  v = random.choice((1, -1)) * random.randrange(1000, 10000) * 10.0 ** random.randrange(-17, 14)
  show, read, _ = kui.number(random.choice(("V", "", "Hz", "dB")))
  assert abs(read(show(v)) - v) <= 1e-13 * abs(v), (v, show(v))

# Typing them in a form
log = []
num = kui.number("ohm")
assert type_in(num, 0, "4 DOT 7 F6 EXE") == 4700 and type_in(num, 0, "1 0 0 F5 F5 F5 EXE") == 1e-7
# F5 and F6 go through p n u m - k M G, and around
up = ["1"] + ["1" + c for c in "kMGpnum"] + ["1"]
for i, s in enumerate(up): assert type_in(num, 0, "1 " + "F6 " * i + "EXE") == E(s), s
for i, s in enumerate(up): assert type_in(num, 0, "1 " + "F5 " * (8 - i) + "EXE") == E(s), s
for keys, s in (
    # The prefix is for the whole field, wherever the cursor is
    ("2 F6 MUL 3", "6k"), ("1 FRAC F6 4", "250"), ("4 7 LEFT F6", "47k"),
    ("5 EXP 3 F6", "5M"), ("NEG 2 DOT 2 F5", "-2.2m"), ("2 F6 F5", "2"), ("1 ALPHA F6 F6", "1M"),
    # Structures
    ("1 FRAC 4", ".25"), ("FRAC 1 DOWN 4", ".25"), ("FRAC DOWN 4 UP 1", ".25"), ("1 ADD 2 FRAC 4", "1.5"),
    ("LEFTP 1 ADD 2 RIGHTP FRAC 4", ".75"), ("2 SHIFT EXP FRAC 2", "pi"), ("SIN 0 RIGHTP FRAC 4", "0"),
    ("1 FRAC 4 RIGHT MUL 8", "2"), ("3 SQUARE FRAC 2", "4.5"), ("5 EXP 3 RIGHT FRAC 2", "2500"),
    ("1 FRAC 2 RIGHT FRAC 2", ".25"), ("1 DIV 4", ".25"), ("1 DIV 2 EXP 3", "1/2000"),
    ("SHIFT SQUARE 1 6", "4"), ("SHIFT SQUARE 1 6 RIGHT ADD 1", "5"), ("3 SQUARE", "9"), ("3 SQUARE ADD 1", "10"),
    ("2 POWER 3 RIGHT ADD 1", "9"), ("2 POWER 1 FRAC 2", "sqrt(2)"), ("4 SHIFT RIGHTP", ".25"),
    ("2 POWER 3 RIGHT SQUARE", "64"), ("2 EXP 3 RIGHT SQUARE", "4e6"), ("NEG 3 SQUARE", "-9"),
    ("LEFTP 1 ADD 2 RIGHTP SQUARE SQUARE", "81"), ("SHIFT LN 2 RIGHT SQUARE", "exp(4)"),
    ("5 EXP 6", "5M"), ("5 EXP NEG 6", "5u"), ("EXP 3", "1k"), ("2 SHIFT LOG 3", "2k"), ("SHIFT LOG 3", "1k"),
    ("LEFTP 2 RIGHTP EXP 3", "2k"), ("5 EXP 1 ADD 2", "5k"), ("1 DIV 5 EXP 1 ADD 2", "1/5e3"), ("5 EXP 1 FRAC 2", "5*sqrt(10)"),
    ("SHIFT LN 1", "e"), ("2 SHIFT LN 1", "2exp(1)"), ("SHIFT EXP SHIFT LN 1", "pi*e"), ("2 SHIFT EXP", "2pi"),
    ("SHIFT EXP COS 0 RIGHTP", "pi"), ("LOG 1 0 0 RIGHTP", "2"),
    ("SHIFT SIN 1 RIGHTP MUL 2", "pi"), ("SHIFT EXP SHIFT SQUARE 4", "2pi"), ("1 FRAC 2 RIGHT 3", "1.5"),
    # Roots with an index
    ("SHIFT POWER 3 RIGHT 8", "2"), ("SHIFT LEFTP 6 4", "4"), ("SHIFT LEFTP NEG 2 7", "-3"), ("SHIFT POWER 3 DOWN 8 UP DEL 5 DOWN DEL 3 2", "2"),
    ("2 SHIFT LEFTP 8 RIGHT SQUARE", "8"), ("SHIFT POWER 1 FRAC 2 RIGHT RIGHT 3", "9"), ("SHIFT POWER 2 RIGHT 2", "sqrt(2)"),
    ("SHIFT LEFTP 8 RIGHT FRAC 4", ".5"), ("SHIFT LEFTP SHIFT LEFTP 5 1 2", "2"), ("SHIFT POWER DEL 3", "3"),
    # Constants, with F1 or OPTN
    ("OPTN EXE", "299792458"), ("2 F1 EXE", "2*299792458"), ("OPTN EXE SQUARE", "299792458^2"), ("OPTN EXIT 3", "3"),
    ("OPTN UP EXE", "101325"), ("OPTN RIGHT EXE", "1.380649e-23"), ("OPTN RIGHT LEFT DOWN EXE FRAC 2", "4.4270939094e-12"),
    ("OPTN EXE DEL 3", "3"), ("3 OPTN EXE FRAC 3", "299792458"), ("4 OPTN F1 F6", "4k"), ("SHIFT EXP OPTN EXE", "pi*299792458"),
    # DEL: into structures, and what's in the other part of a fraction stays
    ("5 FRAC DEL 7", "57"), ("FRAC DOWN 7 UP DEL", "7"), ("FRAC DEL 3", "3"), ("5 FRAC 2 RIGHT DEL DEL 4", "1.25"),
    ("5 FRAC 2 LEFT DEL DEL 6 RIGHT RIGHT", "3"), ("3 SQUARE DEL DEL 3", "27"), ("3 SQUARE DEL DEL DEL 3", "33"),
    ("SHIFT SQUARE DEL 3", "3"), ("SHIFT EXP DEL 3", "3"), ("SIN DEL DEL 3", "3"), ("5 EXP DEL 2", "52"),
    ("2 POWER 3 LEFT DEL 4", "24^3"),
    # Up and down, also from fractions inside of fractions
    ("FRAC FRAC 6 DOWN 3 DOWN 4", ".5"), ("FRAC 1 DOWN FRAC 4 DOWN 2 UP UP 0", "5"),
    ("FRAC 1 DOWN 2 UP DOWN 5", "1/25"), ("2 ALPHA FRAC", "2G"), ("1 EXP NEG 3", ".001")):
  v = type_in(num, 0, keys + " EXE")
  assert abs(v - E(s)) <= 1e-12 * abs(v), (keys, s, v)
# The unit and prefix aren't part of the text, so they can be changed in an old value
assert type_in(num, 4700, "EXE F6 EXE") == 4.7e6 and type_in(num, 4700, "EXE DEL DEL EXE") == 4000
assert type_in(num, 1e30, "EXE DEL EXE") == 1e30 and type_in(num, 1e30, "EXE LEFT DEL EXE") == 1000
assert type_in(kui.phasor("V"), 3 + 4j, "EXE F5 EXE") == .003 + .004j
assert type_in(kui.phasor("V"), 0, "1 0 SHIFT XOT 0 F6 EXE") == 10000
assert type_in(kui.number("dB"), 3, "EXE F5 F6 1 EXE") == 31
# Nothing is stored while something is missing
for keys in ("1 LEFTP", "3 SHIFT 0", "FRAC", "3 FRAC", "FRAC DOWN 3", "SHIFT SQUARE", "SHIFT POWER", "SHIFT POWER 3", "SHIFT LEFTP", "3 POWER", "5 EXP", "POWER 3", "LEFTP RIGHTP"):
  assert type_in(num, 7, keys + " EXE EXIT EXIT") == 7, keys
# 6 fractions inside of each other are the most, and the rest is ignored
assert abs(type_in(num, 0, "1 FRAC " * 9 + "2 EXE") - 1112) < 1e-9
# Long formulas
assert type_in(num, 0, "1 ADD " * 120 + "1 EXE") == 121
type_in(num, 0, "SHIFT TAN " * 200 + "EXE EXIT EXIT")
assert type_in(num, 0, "SHIFT SQUARE 1 RIGHT " * 60 + "EXE") == 1
type_in(num, 0, "LEFTP " * 100 + "1 " + "RIGHTP " * 100 + "EXE")

# Random formulas, typed with the keys, give the same as in Python
def formula(level):
  """Keys, and the same for Python"""
  keys, s = part(level)
  for i in range(random.randrange(3)):
    k, sign = random.choice((("ADD", "+"), ("SUB", "-"), ("MUL", "*"), ("DIV", "/")))
    a, b = part(level)
    keys += " " + k + " " + a
    s += sign + b
  return keys, s
def part(level):
  kind = random.randrange(8) if level else 0
  n = str(random.randrange(1, 100))
  digits = " ".join(n)
  if kind < 2: return digits, n + ".0"
  if kind == 2:
    e = random.randrange(-9, 10)
    return digits + " EXP " + ("NEG " if e < 0 else "") + str(abs(e)) + " RIGHT", "%se%d" % (n, e)
  if kind == 3: return digits + " POWER 3 RIGHT", "(%s.0**3)" % n
  a, x = formula(level - 1)
  if kind == 4: return "SHIFT SQUARE " + a + " RIGHT", "root(%s)" % x
  if kind == 5: return "LEFTP " + a + " RIGHTP SQUARE", "((%s)**2)" % x
  if kind == 6: return "SHIFT LN 1 DIV LEFTP " + a + " RIGHTP RIGHT", "cmath.exp(1/(%s))" % x
  b, y = formula(level - 1)
  return "FRAC " + a + " DOWN " + b + " RIGHT", "((%s)/(%s))" % (x, y)
import cmath
def root(x):
  # The root of a number such as -4-0j is positive
  x = complex(x)
  return cmath.sqrt(complex(x.real, x.imag or 0.0))
right = 0
z = kui.phasor()
for i in range(3000):
  keys, s = formula(3)
  try: value = eval(s)
  except (ZeroDivisionError, OverflowError, ValueError): continue
  if keys.count(" ") > 180 or not 1e-30 < abs(value) < 1e30: continue
  # Differences of numbers that are almost equal have less digits
  v = type_in(z, 0j, keys + " EXE")
  assert abs(v - value) <= 1e-6 * abs(value), (keys, s, v, value)
  right += 1
assert right > 2000, right
# Any keys, also in small steps with drawing
KEYS2 = "0 1 5 DOT FRAC FRAC POWER SQUARE SHIFT SHIFT EXP DEL DEL LEFT LEFT RIGHT RIGHT UP DOWN LEFTP RIGHTP ADD MUL NEG SIN LN LOG XOT F1 OPTN EXE F5 F6 ALPHA".split()
for i in range(1500):
  kui.form("F", (("Label", "v", num), ("Other", "o", float)), {"v": 1.0})
  kui._press(KEY_1)
  for k in range(random.randrange(120)):
    scenes.press(random.choice(KEYS2))
    if k % 4 == 0: kui._draw()
  scenes.press("EXE")
  kui._draw()
  while kui._blocks(): kui.back()
z = type_in(kui.phasor("V"), 0, "1 0 SHIFT XOT 9 0 EXE")
assert abs(z - 10j) < 1e-12
assert type_in(kui.phasor("V"), 0, "3 SUB SHIFT 0 4 EXE") == 3 - 4j
# Confirming without a change keeps all digits, and doesn't call the app
assert type_in(num, 1234.56789, "EXE EXE") == 1234.56789 and log == []
assert type_in(float, 1 / 3, "EXE EXE") == 1 / 3
kui_pc.keys = [KEY_EXE]
assert kui.ask("R?", num, 1234.56789) == 1234.56789
kui_pc.keys = [KEY_4, KEY_DOT, KEY_7, KEY_F6, KEY_EXE]
assert kui.ask("R?", num) == 4700

# The unknown follows the others, until it's typed
ohm = {"v": 10.0, "r": 5.0, "i": 0.0}
def find(k):
  if k == "i": return ohm["v"] / ohm["r"]
  if k == "v": return ohm["r"] * ohm["i"]
  raise ValueError("no")
seen = []
kui.form("O", [(k, k, num) for k in "vri"] + [("p", lambda: ohm["v"] * ohm["i"], num), ("t", "t", str)], ohm,
  seen.append, (("X", seen.clear),), find=find)
scenes.press("DOWN DOWN F1")
assert ohm["i"] == 2
scenes.press("UP 2 EXE")
assert ohm["i"] == 5 and seen == ["r"], (ohm, seen)
scenes.press("UP 0 EXE EXIT")          # divided by 0: a message, and the value stays
assert ohm["i"] == 5
scenes.press("4 EXE")
scenes.press("7 EXE UP 1 EXE")
kui._draw()
scenes.press("DOWN DOWN DOWN EXE F1")
kui._draw()
while kui._blocks(): kui.back()
# If one can't be found, the one before is still the unknown
ohm = {"v": 10.0, "r": 5.0, "i": 0.0}
kui.form("O", [(k, k, num) for k in "vri"], ohm, find=find)
scenes.press("DOWN DOWN F1 UP F1 EXIT 4 EXE")
assert ohm == {"v": 10.0, "r": 4.0, "i": 2.5}, ohm
scenes.press("EXIT")
assert kui._blocks() == 0
def ends(k): kui.back(); return 1
kui.form("O", [("a", "a", int)], {}, find=ends)
scenes.press("F1")
assert kui._blocks() == 0
raises(lambda: kui.ask("x", kui.back), TypeError)
print("numbers ok")

# Values that are kept in files
import os
FOLDER = os.getcwd() + "/build/pc/files/"
for f in ("", "sub/"):
  try: os.mkdir(FOLDER + f)
  except OSError: pass
for f, _, _ in [i[:3] for i in os.ilistdir(FOLDER)] + [i[:3] for i in os.ilistdir(FOLDER + "sub")]:
  for d in ("", "sub/"):
    try: kui.delete(FOLDER + d + f)
    except OSError: pass
try: os.rmdir(FOLDER + "gone")
except OSError: pass
T = FOLDER + "value"
for v in (None, True, False, 0, -5, 10 ** 30, 1.5, -2e-300, 1e100, "", "a'b", 'a"b', "\\n\n\r\t\x01\x7f",
    "caff\u00e8 \u4e2d \U0001f600", [], (), {}, [1], (1,), (1, 2), [[], [[]]], {"a": {"b": (1, [2])}},
    {(1, 2): None, 3: "x", None: 4}, float("inf"), -float("inf"), scenes.MISTAKES, "x" * 5000):
  kui.save(T, v)
  r = kui.load(T)
  assert r == v and type(r) == type(v), (v, r)
def store(s):
  with open(T, "w") as f: f.write(s)
for s, v in ((" [ 1 , 2 , ] ", [1, 2]), ("(1)", 1), ("((1),)", (1,)), ("{1:2,\n3:4}", {1: 2, 3: 4}),
    ("'\\u00e8\\x41'", "\u00e8A"), ("+5", 5), ("1_0", None)):
  store(s)
  assert v is None or kui.load(T) == v, s
# Damaged files, and ones with code, give the other value
for s in ("", "[", "[1", "[1 2]", "{1}", "{1:}", "{1:2", "'", "'a", "'\\", "'\\x4'", "'\\q'", "print(1)",
    "1 2", ")", "(,)", "[,]", "__import__('os')", "1+1", "[" * 17 + "]" * 17, "[" * 5000, "{[]:1}",
    "'\\UFFFFFFFF'", "nope", "-", "1e", "\0", "[1,,2]", "b'a'"):
  store(s)
  assert kui.load(T, "other") == "other", s
assert kui.load(FOLDER + "missing") is None and kui.load(FOLDER, 3) == 3
kui.save(T, [5])
for v in (print, [print], {1: {2}}, b"x", 1j): raises(lambda: kui.save(T, v), ValueError)
assert kui.load(T) == [5]
# The same value isn't written again.
import builtins
real_open, modes = builtins.open, []
def spy(path, mode="r"):
  modes.append(mode)
  return real_open(path, mode)
builtins.open = spy
for v, m in (([5], ["r"]), ([6], ["r", "w"]), ([6], ["r"])):
  modes.clear()
  kui.save(T, v)
  assert modes == m, (v, modes)
builtins.open = real_open
# Random damage never crashes
good = repr({"a": [1, -2.5, None, True], (1, 2): "caff\u00e8\n'\"\\", 3: ({}, [])})
for i in range(5000):
  s = list(good)
  for _ in range(random.randrange(1, 4)): s[random.randrange(len(s))] = random.choice("[](){}'\",:\\x1. ")
  store("".join(s[:random.randrange(len(s) + 1)]))
  kui.load(T)
kui.delete(T)
raises(lambda: kui.delete(T), OSError)
raises(lambda: kui.save("/nowhere/x", 1), OSError)

# Folders
for f in ("b.txt", "A.TXT", "c.py", "sub/d.txt", ".hidden"): kui.save(FOLDER + f, f)
assert kui.files(FOLDER) == ["sub/", "A.TXT", "b.txt", "c.py"]
assert kui.files(FOLDER, ".txt") == ["sub/", "A.TXT", "b.txt"]
assert kui.files(FOLDER, (".py", ".TXT")) == ["sub/", "A.TXT", "b.txt", "c.py"]
raises(lambda: kui.files(FOLDER + "missing"), OSError)
choose = lambda: kui.choose_file(FOLDER[:-1], ".txt")
assert answer([KEY_EXIT], choose) is None
assert answer([KEY_DOWN, KEY_DOWN, KEY_EXE], choose) == FOLDER + "A.TXT"
assert answer([KEY_DOWN, KEY_EXE, KEY_DOWN, KEY_EXE], choose) == FOLDER + "sub/d.txt"
assert answer([KEY_DOWN, KEY_EXE, KEY_EXE, KEY_UP, KEY_EXE], choose) == FOLDER + "b.txt"
assert answer([KEY_EXE] * 30 + [KEY_LEFT, KEY_EXIT], lambda: kui.choose_file(FOLDER)) is None
for a in (("x",), (1,), ("/nowhere",)): raises(lambda: kui.choose_file(*a))
# A folder that disappears looks empty
os.mkdir(FOLDER + "gone")
class Keys:
  left = [KEY_DOWN, KEY_EXE, KEY_EXE, KEY_EXIT]
  def pop(self, i):
    if len(self.left) == 3: os.rmdir(FOLDER + "gone")
    return self.left.pop(i)
kui_pc.keys = Keys()
assert choose() is None and Keys.left == [] and kui._blocks() == 0
# A new file: adds the ending, asks before replacing, and refuses some letters
new = lambda n, e=".txt": lambda: kui.new_file("Name?", FOLDER + n, e)
assert answer([KEY_LOG, KEY_EXE], new("")) == FOLDER + "B.txt"
assert answer([KEY_EXE], new("n.TXT")) == FOLDER + "n.TXT"
assert answer([KEY_EXIT], new("n")) is None and answer([KEY_EXE], lambda: kui.new_file("?")) is None
assert answer([KEY_EXE, KEY_F1], new("b")) == FOLDER + "b.txt"
assert answer([KEY_EXE, KEY_F6, KEY_LOG, KEY_EXE], new("b")) == FOLDER + "bB.txt"
assert answer([KEY_EXE, KEY_EXIT, KEY_DEL, KEY_EXE], new("z?")) == FOLDER + "z.txt"

# Names without a folder are in the program's folder, whoever imports it
with open(FOLDER + "sub/prog.py", "w") as f: f.write("""import kui
def save(v): kui.save("here", v)
def load(): return kui.load("here")
def files(): return kui.files(), kui.files("", ".TXT"), kui.files("../sub") == kui.files()
def delete(): kui.delete("here")
def new(n): return kui.new_file("?", n, ".txt")
def choose(): return kui.choose_file("", ".txt")
""")
sys.path.append(FOLDER + "sub")
import prog
prog.save(7)
assert prog.load() == 7 and kui.load(FOLDER + "sub/here") == 7
assert prog.files() == (["d.txt", "here", "prog.py"], ["d.txt"], True)
prog.delete()
assert prog.load() is None
assert answer([KEY_EXE], lambda: prog.new("n")) == FOLDER + "sub/n.txt"
assert answer([KEY_EXE], lambda: prog.new("/x/n")) == "/x/n.txt"
assert answer([KEY_EXE, KEY_F1], lambda: prog.new("d")) == FOLDER + "sub/d.txt"
assert answer([KEY_DOWN, KEY_EXE], prog.choose) == FOLDER + "sub/d.txt"
# How PythonExtra+ writes it, a program in the top folder, and the shell
for file, folder in (("build/x.py", "/build/"), ("/x.py", "/"), ("x.py", "/"), (None, "/"),
    ("//a//b//x.py", "/a//b/")):
  if file: prog.__file__ = file
  else: del prog.__file__
  assert answer([KEY_EXE], lambda: prog.new("n")) == folder + "n.txt", file
kui.delete(FOLDER + "sub/prog.py")

# Sketch: paint, save, clear, open, change the color, and the settings are kept
EXAMPLES = os.getcwd() + "/examples/"
toolbox.clean()
toolbox.run("8 EXE RIGHT EXE F2 LOG EXE EXIT F4 F1 F1 DOWN EXE F3 DOWN DOWN EXE EXE EXIT EXIT")
assert toolbox.module("sketch").picture == {(5, 5): 0, (6, 5): 2} and kui.load(EXAMPLES + "tbox/B.pic") == {(5, 5): 0, (6, 5): 0}
toolbox.clean()
toolbox.run("B EXE LOG EXE 9 9 EXE F2 DOWN 7 5 EXE F2 EXIT 9 F1 1 EXE EXIT EXIT")
saved = {"settings": {"name": "B", "digits": 8, "complex": "Angle", "z0": 75.0, "grid": False}, "notes": ["U"]}
saved["drawing"] = toolbox.module("shared").drawing
saved["simulation"] = toolbox.module("shared").simulation
assert kui.load(EXAMPLES + "toolbox.set") == saved, kui.load(EXAMPLES + "toolbox.set")
toolbox.run("9 EXE EXIT F2 2 EXE F3 F1 EXIT B UP EXE F1 EXIT EXIT")
assert toolbox.module("shared").state() == {"settings": toolbox.module("shared").DEFAULTS, "notes": [], "drawing": saved["drawing"], "simulation": saved["simulation"]}
# AC/ON also keeps them, and damaged files are ignored
raises(lambda: toolbox.run("9 F1 5 EXE", 0, [None]), KeyboardInterrupt)
while kui._blocks(): kui.back()
assert kui.load(EXAMPLES + "toolbox.set")["notes"] == ["Q"]
kui.save(EXAMPLES + "toolbox.set", 5)
toolbox.run("EXIT")
toolbox.clean()
print("files ok")

# Every tool, and then random keys in each of them
for keys in toolbox.TOOLS: toolbox.run(keys)
toolbox.clean()
toolbox.run("1 DOWN 2 F6 EXE EXIT EXIT")
v = toolbox.module("filters").values
assert v["r"] == 2000 and abs(v["f"] * 2 * math.pi * 2000 * v["c"] - 1) < 1e-12
toolbox.run("1 DOWN F1 DOWN 2 DOT 2 F5 F5 F5 EXE 1 0 F6 EXE F2 EXIT EXIT EXIT")
v = toolbox.module("filters").values
assert v["c"] == 2.2e-9 and v["f"] == 10000 and abs(v["r"] - 7234.3156) < 1e-3, v
assert toolbox.module("shared").notes == ["Low-pass: R=7.234kohm C=2.2nF f=10kHz"], toolbox.module("shared").notes
toolbox.run("3 F2 EXIT EXIT EXIT")
line = toolbox.module("line")
z, l = line.values["load"], math.tan(math.pi / 4)   # 45 degrees
assert abs(line.impedance() - 50 * (z + 50j * l) / (50 + 1j * z * l)) < 1e-9
toolbox.clean()
# Each value of the solver is the one that the others give, also at the start
for name, _, items in toolbox.module("solver", "2").EQUATIONS:
  v = {key: start for key, _, _, start, _ in items}
  for i in range(20):
    for key, _, _, start, function in items:
      r = function(v)
      assert abs(r - v[key]) <= (1e-5 if i == 0 else 1e-9) * abs(r), (name, key, r, v[key])
    for key, _, _, start, _ in items: v[key] = start * random.uniform(.1, 10)
    v[items[-1][0]] = items[-1][4](v)
errors = kui._errors()
for tool in "1 2 3 4 5 6 7 8 9 A B".split():
  for i in range(40):
    gc.threshold(2000 if i % 4 == 0 else 50000)
    toolbox.random_keys(toolbox.codes(tool) + [random.choice(ALL + [0, 0, 0, KEY_EXE, KEY_DOWN, KEY_F1, KEY_F2, KEY_ADD])
      for _ in range(200)] + [None])
    for m in ("filters", "line", "antenna", "solver"): sys.modules.pop("tbox." + m, None)
gc.threshold(20000)
toolbox.clean()

# In a folder that isn't in the path, like when it's opened with the file browser
def copy(name, to):
  with open(EXAMPLES + name) as f: text = f.read()
  with open(to + "/" + name, "w") as f: f.write(text)
BUILD = os.getcwd() + "/build/pc/"
for d in ("APPS", "APPS/tbox"):
  try: os.mkdir(BUILD + d)
  except OSError: pass
for f in ["toolbox.py"] + ["tbox/" + f for f in kui.files(EXAMPLES + "tbox", ".py") if f[-1] != "/"]: copy(f, BUILD + "APPS")
path = sys.path[:]
for m in list(sys.modules):
  if m.startswith("tbox") or m == "toolbox": sys.modules.pop(m)
sys.path[:] = [BUILD[:-1]]
before = kui._errors()
kui_pc.keys = toolbox.codes("9 F1 1 EXE EXIT 2 EXIT 8 EXIT EXIT")
__import__("APPS.toolbox")
sys.path[:] = path
assert kui_pc.keys == [] and kui._errors() == before
assert sys.modules["tbox.notes"].__file__.startswith(BUILD + "APPS/"), sys.modules["tbox.notes"].__file__
assert kui.load(BUILD + "APPS/toolbox.set")["notes"][-1] == "U"
print("toolbox ok")

# The programs in the README and the manual
def programs(path):
  with open(path) as f: return [p.split("```")[0] for p in f.read().split("```python\n")[1:]]
manual = programs(EXAMPLES + "../docs/manual.md")
readme = programs(EXAMPLES + "../README.md")
for code, keys, shown_errors in (
    (readme[0], [KEY_1, KEY_F6, KEY_EXE, KEY_EXIT], 0),
    (manual[0], [KEY_UP, KEY_EXIT], 0),
    (manual[1], [KEY_UP, KEY_EXE, KEY_LEFT, KEY_EXIT, KEY_UP, KEY_UP, KEY_2, KEY_F6, KEY_EXE, KEY_EXIT], 0),
    (manual[2], [KEY_F1, KEY_5, KEY_EXE, KEY_2, KEY_EXE, KEY_F1, KEY_5, KEY_EXE, KEY_0, KEY_EXE,
      KEY_EXIT, KEY_F2, KEY_F1, KEY_EXIT], 0)):
  errors = kui._errors()
  kui_pc.keys = keys
  exec(code, {"__name__": "app"})
  assert kui_pc.keys == [] and kui._blocks() == 0, (code, kui_pc.keys)
  assert kui._errors() - errors == shown_errors, code
print("manual ok")

# Tables. edit() presses keys and returns the rows.
log = []
def edit(rows, keys, *args, **kw):
  log.clear()
  kui.table("T", rows, *args, **kw)
  for k in keys.split(): scenes.press(k); kui._draw()
  place = kui.selected()
  while kui._blocks(): kui.back()
  return rows, place
told = lambda r, c: log.append((r, c))
M = lambda: [[1.0, 2.0], [3.0, 4.0]]
assert edit(M(), "5 EXE 6 EXE 7 EXE 8 EXE", None, float, told) == ([[5, 6], [7, 8]], (1, 1)) and log == [(0, 0), (0, 1), (1, 0), (1, 1)]
assert edit(M(), "5 DOWN RIGHT 6 UP 7 UP", None, float) == ([[5, 7], [3, 6]], (0, 1))
assert edit(M(), "EXE EXE", None, float, told) == (M(), (0, 1)) and log == []
assert edit(M(), "5 EXIT UP LEFT EXE DEL DEL DEL 9 EXE", None, float)[0] == [[9, 2], [3, 4]]
assert edit(M(), "1 FRAC 4 DOWN SHIFT SQUARE 9 EXE", None, float)[0] == [[.25, 2], [3, 4]]
assert edit(M(), "7 LEFTP EXE EXIT EXIT RIGHT 5 EXE", None, float)[0] == [[1, 5], [3, 4]]
assert edit(M(), "5 EXE F1 F2") == (M(), (0, 0))      # can't be changed
assert edit(M(), "2 DOT 2 F6 EXE", None, kui.number("ohm"))[0] == [[2200, 2], [3, 4]]
assert edit(M(), "2 SHIFT XOT 9 0 EXE", None, kui.phasor())[0][0][0].imag == 2
# Rows and columns: F1 deletes, F2 inserts before and F3 adds after
assert edit(M(), "F1 F1", None, float, told, resize=True) == ([[3, 4]], (0, 0)) and log == [(None, None)]
assert edit(M(), "F1 F1 F1 F1 EXIT F2 F1 F1 F1", None, float, resize=True)[0] == [[4]]
assert edit(M(), "F1 F2 EXIT F2 F3 F3", None, float, resize=True) == ([[0, 0, 0, 0], [1, 0, 0, 2], [3, 0, 0, 4]], (0, 2))
assert edit(M(), "F1 DOWN F3 5 EXE EXIT 6 EXE", None, float, resize=True)[0] == [[1, 2], [3, 4], [5, 6]]
assert edit([], "F1 F3 F2 EXIT EXE LOG EXE EXE", (("a", str), ("b", bool), ("c", ("x", "y"))), resize=True)[0] == [["B", True, "x"], ["", False, "x"]]
assert edit([["", False, "x"]], "RIGHT RIGHT EXE", (("a", str), ("b", bool), ("c", ("x", "y"))))[0] == [["", False, "y"]]
assert edit([[]], "RIGHT 5 EXE", (("a", int), ("b", int), "c"))[0] == [[None, 5]]
assert edit([(1, 2)], "RIGHT", ("a", "b"))[1] == (0, 1)
pressed = []
edit(M(), "F1", None, float, fkeys=((("A", lambda: pressed.append(kui.selected()))), None, ("B", kui.back)))
assert pressed == [(0, 0)]
# A changed value can close the table
kui.table("T", M(), None, float, lambda r, c: kui.back())
scenes.press("5 EXE")
assert kui._blocks() == 0
kui.table("T", M(), None, (lambda v: str(v), lambda s: kui.back()), None)
scenes.press("5 EXE")
assert kui._blocks() == 0
for bad in (lambda: kui.table("T", 5), lambda: kui.table("T", [5]), lambda: kui.table(5, []), lambda: kui.table("T", [[1]], [5]),
    lambda: kui.table("T", [[1]], [("a",)]), lambda: kui.table("T", [[1]], None, 5), lambda: kui.table("T", [[1]], None, ())):
  raises(bad)
assert kui._blocks() == 0
errors = kui._errors()
TYPES = (float, int, str, bool, ("a", "b"), kui.number("V"), kui.phasor("ohm"), None)
for i in range(400):
  gc.threshold(2000 if i % 4 == 0 else 50000)
  m = random.randrange(1, 9)
  rows = [[None] * m for _ in range(random.randrange(12))]
  columns = random.choice((None, [("x" * random.randrange(25), random.choice(TYPES), random.randrange(50)) for _ in range(m)]))
  kui_pc.keys = [random.choice(ALL + [KEY_EXE, KEY_F1, KEY_F2, KEY_F3, KEY_RIGHT, KEY_DOWN]) for _ in range(150)] + [None]
  kui.table("T", rows, columns, random.choice(TYPES), told, resize=random.random() < .7, width=random.randrange(50))
  try: kui.run()
  except KeyboardInterrupt: pass
  while kui._blocks(): kui.back()
gc.threshold(20000)
print("tables ok")

# Circuits
def change(keys, values, text=scenes.RLC):
  log.clear()
  kui.schematic("C", text, values, log.append, (("X", kui.back),))
  for k in keys.split(): scenes.press(k); kui._draw()
  while kui._blocks(): kui.back()
  return values
c = {"R1": 100, "C1": 1e-6}
assert change("5 F6 EXE", dict(c)) == {"R1": 5000, "C1": 1e-6} and log == ["R1"]
assert change("RIGHT 1 FRAC 2 EXE", dict(c)) == {"R1": 100, "C1": .5} and log == ["C1"]
assert change("RIGHT LEFT 7 EXIT EXE EXE", dict(c)) == c and log == []
assert change("EXE DEL EXE LEFT UP DOWN", dict(c))["R1"] == 10
assert change("1 LEFTP EXE EXIT EXIT", dict(c)) == c
assert change("5 EXE LEFT RIGHT", {}) == {} and change("5 EXE", {"X": 1}) == {"X": 1}
assert kui.circuit(0, 0, "") == (1, 1) and kui.circuit(0, 0, "# x\n\nwire 0,0 3,0") == (50, 2)
def mistake(text):
  try: kui.circuit(0, 0, text)
  except ValueError as e: return str(e)
for text, message in (("R1", "line 1: a position is missing, such as 3,1"), ("\nX1 1,1", "line 2: unknown part"), ("wire 1,1", "line 1: a position is missing, such as 3,1"),
    ("wire 1,1 2,2", "line 1: wires can't be diagonal"), ("R1 1,1\n" * 70, "line 65: too many parts"), ("wire 1,1 1,2 1,1 1,2\n" * 50, "line 43: too many wires")):
  assert mistake(text) == message, (text[:20], mistake(text))
for bad in (lambda: kui.schematic("x", "R1"), lambda: kui.schematic(5, ""), lambda: kui.schematic("x", 5), lambda: kui.schematic("x", "R1 1,1", {"R1": "a"}),
    lambda: kui.schematic("x", "R1 1,1", 5), lambda: kui.circuit(0, 0, "", 0, 5)): raises(bad)
kui.schematic("C", scenes.RLC, dict(c), lambda k: kui.back())
scenes.press("5 EXE")
assert kui._blocks() == 0
print("circuits ok")

# The editor: keys, and the lines that they make
def drawn(keys, text=None, **kw):
  log.clear()
  v = {} if text is None else {"circuit": text}
  kui.circuit_editor("E", v, **kw)
  for k in keys.split(): scenes.press(k); kui._draw()
  while kui._blocks(): kui.back()
  return v["circuit"].strip().split("\n")
R = "R1 2,2 right"
TEXT = "F1 DOWN DOWN DOWN RIGHT RIGHT EXE EXE "
for keys, lines in (("", [""]), ("EXE EXE EXE EXE", [R]), ("EXE EXIT EXIT", None), ("F1 EXE F1 F1 EXE 4 DOT 7 F6 EXE", ["R1 2,2 left 4.7k"]),
    ("EXE EXE EXE EXE F1 EXE EXE EXE", [R, "R2 4,2 right"]),                    # the next one starts at the end
    ("EXE EXE EXE EXE F1 EXE EXE EXE F6 F4", [R]), ("EXE EXE EXE EXE F6 F5", [""]), ("EXE EXE EXE 1 EXE F6 F5", [R]), ("EXE EXE EXE EXE DEL F6 F5", [R]),
    ("EXE EXE EXE EXIT", [R]), ("EXE EXIT", [""]), ("EXE RIGHT EXE EXE 1 0 F5 F5 F5 EXE", ["L1 2,2 right 10nH"]),
    ("EXE EXE EXE EXE F6 F1 F1 F2 F1 F2", [R]), ("EXE EXE EXE EXE F6 F1 F2", [R + " box flip"]), ("EXE EXE EXE EXE F4", ["R1 2,2 down"]),
    ("EXE EXE EXE EXE F6 F3 UP EXE 7 EXE EXIT", ["R17 2,2 right"]), ("EXE EXE EXE EXE F6 F3 UP EXE DEL DEL LOG EXE EXIT EXIT", [R]),
    ("EXE EXE EXE EXE F3 DOWN DOWN RIGHT EXE", ["R1 3,4 right"]), ("EXE EXE EXE EXE F3 DOWN EXIT", [R]),
    ("F2 RIGHT RIGHT DOWN EXE EXE", ["wire 2,2 4,2 4,3"]), ("F2 DOWN RIGHT RIGHT EXE EXIT", ["wire 2,2 2,3 4,3"]), ("F2 EXE", [""]), ("F2 RIGHT F2", [""]),
    ("F2 RIGHT EXE DOWN EXE EXE", ["wire 2,2 3,2", "wire 3,2 3,3"]), ("F2 RIGHT RIGHT DOWN EXE EXE DEL", ["wire 2,2 4,2"]),
    ("F2 RIGHT RIGHT DOWN EXE EXE UP LEFT DEL", ["wire 4,2 4,3"]),
    (TEXT + "EXE", [""]), (TEXT + "EXIT", [""]), (TEXT + "LOG EXE", ["text 2,2 B"]), ("F1 DOWN DOWN DOWN RIGHT EXE EXE LOG EXE", ["node 2,2 B"]),
    ("F1 LEFT EXE EXE", ["S1 2,2 right closed"]), ("F1 LEFT LEFT EXE EXE 2 EXE", ["T1 2,2 right 2"]), ("F1 DOWN DOWN DOWN EXE EXE 5 EXE", ["vcc 2,2 5V"]),
    ("F1 DOWN DOWN LEFT EXE EXE", ["gnd 2,2"]), ("F1 DOWN DOWN RIGHT EXE EXE", ["Q1 2,2 right pnp"]), ("F1 DOWN DOWN RIGHT RIGHT EXE EXE", ["M1 2,2 right"]),
    ("F1 UP RIGHT EXE EXE", ["J1 2,2 right pjf"]), ("F1 DOWN EXE EXE F1 RIGHT RIGHT EXE EXE 5 EXE", ["D1 2,2 right", "D2 4,2 right zener 5V"]),
    ("EXE EXE EXE 1 EXE 5 F6 EXE", ["R1 2,2 right 5k"]), ("EXE EXE EXE 1 EXE 5 EXIT", [R + " 1"]),
    # Parameters
    ("F1 DOWN DOWN EXE EXE EXE DOWN DOWN 2 5 0 EXE EXIT", ["Q1 2,2 right bf=250"]), ("F1 DOWN DOWN EXE EXE EXE DOWN DOWN 2 5 0 EXE UP 1 0 0 EXE EXIT", ["Q1 2,2 right"]),
    ("F1 DOWN DOWN EXE EXE EXE DOWN DOWN 2 EXE UP UP F2 UP EXE 5 EXE EXIT", ["Q1 2,2 right pnp 5 bf=2"]), ("F1 DOWN DOWN EXE EXE EXE EXE 5 EXE EXIT F6 F5", ["Q1 2,2 right"]),
    ("F1 RIGHT RIGHT RIGHT EXE EXE 5 EXE EXE DOWN F2 DOWN DOWN 1 F6 EXE EXIT", ["V1 2,2 right ac 5V freq=1000"]),
    # Parameters of another type are left out, unless it's chosen again
    ("F1 RIGHT RIGHT RIGHT EXE EXE 5 EXE EXE DOWN F2 DOWN DOWN 1 F6 EXE UP UP UP F1 EXIT", ["V1 2,2 right 5V"]),
    ("F1 RIGHT RIGHT RIGHT EXE EXE 5 EXE EXE DOWN F2 DOWN DOWN 1 F6 EXE UP UP UP F1 F2 EXIT", ["V1 2,2 right ac 5V freq=1000"]),
    ("F1 RIGHT RIGHT RIGHT EXE EXE 5 EXE EXE 7 EXE EXIT F6 F5", ["V1 2,2 right 5V"])):
  if lines: assert drawn(keys) == lines, (keys, drawn(keys))
# The RLC circuit, only with keys
assert drawn("F1 RIGHT RIGHT RIGHT EXE F1 F3 F3 EXE 5 EXE UP UP F2 RIGHT EXE EXE "
  "EXE LEFT LEFT LEFT EXE EXE 1 0 0 EXE F2 RIGHT EXE EXE F1 RIGHT EXE EXE 1 0 F5 EXE F2 RIGHT RIGHT EXE EXE "
  "EXE RIGHT EXE F1 EXE 1 F5 F5 EXE F2 LEFT LEFT LEFT LEFT LEFT LEFT LEFT LEFT EXE "
  "RIGHT RIGHT RIGHT F1 DOWN RIGHT RIGHT EXE EXE") == ["V1 2,2 down pulse 5V", "R1 3,2 right 100", "L1 6,2 right 10mH", "C1 10,2 down 1uF", "gnd 5,4",
  "wire 2,2 3,2", "wire 5,2 6,2", "wire 8,2 10,2", "wire 10,4 2,4"]
assert drawn("", scenes.RLC) == scenes.RLC.split("\n") and drawn("DOWN", "# x\n\nr1 1,1\n") == ["# x", "", "r1 1,1"]
assert drawn("F4", "# x\n\nr1 1,1\n") == ["r1 1,1 down"]
drawn("F4 F6 F5 F5", "R1 1,1", changed=lambda: log.append(1)); assert log == [1, 1]
drawn("F5", "R1 1,1", fkey=("RUN", lambda: log.append(5))); assert log == [5]
drawn("F4 " * 40 + "F6 " + "F5 " * 50, "R1 1,1")
for bad in (lambda: kui.circuit_editor("E", 5), lambda: kui.circuit_editor("E", {"circuit": "x"}), lambda: kui.circuit_editor(5, {}),
    lambda: kui.circuit_editor("E", {}, fkey=5), lambda: kui.circuit_editor("E", {"a": 5}, "a")): raises(bad)
kui.circuit_editor("E", {"circuit": "R1 1,1"}, changed=kui.back)
scenes.press("F4")
assert kui._blocks() == 0
kui.circuit_editor("E", {}, changed=kui.back)
scenes.press("EXE EXE EXE")
assert kui._blocks() == 0
errors = kui._errors()
for i in range(250):
  gc.threshold(2000 if i % 4 == 0 else 50000)
  v = {"circuit": random.choice(("", scenes.RLC, scenes.AMPLIFIER, scenes.PARTS))}
  kui_pc.keys = [random.choice(ALL + [KEY_EXE] * 5 + [KEY_F1, KEY_F2, KEY_F3, KEY_F4, KEY_F6, KEY_RIGHT, KEY_DOWN, KEY_LEFT, KEY_UP] * 3) for _ in range(250)] + [None]
  kui.circuit_editor("E", v)
  try: kui.run()
  except KeyboardInterrupt: pass
  while kui._blocks(): kui.back()
  kui.circuit(0, 0, v["circuit"])
gc.threshold(20000)
assert kui._errors() == errors
# Values and names that aren't possible give a message
for keys in ("EXE UP EXE DEL EXE", "EXE UP EXE 7 7 7 7 7 7 EXE", "EXE UP EXE DEL DEL 7 EXE"):
  assert drawn(keys, "R1 1,1 right\nR 5,1")[0] == "R1 1,1 right", keys
assert drawn("EXE UP EXE DEL 2 EXIT EXIT", "Q1 1,1 right vaf=50 xtb=1.5")[0] == "Q1 1,1 right vaf=50 xtb=1.5"
assert drawn("EXE DOWN F2 EXIT", "Q1 1,1 right BC547 vaf=50 xtb=1.5")[0] == "Q1 1,1 right pnp BC547 vaf=50 xtb=1.5"
print("editor ok")

# Circuits for SPICE
def lines(text, analyses=""): return kui.netlist(text, analyses)[0].split("\n")
netlist, signals = kui.netlist(scenes.AMPLIFIER, ".op\n.tran 1m 2m")
assert netlist == """* kui
v1 1 0 dc 0 ac 1 sin( 0 1 50 )
v_c1 1 i_c1 0
c1 i_c1 2 1e-05
v_supply1 12v 0 12
r1 12v 2 47000
r2 2 0 10000
r3 12v out 3900
v_q1 out i_q1 0
q1 i_q1 2 3 m_q1
r4 3 0 1000
.model m_q1 npn( bf=100 is=1e-14)
.op
.tran 1m 2m
.end""", netlist
assert signals[0] == ("out", "v(out)", "V", 1, (9, 3)) and [s[0] for s in signals] == ["out", "V1 C1", "C1 R1", "12V", "Q1 R4", "V1", "C1", "R1", "R2", "R3", "Q1", "R4"]
G = "\ngnd 0,0"
for text, parts in (("M1 0,0 right" + G, ["v_m1 1 i_m1 0", "m1 i_m1 0 2 2 m_m1 w=0.0001 l=1e-06", "r_1 1 0 1e+12", ".model m_m1 nmos(level=1 kp=0.0002 vto=1)"]),
    ("M1 0,0 right pmos lambda=.1" + G, ["v_m1 2 i_m1 0", "m1 i_m1 0 1 1 m_m1 w=0.0001 l=1e-06", ".model m_m1 pmos(level=1 kp=0.0002 lambda=0.1 vto=-1)"]),
    ("J1 0,0 right" + G, ["j1 i_j1 0 2 m_j1", ".model m_j1 njf( beta=0.001 vto=-2)"]), ("D1 0,0 right zener 5.1V tt=2n" + G, [".model m_d1 d( bv=5.1 is=1e-14 n=1 tt=2e-09)"]),
    ("D1 0,0 right led vf=3" + G, ["v_d1 0 i_d1 0", "d1 i_d1 1 m_d1"]), ("S1 0,0 right" + G, ["r_s1 0 1 1e+15"]), ("S1 0,0 right closed" + G, ["r_s1 0 1 0.001"]),
    ("S1 0,0 right t=1m" + G, ["s1 0 1 x_s1 0 m_s1", "v_s1 x_s1 0 pulse( 0 1 0.001 1e-06 1e-06 )"]), ("T1 0,0 right 10:1" + G, ["l1_t1 0 1 1", "l2_t1 2 3 0.01", "k_t1 l1_t1 l2_t1 0.999"]),
    ("V1 0,0 right 1V\nL1 0,0 right 1mH" + G, ["r_l1 0 i_l1 0.001", "l1 i_l1 1 0.001"]), ("L1 0,0 right 1mH ic=2" + G, ["l1 0 1 0.001 ic=2", ".tran 1m 1 uic"]),
    ("I1 0,0 right ac 1mA" + G, ["i1 0 1 dc 0 ac 1 sin( 0 0.001 50 )"]), ("V1 0,0 right pulse 5V low=1" + G, ["v1 0 1 dc 1 ac 1 pulse( 1 5 0 1e-06 1e-06 0.001 0.002 )"]),
    ("U1 0,0 right" + G, ["b_u1 0 x_u1 i=0.1*(v(1)-v(0))-10*uramp(v(x_u1)-(12))+10*uramp((-12)-v(x_u1))", "e_u1 2 0 x_u1 0 1"]),
    # Wires that cross aren't connected, and labels are
    ("R1 0,0 right 1\nwire 2,0 5,0\nwire 3,-2 3,2\nR2 5,0 right 1\nR3 3,2 right 1" + G, ["r2 1 2 1", "r3 3 4 1"]),
    ("R1 0,0 right 1\nnode 2,0 a\nnode 5,5 a\nR2 5,5 right 1\nvcc 7,5 5V\nvcc 9,9 5V\nR3 9,9 right 1" + G, ["r2 a 5v 1", "r3 5v 1 1", "v_supply1 5v 0 5"]),
    ("R1 0,0 right 1\nwire 2,0 4,0 4,3\nR2 4,3 right 1\nR3 3,0 up 1" + G, ["r2 1 2 1", "r3 1 3 1"])):
  got = lines(text, ".tran 1m 1")
  for p in parts: assert p in got, (p, got)
assert "r_3 3 0 1e+12" in lines("T1 0,0 right 1\nV1 0,0 down 1V" + G)
for text, message in (("R1 0,0 right 1", "The circuit needs a ground"), ("R1 0,0 right" + G, "R1 has no value"), ("C1 0,0 right 0" + G, "C1 must be more than 0"), ("R1 0,0 right 1x" + G, "R1: Unknown: x"),
    ("R1 0,0 right 1\nr1 0,0 right 1" + G, "There are two parts r1"), ("R1 0,0 right 1 a=2" + G, "R1 has no parameter a"), ("vcc 1,1" + G, "The supply has no value"), ("T1 0,0 right 1:0" + G, "T1 has an impossible value"),
    ("T1 0,0 right" + G, "T1 needs a ratio such as 10:1"), ("Q1 0,0 right a=1 b" + G, "Mistake at b"), ("R? 0,0 right 1" + G, "Only letters and digits in R?"), ("U1 0,0 right max=-20" + G, "U1 has impossible limits"),
    ("X1 1,1", "line 1: unknown part"), ("Q1 0,0 right " + "a=1 " * 30, "line 1: too many parameters")):
  try: kui.netlist(text)
  except ValueError as e: assert str(e) == message, (text, str(e))
  else: assert 0, text
print("netlist ok")

# Matrices in forms
v = {"a": [[1.0, 2.0], [3.0, 4.0]], "e": []}
seen = []
def find(k): return sum([sum(r) for r in v["a"]])
def fields(keys):
  seen.clear()
  kui.form("F", (("A", "a", [float]), ("New", "n", [int]), ("Empty", "e", [float]), ("S", "s", float),
    ("T", lambda: kui.mat_transpose(v["a"]), [float]), ("Bad", lambda: 5, [float]), ("None", kui.selected, [float])), v, seen.append, find=find)
  for k in keys.split(): scenes.press(k); kui._draw()
  while kui._blocks(): kui.back()
fields("EXE 5 EXE EXIT")
assert v["a"] == [[5, 2], [3, 4]] and v["n"] == [[0, 0], [0, 0]] and seen == ["a"]
fields("UP UP UP UP F1 UP UP UP EXE 6 EXE F1 F1 EXIT EXIT")
assert v["a"] == [[3, 4]] and v["s"] == 7 and seen == ["a", "a"], (v, seen)
fields("DOWN EXE 7 EXE EXIT DOWN EXE 8 EXE EXIT")
assert v["n"][0][0] == 7 and v["e"] == [[8]] and seen == ["n", "e"]
fields("UP UP UP EXE 5 EXE EXIT UP EXE UP UP EXE")          # results can't be changed
assert v["a"] == [[3, 4]] and seen == []
for bad in (5, [1], "ab", {}):
  raises(lambda: kui.form("F", (("A", "a", [float]),), {"a": bad}))
raises(lambda: kui.form("F", (("A", "a", [[float]]),), {}))
raises(lambda: kui.ask("x", [float]))
assert kui._blocks() == 0
# The app can close both screens after a change
kui.form("F", (("A", "a", [float]),), v, lambda k: (kui.back(), kui.back()))
scenes.press("EXE 1 EXE")
assert kui._blocks() == 0
for i in range(200):
  kui_pc.keys = [random.choice(ALL + [KEY_EXE, KEY_F1, KEY_F2, KEY_F3, KEY_RIGHT, KEY_DOWN, KEY_EXIT]) for _ in range(150)] + [None]
  v = {"a": [[1.0]]}
  kui.form("F", (("A", "a", [float]), ("B", "b", [random.choice(TYPES[:-1])]), ("C", lambda: kui.mat_mul(v["a"], v["b"]), [float])), v, find=find)
  try: kui.run()
  except KeyboardInterrupt: pass
  while kui._blocks(): kui.back()
print("matrix fields ok")

# Matrices
def near(a, b, limit=1e-9):
  if isinstance(a, list): return len(a) == len(b) and all(near(x, y, limit) for x, y in zip(a, b))
  return abs(a - b) <= limit * (1 + abs(b))
A, B = [[1, 2], [3, 4]], [[5, 6], [7, 8]]
assert kui.mat_add(A, B) == [[6, 8], [10, 12]] and kui.mat_sub(A, B) == [[-4, -4], [-4, -4]]
assert kui.mat_mul(A, B) == [[19, 22], [43, 50]] and kui.mat_mul(A, [1, 1]) == [3, 7]
assert kui.mat_mul(A, 2) == kui.mat_mul(2, A) == [[2, 4], [6, 8]] and kui.mat_mul([1, 2], 2j) == [2j, 4j]
assert kui.mat_transpose([[1, 2, 3]]) == [[1], [2], [3]] and kui.mat_transpose([[1j, 2]]) == [[1j], [2]]
assert near(kui.mat_det(A), -2) and near(kui.mat_inv(A), [[-2, 1], [1.5, -.5]]) and near(kui.mat_solve(A, [5, 6]), [-4, 4.5])
assert near(kui.mat_solve(A, [[5], [6]]), [[-4], [4.5]]) and near(kui.mat_solve(((1, 1j), (1j, 1)), (2, 0)), [1, -1j])
assert kui.mat_det([[0, 1], [1, 0]]) == -1 and kui.mat_det([[5]]) == 5 and kui.mat_det([[1j, 0], [0, 1j]]) == -1
S = [[1, 2, 3], [4, 5, 6], [7, 8, 9]]
for s in (S, [[.1, .3], [.2, .6]], [[0, 0], [0, 1]], [[1, 1j], [1j, -1]], kui.mat_mul(S, 1e-200), [[1e200, 1e200], [1, 1]]):
  assert kui.mat_det(s) == 0, s
  raises(lambda: kui.mat_inv(s), ValueError)
  raises(lambda: kui.mat_solve(s, [1] * len(s)), ValueError)
# Very different sizes still have an inverse
for s in ([[1e-20, 0], [0, 1]], [[1, 1e-20], [1, 2e-20]], [[1e150, 1], [1, 1e-100]], [[1e-9, 1e9], [1, 1]]):
  assert near(kui.mat_mul(s, kui.mat_inv(s)), [[1, 0], [0, 1]], 1e-6), (s, kui.mat_inv(s))
for bad in (lambda: kui.mat_inv([[1, 2]]), lambda: kui.mat_det([1, 2]), lambda: kui.mat_add(A, [1, 2]), lambda: kui.mat_mul(A, [1, 2, 3]),
    lambda: kui.mat_solve(A, [1]), lambda: kui.mat_inv([]), lambda: kui.mat_inv([[]]), lambda: kui.mat_inv([[1, 2], [3]]), lambda: kui.mat_inv(5),
    lambda: kui.mat_inv([["a"]]), lambda: kui.mat_inv([[None]]), lambda: kui.mat_inv([[float("inf")]]), lambda: kui.mat_inv([[float("nan")]])):
  raises(bad)
for i in range(300):
  n = random.randrange(1, 9) if i else 100
  value = random.choice((lambda: random.uniform(-9, 9), lambda: complex(random.uniform(-9, 9), random.uniform(-9, 9))))
  a = [[value() for _ in range(n)] for _ in range(n)]
  x = [value() for _ in range(n)]
  one = [[float(r == c) for c in range(n)] for r in range(n)]
  assert near(kui.mat_mul(a, kui.mat_inv(a)), one, 1e-6), a
  assert near(kui.mat_solve(a, kui.mat_mul(a, x)), x, 1e-6)
  if n < 9:
    b = [[value() for _ in range(n)] for _ in range(n)]
    assert near(kui.mat_det(kui.mat_mul(a, b)), kui.mat_det(a) * kui.mat_det(b), 1e-6)
    assert near(kui.mat_transpose(kui.mat_mul(a, b)), kui.mat_mul(kui.mat_transpose(b), kui.mat_transpose(a)))
assert kui.mat_latex([[1, -2.5], [1e-9, 3 - 1j]]) == r"\begin{bmatrix}1&-2.5\\1\cdot 10^{-9}&3-j\end{bmatrix}"
print("matrices ok")

# CSV files
C = BUILD + "t.csv"
R = [["Name", "Value"], ["a,b", 1.5], ['say "x"', -2], ["1.5", None], ["two\nlines;", 1e-9], ["caff\u00e8", 3]]
kui.save_table(C, R)
assert kui.load_table(C) == R, kui.load_table(C)
for text, rows in (("1;2,5\r\n;x\r\n", [[1, 2.5], [None, "x"]]), ("1\t2\n\n3\t4", [[1, 2], [3, 4]]), ("\ufeffa,1e3", [["a", 1000]]), ("", []),
    ('"a;b";"c""d"\n"";5', [["a;b", 'c"d'], ["", 5]]), ('"open', [["open"]]), ("inf,nan,-", [["inf", "nan", "-"]]), ('"a" ,"b",', [["a", "b", None]])):
  with open(C, "w") as f: f.write(text)
  assert kui.load_table(C) == rows, (text, kui.load_table(C))
assert kui.load_table(BUILD + "none.csv") is None and kui.load_table(BUILD + "none.csv", 5) == 5
for i in range(3000):
  with open(C, "w") as f: f.write("".join(random.choice('ab1.;,"\n\t e-') for _ in range(random.randrange(20))))
  rows = kui.load_table(C)
  kui.save_table(C, rows)
  # A row with only one empty value is an empty line
  assert kui.load_table(C) == [r for r in rows if r != [None]], rows
kui.delete(C)
print("csv ok")

# Wrong arguments raise errors and leave nothing behind
for bad in (lambda: kui.line(7, "x"), lambda: kui.line(-1, "x"),
    lambda: kui.fkeys("1234567"), lambda: kui.status([1]), lambda: kui.title(3),
    lambda: kui.icons("x", [("a", 1)], 0), lambda: kui.icons("x", [], 0),
    lambda: kui.icons("x", [("a", 1, "b")], 1), lambda: kui.formula(1, 2, 3), lambda: kui.formula(1, 2, 'a', 0, 0, 2), lambda: kui.formula(1, 2, 'a', 0, 0, -1),
    lambda: kui.screen(), lambda: kui.screen(1, foo=2), lambda: kui.menu(1, ()),
    lambda: kui.screen(print, fkeys=[1]), lambda: kui.screen(print, None, 5),
    lambda: kui.screen(print, fkeys=[None] * 7), lambda: kui.timer("a", print),
    lambda: kui.screen(print, fkeys=[("A",)]), lambda: kui.timer(-1, print),
    lambda: kui.menu("x", [("a", 0, "b")]), lambda: kui.icons("x", (), 0),
    lambda: kui.form("x", [("a",)], {}), lambda: kui.form("x", [("a", 1, 2)], {}),
    lambda: kui.form("x", [("a", 1, ())], {}), lambda: kui.form("x", [(1, 1)], {}),
    lambda: kui.form("x", [("a", 1, ("a", 1))], {}), lambda: kui.form("x", 1, {}),
    lambda: kui.form("x", [("a", 1, (str,))], {1: 1}), lambda: kui.form("x", []),
    lambda: kui.pick("x", 1), lambda: kui.pick(1, []), lambda: kui.pick("x", [], None, 1),
    lambda: kui.ask("x", bool), lambda: kui.ask("x", ("a", "b")), lambda: kui.ask(1),
    lambda: kui.text(1, 2, 3), lambda: kui.text(1, 2, "x", 0, 3), lambda: kui.rect(1, 2, 3, 4),
    lambda: kui.files(1),
    lambda: kui.ask("x", int, "x" * 300), lambda: kui.progress("x")):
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

# A matrix that is too large is cut
for s in ("&", r"\\"):
  try: kui.formula(0, 0, r"\begin{matrix}" + s * 40000 + r"\end{matrix}")
  except MemoryError: pass
assert kui._blocks() == 0

# Running out of memory: the first request fails, then the second one, and so on
import _kui
def open_all():
  kui.formula(0, 0, s)
  kui.menu("M", (("A", 0, "x^2", None),))
  kui.pick("L", ["a", "b"])
  kui.form("F", scenes.FIELDS, {"t": 1})
  kui.plot("G", None, [("a", [1, 2, 3]), ("b", [3, 1, 2])])
  kui._draw()
  kui.smith("S", [("a", [1, 2j, 30])])
  kui._press(KEY_F3)
  kui._press(KEY_F3)
  kui._draw()
  kui.ask(s)
  kui._draw()
kui._test(True)
failed = 0
for s in [f for p in scenes.PAGES for _, f in p] + list(scenes.MISTAKES):
  n = 1
  while True:
    _kui.no_memory(n)
    try: open_all()
    except MemoryError: failed += 1
    done = _kui.no_memory(0) > 0
    while kui._blocks():
      before = kui._blocks()
      kui.back()
      assert kui._blocks() < before, "lost memory: %s, request %d" % (s, n)
    if done: break
    n += 1
kui._test(False)
assert failed > 300, failed
print("low memory ok:", failed, "failures")
print("all passed")
