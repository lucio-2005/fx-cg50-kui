# A sheet of formulas, on a screen that's drawn here, and questions about them.
# Up and down: choose   left and right: other page   EXIT: back
import kui
import random
from gint import KEY_UP, KEY_DOWN, KEY_LEFT, KEY_RIGHT, KEY_EXE

# Name of each page, and name and LaTeX of its formulas. LaTeX is written as
# r"...", or Python would change the backslashes.
PAGES = (
  ("Maths", (
    ("Quadratic formula", r"x=\frac{-b\pm\sqrt{b^2-4ac}}{2a}"),
    ("Exponential", r"e^x=\sum_{n=0}^{\infty}\frac{x^n}{n!}"),
    ("Limit", r"\lim_{x\to 0}\frac{\sin x}{x}=1"),
    ("Binomial", r"\binom{n}{k}=\frac{n!}{k!(n-k)!}"),
    ("Absolute value", r"|x|=\begin{cases}x&x\ge 0\\-x&x<0\end{cases}"),
    ("Gauss", r"\int_{-\infty}^{\infty}e^{-x^2}dx=\sqrt{\pi}"),
    ("Rotation", r"\begin{bmatrix}\cos\theta&-\sin\theta\\\sin\theta&\cos\theta\end{bmatrix}"))),
  ("Circuits", (
    ("Line impedance", r"Z_0=\sqrt{\frac{R+j\omega L}{G+j\omega C}}"),
    ("Reflection", r"\Gamma=\frac{Z_L-Z_0}{Z_L+Z_0}"),
    ("RC discharge", r"v(t)=V_0 e^{-\frac{t}{RC}}"),
    ("Second order", r"H(s)=\frac{\omega_0^2}{s^2+2\zeta\omega_0 s+\omega_0^2}"))),
  ("Fields", (
    ("Lorentz force", r"\vec{F}=q\left(\vec{E}+\vec{v}\times\vec{B}\right)"),
    ("Gauss's law", r"\nabla\cdot\vec{D}=\rho"),
    ("Faraday's law", r"\nabla\times\vec{E}=-\frac{\partial\vec{B}}{\partial t}"),
    ("Ampere-Maxwell", r"\nabla\times\vec{H}=\vec{J}+\frac{\partial\vec{D}}{\partial t}"))),
)
ROWS = 4             # of the list. The formula is under it.
page = selected = first = 0

def draw():
  name, formulas = PAGES[page]
  kui.status((name, "%d of %d" % (selected + 1, len(formulas))))
  for i in range(first, min(first + ROWS, len(formulas))):
    kui.line(i - first, formulas[i][0], i == selected)
  # In the middle of the screen
  kui.formula(198, 140, formulas[selected][1], 0, 1)

def key(k):
  global selected, first
  n = len(PAGES[page][1])
  if k == KEY_UP: selected = (selected - 1) % n
  if k == KEY_DOWN: selected = (selected + 1) % n
  if k == KEY_LEFT: turn(-1)
  if k == KEY_RIGHT: turn(1)
  # Move the list only when the selected row would be outside
  first = min(max(first, selected - ROWS + 1), selected)

def turn(by):
  global page, selected, first
  page = (page + by) % len(PAGES)
  selected = first = 0

def quiz():
  """Asks for the formulas of this page, until all of them are known"""
  cards = sorted(PAGES[page][1], key=lambda card: random.random())
  def draw():
    kui.status(("Quiz", "%d left" % len(cards)))
    kui.text(198, 50, cards[0][0], 0, 2, 1)
    # Size 1 is twice as large as in the list
    if fkeys != QUESTION: kui.formula(198, 85, cards[0][1], 0, 1, 1)
  def show(): fkeys[:] = ANSWER
  def answer(known):
    fkeys[:] = QUESTION
    card = cards.pop(0)
    if not known: cards.append(card)      # ask it again later
    if not cards:
      kui.back()
      kui.message("You know all of them!")
  QUESTION = [("SHOW", show)]
  ANSWER = [("I KNEW", lambda: answer(True)), ("NO", lambda: answer(False))]
  fkeys = QUESTION[:]                     # the labels can change at any time
  # EXE is the same as F1
  kui.screen(draw, lambda k: fkeys[0][1]() if k == KEY_EXE else None, fkeys)

def open():
  kui.screen(draw, key, (("PREV", lambda: turn(-1)), ("NEXT", lambda: turn(1)),
    None, None, None, (">QUIZ", quiz)))
