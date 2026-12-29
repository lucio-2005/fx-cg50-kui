# A circuit whose values can be changed, and an editor to draw one. The simulation
# needs spice.mpy next to kui.mpy, from https://github.com/lucio-2005/fx-cg50-spice
import kui
from tbox.shared import drawing

# One line for each part: name, position on the grid, direction and value. The
# values of the parts in the dictionary are written by kui.
CIRCUIT = """
V1 1,1 down pulse 5V
wire 1,1 2,1
R1 2,1 right
wire 4,1 5,1
L1 5,1 right
wire 7,1 10,1
C1 9,1 down
node 10,1 out
wire 1,3 9,3
gnd 5,3
"""
values = {"R1": 100, "L1": 10e-3, "C1": 1e-6}

NETLIST = """RLC circuit
v1 in 0 ac 1 pulse(0 5 0 1u)
r1 in a %g
l1 a out %g
c1 out 0 %g
.tran 10u 5m
.ac dec 50 10 100k
.end"""

def step(p):
  kui.plot("STEP RESPONSE", p["time"], (("Output", p["v(out)"], "V"),
    ("Input", p["v(in)"], "V"), ("Current", p["i(v1)"], "A")), "t", "s")

def frequency(p):
  kui.plot("FREQUENCY RESPONSE", p["frequency"], (("Gain", p["vdb(out)"], "dB"),
    ("Phase", p["vp(out)"], "deg")), "f", "Hz", "x")

def simulate():
  # This is here and not at the top, as the drawing doesn't need it
  try: import spice
  except ImportError:
    kui.message("This needs spice.mpy, next to kui.mpy")
    return
  # EXIT cancels it, and mistakes in the circuit appear in a message
  results = spice.run(NETLIST % (values["R1"], values["L1"], values["C1"]), kui.progress)
  # SPICE chooses the order of the analyses, so look for them by their x axis
  plots = {p.sweep: p for p in results}
  kui.pick("RESULTS", ("Step response", "Frequency response"), lambda i:
    frequency(plots["frequency"]) if i else step(plots["time"]))

def rlc():
  # Arrows: choose a part   EXE: change its value
  kui.schematic("RLC CIRCUIT", CIRCUIT, values, None, (("RUN", simulate),))

def draw():
  # The editor changes the text in drawing["circuit"], which is written like the
  # one above. toolbox.py saves it at the end.
  kui.circuit_editor("DRAWING", drawing, fkey=(">VIEW", view))

def view():
  kui.schematic("DRAWING", drawing["circuit"])

def open():
  kui.pick("CIRCUITS", ("RLC circuit", "Draw a circuit"), lambda i: (rlc, draw)[i]())
