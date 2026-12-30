# SCREENS: when lists and forms aren't enough, draw your own
# Shows: kui.screen, title, status, line, text, rect, scrollbar, timer, and without
# screens show, getkey, fkeys
import kui
import time
from gint import *
from tbox import saved

def drawing():
  # draw() only describes the screen. kui calls it after each key, and when another
  # screen or window is closed. The positions go from (0, 0) to (395, 223).
  def draw():
    kui.title("DRAWING")
    kui.text(10, 30, "Small", 0, 0)
    kui.text(70, 30, "Medium", 0, 1)
    kui.text(150, 30, "Large", 0, 2)
    kui.text(386, 30, "On the right", C_RGB(0, 10, 31), 1, 2)
    # 7 rows, like in the lists. The third argument selects one.
    kui.line(2, "A row of text")
    kui.line(3, "A selected row", True)
    for i in range(8): kui.rect(10 + i * 40, 140, 40 + i * 40, 180, C_RGB(4 * i, 10, 31 - 4 * i))
    kui.scrollbar(3, 20)
  kui.screen(draw)

def keys():
  # Arrows: move   EXE: paint   F1: clear
  size, columns, rows = 16, 24, 9
  painted = set()
  cursor = [5, 4]
  def square(x, y, border, color):
    kui.rect(6 + x * size + border, 40 + y * size + border,
      5 + (x + 1) * size - border, 39 + (y + 1) * size - border, color)
  def draw():
    # Up to 8 tags at the top, instead of a title
    kui.status(("Paint", "%d,%d" % tuple(cursor), "%d squares" % len(painted)))
    if saved.values["grid"]:
      for x in range(columns + 1): kui.rect(5 + x * size, 40, 5 + x * size, 40 + rows * size, 0xdedb)
      for y in range(rows + 1): kui.rect(5, 39 + y * size, 5 + columns * size, 39 + y * size, 0xdedb)
    for x, y in painted: square(x, y, 0, C_RGB(3, 20, 6))
    square(cursor[0], cursor[1], 4, C_RED)
  def key(k):
    # The codes are the ones of gint. EXIT closes the screen by itself.
    if k == KEY_LEFT: cursor[0] = (cursor[0] - 1) % columns
    if k == KEY_RIGHT: cursor[0] = (cursor[0] + 1) % columns
    if k == KEY_UP: cursor[1] = (cursor[1] - 1) % rows
    if k == KEY_DOWN: cursor[1] = (cursor[1] + 1) % rows
    if k == KEY_EXE: painted.symmetric_difference_update((tuple(cursor),))
  kui.screen(draw, key, (("CLEAR", painted.clear),))

def stopwatch():
  # The time when it was started, or None, and the seconds before that
  state = {"start": None, "before": 0}
  def seconds():
    now = 0 if state["start"] is None else time.monotonic() - state["start"]
    return state["before"] + now
  def draw():
    kui.title("STOPWATCH")
    kui.text(198, 90, "%.1f s" % seconds(), 0, 2, 1)
  def start_stop():
    running = state["start"] is not None
    state["before"], state["start"] = seconds(), None if running else time.monotonic()
    # Draw again every 100 ms, or never. The function has nothing to do, as the screen
    # is always drawn after it.
    kui.timer(0 if running else 100, lambda: None)
  kui.screen(draw, None, (("ST/STOP", start_stop),))

def loop():
  # Without kui.screen: a small program can draw, show it and wait for a key by itself.
  # Here, the labels of the F-keys are only drawn.
  count = 0
  while True:
    kui.title("COUNTER")
    kui.text(198, 90, str(count), 0, 2, 1)
    kui.fkeys(("LESS", "MORE"))
    kui.show()
    k = kui.getkey()
    if k == KEY_F1: count -= 1
    if k == KEY_F2: count += 1
    if k == KEY_EXIT: return

EXAMPLES = (
  ("Texts, rows and rectangles", drawing),
  ("Use the keys", keys),
  ("Timer: a stopwatch", stopwatch),
  ("Without kui.screen", loop),
)
