# Settings that the other tools use. toolbox.py saves them at the end.
import kui
from tbox.shared import settings, DEFAULTS, number

def changed(key):
  if key == "digits": settings[key] = min(max(settings[key], 2), 8)

def reset():
  if kui.confirm("Go back to the first settings?"): settings.update(DEFAULTS)

def open():
  kui.form("SET UP", (
    # The title of the menu, the next time
    ("Name", "name", str),
    ("Digits", "digits", int),
    ("Complex", "complex", ("a+jb", "Angle")),
    ("Line Z0", "z0", number("ohm")),
    ("Sketch grid", "grid", bool),
    ("Reset", reset),
  ), settings, changed)
