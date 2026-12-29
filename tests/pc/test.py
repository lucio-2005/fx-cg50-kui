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
  kui_pc.keys = [KEY_1, KEY_DOWN, KEY_EXIT, KEY_2, KEY_EXIT, KEY_3, KEY_EXIT, KEY_4, KEY_EXIT, KEY_EXIT]
  import first
  kui_pc.keys = [KEY_EXE, KEY_DEL, KEY_F6, KEY_EXE, KEY_EXE, KEY_UP, KEY_UP, KEY_EXE,
    KEY_EXIT, KEY_EXIT]
  import form
  kui_pc.keys = [KEY_EXE, KEY_F1, KEY_1, KEY_EXE, KEY_F2, KEY_F1, KEY_EXIT, KEY_DOWN,
    KEY_DOWN, KEY_EXE] + [0] * 60 + [KEY_EXIT, KEY_EXIT, KEY_EXIT]
  import list as example
  kui_pc.keys = [KEY_DOWN, KEY_RIGHT, KEY_LEFT, KEY_UP, KEY_EXIT]
  import formulas
  kui_pc.keys = [KEY_F1] + [0] * 9 + [KEY_F2, 0, KEY_F6, KEY_EXIT, KEY_F1, KEY_EXIT]
  import timer
  kui_pc.keys = []
  for i in range(6): kui_pc.keys += [KEY_EXE, KEY_F6, KEY_EXIT, KEY_EXIT, KEY_DOWN]
  kui_pc.keys += [KEY_EXIT]
  import solver
  kui_pc.keys = [KEY_EXE, KEY_RIGHT, KEY_EXE, KEY_F3, KEY_F4, KEY_EXIT, KEY_DOWN, KEY_EXE,
    KEY_F2, KEY_LOG, KEY_EXIT, KEY_F1, KEY_EXIT, KEY_EXIT, KEY_F1]
  import sketch
  kui_pc.keys = [KEY_EXE, KEY_DOWN, KEY_EXE] + [KEY_EXE] * 12 + [KEY_EXIT, KEY_EXIT]
  import flash
  def broken(): return [1][len(PAGES) + 9] / 0
  PAGES = ()
  kui_pc.keys = [KEY_EXE, KEY_EXIT, KEY_EXIT]
  kui.pick("LIST", ["Broken"], lambda i: broken())
  kui.run()
  kui_pc.keys = []
  for i in range(5): kui_pc.keys += [KEY_EXE, KEY_EXIT, KEY_DOWN]
  kui_pc.keys += [KEY_EXIT]
  import plots
  kui_pc.keys = []
  for i in range(4): kui_pc.keys += [KEY_EXE, KEY_EXIT, KEY_DOWN]
  kui_pc.keys += [KEY_EXIT]
  import charts
  kui_pc.keys = [KEY_F1, KEY_DOWN, KEY_2, KEY_DOT, KEY_2, KEY_F5, KEY_F5, KEY_F5, KEY_EXE, KEY_EXIT]
  import rcfilter
  kui.delete(sketch.__file__.replace("sketch.py", "sketch.set"))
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
assert kui._errors() == 0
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
sys.modules.pop("form", None)
kui_pc.keys = [KEY_UP, KEY_EXE, KEY_EXIT, KEY_EXIT]
import form
assert kui_pc.keys == []
for i in range(100):
  kui_pc.keys = [random.choice(ALL) for _ in range(300)] + [None]
  sys.modules.pop("form", None)
  try: import form
  except KeyboardInterrupt: pass
  while kui._blocks(): kui.back()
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

# Random keys on the example, and in random windows
for i in range(100):
  kui_pc.keys = [random.choice(ALL + [KEY_EXIT, KEY_EXE, KEY_F1, KEY_DOWN]) for _ in range(500)] + [None]
  gc.threshold(500 if i % 2 else 20000)
  sys.modules.pop("list", None)
  try: import list as example
  except (KeyboardInterrupt, IndexError): pass
  while kui._blocks(): kui.back()
gc.threshold(20000)

assert kui._errors() == errors

# The example with SPICE: a run and its graphs, cancelling, and a mistake
class Plot(dict):
  xlog = False
