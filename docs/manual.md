# Making an app with kui

This is a small app, made in four steps. Every step is a complete program: write it in a file such as `ohm.py`, copy it next to `kui.mpy` and open it in PythonExtra+. [Functions of kui](reference.md) describes all of them.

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

values = {"v": 5, "r": 1000}

def current():
    return values["v"] / values["r"]

def graph():
    kui.plot("CURRENT", (0, 2 * values["v"]), [("I", lambda v: v / values["r"], "A")], "V", "V")

kui.form("OHM'S LAW", (
    ("Voltage", "v", kui.number("V")),
    ("Resistance", "r", kui.number("ohm")),
    ("Current", current, kui.number("A")),
    ("Graph", graph),
), values)
kui.run()
```

There are three kinds of fields here:

- **Values** have a key of the dictionary, such as `"v"`. The form changes `values` by itself. `kui.number` is for numbers with a unit, and there are also types for text, choices and more.
- **Results** have a function instead of a key. They're calculated again after each change.
- **Buttons** have only a function, which is called with EXE.

Screens open on top of each other, so EXIT goes back from the graph to the form.

Set the resistance to 0. The current becomes `-`, as it can't be calculated. If you then press Graph, there's nothing to draw. Errors in other functions appear in a message with the line where they happened, and the app goes on.

## 3. Questions and lists

```python
import kui

history = []

def add():
    v = kui.ask("Voltage?", kui.number("V"))
    if v is None: return          # EXIT was pressed
    r = kui.ask("Resistance?", kui.number("ohm"))
    if r is None: return
    if r == 0:
        kui.message("The resistance can't be 0")
        return
    history.append("%s, %s: %s" % (kui.si(v, 3, "V"), kui.si(r, 3, "ohm"), kui.si(v / r, 3, "A")))

def delete():
    if history and kui.confirm("Delete this?"):
        history.pop(kui.selected())

kui.pick("OHM'S LAW", history, None, (("ADD", add), ("DELETE", delete)))
kui.run()
```

`ask`, `confirm` and `message` wait for the answer. `si` writes a number with a prefix, such as `5.00mA`. The list always shows what's in `history`, so there's nothing to update.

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
- `kui.timer(1000, function)` calls a function every second while the screen on top is visible.
- Windows can open other windows, but only a few inside each other: the calculator has little memory for this.

## A larger app

The [toolbox](../README.md#the-toolbox) in `examples` is a complete app. When yours grows, you can organize it in the same way:

- `toolbox.py` has only the menu, and loads and saves the settings.
- Each tool is a file in the folder `tbox`, with a function `open()`. It's imported when it's opened for the first time, so tools that aren't used take no memory.
- `shared.py` has what they all use, such as the settings and the notes. The other files import it with `from tbox import shared`.
