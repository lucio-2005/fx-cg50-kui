# First example of kui. Copy this file and kui.mpy to the calculator, then open
# this one. Arrows and EXE, or 1 to 4: open   EXIT: back
import kui
import time
from gint import *

PAGES = (
  (("Quadratic formula", r"x=\frac{-b\pm\sqrt{b^2-4ac}}{2a}"),
   ("Exponential", r"e^x=\sum_{n=0}^{\infty}\frac{x^n}{n!}"),
   ("Limit", r"\lim_{x\to 0}\frac{\sin x}{x}=1"),
   ("Taylor remainder", r"\int_a^b\frac{(b-t)^{n+1}}{n!}\,dt"),
   ("Binomial", r"\binom{n}{k}=\frac{n!}{k!(n-k)!}"),
   ("Absolute value", r"|x|=\begin{cases}x&x\ge 0\\-x&x<0\end{cases}"),
   ("Cube root", r"\sqrt[3]{\frac{a}{b}}=\frac{\sqrt[3]{a}}{\sqrt[3]{b}}"),
   ("Gauss", r"\int_{-\infty}^{\infty}e^{-x^2}dx=\sqrt{\pi}")),
  (("Line impedance", r"Z_0=\sqrt{\frac{R+j\omega L}{G+j\omega C}}"),
   ("Reflection", r"\Gamma=\frac{Z_L-Z_0}{Z_L+Z_0}"),
   ("RC discharge", r"v(t)=V_0 e^{-\frac{t}{RC}}"),
   ("Second order", r"H(s)=\frac{\omega_0^2}{s^2+2\zeta\omega_0 s+\omega_0^2}")),
  (("Lorentz force", r"\vec{F}=q\left(\vec{E}+\vec{v}\times\vec{B}\right)"),
   ("Ampere-Maxwell", r"\nabla\times\vec{H}=\vec{J}+\frac{\partial\vec{D}}{\partial t}"),
   ("Matrix", r"\begin{bmatrix}\frac{1}{2}&5\\-1&a+b\end{bmatrix}")),
)

class List:
  """A page of formulas. F1 and F2 change it."""
  def __init__(self, page):
    self.page = page
    self.sel = self.first = 0
    kui.screen(self.draw, self.key, (("PREV", self.prev), ("NEXT", self.next),
      None, None, None, (">MENU", kui.back)))

  def draw(self):
    page = PAGES[self.page]
    kui.status((NAMES[self.page], "%d of %d" % (self.sel + 1, len(page))))
    for i in range(self.first, min(self.first + 4, len(page))):
      kui.line(i - self.first, page[i][0], i == self.sel)
    kui.formula(10, 132, page[self.sel][1])

  def key(self, k):
    n = len(PAGES[self.page])
    if k == KEY_DOWN: self.sel = (self.sel + 1) % n
    if k == KEY_UP: self.sel = (self.sel - 1) % n
    self.first = min(max(self.first, self.sel - 3), self.sel)

  def change(self, by):
    self.page = (self.page + by) % len(PAGES)
    self.sel = self.first = 0

  def prev(self): self.change(-1)
  def next(self): self.change(1)

class Stopwatch:
  """Shows the timer. The time is counted only while this is open."""
  def __init__(self):
    self.start = None
    self.total = 0
    kui.screen(self.draw, fkeys=(("ST/STOP", self.toggle), ("RESET", self.reset),
      None, None, None, (">MENU", kui.back)))

  def time(self):
    if self.start is None: return self.total
    return self.total + time.monotonic() - self.start

  def draw(self):
    kui.title("STOPWATCH")
    kui.line(2, "Time    :%.1f s" % self.time())
    kui.line(3, "Running :" + ("no" if self.start is None else "yes"))

  def toggle(self):
    self.total = self.time()
    self.start = time.monotonic() if self.start is None else None
    # Draw again 10 times a second, but only while it's running
    kui.timer(0 if self.start is None else 100, self.tick)

  def tick(self): pass

  def reset(self):
    self.total = 0
    if self.start is not None: self.start = time.monotonic()

NAMES = ("Formulas", "Circuits", "Maths")
# Name, colour, formula on the icon, function that opens it
kui.menu("KUI", (
  ("Formulas", C_RGB(14, 10, 30), r"\int_a^b\frac{1}{x}\,dx", lambda: List(0)),
  ("Circuits", C_RGB(4, 20, 26), r"\sqrt{\frac{L}{C}}", lambda: List(1)),
  ("Maths", C_RGB(28, 17, 2), r"\begin{bmatrix}a&b\\c&d\end{bmatrix}",
    lambda: List(2)),
  ("Stopwatch", C_RGB(26, 6, 8), r"\Delta t", Stopwatch),
))
kui.run()
