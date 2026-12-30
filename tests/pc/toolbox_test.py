# Runs the toolbox, as if it was opened on the calculator
import sys
import os
import gint
import kui
import kui_pc

FOLDER = os.getcwd() + "/examples/"
SHORTCUTS = {"A": "XOT", "B": "LOG", "C": "LN"}

# Keys that open every example and use it. NO is no key until the timer. First 1 to C
# opens a part of kui, and the last EXIT EXIT close its list and the menu.
TOOLS = (
  "1 F1 EXIT EXE EXIT DOWN EXE F1 EXIT EXE F6 DOWN EXE LOG EXE EXIT EXE EXIT DOWN EXE EXIT EXE EXE EXIT DOWN EXE " + "NO " * 100 + "EXIT EXE EXIT EXIT EXIT",
  "2 EXE DOWN EXE EXIT EXIT DOWN EXE F1 LOG EXE F2 LOG EXE F3 F1 DOWN F3 F6 F3 F1 F3 F1 F2 F3 F1 EXIT EXIT DOWN EXE UP EXIT EXIT EXIT",
  "3 EXE EXE LOG EXE 4 EXE 5 EXE F2 DOWN F3 DOWN 2 F6 EXE 2 DOT EXE EXIT EXIT DOWN EXE EXIT EXIT DOWN EXE DOWN 0 EXE EXIT DOWN EXE 1 0 EXE EXIT DOWN EXE F1 DOWN 2 EXE EXIT EXIT EXIT",
  "4 EXE 1 FRAC 2 EXE OPTN EXIT EXIT EXIT DOWN EXE 2 SHIFT XOT 9 0 EXE EXIT DOWN EXE EXE EXIT EXIT EXIT",
  "5 EXE " + "RIGHT " * 8 + "F1 " + "LEFT " * 8 + "EXIT DOWN EXE EXIT EXIT EXIT",
  "6 " + "EXE LEFT F2 F1 ADD EXIT DOWN " * 6 + "EXIT EXIT",
  "7 EXE F1 F3 EXIT EXE LOG EXE EXIT DOWN EXE 5 EXE EXIT EXIT DOWN EXE F4 LOG EXE 5 EXE F3 DOWN EXE EXIT EXIT EXIT",
  "8 EXE EXE 3 EXE F1 F3 EXIT EXIT DOWN DOWN F1 F2 F3 F4 F5 DOWN EXE EXIT EXIT DOWN EXE EXIT EXIT EXIT",
  "9 EXE EXIT DOWN EXE RIGHT 4 DOT 7 F5 EXE F1 EXIT EXIT DOWN EXE DOWN DOWN DOWN F1 DOWN DOWN RIGHT EXE EXE EXIT EXIT EXIT",
  "A EXE F5 EXE EXIT DOWN EXE EXIT DOWN EXE EXIT EXIT EXIT DOWN EXE EXIT EXIT EXIT",      # without spice.mpy
  "B EXE EXE LOG EXE F2 EXIT DOWN EXE DOWN EXE EXIT DOWN EXE 7 EXE DOWN EXE LOG EXE DOWN EXE DOWN EXE EXIT DOWN EXE F1 F1 " + "DOWN " * 5 + "EXIT EXIT EXIT",
  "C EXE EXIT DOWN EXE RIGHT EXE DOWN EXE EXE UP LEFT EXE F1 EXIT DOWN EXE F1 NO NO F1 F1 NO EXIT DOWN EXE F2 F2 F1 7 EXIT EXIT EXIT",
)

def codes(keys):
  return [0 if k == "NO" else getattr(gint, "KEY_" + SHORTCUTS.get(k, k)) for k in keys.split()]

def open():
  for name in list(sys.modules):
    if name == "toolbox" or name.startswith("tbox"): sys.modules.pop(name)
  import toolbox

def run(keys, errors=0, more=[]):
  """Press keys, which must close the toolbox, with a number of error messages"""
  before = kui._errors()
  kui_pc.keys = codes(keys) + more
  open()
  assert kui_pc.keys == [] and kui._blocks() == 0, (keys, kui_pc.keys, kui._blocks())
  assert kui._errors() - before == errors, (keys, kui._errors() - before)

def random_keys(keys):
  """Press any keys. Values such as 0 can give errors, but nothing else."""
  kui_pc.keys = keys
  try: open()
  except KeyboardInterrupt: pass
  while kui._blocks(): kui.back()

def module(name):
  return sys.modules["tbox." + name]

def clean():
  """Delete the files of the toolbox"""
  for folder, end in ((FOLDER, ".set"), (FOLDER + "tbox/", (".num", ".csv"))):
    for f in kui.files(folder, end):
      if f[-1] != "/": kui.delete(folder + f)
