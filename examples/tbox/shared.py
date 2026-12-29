# What all the tools have in common: settings, notes and how numbers are shown
import kui

DEFAULTS = {"name": "", "digits": 4, "complex": "a+jb", "z0": 50.0, "grid": True}
settings = dict(DEFAULTS)
notes = []
# A drawing to start with, for the circuit editor, and how it's simulated
drawing = {"circuit": """V1 0,4 down ac 100mV freq=1k
wire 0,4 1,4
C1 1,4 right 10uF
wire 3,4 8,4
vcc 9,1 12V
wire 5,2 5,1 9,1
R1 5,2 down 47k
R2 5,4 down 10k
R3 9,1 down 3.9k
wire 9,3 13,3
node 13,3 out
Q1 8,4 right BC547 bf=300
R4 9,5 down 1k
wire 5,6 5,7
gnd 0,6
gnd 5,7
gnd 9,7"""}
simulation = {"kind": "Time", "end": 5e-3, "low": 10.0, "high": 1e6, "source": "", "from": 0.0, "to": 5.0}

def restore(saved):
  # The file can be missing or from another version
  if not isinstance(saved, dict): return
  settings.update(saved.get("settings", {}))
  notes.extend(saved.get("notes", []))
  drawing.update(saved.get("drawing", {}))
  simulation.update(saved.get("simulation", {}))

def state():
  return {"settings": settings, "notes": notes, "drawing": drawing, "simulation": simulation}

# Types for fields and questions
def number(unit=""):
  return kui.number(unit, settings["digits"])

def complex_number(unit=""):
  return kui.phasor(unit, settings["digits"], settings["complex"] == "Angle")

def text(value, unit=""):
  """A value as text, such as 4.7kohm"""
  return kui.si(value, settings["digits"], unit, True)

def spice():
  """The simulator, or None. The rest of the toolbox doesn't need it."""
  try: import spice
  except ImportError: kui.message("This needs spice.mpy, next to kui.mpy")
  else: return spice

def note(line):
  notes.append(line)
  kui.message("Added to the notes:\n" + line)
