# Simulates a circuit with SPICE and shows the graphs. It also needs spice.mpy,
# from https://github.com/lucio-2005/fx-cg50-spice
import kui
import spice

values = {"r": 100.0, "l": 10.0, "c": 1.0}

def unit(name):
  if name.startswith("vdb"): return "dB"
  if name.startswith("vp"): return "deg"
  return "A" if name.startswith("i") else "V"

def show(title, plot, names):
  """Graph of some signals of an analysis"""
  kui.plot(title, plot[plot.sweep], [(n, plot[n], unit(n)) for n in names],
    "t" if plot.sweep == "time" else "f", "s" if plot.sweep == "time" else "Hz",
    "x" if plot.xlog else "")

def simulate():
  # EXIT cancels the simulation, and mistakes appear in a message
  results = spice.run("""RLC circuit
v1 in 0 ac 1 pulse(0 5 0 1u)
r1 in a %g
l1 a out %gm
c1 out 0 %gu
.tran 10u 5m
.ac dec 50 10 100k
.end""" % (values["r"], values["l"], values["c"]), kui.progress)
  # SPICE chooses the order of the analyses, so look for them by their x axis
  plots = {p.sweep: p for p in results}
  kui.pick("RESULTS", ("Step response", "Frequency response"), lambda i:
    show("FREQUENCY RESPONSE", plots["frequency"], ("vdb(out)", "vp(out)")) if i else
    show("STEP RESPONSE", plots["time"], ("v(out)", "v(in)", "i(v1)")))

kui.form("RLC CIRCUIT", (("R (ohm)", "r", float), ("L (mH)", "l", float),
  ("C (uF)", "c", float), ("Simulate", simulate)), values)
kui.run()
