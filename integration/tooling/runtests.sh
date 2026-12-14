#!/bin/bash
set -eu
binary=$(sed -n 's|.*(target/\(armv7-unknown-linux-gnueabihf/release/deps/reborn-[0-9a-f]*\))$|\1|p' tests-build.log | tail -1)
test -n "$binary"
docker run --rm --pull never --network none --read-only --tmpfs /tmp:rw,noexec,nosuid,nodev,size=32m --cap-drop ALL --cap-add SETUID --cap-add SETGID --cap-add KILL --security-opt no-new-privileges -v "$HERE/reborn/target/$binary:/reborn-tests:ro" -v "$HERE/stock-lib:/stock:ro" -v "$HERE/extracted-usb/y2-apps:/usr/libexec/y2-apps:ro" y2-emulator:322 timeout 60s qemu-arm -cpu cortex-a7 -E LD_BIND_NOW=1 /stock/ld-linux-armhf.so.3 --inhibit-cache --library-path /stock /reborn-tests --include-ignored --test-threads=1 main_loop::apps:: session_recovery_tests:: >unit-usb.log 2>&1 || { tail -40 unit-usb.log | cut -c1-220; exit 1; }
cat unit-usb.log
