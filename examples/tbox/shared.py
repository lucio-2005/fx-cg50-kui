# What all the tools have in common: settings, notes and how numbers are shown
import kui

DEFAULTS = {"name": "", "digits": 4, "complex": "a+jb", "z0": 50.0, "grid": True}
settings = dict(DEFAULTS)
notes = []

def restore(saved):
  # The file can be missing or from another version
  if not isinstance(saved, dict): return
  settings.update(saved.get("settings", {}))
  notes.extend(saved.get("notes", []))

def state():
  return {"settings": settings, "notes": notes}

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
