# Tables: a linear system, and a list where each column has its type
import kui
from tbox import shared

# 2x + y = 5 and x - 3y = -8. The last column is what's after the "=".
system = [[2.0, 1.0, 5.0], [1.0, -3.0, -8.0]]
parts = [["Resistor", 4700.0, 10, True], ["Load", 50.0, 1, False]]

def solve():
  # A mistake, such as a system without a solution, appears in a message
  a = [row[:-1] for row in system]
  x = kui.mat_solve(a, [row[-1] for row in system])
  latex = kui.mat_latex(a, 3) + "x=" + kui.mat_latex([row[-1] for row in system], 3)
  def draw():
    kui.title("SOLUTION")
    # Small matrices fit in a formula, and large ones are easier to read in a table
    if len(x) > 4: kui.formula(198, 40, "x=" + kui.mat_latex(x), 0, 1)
    else:
      kui.formula(198, 40, latex, 0, 1)
      kui.formula(198, 110, "x=" + kui.mat_latex(x), 0, 1)
  kui.screen(draw)

def inverse():
  kui.table("INVERSE", kui.mat_inv([row[:-1] for row in system]))

def open_system():
  # F1 and F2 change the number of rows and columns
  kui.table("SYSTEM", system, None, float, None, (None, None, ("SOLVE", solve),
    ("INVERSE", inverse)), resize=True)

def load():
  path = kui.choose_file("", ".csv")
  if path: parts[:] = kui.load_table(path, [])

def save():
  path = kui.new_file("Name of the file?", "", ".csv")
  if path: kui.save_table(path, parts)

def open_parts():
  kui.table("PARTS", parts, (("Part", str), ("Value", shared.number("ohm")),
    ("Count", int), ("Bought", bool)), None, None,
    (None, None, ("LOAD", load), ("SAVE", save)), resize=True)

def open():
  kui.pick("TABLES", ("Linear system", "Parts"), lambda i: (open_system, open_parts)[i]())
