# Simulates a circuit with SPICE and shows its progress. It also needs spice.mpy,
# from https://github.com/lucio-2005/fx-cg50-spice
import kui
import spice

values = {"r": 1.0, "c": 1.0}

def simulate():
  # EXIT cancels the simulation, and mistakes appear in a message
  try:
    tr, = spice.run("""RC step response
v1 in 0 pulse(0 5 0)
r1 in out %gk
c1 out 0 %gu
.tran 10u 20m
.end""" % (values["r"], values["c"]), kui.progress)
  except kui.Cancel: return
  except Exception as e: return kui.message(e)
  t, v = tr["time"], tr["v(out)"]
  def row(i):
    i = i * (len(t) - 1) // 50
    return "%6.2f ms  %.3f V" % (t[i] * 1000, v[i])
  kui.pick("V(OUT)", (51, row))

kui.form("RC CIRCUIT", (("R (kohm)", "r", float), ("C (uF)", "c", float),
  ("Simulate", simulate)), values)
kui.run()
