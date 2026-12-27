# First example of kui. Copy this file and kui.mpy to the calculator, then open
# this one. EXE or 1 to 3: open   F1, F2: change page   EXIT: back
import kui
from gint import *

ICONS = (
  ("Formulas", C_RGB(14, 10, 30), r"\int_a^b\frac{1}{x}\,dx"),
  ("Circuits", C_RGB(4, 20, 26), r"\sqrt{\frac{L}{C}}"),
  ("Maths", C_RGB(28, 17, 2), r"\begin{bmatrix}a&b\\c&d\end{bmatrix}"),
)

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

def draw_list(tag, page, first, sel):
  kui.status((tag, "%d of %d" % (sel + 1, len(page))))
  for i in range(first, min(first + 4, len(page))):
    kui.line(i - first, page[i][0], i == sel)
  # Middle of the free area under the list
  kui.formula(10, 132, page[sel][1])
  kui.fkeys(("PREV", "NEXT", "", "", "", ">MENU"))

def show_page(p):
  sel = first = 0
  while True:
    page = PAGES[p]
    draw_list(ICONS[p][0], page, first, sel)
    kui.show()
    k = kui.getkey()
    if k in (KEY_EXIT, KEY_F6): return p
    if k == KEY_DOWN: sel = (sel + 1) % len(page)
    if k == KEY_UP: sel = (sel - 1) % len(page)
    if k in (KEY_F1, KEY_F2):
      p = (p + (1 if k == KEY_F2 else -1)) % len(PAGES)
      sel = first = 0
    first = min(max(first, sel - 3), sel)

def main():
  sel = 0
  while True:
    kui.icons("KUI", ICONS, sel)
    kui.show()
    k = kui.getkey()
    if k == KEY_EXIT: return
    if k == KEY_RIGHT: sel = (sel + 1) % len(ICONS)
    if k == KEY_LEFT: sel = (sel - 1) % len(ICONS)
    if k in (KEY_1, KEY_2, KEY_3): sel = (KEY_1, KEY_2, KEY_3).index(k)
    if k in (KEY_EXE, KEY_1, KEY_2, KEY_3): sel = show_page(sel)

# Not under "if __name__", as PythonExtra+ opens files by importing them
main()
