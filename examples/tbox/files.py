# FILES: settings and documents
# Shows: kui.save, kui.load, kui.new_file, kui.choose_file, kui.files, kui.delete
# A name without a folder is next to the program that uses it, here in tbox.
import kui
from tbox import saved

def settings():
  # saved.py loads these when the demo opens, and saves them when it closes
  kui.form("SETTINGS", (
    ("Menu title", "title", str),      # visible the next time
    ("Grid", "grid", bool),            # of the drawing in screens.py
  ), saved.values)

def documents():
  # A list of numbers that's saved with the name that you choose
  data = [1, 2, 3]
  def add():
    x = kui.ask("Number?", float)
    if x is not None: data.append(x)
  def save():
    # Asks before replacing a file. None if EXIT was pressed.
    path = kui.new_file("Name of the file?", "", ".num")
    if path: kui.save(path, data)
  def load():
    path = kui.choose_file("", ".num")
    if path: data[:] = kui.load(path, [])
  def show(): kui.message(str(data))
  kui.form("DOCUMENT", (("Numbers", lambda: len(data), int), ("Show them", show), ("Add one", add),
    ("Save", save), ("Open", load)), {})

def folder():
  # Folders end with /
  names = kui.files()
  def delete():
    name = kui.selected() < len(names) and names[kui.selected()]
    # Only the ones from the example above and from tables.py
    if name and name[-4:] in (".num", ".csv") and kui.confirm("Delete %s?" % name):
      kui.delete(name)
      names[:] = kui.files()
  kui.pick("FILES IN TBOX", names, None, (("DELETE", delete),))

EXAMPLES = (
  ("Settings that are kept", settings),
  ("Save and open documents", documents),
  ("Files in a folder", folder),
)
