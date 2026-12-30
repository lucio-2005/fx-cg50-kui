# TABLES: grids that read and change a list of rows
# Shows: kui.table, kui.load_table, kui.save_table
import kui

def columns():
  rows = [["Resistor", 4700.0, 10, True], ["Capacitor", 1e-3, 2, False], ["Load", 50.0, 1, False]]
  # A name and a type for each column. With resize, F1 adds and deletes rows.
  kui.table("PARTS", rows, (("Part", str), ("Value", kui.number()), ("Count", int),
    ("Bought", bool)), resize=True)

def grid():
  # Without columns, they have numbers. One type is for all cells, and changed is
  # called with the row and column after each change.
  rows = [[1.0, 2.0, 3.0], [4.0, 5.0, 6.0]]
  def changed(row, column):
    if row is not None: kui.message("The sum of the row is %g" % sum(rows[row]))
  kui.table("NUMBERS", rows, type=float, changed=changed)

def csv():
  # F3 and F4: files that a spreadsheet can open. They're next to this file.
  rows = [["Time", "Voltage"], [0, 5.0], [1, 3.03], [2, 1.84]]
  def load():
    path = kui.choose_file("", ".csv")
    if path: rows[:] = kui.load_table(path, [])
  def save():
    path = kui.new_file("Name of the file?", "", ".csv")
    if path: kui.save_table(path, rows)
  kui.table("CSV FILE", rows, None, None, None, (None, None, ("LOAD", load), ("SAVE", save)))

EXAMPLES = (
  ("Columns with types", columns),
  ("Only numbers", grid),
  ("CSV files", csv),
)
