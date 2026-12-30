# MATRICES: lists of rows, with real or complex numbers
# Shows: matrices in kui.form, kui.mat_add, mat_mul, mat_solve, mat_inv, mat_det,
# mat_transpose, mat_latex
import kui

OPERATIONS = {
  "A+B": lambda a, b: kui.mat_add(a, b),
  "AxB": lambda a, b: kui.mat_mul(a, b),
  "inv A": lambda a, b: kui.mat_inv(a),
  "det A": lambda a, b: [[kui.mat_det(a)]],
  "A^T": lambda a, b: kui.mat_transpose(a),
}

def operations():
  values = {"a": [[2.0, 1.0], [1.0, -3.0]], "b": [[5.0, 0.0], [-8.0, 1.0]], "do": "AxB"}
  # [float] is a matrix of numbers. EXE opens a table to change it. A result can be a
  # matrix too, and is "-" when it isn't possible.
  kui.form("MATRICES", (
    ("A", "a", [float]),
    ("B", "b", [float]),
    ("Do", "do", ("A+B", "AxB", "inv A", "det A", "A^T")),
    ("Result", lambda: OPERATIONS[values["do"]](values["a"], values["b"]), [float]),
  ), values)

def equations():
  # 2x + y = 5 and x - 3y = -8, as a matrix and a vector
  a = [[2, 1], [1, -3]]
  b = [5, -8]
  x = kui.mat_solve(a, b)
  def draw():
    kui.title("EQUATIONS")
    kui.formula(198, 40, r"\begin{cases}2x+y=5\\x-3y=-8\end{cases}", 0, 1, 1)
    # mat_latex writes a matrix for kui.formula
    kui.formula(198, 120, r"\begin{bmatrix}x\\y\end{bmatrix}=" + kui.mat_latex(x), 0, 1, 1)
  kui.screen(draw)

EXAMPLES = (
  ("Operations in a form", operations),
  ("Solve equations", equations),
)
