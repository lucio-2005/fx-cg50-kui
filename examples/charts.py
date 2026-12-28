# Smith chart and polar graphs. Copy this file and kui.mpy to the calculator,
# then open this one. Arrows: cursor   + and -: zoom   F3: other grid
import kui
import math
import cmath

def antenna():
  # Impedance of a series R, L and C at each frequency. The cursor also shows the
  # value of the L or C that has this reactance.
  f = [(80 + i / 2) * 1e6 for i in range(81)]
  z = [30 + 2j * math.pi * v * 200e-9 + 1 / (2j * math.pi * v * 12.7e-12) for v in f]
  kui.smith("ANTENNA", [("Antenna", z)], f)

line = {"r": 25.0, "x": 50.0, "z0": 50.0}

def transmission_line():
  # The impedance at each distance from the load. 180 degrees are half a
  # wavelength, and end where they started.
  load = complex(line["r"], line["x"])
  s = (load - line["z0"]) / (load + line["z0"])
  d = [i * 2 for i in range(91)]
  kui.smith("LINE", (("On the line", [s * cmath.exp(-2j * math.radians(v)) for v in d]),
    ("Load", s)), d, "length", "deg", line["z0"], "s")

def line_form():
  kui.form("TRANSMISSION LINE", (("Load R", "r", float), ("Load X", "x", float),
    ("Line Z0", "z0", float), ("Show", transmission_line)), line)

def dipole():
  # A function of the angle, in degrees
  def half_wave(a):
    s = math.sin(math.radians(a))
    if abs(s) < 1e-9: return 0
    return abs(math.cos(math.pi / 2 * math.cos(math.radians(a))) / s)
  kui.polar("ANTENNA PATTERN", (("Half-wave dipole", half_wave),
    ("Short dipole", lambda a: abs(math.sin(math.radians(a))))))

def nyquist():
  # Complex numbers. The loop is stable if the curve doesn't go around -1.
  w = [10 ** (i / 25 - 1) for i in range(76)]
  kui.polar("NYQUIST", (("G(jw)", [4 / (1 + 1j * v) ** 3 for v in w]), ("-1", -1)),
    w, "w", "rad/s")

CHARTS = (("Smith: antenna", antenna), ("Smith: transmission line", line_form),
  ("Polar: antenna pattern", dipole), ("Polar: Nyquist", nyquist))
kui.pick("CHARTS", [name for name, _ in CHARTS], lambda i: CHARTS[i][1]())
kui.run()
