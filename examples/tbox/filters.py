# RC filters: a form where the values follow each other, and graphs
import kui
import math
import random
from array import array
from tbox import shared

values = {"kind": "Low", "r": 1e3, "c": 100e-9, "f": 1591.549431, "at": 1e3}

def find(key):
  """Calculate one of the values from the others"""
  if key == "r": return 1 / (2 * math.pi * values["f"] * values["c"])
  if key == "c": return 1 / (2 * math.pi * values["f"] * values["r"])
  if key == "f": return 1 / (2 * math.pi * values["r"] * values["c"])
  raise ValueError("Choose R, C or the cutoff")

def changed(key):
  # The cutoff follows R and C, and R follows the cutoff. F1 on a value chooses
  # another one to follow.
  if key in ("r", "c"): values["f"] = find("f")
  if key == "f": values["r"] = find("r")

def gain(f):
  s = 1j * f / values["f"]
  return 1 / (1 + s) if values["kind"] == "Low" else s / (1 + s)

def decibel(z): return 20 * math.log(abs(z), 10)

def bode():
  # Two decades on each side of the cutoff
  f = array("d", [values["f"] * 10 ** (i / 50 - 2) for i in range(201)])
  h = [gain(x) for x in f]
  kui.plot(values["kind"].upper() + "-PASS FILTER", f, (("Gain", [decibel(z) for z in h], "dB"),
    ("Phase", [math.degrees(math.atan2(z.imag, z.real)) for z in h], "deg")),
    "f", "Hz", log="x")

def tolerance():
  # The cutoffs of 500 filters, with resistors of 5% and capacitors of 10%
  cutoffs = []
  for i in range(500):
    # EXIT stops it here, and goes back to the form
    if i % 10 == 0: kui.progress(i // 5, "Measuring 500 filters")
    cutoffs.append(values["f"] / random.uniform(.95, 1.05) / random.uniform(.9, 1.1))
  low, high = min(cutoffs), max(cutoffs)
  bars = [0] * 16
  for f in cutoffs: bars[min(int((f - low) / (high - low) * 16), 15)] += 1
  kui.plot("TOLERANCE", (low, high), [("Filters", bars, "", "bars")], "Cutoff", "Hz")

def note():
  shared.note("%s-pass: R=%s C=%s f=%s" % (values["kind"], shared.text(values["r"], "ohm"),
    shared.text(values["c"], "F"), shared.text(values["f"], "Hz")))

def open():
  kui.form("FILTER", (
    ("Pass", "kind", ("Low", "High")),
    ("R", "r", shared.number("ohm")),
    ("C", "c", shared.number("F")),
    ("Cutoff", "f", shared.number("Hz")),
    ("Frequency", "at", shared.number("Hz")),
    # A result: a function instead of the name of a value
    ("Gain there", lambda: decibel(gain(values["at"])), shared.number("dB")),
    # Buttons: a label and a function
    ("Bode plot", bode),
    ("Tolerance", tolerance),
  ), values, changed, (None, ("NOTE", note)), find)
