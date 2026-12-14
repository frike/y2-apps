#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
py=${PIL_PYTHON:-python3}
mkdir -p build/tests
"$py" tools/type.py build/tests/glyphs.h
"$py" tests/smoke.py
for name in game pixels; do
    clang -O2 -Isrc -Ibuild/tests "tests/$name.c" -o "build/tests/$name"
    "build/tests/$name"
done
clang -O2 -Isrc -Iapps/orbit -Ibuild/tests tests/bench.c apps/orbit/game.c -o build/tests/bench
build/tests/bench
