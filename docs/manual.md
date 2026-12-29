# Making an app with kui

This is a small app, made in four steps. Every step is a complete program: write it in a file such as `ohm.py`, copy it next to `kui.mpy` and open it in PythonExtra+. The [README](../README.md) describes all the functions.

## 1. A screen

```python
import kui

def draw():
    kui.title("OHM'S LAW")
    kui.line(0, "Hello!")
    kui.formula(198, 80, r"I=\frac{V}{R}", 0, 1)

kui.screen(draw)
kui.run()
```

`draw` only describes what's on the screen. kui calls it when it's needed: at the start, after a key, and when you come back from another screen. EXIT closes the screen, and the program ends when there are none left.

Always write formulas as `r"..."`, or Python changes the backslashes.

## 2. Values that can be changed

```python
import kui

values = {"v": 5.0, "r": 1000.0}

def result():
    def draw():
        kui.title("RESULT")
        kui.line(0, "I :%.3f mA" % (values["v"] / values["r"] * 1000))
    kui.screen(draw)

kui.form("OHM'S LAW", (
    ("Voltage (V)", "v", float),
    ("Resistance (ohm)", "r", float),
    ("Calculate", result),
), values)
kui.run()
```

The form changes `values` by itself. Screens open on top of each other, so EXIT goes back from the result to the form.

Set the resistance to 0 and press Calculate. Errors appear in a message with the line where they happened, and the app goes on.

## 3. Questions and lists

```python
import kui

history = []

def add():
    v = kui.ask("Voltage (V)?", float)
    if v is None: return          # EXIT was pressed
    r = kui.ask("Resistance (ohm)?", float)
    if r is None: return
    if r == 0:
        kui.message("The resistance can't be 0")
        return
    history.append("%g V, %g ohm: %g A" % (v, r, v / r))

def delete():
    if history and kui.confirm("Delete this?"):
        history.pop(kui.selected())

kui.pick("OHM'S LAW", history, None, (("ADD", add), ("DELETE", delete)))
kui.run()
```

`ask`, `confirm` and `message` wait for the answer. The list always shows what's in `history`, so there's nothing to update.

## 4. Keeping them for the next time

Replace the first and last lines:

```python
import kui

history = kui.load("ohm.set", [])
before = list(history)

# ... the same as before ...

try:
    kui.run()
finally:
    if history != before:
        kui.save("ohm.set", history)
```

The file is next to the program. `finally` also saves it if AC/ON is pressed. Only save at the end, as writing is slow and wears out the flash memory.

## Good to know

- `draw` is called often, so do long calculations before opening the screen.
- For something slow, call `kui.progress(percent, "Text")` regularly. EXIT then stops it with `kui.Cancel`, which goes back to the screen if you don't catch it.
- AC/ON always stops the program.
- `kui.number("V")` instead of `float` lets you type `4.7k` or `2*pi*50`, and shows the unit.
- `kui.plot("SINE", (0, 10), [("sin", math.sin)])` opens a graph with a cursor and zoom. It can also show lists of values.
- `kui.timer(1000, function)` calls a function every second while the screen on top is visible.
- Windows can open other windows, but only a few inside each other: the calculator has little memory for this.

More examples are in [`examples`](../examples): [`flash.py`](../examples/flash.py) shows flashcards from a text file, [`list.py`](../examples/list.py) has lists and windows, [`plots.py`](../examples/plots.py) has graphs, [`charts.py`](../examples/charts.py) has Smith charts and polar graphs, [`rcfilter.py`](../examples/rcfilter.py) has units, results and a value to find, and [`sketch.py`](../examples/sketch.py) draws freely.
