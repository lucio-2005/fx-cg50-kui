# A stopwatch, on a screen that changes by itself.
# F1: start and stop   F2: lap   F3: reset   F6: all laps   EXIT: quit
import kui
import time

start = None         # when it was started, or None if it isn't running
before = 0           # seconds, until it was stopped the last time
laps = []

def seconds():
  return before if start is None else before + time.monotonic() - start

def text(s):
  return "%d:%04.1f" % (s // 60, s % 60)

def draw():
  kui.title("STOPWATCH")
  kui.text(198, 50, text(seconds()), 0, 2, 1)
  for i, lap in enumerate(laps[-4:]):
    kui.line(i + 2, "Lap %2d :%s" % (max(len(laps) - 4, 0) + i + 1, text(lap)))

def start_stop():
  global start, before
  before, start = seconds(), time.monotonic() if start is None else None
  # Draw it again 10 times a second, but only while it's running. The function
  # has nothing to do, as the screen is drawn after it.
  kui.timer(0 if start is None else 100, lambda: None)

def lap():
  if start is not None: laps.append(seconds())

def reset():
  global start, before
  before = 0
  if start is not None: start = time.monotonic()
  laps.clear()

def all_laps():
  # The timer waits while another screen is on top, but the time goes on
  kui.pick("LAPS", [text(s) for s in laps])

kui.screen(draw, None, (("ST/STOP", start_stop), ("LAP", lap), ("RESET", reset),
  None, None, (">LAPS", all_laps)))
kui.run()
