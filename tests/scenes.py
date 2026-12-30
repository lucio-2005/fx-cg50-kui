# Screens drawn by the tests, on the calculator and on a computer
import kui
import gint
from array import array

MISTAKES = (r"\foo{y}+1", r"\frac{a}{b", r"\frac", "", r"\vec{}+\sqrt[", "}}x^",
  r"\begin{foo}a&b\end{bar}", r"\left(\left(x\right]", "{" * 300,
  r"\frac{" * 40, "x" * 300, r"\begin{matrix}a\\b\\c\end{matrix}", "\\", "^^")

def icons():
  kui.icons("TITLE", [("Icon %d" % i, 0x7a1f + 997 * i, "x_{%d}" % i)
    for i in range(18)], 13)

def rows():
  kui.status(("Math", "Rad", "Norm1"))
  for i in range(7):
    kui.line(i, "Row %d :0123 ABC xyz" % i, i == 2, 0xf800 if i == 5 else 0)
  kui.scrollbar(3, 20)
  kui.fkeys(("JUMP", "DELETE", ">MAT", "MATH", "", ">MENU"))

def edges():
  kui.title("A TITLE THAT IS LONGER THAN THE WHOLE SCREEN, SO IT'S CUT")
  kui.line(6, "A line that is also longer than the whole screen")
  for x, y in ((-20, 30), (380, 60), (100, -10), (150, 215), (-9999, 9999)):
    kui.formula(x, y, r"\sqrt{\frac{a}{b}}+\left(\sum_{i=0}^{n}i\right)", 0x001f)

