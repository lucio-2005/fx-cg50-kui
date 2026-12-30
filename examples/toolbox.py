# TOOLBOX: a demo of everything kui can do
#
# How it's organized:
# - Each icon of the menu is one part of kui, and has its own file in the folder tbox.
# - Each row in the list of an icon is one example, and is one function in that file.
# - The examples don't depend on each other, so any function can be copied to your app.
#   Only tbox/saved.py is shared: it has what's kept when the demo is closed.
#
# In the demo, F1 (CODE) tells where the code of the selected example is. At the end of
#   each file, EXAMPLES has the function for each row.
#
# To open it, copy this file, the folder tbox and kui.mpy to the same place on the
# calculator. Arrows and EXE: open   EXIT: back
import kui
from tbox import saved

def part(title, name):
  """Function that shows the examples in tbox/<name>.py"""
  def open():
    # The file is only loaded now, so parts that aren't used take no memory.
    # EXAMPLES has (text of the row, function) for each example.
    examples = __import__("tbox." + name, None, None, (name,)).EXAMPLES
    def start(i): examples[i][1]()
    def code(): kui.message('In tbox/%s.py, look for\n"%s"' % (name, examples[kui.selected()][0]))
    kui.pick(title, [text for text, function in examples], start, (("CODE", code),))
  return open

saved.load()

# For each icon: name, color, formula on it, function
kui.menu(saved.values["title"], (
  ("Windows", 0x039f, r"?", part("WINDOWS", "windows")),
  ("Lists", 0x7a9e, r"\sum_i n_i", part("LISTS", "lists")),
  ("Forms", 0x04d3, r"x=\,?", part("FORMS", "forms")),
  ("Numbers", 0xc2a0, r"10^{-3}", part("NUMBERS", "numbers")),
  ("Formulas", 0xe460, r"\int_a^b\frac{1}{x}\,dx", part("FORMULAS", "formulas")),
  ("Graphs", 0xd0c8, r"y=f(x)", part("GRAPHS", "graphs")),
  ("Tables", 0x5b5a, r"\begin{matrix}1&2\\3&4\end{matrix}", part("TABLES", "tables")),
  ("Matrices", 0x0452, r"\begin{bmatrix}a&b\\c&d\end{bmatrix}", part("MATRICES", "matrices")),
  ("Circuits", 0x2d08, r"V=RI", part("CIRCUITS", "circuits")),
  ("SPICE", 0x9ae0, r"\frac{dv}{dt}", part("SPICE", "simulate")),
  ("Files", 0x632c, r"\{a,b\}", part("FILES", "files")),
  ("Screens", 0x9013, r"(x,y)", part("SCREENS", "screens")),
))

# Show the menu until EXIT closes it. "finally" also saves after AC/ON.
try: kui.run()
finally: saved.save()
