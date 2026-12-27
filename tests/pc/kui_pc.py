# Used by port_pc.c: gets the pictures and gives the keys
keys = []
shown = 0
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

def show(picture):
  global shown
  if save: write("%s%d.ppm" % (save, shown), picture)
  shown += 1

def getkey():
  k = keys.pop(0)
  if k is None: raise KeyboardInterrupt
  return k
