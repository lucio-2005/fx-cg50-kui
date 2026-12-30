# Functions of kui

All the functions, by topic. To learn kui step by step, see [Making an app with kui](manual.md). Each topic has examples that you can run, in the [toolbox](../README.md#the-toolbox).

[Screens](#screens) · [Forms](#forms) · [Numbers and formulas](#numbers-and-formulas) · [Lists](#lists) · [Tables](#tables) · [Matrices](#matrices) · [Circuits](#circuits) · [Windows](#windows) · [Graphs](#graphs) · [Smith charts and polar graphs](#smith-charts-and-polar-graphs) · [Files](#files) · [Drawing](#drawing) · [Without screens](#without-screens)

## Screens

Screens open on top of each other, up to 8. The one on top is visible and gets the keys, and EXIT goes back to the one below.

| Function | What it does |
|-|-|
| `kui.menu(title, icons)` | Opens a menu of up to 24 icons. Each one is `(name, color, formula, function)`, and the function is called when the icon is chosen |
| `kui.screen(draw, key=None, fkeys=())` | Opens a screen. `draw()` draws it with the functions below, starting from an empty screen. `fkeys` has `(label, function)` or `None` for F1 to F6. `key(code)` gets all other keys, with the same codes as in `gint`, such as `gint.KEY_UP` |
| `kui.back()` | Closes the screen on top |
| `kui.timer(ms, function)` | Calls a function regularly while the screen on top is visible. 0 stops it |
| `kui.run()` | Shows the screens and waits for keys, until all of them are closed. Call it once, at the end. Errors appear in a message with their line, and the program goes on |

The screen is drawn again after each of these functions is called. If `key()` gets EXIT, it can return `True` to stay on the screen.

See [`screens.py`](../examples/tbox/screens.py), and [`toolbox.py`](../examples/toolbox.py) for the menu.

## Forms

```python
values = {"name": "Pizza", "people": 4}
kui.form("RECIPE", (
    ("Name", "name", str),
    ("People", "people", int),
    ("Oven", "oven", ("Low", "Medium", "High")),
    ("Show the result", result),
), values)
```

`kui.form(title, fields, values, changed=None, fkeys=(), find=None)` opens a screen with fields that read and change a dictionary. Each field is `(label, key, type)`, for `values[key]`, or `(label, function)` for a button. If the dictionary doesn't have a value, it gets an empty one. `changed(key)` is called after each change.

| Type | How to change it |
|-|-|
| `str` | Type, or press EXE to change what's there |
| `int`, `float` | The same. Mistakes show a message |
| `bool` | F1 is on and F2 is off, or press EXE |
| A list of strings | F1 to F6 if there are up to 6, or left and right |
| `kui.number("V")`, `kui.phasor("V")` | Numbers with prefixes and calculations, see [below](#numbers-and-formulas) |
| `[float]`, `[kui.phasor()]` | A matrix, as a list of rows. EXE opens it in a [table](#tables), and a small one is drawn under the fields. The type of its cells is in the list |
| Two functions, `(format, parse)` | Like text. `format(value)` returns the text to show, and `parse(text)` returns the value. If it raises an exception, its message is shown. With a unit as a third value, it's typed like `kui.number`, and `parse` gets a text for `kui.evaluate`, such as `(2*pi )*1k` |

EXE confirms and EXIT cancels. A field with a function instead of a key is a result, which follows the other values.

In text, ALPHA and SHIFT work like on the rest of the calculator: SHIFT and then ALPHA locks the letters, and ALPHA unlocks them. F5 changes between capital and small letters, F6 has more symbols, and SHIFT with left or right goes to the start or the end. See [`forms.py`](../examples/tbox/forms.py).

## Numbers and formulas

```python
values = {"r": 4700, "c": 100e-9}
def frequency(): return 1 / (2 * math.pi * values["r"] * values["c"])

kui.form("RC FILTER", (
    ("R", "r", kui.number("ohm")),
    ("C", "c", kui.number("F")),
    ("Cutoff", frequency, kui.number("Hz")),
), values)
```

`kui.number(unit="", digits=4)` is a type for fields and `kui.ask`. It shows values such as `4.7kohm`, or `2.5×10¹⁶A` when there's no prefix for them, and you type them like in the calculator's own applications.

| Typing | Constants |
|:-:|:-:|
| ![A field with a fraction and a root](pictures/typing.png) | ![List of physical constants with the value of the selected one](pictures/constants.png) |

| Key | |
|-|-|
| Fraction key | Makes a fraction, with what's before the cursor on top. `÷` only writes the sign |
| `^`, `x²`, `√`, SHIFT `^`, SHIFT `(` | Powers, and roots with any index |
| `×10ˣ` | An exponent, as part of the number |
| `sin`, `log`, SHIFT `ln`... | The functions on the keys, and π |
| SHIFT `X,θ,T` | `∠`, for a magnitude and an angle in degrees |
| F5 and F6 | A smaller or larger prefix: p, n, u, m, none, k, M or G. It's next to the unit, and it's for the whole field |
| F1 or OPTN | Physical constants, such as ε₀, μ₀ and k<sub>B</sub>: 27 values in SI units, from [CODATA 2022](https://physics.nist.gov/cuu/Constants) |
| Left and right | Go through all parts of the formula. With SHIFT, to the start or the end |
| Up and down | The other part of a fraction or root, or the next field |
| DEL | Goes into a structure before deleting what's in it. An empty structure is deleted |

- The field grows when a formula needs more space, and scrolls when it's larger than the screen. Up to 6 structures can be inside of each other.
- Angles are in radians, or in degrees with `sin(30deg)`.
- A product without a sign goes first, so `1÷2π` is `1÷(2π)`.
- Odd roots of negative numbers are real, so `∛-27` is -3.
- Fields with the type `float` work in the same way, without a unit and prefix.

`kui.phasor(unit="", digits=4, polar=False)` is the same for complex numbers, such as `25+j50` or `10∠45`. `polar` chooses how they're shown.

**Results:** a field with a function instead of a key, such as the cutoff above, shows what the function returns, and is updated after each change. If there's an error in it, such as a division by zero, it shows `-`.

**Finding any value:** with `find=function` in `kui.form`, F1 marks a number as the unknown. From then on, `function(key)` calculates it after each change of the others. See [`forms.py`](../examples/tbox/forms.py).

`kui.evaluate(text)` calculates a text such as `1/(2*pi*sqrt(4.7k))`, `10<45`, `2^3` or `3root(8)`, and `kui.si(value, digits=4, unit="", short=False)` writes a number with a prefix, such as `"3.142kV"`. `short` leaves out zeros at the end.

See [`numbers.py`](../examples/tbox/numbers.py).

## Lists

`kui.pick(title, items, chosen=None, fkeys=())` opens a list, and `chosen(i)` is called when a row is chosen with EXE. Left and right move by a page.

For long lists, `items` can be a tuple `(number, function)`. `function(i)` returns the text of a row, and is only called for the rows on the screen:

```python
kui.pick("SQUARES", (100000, lambda i: str(i * i)))
```

`kui.selected()` returns the selected row, which is useful in the F-keys' functions. It also works for menus and forms. For tables, it returns `(row, column)`.

See [`lists.py`](../examples/tbox/lists.py).

## Tables

```python
parts = [["Resistor", 4700, 10], ["Load", 50, 1]]
kui.table("PARTS", parts, (("Part", str), ("Value", kui.number("ohm")), ("Count", int)), resize=True)

matrix = [[2, 1], [1, -3]]
kui.table("MATRIX", matrix, type=float, resize=True)
```

`kui.table(title, rows, columns=None, type=None, changed=None, fkeys=(), resize=False, width=0)` opens a grid that reads and changes a list of rows. Each row is also a list.

- `columns` has a name for each column, or `(name, type)` or `(name, type, width)`. Without it, columns have numbers, like in a matrix.
- `type` is for the columns that don't have their own. The types are the same as in [forms](#forms). Cells with the type `None` can't be changed.
- `changed(row, column)` is called after each change, and `changed(None, None)` after adding or deleting rows or columns.
- With `resize`, F1 adds and deletes rows. If there are no `columns`, F2 does the same with columns. `fkeys` can then use the other keys.
- `width` is in letters. Without it, it depends on the type. Longer values end with three points, and the whole value of the selected cell is under the grid.

| Key | |
|-|-|
| Arrows | Move |
| Numbers and letters | Replace the value |
| EXE | Change the value, then confirm and go to the next cell. It also changes `bool` and lists of strings |
| Up and down, while typing | Confirm and move |

Cells with `None` are empty. See [`tables.py`](../examples/tbox/tables.py).

`kui.load_table(path, value=None)` reads a CSV file from a spreadsheet as a list of rows, or returns `value` if there's no such file. It finds out whether values are separated by commas, semicolons or tabs, and reads numbers with a decimal comma when there are semicolons. `kui.save_table(path, rows)` writes a CSV file with commas. Paths are the same as for [other files](#files).

## Matrices

A matrix is a list of rows, with real or complex numbers, and a vector is a list of numbers. In a form, choose a matrix with EXE to change it:

![Form with two matrices and a result, which is drawn under them](pictures/matrix.png)

```python
values = {"a": [[2, 1], [1, -3]]}
kui.form("MATRICES", (
    ("A", "a", [float]),
    ("Inverse", lambda: kui.mat_inv(values["a"]), [float]),
), values)
```

A result can be a matrix too. It's `-` when it can't be calculated.

| Function | Result |
|-|-|
| `kui.mat_add(a, b)`, `kui.mat_sub(a, b)` | Sum and difference |
| `kui.mat_mul(a, b)` | Product of matrices. One of them can also be a number, and `b` can be a vector |
| `kui.mat_transpose(a)` | Rows and columns exchanged |
| `kui.mat_det(a)` | Determinant |
| `kui.mat_inv(a)` | Inverse. Raises `ValueError` if there's none |
| `kui.mat_solve(a, b)` | The `x` for `a * x = b`, where `b` is a vector or a matrix. Raises `ValueError` if there isn't only one |
| `kui.mat_latex(a, digits=4)` | Text for `kui.formula`, for small matrices |

```python
x = kui.mat_solve([[2, 1], [1, -3]], [5, -8])       # [1.0, 3.0]
kui.formula(10, 40, "x=" + kui.mat_latex(x))
```

This solves two equations, 2x₁ + x₂ = 5 and x₁ − 3x₂ = −8. `a` has the numbers in front of the unknowns, and `b` the ones after the `=`. The result has one value for each unknown: x₁ = 1 and x₂ = 3. See [`matrices.py`](../examples/tbox/matrices.py).

## Circuits

![Circuit where a part is selected to change its value](pictures/circuit.png)

```python
CIRCUIT = """
V1 1,1 down pulse 5V
wire 1,1 2,1
R1 2,1 right 100
wire 4,1 7,1
C1 6,1 down 1uF
node 7,1 out
wire 1,3 6,3
gnd 3,3
"""
kui.circuit(10, 40, CIRCUIT)
kui.schematic("RC CIRCUIT", CIRCUIT, {"R1": 100, "C1": 1e-6})
```

`kui.circuit(x, y, text, color=0, align=0)` draws a circuit and returns its width and height. `align` is 0 for left, 1 for center and 2 for right.

`kui.schematic(title, circuit, values=None, changed=None, fkeys=())` opens a screen with it. The parts with their name in the dictionary `values` can be chosen with the arrows and changed with EXE. Then `changed(name)` is called. If nothing can be changed, the arrows move a circuit that's larger than the screen.

Each line has a part: `name x,y direction options value`. Positions are on a grid of 16 pixels, and most parts are 2 squares long. The direction is `right`, `down`, `left` or `up`, and the first letter of the name says which part it is:

| Name | Part | Options | Ends, for `right` |
|-|-|-|-|
| `R1` | Resistor | `box`, `var` | 0,0 and 2,0 |
| `L1` | Inductor | `core` | 0,0 and 2,0 |
| `C1` | Capacitor | `polar`, with + at the start | 0,0 and 2,0 |
| `V1` | Voltage source, with + at the start | `ac`, `pulse`, `battery` | 0,0 and 2,0 |
| `I1` | Current source | `ac` | 0,0 and 2,0 |
| `D1` | Diode | `led`, `zener`, `schottky` | 0,0 and 2,0 |
| `S1` | Switch | `closed` | 0,0 and 2,0 |
| `Q1` | Transistor | `pnp` | base 0,0, collector 1,-1, emitter 1,1. In `pnp`, collector and emitter are exchanged |
| `M1` | MOSFET | `pmos` | gate 0,0, drain 2,-1, source 2,1. In `pmos`, drain and source are exchanged |
| `J1` | JFET | `pjf` | gate 0,0, drain 1,-1, source 1,1. In `pjf`, drain and source are exchanged |
| `U1` | Operational amplifier | | - 0,0, + 0,2, output 3,1 |
| `T1` | Transformer | | 0,0 and 0,2, 3,0 and 3,2 |

`flip` mirrors a part, for example to have the + of an amplifier over the -. The value is the rest of the line, up to 15 letters. [Parameters](#simulation) such as `bf=200` can be after it, and aren't drawn.

| Line | |
|-|-|
| `wire 1,1 4,1 4,3` | Lines from place to place |
| `gnd 3,3` | Ground |
| `vcc 3,1 12V` | Supply |
| `node 7,1 out` | A circle with a name |
| `text 2,2 Hello` | Text |
| `# ...` | A comment |

Points where 3 or more lines meet get a dot, and wires that only cross don't. Names and values are placed where they don't cover anything, if there's enough space. A mistake raises `ValueError` with its line. A circuit can have up to 64 parts and 128 lines between two places.

### Editor

| | |
|:-:|:-:|
| ![Editor with a circuit on a grid](pictures/editor.png) | ![The parts that the editor has](pictures/parts.png) |
| ![Form with the parameters of a voltage source](pictures/parameters.png) | |

```python
values = {"circuit": ""}
kui.circuit_editor("MY CIRCUIT", values)
```

`kui.circuit_editor(title, values, key="circuit", changed=None, fkey=None)` opens a screen to draw a circuit. It changes the text in `values[key]`, which can then be used with `kui.circuit` and `kui.schematic`, or saved. `changed()` is called after each change, and `fkey` is `(label, function)` for F5.

The arrows move the cursor, and what's under it is blue.

| Key | |
|-|-|
| EXE | On a part: change its value, type, parameters and name. Somewhere else: choose a new part |
| Numbers | On a part: replace its value |
| F1 PART | Choose a new part, from two pages. Move it with the arrows, turn it with F1, mirror it with F2, change its type with F3, and put it down with EXE. Then type its value, if it needs one, or press EXE for none. The cursor goes to its other end |
| F2 WIRE | Start a wire here. EXE ends it at a part or another wire, and makes a corner anywhere else. F2, EXIT or EXE again end it there |
| F3 MOVE | Move the part. Its wires stay |
| F4 TURN | Turn it |
| F5 | The app's own function, or UNDO |
| F6 | The other keys: TYPE, FLIP, EDIT, DELETE and UNDO |
| DEL | Delete the part or wire |

Parts get a free name, such as `R3`. A new name must start with the same letter, as it says which part it is. UNDO goes back up to 30 changes. Comments and empty lines in a text are lost when the circuit is changed.

See [`circuits.py`](../examples/tbox/circuits.py).

### Simulation

`kui.netlist(circuit, analyses="")` makes the text for [SPICE](https://github.com/lucio-2005/fx-cg50-spice) from a circuit. It returns the text and a list with what can be shown:

```python
import spice
text, signals = kui.netlist(CIRCUIT, ".tran 20u 5m")
p, = spice.run(text, kui.progress)
name, signal, unit, factor, place = signals[0]
kui.plot("RC CIRCUIT", p["time"], ((name, [y * factor for y in p[signal]], unit),), "t", "s")
```

- `analyses` has a line for each analysis, such as `.op`, `.dc v1 0 5 .1`, `.ac dec 20 10 1meg` or `.tran 20u 5m`.
- The voltages are first, and the ones with a `node` before the others. Their name is the one of the node, or two of the parts there, and `place` is a position on the grid where it can be written.
- The currents have the name of a part, and `None` for the place. They go into the first end of a part, the collector or the drain, and out of the + of a voltage source.

The circuit needs a `gnd`. Nodes with the same name are connected, and so are supplies with the same voltage. A mistake raises `ValueError`, such as `R1 has no value`.

Values can have units and prefixes, and are read as in the rest of kui: `1M` is a million and `1m` a thousandth, unlike in SPICE. The value of a transistor, diode or amplifier, such as `BC547`, is only a label. How it works depends on its parameters:

| Part | Parameters, and what they are without one |
|-|-|
| `V1 ac`, `I1 ac` | `freq=50`, `off=0` for the offset. The value is the amplitude |
| `V1 pulse` | `low=0`, `delay=0`, `rise=1u`, `fall=1u`, `width=1m`, `period=2m`. The value is the high level |
| Sources | `ac` is the amplitude for `.ac`: 1 for `ac` and `pulse`, and 0 for the others. A battery has none |
| `C1`, `L1` | `ic` is the voltage or current at the start of `.tran` |
| `D1` | `is=1e-14` or 1u for `schottky`, `n=1`, `rs=0`, `cjo=0`. The value of a `zener` is its voltage |
| `D1 led` | `vf=2` is the voltage at 10 mA, `rs=0`, `cjo=0` |
| `Q1` | `bf=100` is the gain, `is=1e-14`, `vaf=0`, `cje=0`, `cjc=0` |
| `M1` | `vto=1`, or -1 for `pmos`, `kp=200u`, `lambda=0`, `w=100u`, `l=1u` |
| `J1` | `vto=-2`, `beta=1m`, `lambda=0` |
| `U1` | `gain=100k`, `gbw=1M`, `max=12` and `min=-12` for the output |
| `S1` | `t` is when it opens or closes, or 0 for never, `ron=1m`, `roff=1e15` |
| `T1` | `l=1` is the first inductance, `k=0.999`. The value is the ratio, such as `10:1` |

Diodes and transistors can also have the other parameters of SPICE's models, such as `tf=1n`.

See [`simulate.py`](../examples/tbox/simulate.py).

## Windows

These appear over the screen and wait for an answer. They also work without `kui.run()`.

| Function | What it does |
|-|-|
| `kui.message(text)` | Shows a message, until EXIT or EXE |
| `kui.confirm(text)` | Asks a question. Returns `True` for F1, or `False` for F6 and EXIT |
| `kui.ask(text, type=str, value=None)` | Asks for a text or number, starting with `value`. It has the same types as forms, except `bool` and lists. Returns `None` for EXIT |
| `kui.progress(percent, text="")` | Shows a bar from 0 to 100, or only the text for -1. It returns immediately, so call it often. If EXIT was pressed, it raises `kui.Cancel`. Without `try`, this goes back to the screen |

Texts can have up to 5 lines of 32 letters. They're split at spaces and at `\n`. See [`windows.py`](../examples/tbox/windows.py).

`progress` works directly with [SPICE](https://github.com/lucio-2005/fx-cg50-spice), as in [`simulate.py`](../examples/tbox/simulate.py):

```python
try: tr, = spice.run(netlist, kui.progress)
except kui.Cancel: print("Cancelled")
```

## Graphs

```python
import math
kui.plot("FUNCTIONS", (-10, 10), (("sin(x)", math.sin), ("x^2/50", lambda x: x * x / 50)))
kui.plot("CHARGING", t, (("Voltage", v, "V"), ("Current", i, "A")), "t", "s")
```

`kui.plot(title, x, curves, name="x", unit="", log="", y=None)` opens a screen with a graph:

- `x` is a list or array with the values of the x axis, or `(first, last)` for equal steps, or `None` for 0, 1, 2...
- `curves` has up to 8 tuples `(name, y, unit, style)`. The last two are optional.
  - `y` is a list or array, a function that kui calls, or `(x, y)` for a curve with its own x values.
  - Curves with another unit than the first one use a second axis on the right.
  - The style is `"line"`, `"points"` or `"bars"`.
- `name` and `unit` are for the x axis. Units get prefixes, such as `mV`, except `dB`, `deg` and `%`.
- `log` is `"x"`, `"y"` or `"xy"` for logarithmic axes.
- `y` is `(lowest, highest)` for an axis that doesn't follow the curves.

Values that can't be drawn, such as infinity, leave a gap. For complex numbers, it's the absolute value. An `array("d")` is used directly, without a copy, so it needs the least memory.

| Key | |
|-|-|
| Left and right | Move the cursor. It goes faster after a while |
| Up and down | Next curve |
| + and - | Zoom at the cursor. The y axis follows the curves |
| F1 | Change between moving the cursor and moving the graph |
| F2 | Show everything again |
| F3 | Choose which curves are visible |
| F4 | Type the ends of the axes |

See [`graphs.py`](../examples/tbox/graphs.py), and [`simulate.py`](../examples/tbox/simulate.py) for the results of [SPICE](https://github.com/lucio-2005/fx-cg50-spice).

## Smith charts and polar graphs

```python
kui.smith("ANTENNA", [("Antenna", impedances), ("Load", 25 + 50j)], frequencies)
kui.polar("PATTERN", [("Dipole", lambda angle: abs(math.sin(math.radians(angle))))])
```

`kui.smith(title, curves, x=None, name="f", unit="Hz", z0=50, kind="z")` draws impedances, given as complex numbers. Each curve is `(name, values, style)`, where the values are a list or only one number. `kind` is `"y"` for admittances and `"s"` for reflection coefficients.

At the cursor, it shows the impedance, the reflection coefficient, the SWR and the return loss. `x` has the frequency of each point, and with it, the inductance or capacitance with the same reactance is shown too. `name` and `unit` are for `x`, if it isn't a frequency.

`kui.polar(title, curves, x=None, name="x", unit="", top=None)` draws complex numbers, a function of the angle in degrees, or `(angles, values)`. `top` is the value at the border.

The keys are the same as for other graphs, except that `+` and `-` zoom in both directions. On the Smith chart, F3 changes between the impedance grid, the admittance grid and both, and F4 draws the circle with the same SWR as the cursor. See [`graphs.py`](../examples/tbox/graphs.py).

## Files

A name without `/` at the start is in the folder of the program that uses it, so each program keeps its files next to it. `/name` is in the calculator's top folder.

| Function | What it does |
|-|-|
| `kui.choose_file(folder="/", ends="")` | Lets the user choose a file, and returns its path or `None`. With `ends=".txt"`, or a list of endings, only these files appear |
| `kui.new_file(text, name="", ends="")` | Asks for the name of a new file, and returns its path or `None`. It adds the ending, and asks before replacing a file |
| `kui.save(path, value)` | Saves numbers, text, lists, tuples, dictionaries, `True`, `False` and `None` |
| `kui.load(path, value=None)` | Loads them. If the file is missing or damaged, it returns `value` |
| `kui.files(folder="", ends="")` | List of the files in a folder. Folders are first and end with `/` |
| `kui.delete(path)` | Deletes a file |

See [`files.py`](../examples/tbox/files.py). `save` and `load` are also useful for settings, as in [`saved.py`](../examples/tbox/saved.py):

```python
settings = kui.load("app.set", {"grid": True})
```

Writing a file is slow and wears out the calculator's flash memory, so save settings when the program ends and not after each change. `save` doesn't write anything if the file already has the same value. The file is text that looks like Python, but `load` never runs it as code. For other text files, use Python's `open`, but note that its paths always start from the top folder.

## Drawing

| Function | What it does |
|-|-|
| `kui.title(text)` | Clears the screen and draws a title |
| `kui.status(tags)` | Clears the screen and draws up to 8 tags in the status bar |
| `kui.line(row, text, selected=False, color=0)` | Text in one of the rows, from 0 to 6. 38 letters fit |
| `kui.scrollbar(first, total)` | Scroll bar for a list of `total` rows that starts at `first` |
| `kui.formula(x, y, text, color=0, align=0, size=0)` | Draws a formula, and returns its width and height. `align` is 0 for left, 1 for center and 2 for right. Size 1 is twice as large |
| `kui.text(x, y, text, color=0, size=2, align=0)` | Text anywhere, and returns its width. The size goes from 0 to 2, and `align` is 0 for left, 1 for center and 2 for right |
| `kui.rect(x1, y1, x2, y2, color)` | Filled rectangle |

Positions go from (0, 0) to (395, 223), like in `gint`, and the functions of `gint` that draw also work here. Between the title and the F-keys, y goes from 28 to 195.

Formulas can have fractions, roots, sums, integrals, limits, matrices, `cases`, Greek letters and accents. Unknown commands are drawn in red. Write them as `r"..."`, or Python changes the backslashes. See [`formulas.py`](../examples/tbox/formulas.py).

## Without screens

A small program can also wait for keys by itself. It draws, calls `kui.show()`, and then has to draw everything again for the next picture.

| Function | What it does |
|-|-|
| `kui.show()` | Shows what was drawn |
| `kui.getkey()` | Waits for a key and returns its code |
| `kui.fkeys(labels)` | Draws up to 6 labels above F1 to F6. `""` leaves one out |
| `kui.icons(title, icons, selected)` | Draws a menu, where each icon is `(name, color, formula)` |

A `>` at the start of an F-key's label shows that it opens something.

Colors are numbers, the same as in the `gint` module: `gint.C_RGB(red, green, blue)`, from 0 to 31. AC/ON stops the program with `KeyboardInterrupt`.
