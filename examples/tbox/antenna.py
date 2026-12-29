# Dipole antenna: a graph of a function of the angle
import kui
import math
from tbox import shared

# The length is in wavelengths
values = {"f": 145e6, "length": .5}

def wire():
  return values["length"] * 299792458 / values["f"]

def pattern():
  k = math.pi * values["length"]
  def dipole(angle):
    s = math.sin(math.radians(angle))
    if abs(s) < 1e-9: return 0
    return abs((math.cos(k * math.cos(math.radians(angle))) - math.cos(k)) / s)
  kui.polar("PATTERN", [("Dipole", dipole)])

def note():
  shared.note("Dipole: %s for %s" % (shared.text(wire(), "m"), shared.text(values["f"], "Hz")))

def open():
  kui.form("DIPOLE ANTENNA", (
    ("Frequency", "f", shared.number("Hz")),
    # A plain number, which can also be a calculation such as 5/8
    ("Wavelengths", "length", float),
    ("Wire", wire, shared.number("m")),
    ("Pattern", pattern),
  ), values, None, (None, ("NOTE", note)))
