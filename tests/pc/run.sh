#!/usr/bin/env bash
# Runs kui on a computer, inside MicroPython and with checks for memory errors:
#   run.sh                    run the tests
#   run.sh expected           accept the current screens as the right ones
#   run.sh pictures <name>    save the screens as <name>0.ppm, <name>1.ppm...
# This needs GCC, make, Python and Git.
set -euo pipefail
cd "$(dirname "$0")/../.."

version="$(sed -n 's/^PYTHONEXTRA = //p' Makefile)"
source="$PWD/.pythonextra/$version"
[ -d "$source" ] || make ".pythonextra/$version/py/dynruntime.mk"

build="$PWD/build/pc"
mkdir -p "$build"
# The features of the calculator's Python, except the ones that need its hardware
features="$(grep -E '^#define MICROPY_(PY_|CONFIG_|ENABLE_SOURCE|ENABLE_DOC|HELPER_|BUILTIN_|KBD_|MODULE_|ALLOC_PARSE|GC_ALLOC|RELATIVE_FILE)' \
    "$source/ports/sh/mpconfigport.h" | grep -vE 'INCLUDEFILE|SEED_INIT|PY_TIME')"
if [ "$features" != "$(cat "$build/calculator.h" 2>/dev/null)" ]; then
    rm -rf "$build"
    mkdir -p "$build"
    echo "$features" >"$build/calculator.h"
fi
options=(VARIANT_DIR="$PWD/tests/pc/variant" USER_C_MODULES="$PWD/tests/pc/modules" BUILD="$build" FROZEN_MANIFEST=
    MICROPY_PY_BTREE=0 MICROPY_PY_FFI=0 MICROPY_PY_SSL=0 MICROPY_PY_BLUETOOTH=0
    MICROPY_PY_THREAD=0 STRIP=
    CFLAGS_EXTRA="-fsanitize=address,undefined -fno-sanitize-recover=undefined -g -I$build"
    LDFLAGS_EXTRA="-fsanitize=address,undefined")
{ make -C "$source/mpy-cross" -j"$(nproc)" &&
    make -C "$source/ports/unix" -j"$(nproc)" "${options[@]}"; } >"$build/log" 2>&1 ||
    { tail -n 40 "$build/log"; exit 1; }

gcc -std=gnu11 -g -Wall -Wextra -Werror -fsanitize=address,undefined -I. -o "$build/formula" \
    tests/pc/formula.c core/formula.c core/ui.c core/draw.c
"$build/formula"
gcc -std=gnu11 -g -Wall -Wextra -Werror -fsanitize=address,undefined -I. -o "$build/circuit" \
    tests/pc/circuit.c circuit/circuit.c core/formula.c core/ui.c core/draw.c
# The circuits in tests/scenes.py and in the examples
python3 - tests/scenes.py examples/tbox/*.py >"$build/circuits.txt" <<'END'
import re, sys
for path in sys.argv[1:]:
    print("\n\n".join(t for t in re.findall(r'"""(.*?)"""', open(path).read(), re.S)
        if re.search(r"^wire \d", t, re.M)), end="\n\n")
END
"$build/circuit" "$build/circuits.txt"

args=("$@")
if [ "${1:-}" = expected ]; then
    args+=("$PWD/tests/expected.py")
fi
export MICROPYPATH="$PWD/tests/pc:$PWD/tests:$PWD/examples"
# MicroPython keeps some memory until the end
export ASAN_OPTIONS=detect_leaks=0:detect_stack_use_after_return=0
"$build/micropython" -X heapsize=4M tests/pc/test.py "${args[@]}"
