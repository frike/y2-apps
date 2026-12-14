#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
mkdir -p build/tests/arm
"${PIL_PYTHON:-python3}" tools/type.py build/tests/glyphs.h
zig_run() {
    if command -v zig >/dev/null; then zig "$@"; else python3 -m ziglang "$@"; fi
}
zig_run cc -target arm-linux-musleabihf -mcpu=cortex_a7 -static -s -O2 -Isrc -Iapps/orbit -Ibuild/tests -DORBIT src/common.c tests/linux_adapter.c -o build/tests/arm/adapter
zig_run cc -target arm-linux-musleabihf -mcpu=cortex_a7 -static -s -O2 -Isrc -Ibuild/tests tests/game.c -o build/tests/arm/game
docker run --rm --pull=never --network none --read-only --cap-drop ALL \
    --security-opt no-new-privileges --user 65534:65534 -v "$PWD/build/arm:/demo:ro" \
    -v "$PWD/build/tests/arm:/checks:ro" --entrypoint /bin/sh alpine:latest -ec '
        /demo/y2-apps --self-test
        /checks/adapter
        /checks/game
        if /demo/y2-apps --probe; then exit 1; fi
        echo "No physical screen. Probe stopped as expected."
    '
