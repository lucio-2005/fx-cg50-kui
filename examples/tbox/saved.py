# What's kept when the demo is closed, in the file toolbox.set next to toolbox.py
import kui

FILE = "../toolbox.set"    # from the folder of this file

values = {
  "title": "KUI DEMO",     # of the menu. Changed in files.py
  "grid": True,            # Used by screens.py
  # The drawing of the circuit editor: a transistor amplifier. Each line is a part.
  # Changed in circuits.py and simulate.py.
  "circuit": """V1 0,4 down ac 100mV freq=1k
wire 0,4 1,4
C1 1,4 right 10uF
wire 3,4 8,4
vcc 9,1 12V
wire 5,2 5,1 9,1
R1 5,2 down 47k
R2 5,4 down 10k
R3 9,1 down 3.9k
wire 9,3 13,3
node 13,3 out
Q1 8,4 right BC547 bf=300
R4 9,5 down 1k
wire 5,6 5,7
gnd 0,6
gnd 5,7
gnd 9,7""",
}

def load():
  # The file can be missing, damaged or from another version
  old = kui.load(FILE)
  if isinstance(old, dict): values.update({key: old[key] for key in values if key in old})

def save():
  # Only called once, at the end: writing is slow and wears out the memory. Without
  # changes, kui.save writes nothing.
  kui.save(FILE, values)
