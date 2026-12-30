# SPICE: simulate circuits. A small demo of how kui and spice work together
# Shows: kui.netlist, spice.run with kui.progress, its results in kui.plot
# Needs spice.mpy next to kui.mpy: https://github.com/lucio-2005/fx-cg50-spice
import kui
from tbox import saved

def run(netlist):
  """Results of SPICE, or None without spice.mpy. EXIT cancels it, and mistakes in the
  circuit appear in a message."""
  try: import spice
  except ImportError: kui.message("This needs spice.mpy, next to kui.mpy")
  else: return spice.run(netlist, kui.progress)

def text():
  # A circuit written for SPICE: a resistor of 1k charges a capacitor of 1u
  results = run("""RC circuit
v1 in 0 pulse(0 5 0 1u)
r1 in out 1k
c1 out 0 1u
.tran 50u 5m
.end""")
  if not results: return
  p = results[0]
  kui.plot("CHARGING", p["time"], (("Input", p["v(in)"], "V"), ("Output", p["v(out)"], "V")), "t", "s")

def drawn():
  # A circuit drawn in the editor. F5 simulates it.
  kui.circuit_editor("DRAW AND RUN", saved.values, fkey=(">RUN", choose))

def choose():
  kui.pick("SIMULATE", ("Voltages in time", "Frequency response", "Constant voltages"),
    lambda i: (time, frequency, constant)[i]())

def simulate(analysis):
  """First result for the drawing, and its voltages as (name, signal of SPICE)"""
  # Each signal is (name, signal, unit, factor, place). Currents have no place.
  netlist, signals = kui.netlist(saved.values["circuit"], analysis)
  results = run(netlist)
  return results and results[0], [(s[0], s[1]) for s in signals if s[4]]

def time():
  p, voltages = simulate(".tran 50u 5m 0 25u")
  if p: kui.plot("TIME", p["time"], [(name, p[v], "V") for name, v in voltages[:8]], "t", "s")

def frequency():
  p, voltages = simulate(".ac dec 20 10 1meg")
  if not p: return
  # Only the first one: voltages with a name in the drawing, such as "out", are first.
  # vdb(out) and vp(out) are v(out) in decibels and its phase.
  name, v = voltages[0]
  kui.plot("FREQUENCY", p["frequency"], ((name, p["vdb" + v[1:]], "dB"),
    ("Phase", p["vp" + v[1:]], "deg")), "f", "Hz", "x")

def constant():
  p, voltages = simulate(".op")
  if p: kui.pick("VOLTAGES", ["%s: %s" % (name, kui.si(p[v], 4, "V")) for name, v in voltages])

EXAMPLES = (
  ("Draw a circuit and run it", drawn),
  ("Run a text for SPICE", text),
)