class spice:
  def run(text, progress):
    assert "l1 a out 0.01\n" in text and "c1 out 0 1e-06\n" in text
    for i in range(3): progress(i, "Transient")
    if spice.fails: raise RuntimeError("no convergence")
    x = [i + 1 for i in range(9)]
    # The same order as the real one, which isn't the one in the netlist
    tr, ac = Plot({"time": x, "v(out)": x, "v(in)": x, "i(v1)": x}), Plot(
      {"frequency": x, "vdb(out)": x, "vp(out)": x})
    tr.sweep, ac.sweep, ac.xlog = "time", "frequency", True
    return ac, tr
sys.modules["spice"] = spice
start = [KEY_UP, KEY_EXE]
graphs = [KEY_EXE, KEY_LEFT, KEY_EXIT, KEY_DOWN, KEY_EXE, KEY_ADD, KEY_EXIT, KEY_EXIT]
for spice.fails, keys, shown_errors in ((0, [0, 0, 0] + graphs, 0), (0, [KEY_EXIT], 0), (1, [0, 0, 0, KEY_EXE], 1)):
  errors = kui._errors()
  kui_pc.keys = start + keys + [KEY_EXIT]
  sys.modules.pop("kuispice", None)
  import kuispice
  assert kui_pc.keys == [] and kui._blocks() == 0
  assert kui._errors() - errors == shown_errors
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

# Every graph of the example, and then random keys
errors = kui._errors()
kui_pc.keys = [KEY_EXE, KEY_ADD, KEY_LEFT, KEY_EXIT, KEY_DOWN] * 5 + [KEY_EXIT]
import plots
assert kui_pc.keys == [] and kui._errors() == errors, "an example has an error"
for i in range(60):
  kui_pc.keys = [random.choice(ALL + [KEY_EXIT, KEY_EXE, KEY_DOWN, KEY_ADD, KEY_F1]) for _ in range(200)] + [None]
  gc.threshold(2000 if i % 4 == 0 else 50000)
  sys.modules.pop("plots", None)
  try: import plots
  except KeyboardInterrupt: pass
  while kui._blocks(): kui.back()
gc.threshold(20000)
assert kui._errors() == errors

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
errors = kui._errors()
kui_pc.keys = ([KEY_EXE, KEY_ADD, KEY_RIGHT, KEY_EXIT, KEY_DOWN, KEY_EXE, KEY_UP, KEY_EXE, KEY_F3, KEY_LEFT, KEY_EXIT, KEY_EXIT]
  + [KEY_DOWN, KEY_EXE, KEY_DOWN, KEY_EXIT] * 2 + [KEY_EXIT])
import charts
assert kui_pc.keys == [] and kui._errors() == errors, (kui_pc.keys, kui._errors())
for i in range(40):
  kui_pc.keys = [random.choice(ALL + [KEY_EXE, KEY_DOWN, KEY_ADD, KEY_F1, KEY_F3]) for _ in range(150)] + [None]
  gc.threshold(2000 if i % 4 == 0 else 50000)
  sys.modules.pop("charts", None)
  try: import charts
  except KeyboardInterrupt: pass
  while kui._blocks(): kui.back()
gc.threshold(20000)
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
errors = kui._errors()
kui_pc.keys = [KEY_F1, KEY_DOWN, KEY_2, KEY_F5, KEY_F5, KEY_F5, KEY_EXE, KEY_DOWN, KEY_DOWN, KEY_DOWN, KEY_DOWN, KEY_EXE, KEY_LEFT, KEY_EXIT, KEY_EXIT]
import rcfilter
assert kui_pc.keys == [] and kui._blocks() == 0 and kui._errors() == errors
v = rcfilter.values
assert v["c"] == 2e-9 and abs(v["r"] * 2 * math.pi * v["f"] * v["c"] - 1) < 1e-12
for i in range(40):
  kui_pc.keys = [random.choice(ALL + [KEY_EXE, KEY_DOWN, KEY_F1, KEY_1]) for _ in range(200)] + [None]
  gc.threshold(2000 if i % 4 == 0 else 50000)
  sys.modules.pop("rcfilter", None)
  try: import rcfilter
  except KeyboardInterrupt: pass
  while kui._blocks(): kui.back()
gc.threshold(20000)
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

# The example: paint, save, clear, open, set up, and the settings are kept
EXAMPLES = os.getcwd() + "/examples/"
def sketch(keys):
  sys.modules.pop("sketch", None)
  kui_pc.keys = keys
  import sketch
  assert kui_pc.keys == [] and kui._blocks() == 0, kui_pc.keys
  return sketch
