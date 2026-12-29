# Drawing with the arrows, and files with the drawings
# Arrows: move   EXE: paint   DEL: erase   EXIT: back
import kui
from gint import *
from tbox.shared import settings

SIZE = 8             # of a square, on the screen
W, H = 48, 20        # squares
COLORS = (("Black", C_BLACK), ("Red", C_RGB(28, 4, 4)), ("Green", C_RGB(3, 20, 6)),
  ("Blue", C_RGB(4, 10, 28)), ("Yellow", C_RGB(31, 25, 0)))

picture = {}         # (x, y): number of the color
x = y = 5
color = 0

def draw():
  kui.status(("Sketch", COLORS[color][0], "%d,%d" % (x, y)))
  if settings["grid"]:
    for i in range(0, W + 1, 4): kui.rect(6 + i * SIZE, 30, 6 + i * SIZE, 190, 0xdedb)
    for i in range(0, H + 1, 4): kui.rect(6, 30 + i * SIZE, 390, 30 + i * SIZE, 0xdedb)
  for (px, py), c in picture.items(): square(px, py, 0, COLORS[c][1])
  square(x, y, 0, C_BLACK)
  square(x, y, 2, C_WHITE)

def square(px, py, border, c):
  kui.rect(6 + px * SIZE + border, 30 + py * SIZE + border,
    6 + px * SIZE + 7 - border, 30 + py * SIZE + 7 - border, c)

def key(k):
  global x, y
  if k == KEY_LEFT: x = (x - 1) % W
  if k == KEY_RIGHT: x = (x + 1) % W
  if k == KEY_UP: y = (y - 1) % H
  if k == KEY_DOWN: y = (y + 1) % H
  if k == KEY_EXE: picture[x, y] = color
  if k == KEY_DEL: picture.pop((x, y), None)

def choose_color():
  def chosen(i):
    global color
    color = i
    kui.back()
  kui.pick("COLOR", [name for name, _ in COLORS], chosen)

def open_picture():
  # Only the files that end with .pic, next to this one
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

def clear():
  if picture and kui.confirm("Clear the drawing?"): picture.clear()

def open():
  kui.screen(draw, key, (("OPEN", open_picture), ("SAVE", save_picture),
    (">COLOR", choose_color), ("CLEAR", clear)))
