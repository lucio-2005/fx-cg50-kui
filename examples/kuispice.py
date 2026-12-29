# Simulates a circuit with SPICE and shows the graphs. It also needs spice.mpy,
# from https://github.com/lucio-2005/fx-cg50-spice
# On the simulation: EXIT cancels it
import kui
import spice

values = {"r": 100, "l": 10e-3, "c": 1e-6}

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
  # Mistakes in the circuit appear in a message
  results = spice.run(NETLIST % (values["r"], values["l"], values["c"]), kui.progress)
  # SPICE chooses the order of the analyses, so look for them by their x axis
  plots = {p.sweep: p for p in results}
  kui.pick("RESULTS", ("Step response", "Frequency response"), lambda i:
    frequency(plots["frequency"]) if i else step(plots["time"]))

kui.form("RLC CIRCUIT", (
  ("R", "r", kui.number("ohm")),
  ("L", "l", kui.number("H")),
  ("C", "c", kui.number("F")),
  ("Simulate", simulate)), values)
kui.run()
