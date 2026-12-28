# kui

An interface library for Python on the CASIO fx-CG 50 (Graph 90+E). It looks like CASIO's own applications and draws formulas written in LaTeX.

| | |
|:-:|:-:|
| ![Menu with three coloured icons](.github/menu.png) | ![List with a selected row and a formula below it](.github/list.png) |

**This is an early version.** It has menus, lists, forms, windows and formulas, but files, graphs and the rest of [the plan](PLAN.md) aren't there yet, and the functions below may change.

It works with [PythonExtra+](https://github.com/lucio-2005/PythonExtra-Plus) 1.0.0 or later, but not with the original PythonExtra or CASIO's own Python app.

## Quick start

1. Back up your calculator, as a bug in a C module can crash it.
2. Get `kui.mpy`: [build it](#building), or download it from the latest run in the **Actions** tab.
3. Copy `kui.mpy` and [`examples/first.py`](examples/first.py) to the calculator by USB, and open `first.py` in PythonExtra+.

## Using it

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
| `kui.run()` | Shows the screens and waits for keys, until all of them are closed. Call it once, at the end |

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

`kui.form(title, fields, values, changed=None, fkeys=())` opens a screen with fields that read and change a dictionary. Each field is `(label, key, type)`, for `values[key]`, or `(label, function)` for a button. If the dictionary doesn't have a value, it gets an empty one. `changed(key)` is called after each change.

| Type | How to change it |
|-|-|
| `str` | Type, or press EXE to change what's there |
| `int`, `float` | The same. Mistakes show a message |
| `bool` | F1 is on and F2 is off, or press EXE |
| A list of strings | F1 to F6 if there are up to 6, or left and right |
| Two functions, `(format, parse)` | Like text. `format(value)` returns the text to show, and `parse(text)` returns the value. If it raises an exception, its message is shown |

EXE confirms and EXIT cancels. In text, ALPHA and SHIFT work like on the rest of the calculator: SHIFT and then ALPHA locks the letters, and ALPHA unlocks them. F5 changes between capital and small letters, F6 has more symbols, and SHIFT with left or right goes to the start or the end. See [`examples/form.py`](examples/form.py).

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
| `kui.progress(percent, text="")` | Shows a bar from 0 to 100, or only the text for -1. It returns immediately, so call it often. If EXIT was pressed, it raises `kui.Cancel` |

Texts can have up to 5 lines of 32 letters. They're split at spaces and at `\n`.

`progress` works directly with [SPICE](https://github.com/lucio-2005/fx-cg50-spice), as in [`examples/kuispice.py`](examples/kuispice.py):

```python
try: tr, = spice.run(netlist, kui.progress)
except kui.Cancel: print("Cancelled")
```

### Drawing

| Function | What it does |
|-|-|
| `kui.title(text)` | Clears the screen and draws a title |
| `kui.status(tags)` | Clears the screen and draws up to 8 tags in the status bar |
| `kui.line(row, text, selected=False, color=0)` | Text in one of the rows, from 0 to 6. 38 letters fit |
| `kui.scrollbar(first, total)` | Scroll bar for a list of `total` rows that starts at `first` |
| `kui.formula(x, y, text, color=0)` | Draws a formula, and returns its width and height |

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
| [`module.c`](module.c), [`form.c`](form.c), [`dialog.c`](dialog.c) | The functions for Python |
| [`core`](core) | The interface: theme, fonts and drawing |
| [`tex`](tex) | Formulas |
| [`port`](port) | Connection to the calculator, or to a computer for tests |
| [`examples`](examples), [`tests`](tests) | Python programs |
| [`tools`](tools) | Make the font files |
| [`PLAN.md`](PLAN.md) | What's next |
| [`AGENTS.md`](AGENTS.md) | Instructions for AI tools |

## Licences

This repository is under the [MIT licence](LICENSE), except for the parts listed in [`THIRD-PARTY.md`](THIRD-PARTY.md).
