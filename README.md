# kui

An interface library for Python on the CASIO fx-CG 50 (Graph 90+E). It looks like CASIO's own applications and draws formulas written in LaTeX.

| | |
|:-:|:-:|
| ![Menu with three coloured icons](.github/menu.png) | ![List with a selected row and a formula below it](.github/list.png) |

**This is an early version.** It can draw screens, but fields, dialogs, graphs and the rest of [the plan](PLAN.md) aren't there yet, and the functions below may change.

It works with [PythonExtra+](https://github.com/lucio-2005/PythonExtra-Plus) 1.0.0 or later, but not with the original PythonExtra or CASIO's own Python app.

## Quick start

1. Back up your calculator, as a bug in a C module can crash it.
2. Get `kui.mpy`: [build it](#building), or download it from the latest run in the **Actions** tab.
3. Copy `kui.mpy` and [`examples/first.py`](examples/first.py) to the calculator by USB, and open `first.py` in PythonExtra+.

## Using it

```python
import kui

kui.title("OHM'S LAW")
kui.line(0, "Voltage    :5 V")
kui.line(1, "Resistance :1 kohm", True)
kui.formula(10, 100, r"I=\frac{V}{R}")
kui.fkeys(("RUN", "", "", "", "", ">MENU"))
kui.show()
kui.getkey()
```

| Function | What it does |
|-|-|
| `kui.title(text)` | Clears the screen and draws a title |
| `kui.status(tags)` | Clears the screen and draws up to 8 tags in the status bar |
| `kui.line(row, text, selected=False, color=0)` | Text in one of the rows, from 0 to 6. 38 letters fit |
| `kui.scrollbar(first, total)` | Scroll bar for a list of `total` rows that starts at `first` |
| `kui.fkeys(labels)` | Labels above F1 to F6. `""` leaves one out, and `">MENU"` shows that the key opens something |
| `kui.formula(x, y, text, color=0)` | Draws a formula, and returns its width and height |
| `kui.icons(title, icons, selected)` | Menu of up to 24 icons. Each one is `(name, color, formula)` |
| `kui.show()` | Shows what was drawn. Then start the next screen with `title`, `status` or `icons` |
| `kui.getkey()` | Waits for a key and returns its code, such as `gint.KEY_EXE` |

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

On the calculator, copy `kui.mpy`, `examples/first.py` and the Python files in `tests`, and open `test_kui.py`. It ends with "all passed".

## Files

| File | |
|-|-|
| [`module.c`](module.c) | The functions for Python |
| [`core`](core) | The interface: theme, fonts and drawing |
| [`tex`](tex) | Formulas |
| [`port`](port) | Connection to the calculator, or to a computer for tests |
| [`examples`](examples), [`tests`](tests) | Python programs |
| [`tools`](tools) | Make the font files |
| [`PLAN.md`](PLAN.md) | What's next |
| [`AGENTS.md`](AGENTS.md) | Instructions for AI tools |

## Licences

This repository is under the [MIT licence](LICENSE), except for the parts listed in [`THIRD-PARTY.md`](THIRD-PARTY.md).
