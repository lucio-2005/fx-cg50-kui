# FORMULAS: LaTeX on the screen
# Shows: kui.formula in both sizes
import kui
from gint import KEY_LEFT, KEY_RIGHT

# Write LaTeX as r"...", or Python would change the backslashes
FORMULAS = (
  ("Fractions and roots", r"x=\frac{-b\pm\sqrt{b^2-4ac}}{2a}"),
  ("Sums", r"e^x=\sum_{n=0}^{\infty}\frac{x^n}{n!}"),
  ("Integrals", r"\int_{-\infty}^{\infty}e^{-x^2}dx=\sqrt{\pi}"),
  ("Limits", r"\lim_{x\to 0}\frac{\sin x}{x}=1"),
  ("Matrices", r"\begin{bmatrix}\cos\theta&-\sin\theta\\\sin\theta&\cos\theta\end{bmatrix}"),
  ("Cases", r"|x|=\begin{cases}x&x\ge 0\\-x&x<0\end{cases}"),
  ("Brackets", r"\binom{n}{k}=\frac{n!}{k!\left(n-k\right)!}"),
  ("Vectors", r"\nabla\times\vec{H}=\vec{J}+\frac{\partial\vec{D}}{\partial t}"),
)

def browse():
  # Left and right: another formula   F1: size
  state = {"i": 0, "size": 1}
  def draw():
    name, latex = FORMULAS[state["i"]]
    kui.title("%s %d/%d" % (name, state["i"] + 1, len(FORMULAS)))
    # x, y, text, color, align (1: x is the middle), size (0 or 1)
    kui.formula(198, 70, latex, 0, 1, state["size"])
  def key(k):
    if k == KEY_LEFT: state["i"] = (state["i"] - 1) % len(FORMULAS)
    if k == KEY_RIGHT: state["i"] = (state["i"] + 1) % len(FORMULAS)
  def size(): state["size"] = 1 - state["size"]
  kui.screen(draw, key, (("SIZE", size),))

def symbols():
  def draw():
    kui.title("SYMBOLS")
    y = 34
    for latex in (r"\alpha\beta\gamma\delta\epsilon\theta\lambda\mu\pi\rho\sigma\tau\phi\omega",
        r"\Gamma\Delta\Theta\Lambda\Sigma\Phi\Psi\Omega",
        r"\pm\times\cdot\div\le\ge\ne\approx\infty\to\in\partial\nabla\hbar",
        r"\hat{a}\ \vec{b}\ \bar{c}\ \dot{x}\ \ddot{x}\ \tilde{n}"):
      # It returns the width and height, which is useful to place the next one
      width, height = kui.formula(10, y, latex, 0, 0, 1)
      y += height + 10
  kui.screen(draw)

EXAMPLES = (
  ("What it can draw", browse),
  ("Symbols and accents", symbols),
)
