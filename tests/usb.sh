#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
dest=build/tests/usb
mkdir -p "$dest"
docker run --rm --init --pull never --network none --read-only \
  --tmpfs /tmp:rw,exec,nosuid,nodev,size=32m,mode=1777 \
  --tmpfs /media:rw,noexec,nosuid,nodev,size=12m,mode=0700 \
  --cap-drop ALL --cap-add SETUID --cap-add SETGID --security-opt no-new-privileges \
  -v "$PWD/tests:/tests:ro" -v "${USB_SYSTEM:-$PWD/build/usb}:/usr/libexec/y2-apps:ro" \
  -v "$PWD/build/media:/packages:ro" y2-emulator:322 bash -ec '
timeout 70s python3 -u /tests/usb.py >&2
tar -C /tmp/shots -cf - .' > "$dest/screens.tar" 2> "$dest/log" || { tail -30 "$dest/log"; exit 1; }
tar -xf "$dest/screens.tar" -C "$dest"
cat "$dest/log"
