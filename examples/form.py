# Every type of field. Up and down: move   EXE: change or confirm   EXIT: cancel
# or go back   Numbers, letters: replace the value
import kui

# A type of our own: two functions, from the value to text and back. An error in
# the second one appears on the screen.
def show_time(seconds):
  return "%d:%02d" % (seconds // 60, seconds % 60)

def read_time(text):
  parts = text.split(":")
  if len(parts) != 2: raise ValueError("Write it as minutes:seconds")
  return 60 * int(parts[0]) + int(parts[1])

# Values that aren't here start empty
values = {"name": "Pizza", "people": 4, "flour": 162.5, "oven": "High", "time": 510}

def flour():
  return values["people"] * values["flour"]

def summary():
  kui.message("%s for %d\n%.0f g of flour\n%s in the oven" % (values["name"],
    values["people"], flour(), show_time(values["time"])))

kui.form("RECIPE", (
  # Label, name in values, type
  ("Name", "name", str),
  ("People", "people", int),
  ("Flour each", "flour", kui.number("g")),
  # A result: a function instead of a name. It's updated after each change.
  ("Flour", flour, kui.number("g")),
  # Up to 6 choices are on the F-keys, and more with left and right
  ("Oven", "oven", ("Low", "Medium", "High")),
  ("Topping", "topping", ("None", "Tomato", "Cheese", "Basil", "Onion",
    "Mushroom", "Olives")),
  ("Fan", "fan", bool),
  ("Time", "time", (show_time, read_time)),
  # A button: label and function
  ("Show the recipe", summary),
), values)
kui.run()
