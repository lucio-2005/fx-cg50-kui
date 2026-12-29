# Simulates the circuit of the editor with SPICE
import math
import kui
from tbox.shared import drawing, simulation, number, spice, text

fields = []

def sources():
  return [l.split()[0] for l in drawing["circuit"].split("\n")
    if l[:1] in ("V", "v", "I", "i") and l[:3] != "vcc"] or ["-"]

def show(key="kind"):
  """The fields for the chosen analysis"""
  if key != "kind": return
  fields[:] = [("Analysis", "kind", ("Time", "Freq.", "Sweep", "DC"))] + {
    "Time": [("Time", "end", number("s"))],
    "Freq.": [("Lowest", "low", number("Hz")), ("Highest", "high", number("Hz"))],
    "Sweep": [("Source", "source", sources()), ("From", "from", number()), ("To", "to", number())],
    "DC": []}[simulation["kind"]] + [("Run", run)]

def run():
  simulator = spice()
  if not simulator: return
  s = simulation
  kind = s["kind"]
  # The circuit as text for SPICE, and what can be shown. Mistakes in the circuit
  # appear in a message.
  netlist, signals = kui.netlist(drawing["circuit"], {
    "Time": ".tran %g %g 0 %g" % (s["end"] / 100, s["end"], s["end"] / 200),
    "Freq.": ".ac dec 20 %g %g" % (s["low"], s["high"]),
    "Sweep": ".dc %s %g %g %g" % (s["source"], s["from"], s["to"], (s["to"] - s["from"]) / 100),
    "DC": ".op"}[kind])
  p = simulator.run(netlist, kui.progress)[0]
  if kind == "DC": return point(p, signals)
  names = [("Voltage " if i[4] else "Current ") + i[0] for i in signals]
  kui.pick("RESULTS", names, lambda i: graph(p, signals[i:i + 1]),
    (("ALL V", lambda: graph(p, [i for i in signals if i[4]][:8])),))

def graph(p, signals):
  x = p[p.sweep]
  if p.sweep == "frequency":
    # Decibels and phase: v(out) is vdb(out) and vp(out)
    curves = []
    for name, s, unit, factor, place in signals:
      db = 20 * math.log(abs(factor)) / math.log(10)
      curves.append((name, [y + db for y in p[s[0] + "db" + s[1:]]], "dB"))
      if len(signals) == 1: curves.append(("Phase", p[s[0] + "p" + s[1:]], "deg"))
    kui.plot("FREQUENCY RESPONSE", x, curves, "f", "Hz", "x")
  else:
    curves = [(name, p[s] if factor == 1 else [y * factor for y in p[s]], unit)
      for name, s, unit, factor, place in signals]
    if p.sweep == "time": kui.plot("TIME", x, curves, "t", "s")
    else: kui.plot("SWEEP", x, curves, simulation["source"])

def point(p, signals):
  """Write the voltages in the drawing"""
  values = [(i[0], text(p[i[1]] * i[3], i[2]), i[4]) for i in signals]
  # Without the values of the parts, there's more space. Words such as pnp stay.
  lines = [l if l[:1] == l[:1].lower() else " ".join([w for i, w in enumerate(l.split())
    if i < 3 or w.isalpha() and w == w.lower()]) for l in drawing["circuit"].split("\n")]
  for name, value, place in values:
    if not place or name == value: continue
    for i, l in enumerate(lines):
      if l.split()[:1] == ["node"] and l.split()[2:] == [name]:
        lines[i] += " " + value
        break
    else: lines.append("node %d,%d %s" % (place + (value,)))
  kui.schematic("VOLTAGES", "\n".join(lines), fkeys=((">LIST", lambda: kui.pick("VALUES",
    ["%s: %s" % v[:2] for v in values])),))

def open():
  if simulation["source"] not in sources(): simulation["source"] = sources()[0]
  show()
  kui.form("SIMULATION", fields, simulation, show)
