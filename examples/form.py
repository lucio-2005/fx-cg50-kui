# Fields to fill in. Copy this file and kui.mpy to the calculator, then open
# this one. Up and down: move   EXE: change or confirm   EXIT: cancel or go back
import kui

# A type of our own: two functions, from the value to text and back. An error in
# the second one appears on the screen.
def show_time(seconds):
  return "%d:%02d" % (seconds // 60, seconds % 60)

def read_time(text):
  parts = text.split(":")
  if len(parts) != 2: raise ValueError("Write it as minutes:seconds")
  return 60 * int(parts[0]) + int(parts[1])

def result():
  def draw():
    kui.title("RESULT")
    kui.line(0, "%s for %d" % (values["name"], values["people"]))
    kui.line(1, "Flour :%.0f g" % (values["people"] * values["flour"]))
    kui.line(2, "Oven  :%s, %s" % (values["oven"], show_time(values["time"])))
  kui.screen(draw, fkeys=(None, None, None, None, None, (">BACK", kui.back)))

values = {"name": "Pizza", "people": 4, "flour": 162.5, "time": 510}
fields = (
  # Label, name in values, type
  ("Name", "name", str),
  ("People", "people", int),
  ("Flour (g)", "flour", float),
  ("Oven", "oven", ("Low", "Medium", "High")),
  ("Fan", "fan", bool),
  ("Time", "time", (show_time, read_time)),
  ("Topping", "topping", ("None", "Tomato", "Cheese", "Basil", "Onion",
    "Mushroom", "Olives")),
  # A button: label and function
  ("Show the result", result),
)
kui.form("RECIPE", fields, values)
kui.run()
