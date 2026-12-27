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
options=(USER_C_MODULES="$PWD/tests/pc/modules" BUILD="$build" FROZEN_MANIFEST=
    MICROPY_PY_BTREE=0 MICROPY_PY_FFI=0 MICROPY_PY_SSL=0 MICROPY_PY_BLUETOOTH=0
    MICROPY_PY_THREAD=0 STRIP=
    CFLAGS_EXTRA="-fsanitize=address,undefined -fno-sanitize-recover=undefined -g"
    LDFLAGS_EXTRA="-fsanitize=address,undefined")
{ make -C "$source/mpy-cross" -j"$(nproc)" &&
    make -C "$source/ports/unix" -j"$(nproc)" "${options[@]}"; } >"$build/log" 2>&1 ||
    { tail -n 40 "$build/log"; exit 1; }

args=("$@")
if [ "${1:-}" = expected ]; then
    args+=("$PWD/tests/expected.py")
fi
export MICROPYPATH="$PWD/tests/pc:$PWD/tests:$PWD/examples"
# MicroPython keeps some memory until the end
export ASAN_OPTIONS=detect_leaks=0:detect_stack_use_after_return=0
"$build/micropython" -X heapsize=4M tests/pc/test.py "${args[@]}"
