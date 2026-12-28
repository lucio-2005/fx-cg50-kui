# Draw with the arrows, and save and open drawings. Copy this file and kui.mpy to
# the calculator, then open this one. Arrows: move   EXE: paint   EXIT: quit
import kui
from gint import *

SIZE = 8             # of a square, on the screen
W, H = 48, 20        # squares
COLORS = (("Black", C_BLACK), ("Red", C_RGB(28, 4, 4)), ("Green", C_RGB(3, 20, 6)),
  ("Blue", C_RGB(4, 10, 28)), ("Yellow", C_RGB(31, 25, 0)))

# Settings, from the last time if there was one. The file is next to this one.
settings = {"color": "Black", "grid": True}
settings.update(kui.load("sketch.set", {}))
picture = {}         # (x, y): number of the color
x = y = 5

def draw():
  kui.status(("Sketch", settings["color"], "%d,%d" % (x, y)))
  if settings["grid"]:
    for i in range(0, W + 1, 4): kui.rect(6 + i * SIZE, 30, 6 + i * SIZE, 190, 0xdedb)
    for i in range(0, H + 1, 4): kui.rect(6, 30 + i * SIZE, 390, 30 + i * SIZE, 0xdedb)
  for (px, py), c in picture.items(): square(px, py, 0, COLORS[c][1])
  square(x, y, 0, C_BLACK)
  square(x, y, 2, C_WHITE)

def square(px, py, border, color):
  kui.rect(6 + px * SIZE + border, 30 + py * SIZE + border,
    6 + px * SIZE + 7 - border, 30 + py * SIZE + 7 - border, color)

def key(k):
  global x, y
  if k == KEY_LEFT: x = (x - 1) % W
  if k == KEY_RIGHT: x = (x + 1) % W
  if k == KEY_UP: y = (y - 1) % H
  if k == KEY_DOWN: y = (y + 1) % H
  if k == KEY_EXE: picture[x, y] = [n for n, _ in COLORS].index(settings["color"])
  if k == KEY_DEL: picture.pop((x, y), None)
  # Staying here if EXIT was pressed by mistake
  if k == KEY_EXIT and picture: return not kui.confirm("Quit?")

def open_picture():
  path = kui.choose_file("", ".pic")
  if not path: return
  new = kui.load(path)
  if isinstance(new, dict):
    picture.clear()
    picture.update(new)
  else: kui.message("This isn't a drawing")

def save_picture():
  path = kui.new_file("Name of the drawing?", "", ".pic")
  if path:
    kui.save(path, picture)
    kui.message("Saved as\n" + path)

def set_up():
  kui.form("SET UP", (("Colour", "color", [n for n, _ in COLORS]),
    ("Grid", "grid", bool)), settings)

kui.screen(draw, key, (("OPEN", open_picture), ("SAVE", save_picture),
  (">SET UP", set_up), ("CLEAR", picture.clear)))
# Writing a file is slow, so only do it at the end, if something changed. This
# also works for AC/ON.
before = dict(settings)
try: kui.run()
finally:
  if settings != before: kui.save("sketch.set", settings)
