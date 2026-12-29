# kui

An interface library for Python on the CASIO fx-CG 50 (Graph 90+E). Apps made with it look like CASIO's own: menus with icons, forms, lists, windows and graphs. You type fractions, roots and powers as they look on paper, and it draws formulas written in LaTeX.

| | |
|:-:|:-:|
| ![Menu with four coloured icons](docs/pictures/menu.png) | ![Field with a fraction and a root that are being typed](docs/pictures/typing.png) |
| ![Form that calculates an inductance from the other values](docs/pictures/form.png) | ![List with a formula under it](docs/pictures/formulas.png) |
| ![Graph of the gain and phase of a filter](docs/pictures/graph.png) | ![Smith chart of an antenna](docs/pictures/smith.png) |

**This is an early version.** Tables, matrices, circuits and the rest of [the plan](PLAN.md) aren't there yet, and the functions may change.

It works with [PythonExtra+](https://github.com/lucio-2005/PythonExtra-Plus) 1.0.0 or later, but not with the original PythonExtra or CASIO's own Python app.

## Quick start

1. Back up your calculator, as a bug in a C module can crash it.
2. Get `kui.mpy`: open the latest run in the [**Actions** tab](https://github.com/lucio-2005/fx-cg50-kui/actions) and download it from there, which needs a GitHub account, or [build it](#building).
3. Copy `kui.mpy` and [`first.py`](examples/first.py) to the calculator by USB, in the same folder.
4. Open `first.py` in PythonExtra+.

## A small app

```python
import kui

values = {"v": 5, "r": 1000}

kui.form("OHM'S LAW", (
    ("Voltage", "v", kui.number("V")),
    ("Resistance", "r", kui.number("ohm")),
    ("Current", lambda: values["v"] / values["r"], kui.number("A")),
), values)
kui.run()
```

This is a complete program. The first two fields can be changed, with prefixes and calculations, and the current follows them.

- [**Making an app with kui**](docs/manual.md) explains it step by step.
- [**Functions of kui**](docs/reference.md) describes everything.

## Examples

Each one is a single file. Copy it next to `kui.mpy`, together with the files in the last column.

| Example | What it shows | Also needs |
|-|-|-|
| [`first.py`](examples/first.py) | A bit of everything: **start here** | |
| [`form.py`](examples/form.py) | Every type of field, results and buttons | |
| [`list.py`](examples/list.py) | Lists, questions, messages and progress | |
| [`formulas.py`](examples/formulas.py) | LaTeX, and a screen of your own | |
| [`timer.py`](examples/timer.py) | A stopwatch: screens that change by themselves | |
| [`plots.py`](examples/plots.py) | Graphs of functions and values, with two axes, logarithms or bars | |
| [`charts.py`](examples/charts.py) | Smith charts and polar graphs | |
| [`rcfilter.py`](examples/rcfilter.py) | Units, results and a Bode plot | |
| [`solver.py`](examples/solver.py) | Equations that find any of their values | |
| [`sketch.py`](examples/sketch.py) | Free drawing, and files | |
| [`flash.py`](examples/flash.py) | Flashcards from a text file | [`cards.txt`](examples/cards.txt) |
| [`kuispice.py`](examples/kuispice.py) | Circuit simulation, with a bar and graphs | [`spice.mpy`](https://github.com/lucio-2005/fx-cg50-spice) |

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
| [`docs`](docs) | Manual, functions and pictures |
| [`tools`](tools) | Make the fonts and the pictures |
| [`PLAN.md`](PLAN.md) | What's next |
| [`AGENTS.md`](AGENTS.md) | Instructions for AI tools |

## Licences

This repository is under the [MIT licence](LICENSE), except for the parts listed in [`THIRD-PARTY.md`](THIRD-PARTY.md).
