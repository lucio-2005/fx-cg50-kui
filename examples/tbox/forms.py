# FORMS: fields that read and change a dictionary
# Shows: kui.form, every type of field, results, values that follow each other
import kui

def types():
  values = {"name": "Lamp", "count": 3, "weight": .25, "on": True, "size": "M", "r": 4700, "time": 90}
  # A type of your own is two functions: value to text, and text to value
  def to_text(s): return "%d:%02d" % (s // 60, s % 60)
  def to_value(text):
    minutes, seconds = text.split(":")
    return int(minutes) * 60 + int(seconds)
  kui.form("TYPES", (
    # Label, key in the dictionary, type
    ("Text", "name", str),
    ("Whole number", "count", int),
    ("Number", "weight", float),
    ("On or off", "on", bool),
    ("Choice", "size", ("S", "M", "L")),
    ("With a unit", "r", kui.number("ohm")),
    ("Your own type", "time", (to_text, to_value)),
    # Without a key, it's a button
    ("Show the values", lambda: kui.message(str(values))),
  ), values)

def results():
  values = {"v": 5, "r": 1000}
  def current(): return values["v"] / values["r"]
  kui.form("OHM'S LAW", (
    ("Voltage", "v", kui.number("V")),
    ("Resistance", "r", kui.number("ohm")),
    # A function instead of a key: a result, calculated after each change. It's "-" if
    # it isn't possible, such as with 0 ohm.
    ("Current", current, kui.number("A")),
    ("Power", lambda: values["v"] * current(), kui.number("W")),
  ), values)

def follow():
  values = {"c": 20.0, "f": 68.0}
  # Called after each change, with the key of the field
  def changed(key):
    if key == "c": values["f"] = values["c"] * 9 / 5 + 32
    if key == "f": values["c"] = (values["f"] - 32) * 5 / 9
  kui.form("TEMPERATURE", (("Celsius", "c", float), ("Fahrenheit", "f", float)), values, changed)

def find():
  values = {"v": 5, "r": 1000, "i": 5e-3}
  # F1 marks a value as the unknown. After each change of the others, kui calls this
  # with its key.
  def unknown(key):
    if key == "v": return values["r"] * values["i"]
    if key == "r": return values["v"] / values["i"]
    if key == "i": return values["v"] / values["r"]
  kui.form("FIND ANY VALUE", (
    ("Voltage", "v", kui.number("V")),
    ("Resistance", "r", kui.number("ohm")),
    ("Current", "i", kui.number("A")),
  ), values, find=unknown)

EXAMPLES = (
  ("Every type of field", types),
  ("Results", results),
  ("Values that follow each other", follow),
  ("Find any value with F1", find),
)
