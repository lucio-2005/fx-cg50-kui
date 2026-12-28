# Graphs. Copy this file and kui.mpy to the calculator, then open this one.
# Left and right: cursor   up and down: other curve   + and -: zoom   F1: move
import kui
import math
from array import array

def functions():
  # x goes from the first to the last value, and kui calls the functions
  kui.plot("FUNCTIONS", (-10, 10), (("sin(x)", math.sin), ("sin(x)/x",
    lambda x: math.sin(x) / x), ("x^2/50", lambda x: x * x / 50)))

def measured():
  # Two curves with different units: the second one uses the axis on the right
  t = array("d", [i * 20e-6 for i in range(1000)])
  v = array("d", [5 - 5 * math.exp(-x / 3e-3) for x in t])
  i = array("d", [5e-3 * math.exp(-x / 3e-3) for x in t])
  kui.plot("CHARGING", t, (("Voltage", v, "V"), ("Current", i, "A")), "t", "s")

def filter():
  # Frequencies with equal steps on a logarithmic axis
  f = array("d", [10 ** (1 + i / 50) for i in range(251)])
  h = [1 / (1 + 1j * x / 1000) for x in f]
  gain = [20 * math.log(abs(z), 10) for z in h]
  phase = [math.degrees(math.atan2(z.imag, z.real)) for z in h]
  kui.plot("LOW-PASS FILTER", f, (("Gain", gain, "dB"), ("Phase", phase, "deg")),
    "f", "Hz", log="x")

def rain():
  kui.plot("RAIN EACH MONTH", (1, 12), (("Rain", [67, 73, 58, 81, 53, 34, 19, 37,
    73, 113, 115, 81], "mm", "bars"),), "month")

def shapes():
  # Each curve can have its own x values, and go anywhere
  a = [i * math.pi / 100 for i in range(201)]
  kui.plot("SHAPES", None, (
    ("Curve", ([math.sin(3 * t) for t in a], [math.sin(2 * t) for t in a])),
    ("Points", ([-.5, 0, .5], [.5, -.5, .5]), "", "points")))

PLOTS = (("Functions", functions), ("Two axes", measured),
  ("Logarithmic axis", filter), ("Bars", rain), ("Any curve and points", shapes))
kui.pick("GRAPHS", [name for name, _ in PLOTS], lambda i: PLOTS[i][1]())
kui.run()
