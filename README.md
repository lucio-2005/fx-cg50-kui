# kui

An interface library for Python on the CASIO fx-CG 50 (Graph 90+E). Apps made with it look like CASIO's own: menus with icons, forms, lists, tables, windows and graphs. It also has an editor for circuits, which can be simulated with SPICE, and calculates with matrices. You type fractions, roots and powers as they look on paper, and it draws formulas written in LaTeX.

| | |
|:-:|:-:|
| ![Menu with coloured icons](docs/pictures/menu.png) | ![Field with a fraction and a root that are being typed](docs/pictures/typing.png) |
| ![Form that calculates the current from the other values](docs/pictures/form.png) | ![Large formula](docs/pictures/formulas.png) |
| ![Graph of the gain and phase of a filter](docs/pictures/graph.png) | ![Smith chart of a transmission line](docs/pictures/smith.png) |
| ![Two matrices, and their result drawn under them](docs/pictures/matrix.png) | ![Circuit where a part is selected to change its value](docs/pictures/circuit.png) |
| ![Editor with a circuit on a grid](docs/pictures/editor.png) | ![Form with the parameters of a voltage source](docs/pictures/parameters.png) |

**This is an early version.** Some parts haven't been tried on a calculator yet, as noted in [the plan](PLAN.md), and the functions may change.

It works with [PythonExtra+](https://github.com/lucio-2005/PythonExtra-Plus) 1.0.0 or later, but not with the original PythonExtra or CASIO's own Python app.

## Quick start

1. Back up your calculator, as a bug in a C module can crash it.
2. Open the latest run in the [**Actions** tab](https://github.com/lucio-2005/fx-cg50-kui/actions), and download `kui.mpy` and `examples` from there. This needs a GitHub account. You can also [build](#building) `kui.mpy` and take the examples from this repository.
3. Copy `kui.mpy`, [`toolbox.py`](examples/toolbox.py) and the folder [`tbox`](examples/tbox) to the calculator by USB, all in the same place.
4. Open `toolbox.py` in PythonExtra+.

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

## The toolbox

The example is a demo of everything kui can do, and a place to copy code from. Each icon is one part of kui, with its own file, and each row in its list is one example. An example is one short function that doesn't need the others.

| Menu | Examples of an icon |
|:-:|:-:|
| ![Menu with an icon for each part of kui](docs/pictures/menu.png) | ![List with six examples of graphs](docs/pictures/examples.png) |

In the demo, F1 (CODE) tells where the code of the selected example is. In each file, the first lines say which functions it shows, and `EXAMPLES` at the end has the function for each row.

| Icon and file | Functions | Examples |
|-|-|-|
| [Windows](examples/tbox/windows.py) | `message`, `confirm`, `ask`, `progress` | Messages, questions, asking for texts and numbers, progress of slow work |
| [Lists](examples/tbox/lists.py) | `pick`, `selected` | Choosing a row, changing a list with F-keys, 100000 rows |
| [Forms](examples/tbox/forms.py) | `form` | Every type of field, results, values that follow each other, finding any value |
| [Numbers](examples/tbox/numbers.py) | `number`, `phasor`, `evaluate`, `si` | Units and typed formulas, complex numbers, calculating a text |
| [Formulas](examples/tbox/formulas.py) | `formula` | LaTeX in two sizes, symbols and accents |
| [Graphs](examples/tbox/graphs.py) | `plot`, `polar`, `smith` | Functions, lists of values, logarithmic axes, bars, polar graphs, Smith charts |
| [Tables](examples/tbox/tables.py) | `table`, `load_table`, `save_table` | Columns with types, grids of numbers, CSV files |
| [Matrices](examples/tbox/matrices.py) | `mat_mul`, `mat_solve`, `mat_latex`... | Operations in a form, solving equations |
| [Circuits](examples/tbox/circuits.py) | `circuit`, `schematic`, `circuit_editor` | Drawing a circuit, changing its values, the editor |
| [SPICE](examples/tbox/simulate.py) | `netlist` | Simulating a circuit from the editor, or one that's written as text. Needs [`spice.mpy`](https://github.com/lucio-2005/fx-cg50-spice) |
| [Files](examples/tbox/files.py) | `save`, `load`, `new_file`, `choose_file`, `files`, `delete` | Settings that are kept, documents, files in a folder |
| [Screens](examples/tbox/screens.py) | `screen`, `timer`, `text`, `rect`... | Free drawing, keys, a stopwatch, a program without screens |

[`toolbox.py`](examples/toolbox.py) is the menu, and [`saved.py`](examples/tbox/saved.py) has what's kept when the demo is closed.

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
| [`module.c`](module.c), [`form.c`](form.c), [`dialog.c`](dialog.c), [`files.c`](files.c), [`graph.c`](graph.c), [`eng.c`](eng.c), [`table.c`](table.c), [`matmath.c`](matmath.c), [`schema.c`](schema.c), [`editor.c`](editor.c), [`netlist.c`](netlist.c) | The functions for Python |
| [`core`](core) | The interface: theme, fonts and drawing |
| [`plot`](plot) | Graphs |
| [`circuit`](circuit) | Circuits |
| [`tex`](tex) | Formulas |
| [`port`](port) | Connection to the calculator, or to a computer for tests |
| [`examples`](examples) | The toolbox |
| [`tests`](tests) | Tests for a computer and for the calculator |
| [`docs`](docs) | Manual, functions and pictures |
| [`tools`](tools) | Make the fonts and the pictures |
| [`PLAN.md`](PLAN.md) | What's next |
| [`AGENTS.md`](AGENTS.md) | Instructions for AI tools |

## Licences

This repository is under the [MIT licence](LICENSE), except for the parts listed in [`THIRD-PARTY.md`](THIRD-PARTY.md).
