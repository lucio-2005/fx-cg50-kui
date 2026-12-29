# A demo of kui: small tools that show what the library can do. Copy this file, the folder tbox and
# kui.mpy to the same place on the calculator, then open this one.
# Arrows and EXE, or 1 to 9, A and B: open a tool   EXIT: back
import kui
from tbox import shared

def tool(name):
  """Function that opens a tool. Its file is only loaded then, to save memory."""
  return lambda: __import__("tbox." + name, None, None, (name,)).open()

# Settings and notes from the last time. The file is next to this one.
shared.restore(kui.load("toolbox.set"))

# Name, color, formula on the icon, function that opens it
kui.menu(shared.settings["name"] or "TOOLBOX", (
  ("Filter", 0x039f, r"\frac{1}{1+j\omega RC}", tool("filters")),
  ("Solver", 0x7a9e, r"x=\,?", tool("solver")),
  ("Line", 0x04d3, r"\frac{Z_L-Z_0}{Z_L+Z_0}", tool("line")),
  ("Antenna", 0xc2a0, r"\frac{\lambda}{2}", tool("antenna")),
  ("Circuit", 0x2d08, r"\frac{dv}{dt}", tool("circuit")),
  ("Formulas", 0xe460, r"\int_a^b\frac{1}{x}\,dx", tool("formulas")),
  ("Stopwatch", 0xd0c8, r"\Delta t", tool("timer")),
  ("Sketch", 0x9ae0, r"\nabla", tool("sketch")),
  ("Notes", 0x5b5a, r"\sum_i n_i", tool("notes")),
  ("Matrix", 0x0452, r"\begin{bmatrix}a&b\\c&d\end{bmatrix}", tool("matrix")),
  ("Set up", 0x632c, r"\pm", tool("setup")),
))
# Shows the menu until EXIT closes it. AC/ON also gets to "finally". Writing a
# file is slow, so only do it at the end. Nothing is written without changes.
try: kui.run()
finally: kui.save("toolbox.set", shared.state())
