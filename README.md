# kui

An interface library for Python on the CASIO fx-CG 50 (Graph 90+E). It looks like CASIO's own applications and draws formulas written in LaTeX.

| | |
|:-:|:-:|
| ![Menu with three coloured icons](.github/menu.png) | ![List with a selected row and a formula below it](.github/list.png) |

**This is an early version.** It has menus, lists, forms, windows, formulas and graphs, but tables, circuits and the rest of [the plan](PLAN.md) aren't there yet, and the functions below may change.

It works with [PythonExtra+](https://github.com/lucio-2005/PythonExtra-Plus) 1.0.0 or later, but not with the original PythonExtra or CASIO's own Python app.

## Quick start

1. Back up your calculator, as a bug in a C module can crash it.
2. Get `kui.mpy`: [build it](#building), or download it from the latest run in the **Actions** tab.
3. Copy `kui.mpy` and [`examples/first.py`](examples/first.py) to the calculator by USB, and open `first.py` in PythonExtra+.

## Using it

To learn it step by step, see [Making an app with kui](docs/manual.md).

```python
import kui

def result():
    def draw():
        kui.title("OHM'S LAW")
        kui.line(0, "Current :5 mA")
        kui.formula(10, 60, r"I=\frac{V}{R}")
    kui.screen(draw, fkeys=(None, None, None, None, None, (">MENU", kui.back)))

kui.menu("CIRCUITS", (
    ("Ohm", 0x051f, r"\frac{V}{R}", result),
))
kui.run()
```

### Screens

Screens open on top of each other, up to 8. The one on top is visible and gets the keys, and EXIT goes back to the one below.

| Function | What it does |
|-|-|
| `kui.menu(title, icons)` | Opens a menu of up to 24 icons. Each one is `(name, color, formula, function)`, and the function is called when the icon is chosen |
| `kui.screen(draw, key=None, fkeys=())` | Opens a screen. `draw()` draws it with the functions below, starting from an empty screen. `fkeys` has `(label, function)` or `None` for F1 to F6. `key(code)` gets all other keys, with the same codes as in `gint`, such as `gint.KEY_UP` |
| `kui.back()` | Closes the screen on top |
| `kui.timer(ms, function)` | Calls a function regularly while the screen on top is visible. 0 stops it |
| `kui.run()` | Shows the screens and waits for keys, until all of them are closed. Call it once, at the end. Errors appear in a message with their line, and the program goes on |

The screen is drawn again after each of these functions is called. If `key()` gets EXIT, it can return `True` to stay on the screen.

### Forms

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
| `kui.number("V")`, `kui.phasor("V")` | Numbers with prefixes and calculations, see [below](#engineering) |
| Two functions, `(format, parse)` | Like text. `format(value)` returns the text to show, and `parse(text)` returns the value. If it raises an exception, its message is shown. With a unit as a third value, it's typed like `kui.number`, and `parse` gets a text for `kui.evaluate`, such as `(2*pi )*1k` |

EXE confirms and EXIT cancels. In text, ALPHA and SHIFT work like on the rest of the calculator: SHIFT and then ALPHA locks the letters, and ALPHA unlocks them. F5 changes between capital and small letters, F6 has more symbols, and SHIFT with left or right goes to the start or the end. See [`examples/form.py`](examples/form.py).

### Engineering

```python
values = {"r": 4700, "c": 100e-9}
def frequency(): return 1 / (2 * math.pi * values["r"] * values["c"])

kui.form("RC FILTER", (
    ("R", "r", kui.number("ohm")),
    ("C", "c", kui.number("F")),
    ("Cutoff", frequency, kui.number("Hz")),
), values)
```

`kui.number(unit="", digits=4)` is a type for fields and `kui.ask`. It shows values such as `4.7kohm`, and you can type:

- the prefix with F5 and F6, which go down and up through p, n, u, m, none, k, M and G. It's next to the unit, and it's for the whole field
- formulas with the calculator's keys, which look like in its own applications: fractions, powers, roots with any index, `×10` with an exponent, `e` with an exponent, π, `sin`, `cos`, `tan`, `log`, `ln` and the functions over them. Angles are in radians, or in degrees with `sin(30deg)`
- constants from a list, with F1 or OPTN: 27 of them, such as ε₀, μ₀ and the Boltzmann constant, with [CODATA 2022](https://physics.nist.gov/cuu/Constants) values in SI units

The arrows go through all parts of a formula, and up and down also change between the parts of a fraction. The field grows when a formula needs more space. DEL goes into a structure before deleting what's in it, and deletes the structure when it's empty. Up to 6 structures can be inside of each other.

Fields with the type `float` work in the same way, without a unit and prefix.

A product without a sign goes first, so `1÷2π` is `1÷(2π)`.

`kui.phasor(unit="", digits=4, polar=False)` is the same for complex numbers. You can type `25+j50`, or `10∠45` for a magnitude and an angle in degrees with SHIFT and X,θ,T, and `polar` chooses how they're shown.

**Results:** a field with a function instead of a key, such as the cutoff above, shows what the function returns, and is updated after each change. If there's an error in it, such as a division by zero, it shows `-`.

**Finding any value:** with `find=function` in `kui.form`, F1 marks a number as the unknown. From then on, `function(key)` calculates it after each change of the others. See [`examples/rcfilter.py`](examples/rcfilter.py).

`kui.evaluate(text)` calculates a text such as `1/(2*pi*sqrt(4.7k))`, `10<45`, `2^3` or `3root(8)`, and `kui.si(value, digits=4, unit="", short=False)` writes a number with a prefix, such as `"3.142kV"`. `short` leaves out zeros at the end.

### Lists

`kui.pick(title, items, chosen=None, fkeys=())` opens a list, and `chosen(i)` is called when a row is chosen with EXE. Left and right move by a page.

For long lists, `items` can be a tuple `(number, function)`. `function(i)` returns the text of a row, and is only called for the rows on the screen:

```python
kui.pick("SQUARES", (100000, lambda i: str(i * i)))
```

`kui.selected()` returns the selected row, which is useful in the F-keys' functions. It also works for menus and forms.

### Windows

These appear over the screen and wait for an answer. They also work without `kui.run()`.

| Function | What it does |
|-|-|
| `kui.message(text)` | Shows a message, until EXIT or EXE |
| `kui.confirm(text)` | Asks a question. Returns `True` for F1, or `False` for F6 and EXIT |
| `kui.ask(text, type=str, value=None)` | Asks for a text or number, starting with `value`. It has the same types as forms, except `bool` and lists. Returns `None` for EXIT |
| `kui.progress(percent, text="")` | Shows a bar from 0 to 100, or only the text for -1. It returns immediately, so call it often. If EXIT was pressed, it raises `kui.Cancel`. Without `try`, this goes back to the screen |

Texts can have up to 5 lines of 32 letters. They're split at spaces and at `\n`.

`progress` works directly with [SPICE](https://github.com/lucio-2005/fx-cg50-spice), as in [`examples/kuispice.py`](examples/kuispice.py):

```python
try: tr, = spice.run(netlist, kui.progress)
except kui.Cancel: print("Cancelled")
```

### Graphs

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

See [`examples/plots.py`](examples/plots.py), and [`examples/kuispice.py`](examples/kuispice.py) for the results of [SPICE](https://github.com/lucio-2005/fx-cg50-spice).

### Smith charts and polar graphs

```python
kui.smith("ANTENNA", [("Antenna", impedances), ("Load", 25 + 50j)], frequencies)
kui.polar("PATTERN", [("Dipole", lambda angle: abs(math.sin(math.radians(angle))))])
```

`kui.smith(title, curves, x=None, name="f", unit="Hz", z0=50, kind="z")` draws impedances, given as complex numbers. Each curve is `(name, values, style)`, where the values are a list or only one number. `kind` is `"y"` for admittances and `"s"` for reflection coefficients.

At the cursor, it shows the impedance, the reflection coefficient, the SWR and the return loss. `x` has the frequency of each point, and with it, the inductance or capacitance with the same reactance is shown too. `name` and `unit` are for `x`, if it isn't a frequency.

`kui.polar(title, curves, x=None, name="x", unit="", top=None)` draws complex numbers, a function of the angle in degrees, or `(angles, values)`. `top` is the value at the border.

The keys are the same as for other graphs, except that `+` and `-` zoom in both directions. On the Smith chart, F3 changes between the impedance grid, the admittance grid and both, and F4 draws the circle with the same SWR as the cursor. See [`examples/charts.py`](examples/charts.py).

### Files

A name without `/` at the start is in the folder of the program that uses it, so each program keeps its files next to it. `/name` is in the calculator's top folder.

| Function | What it does |
|-|-|
| `kui.choose_file(folder="/", ends="")` | Lets the user choose a file, and returns its path or `None`. With `ends=".txt"`, or a list of endings, only these files appear |
| `kui.new_file(text, name="", ends="")` | Asks for the name of a new file, and returns its path or `None`. It adds the ending, and asks before replacing a file |
| `kui.save(path, value)` | Saves numbers, text, lists, tuples, dictionaries, `True`, `False` and `None` |
| `kui.load(path, value=None)` | Loads them. If the file is missing or damaged, it returns `value` |
| `kui.files(folder="", ends="")` | List of the files in a folder. Folders are first and end with `/` |
| `kui.delete(path)` | Deletes a file |

`save` and `load` are useful for settings, as in [`examples/sketch.py`](examples/sketch.py):

```python
settings = kui.load("app.set", {"grid": True})
```

Writing a file is slow and wears out the calculator's flash memory, so save settings when the program ends and not after each change. `save` doesn't write anything if the file already has the same value. The file is text that looks like Python, but `load` never runs it as code. For other text files, use Python's `open`, but note that its paths always start from the top folder.

### Drawing

| Function | What it does |
|-|-|
| `kui.title(text)` | Clears the screen and draws a title |
| `kui.status(tags)` | Clears the screen and draws up to 8 tags in the status bar |
| `kui.line(row, text, selected=False, color=0)` | Text in one of the rows, from 0 to 6. 38 letters fit |
| `kui.scrollbar(first, total)` | Scroll bar for a list of `total` rows that starts at `first` |
| `kui.formula(x, y, text, color=0, align=0)` | Draws a formula, and returns its width and height. `align` is 0 for left, 1 for center and 2 for right |
| `kui.text(x, y, text, color=0, size=2, align=0)` | Text anywhere, and returns its width. The size goes from 0 to 2, and `align` is 0 for left, 1 for center and 2 for right |
| `kui.rect(x1, y1, x2, y2, color)` | Filled rectangle |

Positions go from (0, 0) to (395, 223), like in `gint`, and the functions of `gint` that draw also work here. Between the title and the F-keys, y goes from 28 to 195.

### Without screens

A small program can also wait for keys by itself. It draws, calls `kui.show()`, and then has to draw everything again for the next picture.

| Function | What it does |
|-|-|
| `kui.show()` | Shows what was drawn |
| `kui.getkey()` | Waits for a key and returns its code |
| `kui.fkeys(labels)` | Draws up to 6 labels above F1 to F6. `""` leaves one out |
| `kui.icons(title, icons, selected)` | Draws a menu, where each icon is `(name, color, formula)` |

A `>` at the start of an F-key's label shows that it opens something.

Colours are the same as in the `gint` module. AC/ON stops the program with `KeyboardInterrupt`.

Formulas can have fractions, roots, sums, integrals, limits, matrices, `cases`, Greek letters and accents. Unknown commands are drawn in red.

## Building

With [Docker](https://docs.docker.com/get-started/get-docker/) installed, on Linux or macOS:

```bash
./build.sh
```

If you have the [fxSDK](https://git.planet-casio.com/Lephenixnoir/fxsdk) and the Python packages `pyelftools` and `ar`, run `make` instead.

## Testing

`tests/pc/run.sh` runs the same Python programs on a computer with Linux, without a calculator. It needs GCC, make, Python and Git.

On the calculator, copy `kui.mpy` and the Python files in `tests`, and open `test_kui.py`. It ends with "all passed".

## Files

| File | |
|-|-|
| [`module.c`](module.c), [`form.c`](form.c), [`dialog.c`](dialog.c), [`files.c`](files.c), [`graph.c`](graph.c), [`eng.c`](eng.c) | The functions for Python |
| [`core`](core) | The interface: theme, fonts and drawing |
| [`plot`](plot) | Graphs |
| [`tex`](tex) | Formulas |
| [`port`](port) | Connection to the calculator, or to a computer for tests |
| [`examples`](examples), [`tests`](tests) | Python programs |
| [`tools`](tools) | Make the font files |
| [`PLAN.md`](PLAN.md) | What's next |
| [`AGENTS.md`](AGENTS.md) | Instructions for AI tools |

## Licences

This repository is under the [MIT licence](LICENSE), except for the parts listed in [`THIRD-PARTY.md`](THIRD-PARTY.md).
