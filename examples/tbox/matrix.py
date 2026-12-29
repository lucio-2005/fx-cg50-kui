# Matrices in a form, and a table where each column has its type
import kui
from tbox import shared

values = {"a": [[2.0, 1.0], [1.0, -3.0]], "b": [[5.0], [-8.0]], "do": "Ax=B"}
parts = [["Resistor", 4700.0, 10, True], ["Load", 50.0, 1, False]]

OPERATIONS = {
  "A+B": lambda a, b: kui.mat_add(a, b),
  "AxB": lambda a, b: kui.mat_mul(a, b),
  "Ax=B": lambda a, b: kui.mat_solve(a, b),
  "inv A": lambda a, b: kui.mat_inv(a),
  "det A": lambda a, b: [[kui.mat_det(a)]],
  "A^T": lambda a, b: kui.mat_transpose(a),
}

def result():
  return OPERATIONS[values["do"]](values["a"], values["b"])

def open_matrices():
  # [float] is a matrix of numbers. EXE opens the table to change it, and it's
  # drawn under the fields. The result is "-" when it isn't possible.
  kui.form("MATRICES", (
    ("A", "a", [float]),
    ("B", "b", [float]),
    ("Do", "do", ("A+B", "AxB", "Ax=B", "inv A", "det A", "A^T")),
    ("Result", result, [float])), values)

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
  kui.pick("TABLES", ("Matrices", "Parts"), lambda i: (open_matrices, open_parts)[i]())
