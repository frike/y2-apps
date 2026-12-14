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
"$py" tools/catalog.py "build/mac/Y2 Apps.app/Contents/Resources/Apps" build/tests/catalog.h mac
clang -O2 -DLAUNCHER -Wno-deprecated-declarations -Isrc -Ibuild/tests \
    src/common.c tests/grid.c -o build/tests/grid
build/tests/grid
for app in orbit snake downhill courier maze wheel starter; do
    set -- "apps/$app/app.c"
    if [ "$app" = orbit ]; then set -- "$@" apps/orbit/game.c; fi
    if [ "$app" = starter ]; then set -- starter/game.c '-DGAME_NAME="Star Catch"'; fi
    clang -O2 -Wall -Wextra -Werror -Wno-unused-parameter -Isrc -Iapps/orbit -Ibuild/tests \
        src/common.c tests/app_frames.c "$@" -o "build/tests/frames-$app"
    "build/tests/frames-$app"
done