s = sketch([KEY_EXE, KEY_RIGHT, KEY_EXE, KEY_F2, KEY_LOG, KEY_EXE, KEY_EXIT, KEY_F4, KEY_F3,
  KEY_F3, KEY_EXIT, KEY_EXE, KEY_EXIT, KEY_F6, KEY_EXIT, KEY_F1])
assert s.picture == {(6, 5): 2} and kui.load(EXAMPLES + "B.pic") == {(5, 5): 0, (6, 5): 0}
assert sketch([KEY_EXIT]).settings["color"] == "Green"
# AC/ON also keeps them, and nothing is written without changes
raises(lambda: sketch([KEY_F3, KEY_F2, None]), KeyboardInterrupt)
while kui._blocks(): kui.back()
assert kui.load(EXAMPLES + "sketch.set")["color"] == "Red"
kui.save(EXAMPLES + "sketch.set", {"color": "Red", "grid": True, "x": 1})
kui.delete(EXAMPLES + "sketch.set")
kui.delete(EXAMPLES + "B.pic")
print("files ok")

# The flashcards: 8 cards, one of them not known the first time
def flash(keys):
  sys.modules.pop("flash", None)
  kui_pc.keys = keys
  import flash
choose = [KEY_EXE, KEY_DOWN, KEY_EXE]
errors = kui._errors()
flash(choose + [KEY_EXE, KEY_F2] + [KEY_EXE, KEY_F1] * 8 + [KEY_EXIT, KEY_EXIT])
assert kui_pc.keys == [] and kui._blocks() == 0 and kui._errors() == errors
# These can also open the computer's own files, which may give errors
for i in range(100):
  try: flash(choose + [random.choice(ALL + [KEY_EXE] * 9) for _ in range(200)] + [None])
  except KeyboardInterrupt: pass
  while kui._blocks(): kui.back()

# The other examples: every screen, and then random keys
def example(name, keys):
  sys.modules.pop(name, None)
  kui_pc.keys = keys
  __import__(name)
  return sys.modules[name]
errors = kui._errors()
for name, keys in (("first", [KEY_1, KEY_EXIT, KEY_2, KEY_EXIT, KEY_3, KEY_LEFT, KEY_EXIT, KEY_4, KEY_EXIT, KEY_EXIT]),
    ("formulas", [KEY_DOWN, KEY_F2] * 20 + [KEY_LEFT, KEY_UP, KEY_F1, KEY_RIGHT, KEY_EXIT]),
    ("timer", [KEY_F1] + [0] * 20 + [KEY_F2] * 6 + [KEY_F6, KEY_EXIT, KEY_F1, KEY_F2, KEY_F3, KEY_F1, KEY_F3, KEY_EXIT])):
  example(name, keys)
  assert kui_pc.keys == [] and kui._blocks() == 0 and kui._errors() == errors, name
solver = example("solver", [KEY_EXE, KEY_F6, KEY_EXIT, KEY_EXIT, KEY_DOWN] * 6 + [KEY_EXIT])
assert kui_pc.keys == [] and kui._errors() == errors
# Each value is the one that the others give, also at the start
for name, _, items in solver.EQUATIONS:
  v = {key: start for key, _, _, start, _ in items}
  for i in range(20):
    for key, _, _, start, function in items:
      r = function(v)
      assert abs(r - v[key]) <= (1e-5 if i == 0 else 1e-9) * abs(r), (name, key, r, v[key])
    for key, _, _, start, _ in items: v[key] = start * random.uniform(.1, 10)
    v[items[-1][0]] = items[-1][4](v)
for name in ("formulas", "timer", "solver"):
  for i in range(40):
    keys = [random.choice(ALL + [0, 0, 0, KEY_EXE, KEY_DOWN, KEY_F1, KEY_F2]) for _ in range(200)] + [None]
    try: example(name, keys)
    except KeyboardInterrupt: pass
    while kui._blocks(): kui.back()
assert kui._errors() == errors
print("examples ok")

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

# Wrong arguments raise errors and leave nothing behind
for bad in (lambda: kui.line(7, "x"), lambda: kui.line(-1, "x"),
    lambda: kui.fkeys("1234567"), lambda: kui.status([1]), lambda: kui.title(3),
    lambda: kui.icons("x", [("a", 1)], 0), lambda: kui.icons("x", [], 0),
    lambda: kui.icons("x", [("a", 1, "b")], 1), lambda: kui.formula(1, 2, 3),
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
