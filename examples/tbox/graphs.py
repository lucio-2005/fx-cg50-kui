# GRAPHS: curves, bars, polar graphs and Smith charts
# Shows: kui.plot, kui.polar, kui.smith
# Left and right move the cursor, + and - zoom, and the F-keys are the same everywhere.
import cmath
import kui
import math

def functions():
  # x is (first, last). Each curve is (name, function).
  kui.plot("FUNCTIONS", (-10, 10), (("sin(x)", math.sin), ("x^2/50", lambda x: x * x / 50)))

def lists_of_values():
  # A capacitor that charges. Curves are (name, values, unit). The current has another
  # unit, so it gets its own axis on the right.
  t = [i * 50e-6 for i in range(101)]
  v = [5 * (1 - math.exp(-x / 1e-3)) for x in t]
  i = [(5 - x) / 1000 for x in v]
  kui.plot("CHARGING", t, (("Voltage", v, "V"), ("Current", i, "A")), "t", "s")

def logarithmic():
  # The gain and phase of an RC filter with a cutoff of 1 kHz
  f = [10 ** (1 + i / 25) for i in range(101)]
  h = [1 / (1 + 1j * x / 1000) for x in f]
  kui.plot("LOW-PASS FILTER", f, (("Gain", [20 * math.log(abs(z), 10) for z in h], "dB"),
    ("Phase", [math.degrees(cmath.phase(z)) for z in h], "deg")), "f", "Hz", log="x")

def styles():
  # The fourth value of a curve is its style: "line", "points" or "bars". The first
  # curve is over the others. With None as x, it's 0, 1, 2...
  kui.plot("SALES", None, (("Goal", (15, 17, 19, 21, 23, 25, 27), "", "line"),
    ("Record", (16, 21, 25, 27, 31, 30, 36), "", "points"),
    ("Sold", (12, 19, 15, 24, 28, 26, 33), "", "bars")), "Day")

def polar():
  # A function of the angle in degrees: how strongly a dipole antenna sends
  def dipole(angle):
    s = math.sin(math.radians(angle))
    return abs(math.cos(math.pi / 2 * math.cos(math.radians(angle))) / s) if abs(s) > 1e-9 else 0
  kui.polar("DIPOLE", [("Dipole", dipole)])

def smith():
  # The impedance of a series circuit from 50 to 150 MHz, and a single point
  f = [50e6 + i * 1e6 for i in range(101)]
  z = [30 + 2j * math.pi * x * 200e-9 + 1 / (2j * math.pi * x * 12.7e-12) for x in f]
  kui.smith("SMITH CHART", (("Antenna", z), ("Load", 25 + 50j)), f)

EXAMPLES = (
  ("Functions", functions),
  ("Lists of values, two axes", lists_of_values),
  ("Logarithmic axis", logarithmic),
  ("Bars, points and lines", styles),
  ("Polar graph", polar),
  ("Smith chart", smith),
)
