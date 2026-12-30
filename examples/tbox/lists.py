# LISTS: rows to choose from
# Shows: kui.pick, kui.selected, F-keys of a list
import kui

def choose():
  planets = ("Mercury", "Venus", "Earth", "Mars", "Jupiter", "Saturn", "Uranus", "Neptune")
  # EXE calls the function with the number of the row
  kui.pick("PLANETS", planets, lambda i: kui.message(planets[i]))

def change():
  # The screen always shows what's in the list, so changing it is enough
  items = ["Bread", "Milk"]
  def add():
    text = kui.ask("What do you need?")
    if text: items.append(text)
  def edit():
    if not items: return
    i = kui.selected()
    text = kui.ask("Change it:", str, items[i])
    if text: items[i] = text
  def delete():
    if items and kui.confirm("Delete %s?" % items[kui.selected()]): items.pop(kui.selected())
  kui.pick("SHOPPING", items, None, (("ADD", add), ("EDIT", edit), ("DELETE", delete)))

def long_list():
  # The number of rows and a function for their text. It's only called for the rows on
  # the screen, so 100000 rows take no memory.
  kui.pick("SQUARES", (100000, lambda i: "%d x %d = %d" % (i, i, i * i)))

EXAMPLES = (
  ("Choose a row", choose),
  ("Change a list with F-keys", change),
  ("100000 rows", long_list),
)
