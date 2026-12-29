# Equations where any value can be found. Change the ones that you know, and press
# F1 on the one to find.
import kui
from math import pi, sqrt
from tbox import shared

H, C, Q, K, G = 6.62607015e-34, 299792458, 1.602176634e-19, 1.380649e-23, 9.80665

# Name, LaTeX, and for each value: key, label, unit, start and how it's calculated
# from the others, which are in v
EQUATIONS = (
  ("Ohm's law", r"V=RI", (
    ("V", "Voltage V", "V", 5, lambda v: v["R"] * v["I"]),
    ("R", "Resistance R", "ohm", 1000, lambda v: v["V"] / v["I"]),
    ("I", "Current I", "A", 5e-3, lambda v: v["V"] / v["R"]))),
  ("Resonance", r"f=\frac{1}{2\pi\sqrt{LC}}", (
    ("L", "Inductance L", "H", 1e-3, lambda v: 1 / (2 * pi * v["f"]) ** 2 / v["C"]),
    ("C", "Capacitance C", "F", 100e-9, lambda v: 1 / (2 * pi * v["f"]) ** 2 / v["L"]),
    ("f", "Frequency f", "Hz", 15915.494309, lambda v: 1 / (2 * pi * sqrt(v["L"] * v["C"]))))),
  ("Energy of a capacitor", r"E=\frac{1}{2}CV^2", (
    ("C", "Capacitance C", "F", 1e-3, lambda v: 2 * v["E"] / v["V"] ** 2),
    ("V", "Voltage V", "V", 10, lambda v: sqrt(2 * v["E"] / v["C"])),
    ("E", "Energy E", "J", .05, lambda v: v["C"] * v["V"] ** 2 / 2))),
  ("Noise of a resistor", r"V=\sqrt{4k_BTRB}", (
    ("T", "Temperature T", "K", 300, lambda v: v["V"] ** 2 / (4 * K * v["R"] * v["B"])),
    ("R", "Resistance R", "ohm", 1e4, lambda v: v["V"] ** 2 / (4 * K * v["T"] * v["B"])),
    ("B", "Bandwidth B", "Hz", 1e4, lambda v: v["V"] ** 2 / (4 * K * v["T"] * v["R"])),
    ("V", "Noise V", "V", 1.28716e-6, lambda v: sqrt(4 * K * v["T"] * v["R"] * v["B"])))),
  ("Energy of a photon", r"E=\frac{hc}{\lambda}", (
    ("l", "Wavelength", "m", 550e-9, lambda v: H * C / (v["E"] * Q)),
    ("E", "Energy E", "eV", 2.2542582, lambda v: H * C / (v["l"] * Q)))),
  ("Pendulum", r"T=2\pi\sqrt{\frac{l}{g}}", (
    ("l", "Length l", "m", 1, lambda v: G * (v["T"] / (2 * pi)) ** 2),
    ("T", "Period T", "s", 2.0064093, lambda v: 2 * pi * sqrt(v["l"] / G)))),
)

def solve(i):
  name, latex, items = EQUATIONS[i]
  values = {key: start for key, _, _, start, _ in items}
  functions = {key: function for key, _, _, _, function in items}

  # kui calls this for the marked value after each change of the others. An error,
  # such as a division by zero, appears in a message.
  def find(key): return functions[key](values)

  def note():
    shared.note(name + ": " + " ".join(["%s=%s" % (key, shared.text(values[key], unit))
      for key, _, unit, _, _ in items]))

  def view():
    def draw():
      kui.title(name)
      kui.formula(198, 80, latex, 0, 1)
    kui.screen(draw)

  kui.form(name, [(label, key, shared.number(unit)) for key, label, unit, _, _ in items],
    values, None, (None, ("NOTE", note), None, None, None, (">VIEW", view)), find)

def open():
  kui.pick("SOLVER", [e[0] for e in EQUATIONS], solve)
