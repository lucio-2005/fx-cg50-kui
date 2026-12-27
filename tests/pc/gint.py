# The parts of gint that kui's examples use, for a computer
def C_RGB(r, g, b): return r << 11 | g << 6 | b
C_WHITE, C_BLACK, C_RED = 0xffff, 0, 0xf800
for row, names in (
    (0x90, "F1 F2 F3 F4 F5 F6"), (0x80, "SHIFT OPTN VARS MENU LEFT UP"),
    (0x70, "ALPHA SQUARE POWER EXIT DOWN RIGHT"), (0x60, "XOT LOG LN SIN COS TAN"),
    (0x50, "FRAC FD LEFTP RIGHTP COMMA ARROW"), (0x40, "7 8 9 DEL"),
    (0x30, "4 5 6 MUL DIV"), (0x20, "1 2 3 ADD SUB"), (0x10, "0 DOT EXP NEG EXE")):
  for i, name in enumerate(names.split()): globals()["KEY_" + name] = row + i + 1
