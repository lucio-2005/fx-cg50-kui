# Runs the toolbox, as if it was opened on the calculator
import sys
import os
import gint
import kui
import kui_pc

FOLDER = os.getcwd() + "/examples/"
SHORTCUTS = {"A": "XOT", "B": "LOG"}

# Keys for every tool. NO is no key until the timer.
TOOLS = (
  # Filter: all fields and graphs, and a note
  "1 F2 UP UP EXE LEFT ADD EXIT DOWN EXE " + "NO " * 50 + "LEFT EXIT DOWN DOWN 2 F6 EXE UP F2 EXIT EXIT EXIT",
  "1 UP EXE EXIT UP EXE EXIT EXIT EXIT",
  "2 " + "EXE F2 EXIT F6 EXIT DOWN F1 EXIT DOWN " * 6 + "EXIT EXIT",
  "3 F2 EXIT UP EXE F3 F4 LEFT EXIT EXIT EXIT",
  "4 DOWN 5 FRAC 8 EXE F2 EXIT DOWN EXE LEFT ADD EXIT EXIT EXIT",
  "5 EXE RIGHT 4 DOT 7 F5 EXE LEFT EXE EXE F1 EXIT EXIT EXIT EXIT",
  "5 DOWN EXE DOWN DOWN DOWN F1 DOWN DOWN RIGHT EXE EXE F5 EXIT EXIT EXIT EXIT",
  "5 DOWN EXE DOWN F5 UP EXE EXIT F2 F3 DOWN EXE DOWN 1 EXE F4 DOWN EXE EXIT EXIT EXIT EXIT EXIT",
  "6 " + "DOWN F2 " * 20 + "LEFT UP F1 RIGHT EXIT EXIT",
  "6 F6 EXE F2 " + "EXE F1 " * 7 + "EXIT EXIT EXIT",
  "7 F1 " + "NO " * 20 + "F2 " * 6 + "F6 EXIT F5 EXIT F1 F2 F3 F1 EXIT 7 NO NO F1 F3 EXIT EXIT",
  "8 EXE RIGHT EXE F3 DOWN EXE EXE DEL F4 F1 EXIT EXIT",
  "9 F1 1 2 EXE EXE EXIT F2 3 EXE F3 F1 EXIT EXIT",
  "A EXE EXE 3 EXE F1 F3 EXIT F2 F3 F1 EXIT EXIT DOWN EXE EXIT DOWN F1 F2 F3 F4 F5 F6 DOWN EXE EXIT EXIT EXIT EXIT",
  "A DOWN EXE F1 F3 EXIT EXE LOG EXE F4 LOG EXE F3 DOWN EXE EXIT EXIT EXIT",
  "B DOWN 6 EXE F2 DOWN 7 5 EXE F2 UP UP EXE F6 EXIT EXIT",
)

def codes(keys):
  return [0 if k == "NO" else getattr(gint, "KEY_" + SHORTCUTS.get(k, k)) for k in keys.split()]

def open():
  for name in list(sys.modules):
    if name.startswith("toolbox") and name != "toolbox_test" or name == "tbox.shared": sys.modules.pop(name)
    # These have the settings and notes from shared
    elif name.startswith("tbox"): sys.modules.pop(name)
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

def module(name, key=None):
  if key: run(key + " EXIT EXIT")
  return sys.modules["tbox." + name]

def clean():
  """Delete the files of the toolbox"""
  for folder, end in ((FOLDER, ".set"), (FOLDER + "tbox/", (".pic", ".csv"))):
    for f in kui.files(folder, end):
      if f[-1] != "/": kui.delete(folder + f)
