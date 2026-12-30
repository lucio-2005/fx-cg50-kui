# Instructions for AI tools

kui is an interface library for Python on the CASIO fx-CG 50 calculator (SH4 processor, 396×224 screen). It's a native MicroPython module, written in C for PythonExtra+.

- `PLAN.md` has the goals, the stages and what's done. Work on one part of a stage at a time, and tick it when it works on the calculator.
- `module.c`, `form.c`, `dialog.c`, `files.c`, `graph.c`, `eng.c`, `table.c`, `matmath.c`, `schema.c`, `editor.c` and `netlist.c` have the functions for Python. `core` is the interface (`core/formula.c` draws formulas while they're typed), `plot` draws graphs, `circuit` draws circuits, `tex` draws formulas and `port` connects kui to the machine.
- Build with `./build.sh` (Docker), or `make` with the fxSDK. This makes `kui.mpy`. Warnings are errors.
- Test with `tests/pc/run.sh`, which runs kui on a computer with checks for memory errors. After changing how something looks, look at the pictures from `run.sh pictures <name>`, then run `run.sh expected`.
- `docs/reference.md` describes every function for Python. Update it with them. `tools/pictures.py` makes the pictures of the README from the examples.
- `examples` is one app, the toolbox: a demo of the library, not a useful application. Each part of kui has a file in `examples/tbox`, which starts with what it shows and ends with `EXAMPLES`. Each example is one short function that doesn't need the others, with simple data, and comments about kui. Add new functions there, not in separate programs. The full SPICE app has its own repository.
- Then ask the user to open `tests/test_kui.py` on the calculator. Don't say that something works there because it works on a computer.

## Read first

The first build downloads PythonExtra+ to `.pythonextra/<version>/`. There:

- `docs/sh/mpy-en.md`: guide to native modules, with their limits and errors
- `ports/sh/native_api.h`: every screen, keyboard, time and file function
- `py/dynruntime.h`: every MicroPython function

Only functions in these files and in `port/libc.c` exist.

## Rules

- `core` doesn't use the other folders except `port`, and knows nothing about engineering. No calculations in the interface: they belong in the app or in separate files.
- Only `port/port_mpy.c` calls gint. Everything else uses `port/port.h`.
- Get memory from `port_calloc()`, not from `m_malloc()`: Python would free it while it's in use. It returns `NULL` if there's none left. Only memory that a function uses until it returns can come from `m_malloc()`, with the pointer in a local variable, as in `matmath.c`. Python then frees it after an exception too.
- `port_getkey()` doesn't return if AC/ON is pressed, and a call to Python code can also raise an exception. Free memory and leave variables in a valid state before them.
- Functions of a screen can close it, which frees it. After calling Python code, only use the screen if `ui_exists(id)`, with the `id` it had before, is still 1.
- Read all arguments before drawing or allocating, as a wrong one raises an exception.
- `port_screen` moves after `port_show()`, and the next picture has to be drawn from the start.
- Variables that are `static` and not `const` can't have an initial value other than 0. Set it in `mpy_init()`.
- `mp_obj_get_int()` is unsigned here. Use `get_int()`.
- The stack is 16 kB. Avoid large local arrays, and limit nesting.
- The processor has no FPU. Prefer integers to floats, and calculate each curve only once for each view.
- In typed formulas, nothing may touch a line: `tests/pc/formula.c` checks it. In circuits, labels don't cover anything, which `tests/pc/circuit.c` checks. Letters are in the middle of their row or box, with the same space over and under them.
- The interface looks like CASIO's applications and uses Terminus Bold everywhere. Positions are in the 384×216 area of `core/ui.h`.
- PythonExtra+ opens a program by importing it, so `__name__` is never `"__main__"`. Examples run directly.
- PythonExtra+ doesn't have all of MicroPython: there's no `os`, `json`, `sys.platform` or `math.log10`, for example. `run.sh` builds a Python with the same features from `ports/sh/mpconfigport.h`, and adds only `os` for the tests.
- C can't catch Python exceptions. Where that's needed, there are small functions in Python inside `form.c`, `dialog.c`, `files.c`, `graph.c`, `eng.c` and `netlist.c`. Don't use recursion there, as nothing checks the stack.
- Writing files wears out the flash memory. Never write in a loop, a timer or after each key; write once at the end, and only if something changed.
- Don't use JustUI or copy code from cgkit.
- New third-party code goes in `THIRD-PARTY.md`.
- Make separate commits with clear names.
