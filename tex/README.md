# TeX

Draws formulas written in LaTeX. This is a modified version of
[Lephenixnoir's TeX library](https://git.planet-casio.com/Lephenixnoir/TeX),
from commit c9430ff.

Licence: NONE

## Fixed

- Crashes on empty formulas, empty or missing arguments, unknown environments
  and commands starting like `\left` (such as `\le`).
- Memory errors with single-column matrices and more than 15 nested brackets.
- Leaks with matrices and unfinished formulas, and crashes without enough memory.
- Brackets around nested brackets now get the right height.

## Added

- `parser.c` replaces the Bison parser. It never fails: mistakes are counted
  by `TeX_errors()` and unknown commands are shown in red.
- LaTeX rules for spaces, minus signs and arguments (`\frac12`, `x^\alpha`).
- Greek letters, symbols, function names, `\text`, accents, `\binom`, `\oint`,
  `\sqrt[n]{}`, and the environments `pmatrix`, `bmatrix`, `Bmatrix`,
  `vmatrix`, `cases` and `aligned`.
- Small font for scripts: `TeX_intf_level()`.
- Built-in font with Greek: `TeX_use_builtin_font()`. Made from the public domain
  X11 fonts 6x12 and 5x7 by `tools/tex_fonts.py`.
- `TeX_width()` and `TeX_height()`.

## Changed

- Memory comes from `port.h`, and the functions for printing a formula's
  structure were removed.

## Limits

16 levels of nesting. Formulas aren't split over several lines. There are no
macros or packages.
