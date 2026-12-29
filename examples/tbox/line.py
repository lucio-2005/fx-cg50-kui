# Transmission line with a load: complex numbers and the Smith chart
import kui
import cmath
import math
from tbox import shared

values = {"load": 25 + 50j, "z0": shared.settings["z0"], "length": 45}

def reflection():
  return (values["load"] - values["z0"]) / (values["load"] + values["z0"])

def swr():
  a = abs(reflection())
  return (1 + a) / (1 - a)

def along(degrees):
  """Reflection at a distance from the load. 360 degrees are a wavelength."""
  return reflection() * cmath.exp(-2j * math.radians(degrees))

def impedance():
  s = along(values["length"])
  return values["z0"] * (1 + s) / (1 - s)

def chart():
  # From the load to the end of the line, with the load as a point
  d = [i * values["length"] / 90 for i in range(91)]
  kui.smith("LINE", (("On the line", [along(x) for x in d]), ("Load", reflection())),
    d, "length", "deg", values["z0"], "s")

def note():
  # The type of a field also makes texts
  show = shared.complex_number("ohm")[0]
  shared.note("Line: %s at %s" % (show(impedance()), shared.text(values["length"], "deg")))

def open():
  kui.form("TRANSMISSION LINE", (
    ("Load", "load", shared.complex_number("ohm")),
    ("Line Z0", "z0", shared.number("ohm")),
    ("Length", "length", shared.number("deg")),
    ("Impedance", impedance, shared.complex_number("ohm")),
    ("Reflection", reflection, shared.complex_number()),
    ("SWR", swr, shared.number()),
    ("Smith chart", chart),
  ), values, None, (None, ("NOTE", note)))
