# CIRCUITS: drawings of electric circuits, and an editor
# Shows: kui.circuit, kui.schematic, kui.circuit_editor
# Simulating them is in simulate.py.
import kui
import math
from tbox import saved

# One line for each part: name, position on the grid, direction and value
RLC = """
V1 1,1 down pulse 5V
wire 1,1 2,1
R1 2,1 right
wire 4,1 5,1
L1 5,1 right
wire 7,1 11,1
C1 10,1 down
node 11,1 out
wire 1,3 10,3
gnd 5,3
"""

def drawing():
  # In a screen of your own, together with other things
  def draw():
    kui.title("DIVIDER")
    kui.circuit(20, 40, "V1 0,0 down 9V\nR1 0,0 right 1k\nR2 2,0 down 2k\nwire 0,2 2,2\ngnd 0,2")
    kui.formula(270, 70, r"V_2=V_1\frac{R_2}{R_1+R_2}=6V", 0, 1, 1)
  kui.screen(draw)

def change_values():
  # The parts in the dictionary can be chosen with the arrows and changed with EXE
  values = {"R1": 100, "L1": 10e-3, "C1": 1e-6}
  def resonance():
    f = 1 / (2 * math.pi * math.sqrt(values["L1"] * values["C1"]))
    kui.message("Resonance at " + kui.si(f, 4, "Hz"))
  kui.schematic("RLC CIRCUIT", RLC, values, None, (("FREQ", resonance),))

def editor():
  # It changes the text in saved.values["circuit"]. EXE on a part opens its parameters,
  # and anywhere else adds a part.
  kui.circuit_editor("EDITOR", saved.values)

EXAMPLES = (
  ("Draw a circuit", drawing),
  ("Change its values", change_values),
  ("Circuit editor", editor),
)