def mistakes():
  kui.title("MISTAKES")
  for i, s in enumerate(MISTAKES):
    kui.formula(8 + 130 * (i % 3), 26 + 34 * (i // 3), s)

def formulas(page):
  def draw():
    kui.status(("Page",))
    for i, (_, s) in enumerate(page):
      kui.formula(8 + 190 * (i % 2), 26 + 46 * (i // 2), s)
  return draw

PAGES = (
  (("Quadratic formula", r"x=\frac{-b\pm\sqrt{b^2-4ac}}{2a}"),
   ("Exponential", r"e^x=\sum_{n=0}^{\infty}\frac{x^n}{n!}"),
   ("Limit", r"\lim_{x\to 0}\frac{\sin x}{x}=1"),
   ("Taylor remainder", r"\int_a^b\frac{(b-t)^{n+1}}{n!}\,dt"),
   ("Binomial", r"\binom{n}{k}=\frac{n!}{k!(n-k)!}"),
   ("Absolute value", r"|x|=\begin{cases}x&x\ge 0\\-x&x<0\end{cases}"),
   ("Cube root", r"\sqrt[3]{\frac{a}{b}}=\frac{\sqrt[3]{a}}{\sqrt[3]{b}}"),
   ("Gauss", r"\int_{-\infty}^{\infty}e^{-x^2}dx=\sqrt{\pi}")),
  (("Line impedance", r"Z_0=\sqrt{\frac{R+j\omega L}{G+j\omega C}}"),
   ("Reflection", r"\Gamma=\frac{Z_L-Z_0}{Z_L+Z_0}"),
   ("RC discharge", r"v(t)=V_0 e^{-\frac{t}{RC}}"),
   ("Second order", r"H(s)=\frac{\omega_0^2}{s^2+2\zeta\omega_0 s+\omega_0^2}")),
  (("Lorentz force", r"\vec{F}=q\left(\vec{E}+\vec{v}\times\vec{B}\right)"),
   ("Ampere-Maxwell", r"\nabla\times\vec{H}=\vec{J}+\frac{\partial\vec{D}}{\partial t}"),
   ("Matrix", r"\begin{bmatrix}\frac{1}{2}&5\\-1&a+b\end{bmatrix}")),
)

def press(names):
  for name in names.split(): kui._press(getattr(gint, "KEY_" + name))

FIELDS = (("Name", "name", str), ("Number", "n", int), ("On", "on", bool),
  ("Choice", "choice", ("One", "Two", "A long option")), ("Button", press),
  ("A label that is too long", "long", str), ("Decimal", "x", float),
  ("Time", "t", (lambda t: "%d s" % t, lambda s: int(s[:-2]))),
  ("Many", "many", ("a", "b", "c", "d", "e", "f", "g")))

def form(keys):
  def draw():
    values = {"name": "caff\u00e8", "long": "0123456789" * 5, "x": 2.5, "t": 7}
    kui.form("FORM", FIELDS, values, None, ((">MENU", kui.back),))
    press(keys)
    kui._draw()
    kui.back()
  return draw

FORMS = [form(k) for k in ("", "DOWN DOWN", "DOWN DOWN DOWN RIGHT RIGHT",
  # Typing: ALPHA locked, SHIFT, small letters, table of symbols
  "EXE LOG F5 LOG", "1 SHIFT", "EXE F6 RIGHT DOWN", "UP UP UP UP EXE SHIFT LEFT",
  "UP UP UP UP RIGHT", "DOWN NEG NEG EXE", "UP", "DOWN DOWN DOWN DOWN")]

# Numbers with units, results and an unknown
OHM = {"v": 5.0, "r": 4700.0, "i": 0.0, "z": 3 + 4j}
def find(key):
  if key == "i": return OHM["v"] / OHM["r"]
  if key == "r": return OHM["v"] / OHM["i"]
  return OHM["r"] * OHM["i"]
def ohm(keys):
  def draw():
    OHM.update({"v": 5.0, "r": 4700.0, "i": 0.0})
    kui.form("OHM", (("V", "v", kui.number("V")), ("R", "r", kui.number("ohm")),
      ("I", "i", kui.number("A")), ("Z", "z", kui.phasor("ohm")),
      ("Z polar", "z", kui.phasor("ohm", polar=True)),
      ("Power", lambda: OHM["v"] * OHM["i"], kui.number("W")),
      ("Mistake", lambda: 1 / 0, float)), OHM, find=find)
    press(keys)
    kui._draw()
    kui.back()
  return draw
FRACTION = "FRAC 1 DOWN 2 SHIFT EXP SHIFT SQUARE 4 DOT 7 EXP 3 RIGHT MUL 1 0 POWER NEG 7"
NUMBERS = [ohm(k) for k in ("", "DOWN DOWN F1 UP 2 DOT 2 F6 EXE", "DOWN EXE",
  "DOWN 5 EXP 6", FRACTION, "3 MUL 5 FRAC F6",
  "LEFTP 1 FRAC 2 RIGHT RIGHTP SQUARE ADD SHIFT SQUARE FRAC 3 SQUARE ADD 4 SQUARE DOWN 1 0 POWER NEG 6",
  "DOWN 1 FRAC 1 FRAC 4 7 RIGHT ADD FRAC 1 DOWN 1 0 0 SQUARE", "DOWN DOWN 2 DOT 5 EXP 1 6 EXE",
  "DOWN DOWN 4 EXP NEG 2 1 EXE UP", "UP UP UP 5 SHIFT XOT 3 0 DIV 2 SUB SIN 3 0 RIGHTP SHIFT TAN 2",
  "SHIFT POWER 5 RIGHT 3 2 RIGHT ADD SHIFT LEFTP FRAC 8 DOWN 2 7 RIGHT RIGHT ADD SHIFT POWER 1 2 RIGHT 5",
  "OPTN", "OPTN UP UP UP UP UP", "OPTN DOWN DOWN EXE MUL OPTN DOWN DOWN DOWN EXE SQUARE FRAC OPTN UP UP UP EXE",
  "UP UP UP " + FRACTION, "1 ADD " + "2 ADD 3 MUL " * 9 + "LEFT " * 4, "1 " + "FRAC 1 ADD 2 " * 6,
  "1 " + "FRAC 1 ADD 2 " * 6 + "UP " * 5, "SHIFT SQUARE EXE", "DOWN 1 LEFTP EXE", "UP UP")]

def pick(items, keys):
  def draw():
    kui.pick("LIST", items, None, (("ADD", press), None, (">MENU", kui.back)))
    # The page only follows the keys when it's drawn
    for k in keys.split(): press(k); kui._draw()
    kui._draw()
    kui.back()
  return draw

# Windows over a screen, without waiting for an answer
def window(open, keys=""):
  def draw():
    kui._test(True)
    kui.pick("LIST", ["Item %d" % i for i in range(9)], None, (("ADD", press),))
    open()
    press(keys)
    kui._draw()
    kui.back()
    kui.back()
    kui._test(False)
  return draw

LONG = "This message is longer than one line, so it's split at the spaces."
LISTS = [pick([], ""), pick(["Row", "caff\u00e8", "x" * 50] * 4, "DOWN DOWN RIGHT"),
  pick((1000000, lambda i: "Item %d" % i), "UP LEFT UP"), pick(["a", 2.5, None], "UP")]
WINDOWS = [window(f, k) for f, k in ((lambda: kui.message("Short"), ""),
  (lambda: kui.message(LONG), ""), (lambda: kui.message("a\n\n" + "b" * 200), ""),
  (lambda: kui.confirm("Delete this?\nItem 3"), ""),
  (lambda: kui.ask("Name?"), "LOG F5 LOG"), (lambda: kui.ask("How many?", int, 12), "3"),
  (lambda: kui.ask("Value?", float), "NEG NEG EXE"),
  (lambda: kui.ask("Resistance?", kui.number("ohm"), 4700), "MUL 2"),
  (lambda: kui.ask("Value?", float), FRACTION),
  (lambda: kui.ask("Name?", str, "x" * 60), "F6 DOWN"))]

# Graphs
T = array("d", [i / 1000 for i in range(501)])
DECAY = array("f", [4 - 8 * t if t < .25 else 16 * (t - .25) for t in T])
PARABOLA = [1e-3 * t * t for t in T]
def graph(keys, *args, **options):
  def draw():
    kui.plot("GRAPH", *args, **options)
    for k in keys.split(): kui._draw(); press(k)
    kui._draw()
    while kui._blocks(): kui.back()
  return draw
TWO = (T, [("v(out)", DECAY, "V"), ("i(r1)", PARABOLA, "A")], "time", "s")
def inverse(x): return 1 / x
GRAPHS = [graph("", *TWO), graph("F1", *TWO), graph("ADD ADD ADD DOWN RIGHT", *TWO),
  graph("F1 ADD RIGHT UP", *TWO), graph("F3 F2 EXIT", *TWO), graph("F4", *TWO),
  graph("", (1, 1e6), [("1/f", inverse, "V")], "f", "Hz", "xy"),
  graph("ADD ADD ADD", (1, 1e6), [("1/f", inverse, "dB")], "f", "Hz", "x"),
  graph("F1", (-4, 4), [("1/x", inverse), ("x", float)], y=(-3, 3)),
  graph("RIGHT", None, [("Bars", [3, 5, -2, 7, 1, 4], "", "bars")]),
  graph("F1", None, [("Line", ([0, 1, 1, 0, 0], [0, 0, 1, 1, .5])),
    ("Points", ([.5, .2], [.5, .7]), "", "points")])]

# Charts: known impedances, the grids, zoom, and polar
IMPEDANCES = [25 + 5j * (i - 10) for i in range(31)]
def chart(keys, function, *args, **options):
  def draw():
    function("CHART", *args, **options)
    for k in keys.split(): kui._draw(); press(k)
    kui._draw()
    while kui._blocks(): kui.back()
  return draw
KNOWN = [("Short", 0), ("Open", float("inf")), ("Matched", 50), ("j50", 50j)]
LINE = [("Z", IMPEDANCES), ("Load", 100 - 25j)]
FREQUENCIES = [1e6 * (i + 1) for i in range(31)]
SPIRAL = [(i / 40) * (1j if i % 2 else 1) for i in range(41)]
CHARTS = [chart("", kui.smith, KNOWN), chart("F1", kui.smith, KNOWN, kind="z"),
  chart("RIGHT RIGHT F4", kui.smith, LINE, FREQUENCIES), chart("F3 F1", kui.smith, LINE),
  chart("F3 F3 DOWN", kui.smith, LINE), chart("ADD ADD RIGHT", kui.smith, LINE),
  chart("RIGHT", kui.polar, [("Spiral", SPIRAL), ("Two", ([0, 90], [.5, .25]))]),
  chart("F1", kui.polar, [("Circle", lambda a: 2), ("Points", [1, 1j, -3], "points")])]

def free():
  kui.title("FREE DRAWING")
  for i in range(3):
    for j in range(3):
      kui.text(20 + 176 * j, 40 + 30 * i, "Size %d" % i, 0x1f << 5 * i, i, j)
  kui.rect(-10, 140, 50, 180, 0xfd20)
  kui.rect(350, 150, 9999, 9999, 0x001f)
  kui.rect(100, 160, 90, 170, 0)
  kui.text(390, 200, "Cut at the side")
  kui.text(-20, -5, "Cut")
# Tables and matrices
def table(keys, rows, *args, **kw):
  def draw():
    kui.table("TABLE", [list(r) for r in rows], *args, **kw)
    for k in keys.split(): press(k); kui._draw()
    kui._draw()
    kui.back()
  return draw
MATRIX = [[1.0, -0.5, 1 / 3], [-1.5e-7, 123456.0, -2e20], [0, 12345678.9, 2.5]]
LARGE = [[i * j / 7 for j in range(12)] for i in range(30)]
PARTS = [["Resistor", 4700.0, 10, True, "THT"], ["Ceramic capacitor", 100e-9, 25, False, "SMD"],
  ["pqgy", 2.2e16], ["", None, None, None, None]]
NAMES = (("Part", str), ("Value", kui.number("ohm")), ("Count", int, 5), ("Bought", bool), ("Case", ("THT", "SMD")))
TABLES = [table("", MATRIX, None, float, resize=True), table("DOWN RIGHT", MATRIX), table("F1", MATRIX, None, float, resize=True),
  table("RIGHT DOWN", [[1, 2 + 3j], [-1.5j, 1e5 - 1e-5j]], None, kui.phasor("V"), width=14),
  table("DOWN " * 20 + "RIGHT " * 7, LARGE, None, float), table("DOWN 1 FRAC 3", MATRIX, None, float),
  table("RIGHT 5 0 FRAC 7 FRAC 2 F6", MATRIX, None, kui.number("ohm")), table("RIGHT", PARTS, NAMES, resize=True),
  table("DOWN RIGHT RIGHT RIGHT RIGHT", PARTS, NAMES), table("DOWN DOWN RIGHT", PARTS, NAMES), table("EXE", PARTS, NAMES),
  table("RIGHT RIGHT NEG NEG EXE", PARTS, NAMES), table("", [], NAMES), table("F1 F3 F3", [], NAMES, resize=True),
  table("", [["a" * 60, 1]], ("A long name for this column", ("Second", None)), width=30)]

def latex():
  kui.title("MATRICES")
  kui.formula(8, 40, kui.mat_latex([[1, 2.5], [-1 / 3, 1e-9]]))
  kui.formula(8, 90, kui.mat_latex([[1j, 2 - 1j], [-3.5j, 4 + 0j]]))
  kui.formula(200, 40, kui.mat_latex([1, 2, 3], 2))
TABLES.append(latex)

# Matrices in a form
def matrices(keys):
  def draw():
    v = {"a": [[1.0, 2.0, 3.0], [4.0, 5.0, 6.0]], "z": [[1j, 2.0]]}
    kui.form("MATRICES", (("A", "a", [float]), ("Z", "z", [kui.phasor("ohm")]),
      ("A^T", lambda: kui.mat_transpose(v["a"]), [float]), ("Mistake", lambda: 1 / 0, [float])), v)
    press(keys)
    kui._draw()
    while kui._blocks() > before: kui.back()
  before = 0
  return draw
TABLES += [matrices(k) for k in ("", "DOWN", "DOWN DOWN", "UP EXE", "EXE", "EXE 9 EXE EXIT", "DOWN EXE", "DOWN DOWN EXE")]

# Circuits: every part in all directions, and the ones of the SPICE examples
def circuit(text, x=8, y=30):
  def draw():
    kui.title("CIRCUIT")
    kui.circuit(x, y, text)
  return draw
def turned(parts):
  text = ""
  for i, p in enumerate(parts):
    for k, (direction, x, y) in enumerate((("right", 0, 1), ("down", 6, 0), ("left", 12, 1), ("up", 16, 2))):
      if p[0] in "QMUJ": x, y = ((0, 1), (7, 0), (12, 1), (17, 2))[k]
      text += "%s %d,%d %s %s\n" % (p.split(" ")[0], x, y + 4 * i, direction, " ".join(p.split(" ")[1:]))
  return circuit(text)
RLC = """V1 1,1 down pulse 5V
wire 1,1 2,1
R1 2,1 right 100
wire 4,1 5,1
L1 5,1 right 10mH
wire 7,1 10,1
C1 9,1 down 1uF
node 10,1 out
wire 1,3 9,3
gnd 5,3"""
RECTIFIER = """V1 1,1 down ac 6V
wire 1,1 2,1
D1 2,1 right 1N4148
wire 4,1 9,1
C1 6,1 down polar 47uF
R1 8,1 down 1k
node 9,1 out
wire 1,3 8,3
gnd 4,3"""
AMPLIFIER = """V1 1,4 down ac 1V
C1 1,4 right 10uF
wire 3,4 8,4
vcc 9,1 12V
wire 5,2 5,1 9,1
R1 5,2 down 47k
R2 5,4 down 10k
R3 9,1 down 3.9k
wire 9,3 13,3
node 13,3 out
Q1 8,4 right BC547
R4 9,5 down 1k
wire 5,6 5,7
gnd 1,6
gnd 5,7
gnd 9,7"""
INVERTER = """node 0,1 in
R1 0,1 right 1k
wire 2,1 3,1
U1 3,1 right
wire 3,3 3,4
gnd 3,4
wire 2,1 2,-1 3,-1
R2 3,-1 right 10k
wire 5,-1 7,-1 7,2 6,2
wire 7,2 8,2
node 8,2 out"""
PARTS = "Q1 1,1 right BC547\nM1 5,1 right pmos kp=1m\nD1 1,4 right schottky\nV1 5,4 right pulse 5V period=1m\nS1 9,4 right t=1m\nD2 9,1 right zener 5.1V\nvcc 12,3 Vdd"
CIRCUITS = [turned(p) for p in (("R1 4.7k", "R2 box 1k", "R3 var 1k"), ("L1 10mH", "L2 core 1H", "C1 1nF"), ("C2 polar 1uF", "D1", "D2 led red"),
  ("D3 zener 5V1", "S1", "S2 closed"), ("V1 5V", "V2 ac 230V", "V3 pulse"), ("V4 battery 9V", "I1 1mA", "I2 ac 1A"),
  ("Q1", "Q2 pnp BC557", "Q3 flip"), ("M1", "M2 pmos", "M3 flip BS170"), ("U1 LM358",), ("U2 flip",), ("T1 10:1",), ("J1", "J2 pjf 2N5460", "J3 flip"), ("D4 schottky", "R4 1k", "S3"))]
def schematic(keys, text, values):
  def draw():
    kui.schematic("SCHEMATIC", text, dict(values), None, (("RUN", None),))
    press(keys)
    kui._draw()
    kui.back()
  return draw
PARTS_RLC = {"V1": 5, "R1": 100, "L1": 10e-3, "C1": 1e-6}
CIRCUITS += [schematic("RIGHT", RLC, PARTS_RLC), schematic("RIGHT RIGHT 4 DOT 7 F5", RLC, PARTS_RLC), schematic("", AMPLIFIER, {}),
  schematic("DOWN DOWN RIGHT", "R1 0,0 down\nR2 0,12 down\nR3 30,12 down 1\nwire 0,2 0,12\nwire 0,14 30,14", {"R1": 1, "R2": 2.2e3, "R3": 3e16}),
  schematic("DOWN DOWN RIGHT RIGHT", "R1 0,0 down\nR2 30,12 down 4", {})]
def editor(keys, text=""):
  def draw():
    kui.circuit_editor("EDITOR", {"circuit": text}, fkey=("RUN", kui.back))
    press(keys)
    kui._draw()
    while kui._blocks(): kui.back()
  return draw
CIRCUITS += [editor(k) for k in ("", "EXE", "F1 DOWN DOWN RIGHT RIGHT RIGHT RIGHT EXE F1 F2", "F1 EXE EXE 4 DOT 7 F6", "F1 EXE EXE 1 EXE F2 RIGHT RIGHT DOWN DOWN DOWN", "F1 DOWN DOWN DOWN RIGHT RIGHT EXE EXE LOG")]
CIRCUITS += [editor(k, RLC) for k in ("RIGHT RIGHT", "F6", "DOWN DOWN RIGHT RIGHT", "F3 LEFT", "DOWN " * 12, "F6", "F6 F3")]
CIRCUITS += [editor(k, PARTS) for k in ("EXE", "RIGHT RIGHT RIGHT RIGHT EXE DOWN DOWN 2 DOT 5", "DOWN DOWN DOWN EXE DOWN", "F1 UP")]
CIRCUITS += [circuit(RLC), circuit(RECTIFIER), circuit(AMPLIFIER), circuit(INVERTER)]

def large():
  kui.title("LARGE FORMULAS")
  for x, y, align, s in ((8, 30, 0, PAGES[0][0][1]), (390, 30, 2, r"\sum_{n=1}^\infty\frac{1}{n^2}=\frac{\pi^2}{6}"),
      (8, 110, 0, r"\left(\begin{bmatrix}1&\hat{x}\\\vec{y}&\sqrt[3]{a}\end{bmatrix}\right)"), (300, 120, 1, r"\int_0^\infty e^{-x^2}dx=\frac{\sqrt{\pi}}{2}"),
      (350, 200, 0, r"\frac{a}{b}+c"), (-20, 190, 0, r"\Omega=\{x\}")): kui.formula(x, y, s, 0x001f, align, 1)

SCENES = [icons, rows, edges, mistakes] + [formulas(p) for p in PAGES] + FORMS + LISTS + WINDOWS + [free, large] + GRAPHS + CHARTS + NUMBERS + TABLES + CIRCUITS
