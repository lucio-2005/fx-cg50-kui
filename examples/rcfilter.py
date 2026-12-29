# RC low-pass filter. Copy this file and kui.mpy to the calculator, then open
# this one. Type numbers or formulas with the calculator's keys, and change the
# prefix with F5 and F6. Before typing, F1 marks the value that you want to find.
import kui
import math
from array import array

values = {"r": 1e3, "c": 100e-9, "f": 0, "input": 5}
ohm, farad, hertz, volt = [kui.number(u) for u in ("ohm", "F", "Hz", "V")]

def find(key):
  """Calculate one of the values from the others"""
  if key == "r": return 1 / (2 * math.pi * values["f"] * values["c"])
  if key == "c": return 1 / (2 * math.pi * values["f"] * values["r"])
  if key == "f": return 1 / (2 * math.pi * values["r"] * values["c"])
  raise ValueError("Choose R, C or f")
values["f"] = find("f")

def gain(f):
  return 1 / (1 + 2j * math.pi * f * values["r"] * values["c"])

def bode():
  # Two decades on each side of the cutoff frequency
  f = array("d", [values["f"] * 10 ** (i / 50 - 2) for i in range(201)])
  h = [gain(x) for x in f]
  kui.plot("RC FILTER", f, (("Gain", [20 * math.log(abs(z), 10) for z in h], "dB"),
    ("Phase", [math.degrees(math.atan2(z.imag, z.real)) for z in h], "deg")),
    "f", "Hz", log="x")

kui.form("RC FILTER", (
  ("R", "r", ohm),
  ("C", "c", farad),
  ("Cutoff f", "f", hertz),
  ("Input", "input", volt),
  # Results: a function instead of the name of a value
  ("Time constant", lambda: values["r"] * values["c"], kui.number("s")),
  ("Output 1 kHz", lambda: values["input"] * gain(1000), kui.phasor("V", polar=True)),
  ("Bode plot", bode),
), values, find=find)
kui.run()
