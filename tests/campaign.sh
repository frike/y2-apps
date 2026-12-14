#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
mkdir -p build/tests
"${PIL_PYTHON:-python3}" tools/type.py build/tests/glyphs.h
for game in MAZE DOWNHILL SNAKE COURIER; do
    clang -O2 -Wall -Wextra -Werror -Wno-unused-parameter -D"$game" -Isrc -Ibuild/tests \
        -fsanitize=undefined,address -fno-sanitize-recover=all src/common.c tests/campaign.c \
        -o "build/tests/test-$game"
    "build/tests/test-$game"
done
