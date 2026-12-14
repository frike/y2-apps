#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
mode=${1:-mac}
if [ "$#" -gt 0 ]; then shift; fi
game=
if [ "$mode" = game ]; then
    [ "$#" -eq 1 ] || { echo 'Usage: tools/build.sh game apps/snake' >&2; exit 2; }
    game=${1%/}; game=${game#apps/}
    case "$game" in ''|*[!a-z0-9-]*) echo 'Expected a directory under apps/' >&2; exit 2;; esac
    mode=arm
    Y2_HOSTED=1
fi
usb=0
if [ "$mode" = usb ]; then
    mode=arm
    usb=1
    Y2_HOSTED=1
    test "$#" -eq 0
fi
case "$mode" in
  mac|arm) ;;
  *) echo "Use mac, arm, usb or game" >&2; exit 2 ;;
esac
adapter=src/linux.c
if [ "$mode" = arm ] && [ "${Y2_HOSTED:-0}" = 1 ]; then adapter=src/hosted.c; fi
mkdir -p build
mkdir -p build/.work
work=$(mktemp -d "build/.work/tmp-$mode-XXXXXXXX")
dest="$work/package"
"${PIL_PYTHON:-python3}" tools/type.py "$work/glyphs.h"
zig_run() {
    if command -v zig >/dev/null; then zig "$@"; else python3 -m ziglang "$@"; fi
}
compile() {
    set -- -O2 -Wall -Wextra -Werror -Wno-unused-parameter -Isrc -Iapps/orbit -I"$work" src/common.c "$@"
    if [ "$mode" = mac ]; then
        if [ "${UI_CHECK:-0}" = 1 ]; then set -- -DUI_CHECK "$@"; fi
        clang -Wno-deprecated-declarations -fobjc-arc -framework Cocoa src/macos.m "$@"
    else
        if [ "$adapter" = src/hosted.c ]; then set -- -DY2_HOSTED "$@"; fi
        zig_run cc -target arm-linux-musleabihf -mcpu=cortex_a7 -static -s "$adapter" "$@"
    fi
}
if [ "$mode" = mac ]; then
    bundle="$dest/Y2 Apps.app"
    home="$bundle/Contents/Resources"
    launcher="$bundle/Contents/MacOS/Y2Apps"
    mkdir -p "$bundle/Contents/MacOS"
    cp src/Info.plist "$bundle/Contents/"
else
    home="$dest"
    launcher="$dest/y2-apps"
fi
build_app() {
    d="$home/Apps/$1.AppDir"
    src="apps/$2"
    slug=$3
    shift 3
    mkdir -p "$d"
    compile "$src/app.c" "$@" -o "$d/AppRun"
    cp "$src/$slug.desktop" "$src/$slug.png" "$d/"
    cp "$src/$slug.png" "$d/.DirIcon"
    chmod 644 "$d"/*.png "$d"/*.desktop "$d/.DirIcon"
    chmod 755 "$d/AppRun"
}
if [ -n "$game" ]; then
    set -- "apps/$game/"*.desktop
    [ "$#" = 1 ] && [ -f "$1" ] || { echo 'Expected one desktop entry' >&2; exit 2; }
    slug=$(basename "$1" .desktop)
    case "$slug" in ''|*[!a-z0-9-]*) echo 'Invalid application ID' >&2; exit 2;; esac
    build_app "$slug" "$game" "$slug" -DARCADE
    "${PIL_PYTHON:-python3}" tools/sign.py "$home/Apps" "$work/owner.h"
    mkdir -p build/media/Apps
    final="build/media/Apps/$slug.AppDir"
    if [ -e "$final" ]; then mv "$final" "$work/previous"; fi
    mv "$home/Apps/$slug.AppDir" "$final"
    echo "Ready for USB: $final"
    exit 0
fi
mkdir -p "$home"
cat fonts/OFL.txt fonts/ChakraPetch-OFL.txt > "$home/OFL.txt"
if [ "$mode" = mac ]; then cp art/Apps.icns "$home/"; fi
build_app OrbitBreak orbit orbit-break -DORBIT apps/orbit/game.c
build_app WheelCheck wheel wheel-check
if [ "$mode" = mac ] || [ "$usb" = 1 ]; then
    original="$home"
    if [ "$usb" = 1 ]; then home="$work/media"; fi
    build_app snake snake snake -DARCADE
    build_app downhill downhill downhill -DARCADE
    build_app space-courier courier space-courier -DARCADE
    build_app maze-escape maze maze-escape -DARCADE
    home="$original"
fi
"${PIL_PYTHON:-python3}" tools/catalog.py "$home/Apps" "$work/catalog.h" "$mode" "$@"
if [ "$mode" = arm ]; then
    zig_run build-obj src/hash.zig -target arm-linux-musleabihf -mcpu=cortex_a7 -O ReleaseSmall -femit-bin="$work/hash.o"
    if [ "$usb" = 1 ]; then
        "${PIL_PYTHON:-python3}" tools/sign.py "$work/media/Apps" "$work/owner.h"
        zig_run cc -target arm-linux-musleabihf -mcpu=cortex_a7 -static -s -O2 -Wall -Wextra -Werror src/open_apps.c -o "$home/y2-start"
        compile -DLAUNCHER -DUSB_APPS src/menu.c "$work/hash.o" -o "$launcher"
    else
        compile -DLAUNCHER src/menu.c "$work/hash.o" -o "$launcher"
    fi
else
    compile -DLAUNCHER src/menu.c -o "$launcher"
    codesign --force --sign - "$bundle"
    codesign --verify --strict "$bundle"
fi
if [ "${UI_CHECK:-0}" = 1 ] && [ "$mode" = mac ]; then mode=mac-check; fi
if [ "$adapter" = src/hosted.c ]; then mode=hosted; fi
if [ "$usb" = 1 ]; then
    mode=usb
    if [ -e build/media ]; then mv build/media "$work/previous-media"; fi
    mv "$work/media" build/media
fi
if [ -e "build/$mode" ]; then mv "build/$mode" "$work/previous"; fi
mv "$dest" "build/$mode"
echo "Built build/$mode"
