#!/bin/bash
set -eu
mkdir -p captures-usb
docker run --pull never --rm --init --network none --read-only --tmpfs /tmp:rw,exec,nosuid,nodev,size=16m --cap-drop ALL --security-opt no-new-privileges --user 65534:65534 -v "$P/tests:/tests:ro" -v "$HERE/extracted-usb/y2-apps:/demo:ro" y2-emulator:322 bash -ec '
mkdir /tmp/shots
/demo/y2-apps --self-test >&2
timeout 35s python3 -u /tests/hosted.py /demo /tmp/shots >&2
tar -C /tmp/shots -cf - Launcher.png Wheel-Check.png Orbit-Break.png' > captures-usb.tar 2>screen-usb.log || { cat screen-usb.log; exit 1; }
tar -xf captures-usb.tar -C captures-usb Launcher.png Wheel-Check.png Orbit-Break.png
cat screen-usb.log
