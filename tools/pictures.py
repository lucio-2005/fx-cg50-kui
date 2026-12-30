#!/usr/bin/env python3
"""Makes the pictures of the README in docs/pictures, from the toolbox.
Run tests/pc/run.sh first. Needs Pillow."""
import glob, os, subprocess, tempfile
from PIL import Image
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
# Keys in the toolbox before the picture
FORMULA = "1 FRAC 2 SHIFT EXP SHIFT SQUARE 4 DOT 7 EXP 3 RIGHT MUL 1 0 POWER NEG 7"
PICTURES = {
    "menu": "",
    "examples": "6",
    "typing": "4 EXE " + FORMULA,
    "constants": "4 EXE OPTN DOWN DOWN",
    "form": "3 UP EXE DOWN DOWN F1 UP UP 1 2 EXE",
    "graph": "6 DOWN DOWN EXE" + " LEFT" * 20,
    "smith": "6 UP EXE" + " RIGHT" * 30,
    "formulas": "5 EXE",
    "matrix": "8 EXE DOWN DOWN DOWN",
    "circuit": "9 DOWN EXE RIGHT",
    "editor": "9 UP EXE RIGHT RIGHT",
    "parts": "9 UP EXE F1",
    "parameters": "9 UP EXE EXE DOWN",
    "table": "7 EXE RIGHT",
}
out = os.path.join(ROOT, "docs", "pictures")
os.makedirs(out, exist_ok=True)
env = dict(os.environ, ASAN_OPTIONS="detect_leaks=0:detect_stack_use_after_return=0",
    MICROPYPATH=":".join(os.path.join(ROOT, d) for d in ("tests/pc", "tests", "examples")))
for name, keys in PICTURES.items():
    with tempfile.TemporaryDirectory() as tmp:
        code = """import gint, kui_pc
kui_pc.save = %r
kui_pc.keys = [getattr(gint, "KEY_" + k) for k in %r.split()] + [None]
try: import toolbox
except KeyboardInterrupt: pass
""" % (tmp + "/", keys)
        subprocess.run([ROOT + "/build/pc/micropython", "-X", "heapsize=4M", "-c", code],
            env=env, check=True, cwd=tmp)
        os.remove(os.path.join(ROOT, "examples", "toolbox.set"))
        last = max(glob.glob(tmp + "/*.ppm"), key=lambda f: int(os.path.basename(f)[:-4]))
        # Twice as large, so that it stays sharp
        image = Image.open(last)
        image.resize((image.width * 2, image.height * 2), 0).quantize(64).save(
            os.path.join(out, name + ".png"), optimize=True)
