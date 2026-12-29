# kui: plan

Updated 28 December 2026.

A small interface library for Python on the Casio fx-CG50. It's one file,
`kui.mpy`, loaded with `import kui` in
[PythonExtra+](https://github.com/lucio-2005/PythonExtra-Plus). It looks like
Casio's own applications, works for any kind of app, and also draws formulas,
graphs, matrices and circuits.

## Rules

1. **Our own code.** cgkit is not changed, copied or replaced, and JustUI is not
   used (see [Decisions](#decisions)).
2. **General.** `core` knows nothing about engineering, and nothing in it
   depends on the other parts. The normal `kui.mpy` has everything; a build
   option leaves out parts you don't want.
3. **No maths in the interface.** `kui` reads, shows and draws. Solving and
   matrix calculations live in separate files or in the app.
4. **Light.** Little memory, little stack, and a redraw only after a key press
   or a timer.
5. **One look.** Casio-style layout, Terminus Bold everywhere.
6. **One file to install.** No changes to PythonExtra+ are needed.

## What we build on

| Already done | Where |
| ------------ | ----- |
| Loading native modules | PythonExtra+ 1.0.0 |
| Screen, keys, time and files from C | `ports/sh/native_api.h`, the gint table |
| 3.3 MB of memory for Python | PythonExtra+ 1.0.0 |
| Project layout, build and GitHub Actions | PythonExtra-Plus-Module, the template |
| Compiler and libraries | fxsdk-cg50, the Docker image |
| Faster decimals inside a module | `fastfp.c`; the SPICE and wasm Makefiles show how to link it |

## How the parts fit together

| Layer | Form | Job |
| ----- | ---- | --- |
| App | Python | Screens and logic |
| `kui` | `kui.mpy`, in C | Drawing, keys, widgets, formulas, graphs |
| Calculations | Other modules | For example, `spice.mpy` |

`kui` draws straight to the screen memory through the gint table. It reaches the
calculator only through one small interface, `port.h`, with two versions:
`port_mpy.c` for the calculator, and `port_pc.c` to run the same screens on a
computer.

### Rules for the C code

- Include `native_api.h` before any gint header, and call gint through `api->`.
- Variables that are `static` and not `const` can't have an initial value. Set
  them in `mpy_init()`.
- **Memory must stay reachable from Python**, or it can be freed while in use.
  Keep everything in one list that starts in an object Python can see, as the
  wasm module does. Always link blocks by their start address.
- `m_malloc()` returns `NULL` when memory runs out. Check it every time.
- `getkey()` and `delay_ms()` don't return if AC/ON is pressed. Before calling
  them, close files and leave everything in a valid state.
- After `dupdate()`, read the screen address again.
- Restore the drawing window before waiting for a key or returning to Python.
- The stack is 16 kB. No large local arrays, and a limit on nesting.
- `mp_obj_get_int()` is unsigned. Store it in an `int` first.

## Repository

`fx-cg50-kui`, made from the module template.

```
fx-cg50-kui/
  module.c     functions seen by Python
  core/        screens, fields, lists, dialogs, theme, fonts
  tex/         formulas
  plot/        graphs, polar, Smith chart
  eng/         quantities, units, complex numbers
  matrix/      grid editor; matmath.c has only the maths
  circuit/     parts and wiring
  port/        port_mpy.c for the calculator, port_pc.c for a computer
  examples/    one app that uses everything
  tests/       for the calculator; tests/pc runs everything on a computer
  docs/        manual, functions, pictures
```

Commits follow the same rules as the other repositories.

## Done

- [x] Formula library: new parser, Greek, accents, matrices, small scripts.
      17 kB with its fonts. No crash in over a million random inputs.
- [x] Casio-style theme: icon menu, status bar, F-key labels, text rows.
- [x] Terminus Bold in three sizes.
- [x] All of that ran on the real calculator, as a separate add-in.

## Stage 0: first screen as a module

- [x] Repository from the template, with the theme, fonts and formulas moved in
- [x] `port_mpy.c` on the gint table, `port_pc.c` for tests and pictures
- [x] The first functions for Python, and an example with menus, lists, F-keys
      and formulas
- [x] Tests on a computer: random formulas, 100,000 random keys, wrong
      arguments and running out of memory, with checks for memory errors
- [x] `tests/test_kui.py` on the calculator: all passed. `kui.mpy` loads in
      148 ms and uses 42 kB. A page of formulas takes 14 ms to draw and 10 ms
      to show
- [x] First example on the calculator

**Finished when**, on the calculator:
- `test_kui.py` ends with "all passed": the same pixels as on the computer, and
  no memory lost
- AC/ON stops the example, and the shell works normally afterwards

## Stage 1: core

Target: about 60 kB for `kui.mpy`, with fonts and formulas.

**1a. Screens and keys**
- [x] Stack of up to 8 screens; opening one adds it, EXIT goes back
- [x] Main loop that sleeps until a key or timer
- [x] Same keys everywhere: arrows move, EXE confirms, EXIT goes back, F1 to F6
      follow their labels, holding an arrow repeats

**1b. Fields**
- [x] Text, whole number, decimal, choice, on/off, button
- [x] Text cursor, SHIFT and ALPHA with lock, delete, symbols, message for
      invalid input
- [x] New field types need two functions, `format` and `parse`, in Python

**1c. Lists and dialogs**
- [x] Scrolling list of any length; items come from a list or a function
- [x] Message, yes/no, one-line question
- [x] Progress with cancel, usable directly as the progress function of
      `spice.run()`

**1d. Files and drawing area**
- [x] File picker, load, save, settings kept between runs
- [x] Free drawing area that receives its own keys

**1e. Python side**
- [x] Every feature above available from a script
- [x] Python errors appear in a dialog; AC/ON always stops the script
- [x] Short manual with examples

**Demo:** flashcards from a text file, with formulas on the cards, in about 30
lines of Python.

**Finished when** the demo needs no special code in `core`, and 100,000 random
key presses cause no crash on the computer.

## Stage 2: plot

Target: about 20 kB.

- [x] **2a. Basics:** axes, grid, automatic scale, SI prefixes on axes, line,
      scatter, bar
- [x] **2b. Interaction:** cursor with values, zoom, pan, up to 8 curves,
      signal picker
- [x] **2c. Engineering:** logarithmic axes and second vertical axis, also for
      Bode plots
- [x] Polar graphs
- [x] **2d. Smith chart:** impedance and admittance grids, points and curves,
      SWR circle, readout of Z, reflection coefficient and SWR
- [x] Speed on the calculator: 2 curves of 1000 points take 100 ms, and moving
      the cursor 26 ms. `fastfp.c` isn't needed for now
- [x] Reads Python's `array('d')` directly, without copying it
- [x] Moving the cursor doesn't calculate the curves again

**Demo:** the job of `examples/spiceplot.py` in the SPICE repository, and a load
moving along a transmission line on the Smith chart.

**Finished when** known points land on the right pixels (short, open, matched
load), and it does everything `spiceplot.py` does today.

## Stage 3: eng

Works on the calculator.

Target: about 10 kB.

- [x] Entry such as `4.7k`, `100n`, `2*pi*50`, `sqrt(2)`
- [x] Display with SI prefixes, units and a choice of digits
- [x] Complex numbers as a+jb or magnitude and angle
- [x] Result rows that update after each change
- [x] A field can be marked as the unknown; the app calculates it

**Demo:** RC filter with its Bode plot, choosing which value to find.

**Finished when** results agree with the computer for thousands of random
values, including very large and very small ones.

### Typing formulas

Works on the calculator.

- [x] Fractions, powers, roots and x10 look like in CASIO's applications while
      they're typed, with the same space everywhere
- [x] Fields grow when a formula needs more space, and scroll if it's too large
- [x] The prefix is next to the unit, and F5 and F6 change it
- [x] Roots with any index, and a list of physical constants

## Stage 4: matrix

Written and tested on a computer, not yet on the calculator. The results match
NumPy's.

Target: about 15 kB.

- [ ] **Editor:** scrolling grid, cell editing, add and remove rows and columns;
      also works as a general table
- [ ] **Maths (`matmath.c`):** sum, product, transpose, determinant, inverse,
      linear systems, real or complex, up to about 100x100
- [ ] Small results drawn as formulas, large ones in the grid
- [ ] CSV import and export
- [ ] Matrices as fields of a form, which open in the editor

**Demo:** solve a linear system.

**Finished when** results match NumPy, and a matrix with no inverse gives a
clear message.

## Stage 5: circuit

Written and tested on a computer, not yet on the calculator.

Target: about 15 kB.

- [ ] Parts: R, L, C, sources, diodes, BJT, MOSFET, JFET, op-amp, switch,
      transformer, ground
- [ ] 16-pixel grid (24x10 cells), rotation, wires, junction dots, labels
- [ ] Short text description, one line per part, from code or a file
- [ ] A screen where parts can be chosen and their values changed
- [ ] An editor to draw circuits with the arrows
- [ ] Parameters of the parts: a form in the editor
- [ ] Netlists for SPICE from these circuits

**Demo:** the hand-drawn circuits of `examples/spice_lab.py`.

**Finished when** every part is right in all four rotations, and labels do not
overlap in the demo circuits.

## Stage 6: SPICE app

Not now: for the moment, there's only the demo in the toolbox, which simulates
the circuits of the editor.

In Python, using `kui.mpy` and `spice.mpy`. The SPICE module stays an engine
with no interface, so the app goes in that repository's `examples` folder.

- [ ] Netlist editor with coloured text and snippets
- [ ] File list
- [ ] Form for `.tran`, `.ac` and `.dc`
- [ ] Signal picker and CSV export, using stage 2

**Finished when** a circuit can be written, run and studied without a computer.

## Later

- Typing formulas in 2D, as in Casio's Math mode
- `kui` in standalone add-ins, with a third version of the port file
- `kui` functions for programs running in `wasm.mpy`

## Every stage ends the same way

1. Tests on the computer, including random key presses.
2. A `kui.mpy` for the calculator and a short list of things to check.
3. Fixes for whatever turns up, before the next stage starts.

## Memory

| What | Size |
| ---- | ---- |
| Python heap in PythonExtra+ | 3.3 MB |
| Left for Python when SPICE is running with its default setting | About 1.4 MB |
| `kui.mpy`, finished | About 170 kB |
| C stack | 16 kB |

## Risks

| Risk | Answer |
| ---- | ------ |
| Python frees memory that `kui` still uses | One list for all allocations; tests that force a clean-up at every step |
| A bug in C can crash the calculator | Random-key and memory tests on the computer first; back up files |
| `core` ends up tied to one kind of app | Two very different demos before fixing its functions |
| Text entry takes several rounds to get right | Build and test it on the calculator early in 1b |
| Slow decimal maths, with no hardware for it | `fastfp.c`, whole numbers for drawing, each curve calculated once |
| Growing too big | Nothing outside this plan before stage 6 is done |

## Decisions

- **No JustUI.** The gint table doesn't include it, so a module can't call it. A
  copy inside `kui` would need porting and restyling, and it doesn't cover
  graphs, tables or circuits.
- **Native module instead of WebAssembly.** It runs at full speed and can draw
  directly. The price is that a bug can crash the calculator.
- **Drawing through the gint table.** No 177 kB picture in memory and no copying
  of the whole screen.

## Still to settle

- [x] **Before stage 5:** is drawing circuits from code enough at first? Yes, but
      the editor came right after it
