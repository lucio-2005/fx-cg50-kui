# Used by port_pc.c: gets the pictures and gives the keys. In keys, None is AC/ON,
# 0 is no key until the timer, and -1 is coming back from the main menu.
keys = []
import gc

shown = 0
clock = 0     # milliseconds
DAY = 24 * 3600 * 1000
save = None   # name for the pictures, such as "/tmp/screen"

def write(name, picture):
  data = bytearray(396 * 224 * 3)
  for i in range(396 * 224):
    c = picture[2 * i] | picture[2 * i + 1] << 8
    data[3 * i] = (c >> 11) * 255 // 31
    data[3 * i + 1] = (c >> 5 & 63) * 255 // 63
    data[3 * i + 2] = (c & 31) * 255 // 31
  with open(name, "wb") as f:
    f.write(b"P6 396 224 255\n")
    f.write(data)

last = None   # copy of the last picture, if it isn't None

def show(picture):
  global shown, last
  if last is not None:
    last = None
    gc.collect()
    last = bytes(picture)
  if save: write("%s%d.ppm" % (save, shown), picture)
  shown += 1

def pixel(x, y): return last[2 * (396 * y + x)] | last[2 * (396 * y + x) + 1] << 8

def getkey():
  k = keys.pop(0)
  if k is None: raise KeyboardInterrupt
  return k

def ms(): return clock

def wait(ms):
  global clock
  while True:
    k = getkey()
    if k == 0 and ms < 0: continue
    # On the calculator, waiting can end a bit early
    clock = (clock + ((ms - 3 if ms > 3 else ms) if k == 0 else 7)) % DAY
    return k
