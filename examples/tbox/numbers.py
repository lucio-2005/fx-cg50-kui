# NUMBERS: units, prefixes, formulas and complex numbers
# Shows: kui.number, kui.phasor, kui.evaluate, kui.si
import kui
import math

def units():
  # In a field, try the fraction key, roots, powers and sin.
  # F5 and F6 change the prefix, and OPTN has physical constants.
  values = {"r": 4700, "c": 100e-9}
  kui.form("RC FILTER", (
    ("R", "r", kui.number("ohm")),
    ("C", "c", kui.number("F")),
    ("Cutoff", lambda: 1 / (2 * math.pi * values["r"] * values["c"]), kui.number("Hz")),
    # The second argument is the number of digits
    ("8 digits", lambda: 1 / (2 * math.pi * values["r"] * values["c"]), kui.number("Hz", 8)),
  ), values)

def complex_numbers():
  # Type 3+4i, or 5 SHIFT X,O,T 53 for a magnitude and an angle in degrees
  values = {"z": 3 + 4j}
  kui.form("COMPLEX NUMBERS", (
    ("Z", "z", kui.phasor("ohm")),
    ("With an angle", lambda: values["z"], kui.phasor("ohm", 4, True)),
    ("1/Z", lambda: 1 / values["z"], kui.phasor("S")),
  ), values)

def evaluate():
  # The same in your own code: a text becomes a number, and a number becomes a text
  text = kui.ask("Calculate this:", str, "1/(2*pi*sqrt(1m*100n))")
  if text: kui.message(text + "\n= " + kui.si(kui.evaluate(text), 6, "Hz"))

EXAMPLES = (
  ("Units and typed formulas", units),
  ("Complex numbers", complex_numbers),
  ("Calculate a text", evaluate),
)
