# A small app with a bit of everything: a menu, a form, a formula and a graph.
# Arrows and EXE, or 1 to 4: open   EXIT: back
import kui

values = {"v": 5, "r": 1000}

def current():
  return values["v"] / values["r"]

def calculate():
  # The form changes the values, and the results follow them
  kui.form("OHM'S LAW", (
    ("Voltage", "v", kui.number("V")),
    ("Resistance", "r", kui.number("ohm")),
    ("Current", current, kui.number("A")),
    ("Power", lambda: values["v"] * current(), kui.number("W"))), values)

def formula():
  def draw():
    kui.title("OHM'S LAW")
    kui.line(0, "The current is the voltage")
    kui.line(1, "divided by the resistance:")
    kui.formula(198, 100, r"I=\frac{V}{R}", 0, 1)
  kui.screen(draw)

def graph():
  # The current for each voltage
  kui.plot("OHM'S LAW", (0, 10), [("I", lambda v: v / values["r"], "A")], "V", "V")

def about():
  kui.message("Made with kui")

# Name, color, formula on the icon, function that opens it
kui.menu("FIRST APP", (
  ("Calculate", 0x039f, r"\frac{V}{R}", calculate),
  ("Formula", 0x7a9e, r"V=RI", formula),
  ("Graph", 0xe460, r"I(V)", graph),
  ("About", 0xd0c8, r"?", about)))
# This shows the menu, and waits until EXIT closes it
kui.run()
