# Screens drawn by the tests, on the calculator and on a computer
import kui

MISTAKES = (r"\foo{y}+1", r"\frac{a}{b", r"\frac", "", r"\vec{}+\sqrt[", "}}x^",
  r"\begin{foo}a&b\end{bar}", r"\left(\left(x\right]", "{" * 300,
  r"\frac{" * 40, "x" * 300, r"\begin{matrix}a\\b\\c\end{matrix}", "\\", "^^")

def icons():
  kui.icons("TITLE", [("Icon %d" % i, 0x7a1f + 997 * i, "x_{%d}" % i)
    for i in range(18)], 13)

def rows():
  kui.status(("Math", "Rad", "Norm1"))
  for i in range(7):
    kui.line(i, "Row %d :0123 ABC xyz" % i, i == 2, 0xf800 if i == 5 else 0)
  kui.scrollbar(3, 20)
  kui.fkeys(("JUMP", "DELETE", ">MAT", "MATH", "", ">MENU"))

def edges():
  kui.title("A TITLE THAT IS LONGER THAN THE WHOLE SCREEN, SO IT'S CUT")
  kui.line(6, "A line that is also longer than the whole screen")
  for x, y in ((-20, 30), (380, 60), (100, -10), (150, 215), (-9999, 9999)):
    kui.formula(x, y, r"\sqrt{\frac{a}{b}}+\left(\sum_{i=0}^{n}i\right)", 0x001f)

def mistakes():
  kui.title("MISTAKES")
  for i, s in enumerate(MISTAKES):
    kui.formula(8 + 130 * (i % 3), 26 + 34 * (i // 3), s)

def formulas(page):
  def draw():
    kui.status(("Page",))
    for i, (_, s) in enumerate(page):
      kui.formula(8 + 190 * (i % 2), 26 + 46 * (i // 2), s)
  return draw

from first import PAGES
SCENES = [icons, rows, edges, mistakes] + [formulas(p) for p in PAGES]
