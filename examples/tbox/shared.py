# What all the tools have in common: settings, notes and how numbers are shown
import kui

DEFAULTS = {"name": "", "digits": 4, "complex": "a+jb", "z0": 50.0, "grid": True}
settings = dict(DEFAULTS)
notes = []
# A drawing to start with, for the circuit editor
drawing = {"circuit": "V1 2,2 down 9V\nR1 2,2 right 330\nD1 4,2 down led\nwire 2,4 4,4"}

def restore(saved):
  # The file can be missing or from another version
  if not isinstance(saved, dict): return
  settings.update(saved.get("settings", {}))
  notes.extend(saved.get("notes", []))
  drawing.update(saved.get("drawing", {}))

def state():
  return {"settings": settings, "notes": notes, "drawing": drawing}

# Types for fields and questions
def number(unit=""):
  return kui.number(unit, settings["digits"])

def complex_number(unit=""):
  return kui.phasor(unit, settings["digits"], settings["complex"] == "Angle")

def text(value, unit=""):
  """A value as text, such as 4.7kohm"""
  return kui.si(value, settings["digits"], unit, True)

def note(line):
  notes.append(line)
  kui.message("Added to the notes:\n" + line)
