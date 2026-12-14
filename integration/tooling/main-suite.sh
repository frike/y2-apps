#!/bin/bash
set -eu
binary=$(sed -n 's|.*(target/\(armv7-unknown-linux-gnueabihf/release/deps/reborn-[0-9a-f]*\))$|\1|p' tests-build.log | tail -1)
test -n "$binary"
bash local.sh 'debugfs -R "dump -p /usr/lib/reborn/libreborn_media.so /build/libreborn_media.so" orig.img'
docker run --rm --pull never --network none --read-only --tmpfs /tmp:rw,noexec,nosuid,nodev,size=160m --cap-drop ALL --user 65534:65534 --security-opt no-new-privileges -v "$HERE/reborn:/build/reborn:ro" -w /build/reborn/app/reborn -v "$HERE/stock-lib:/stock:ro" -v "$HERE/libreborn_media.so:/usr/lib/reborn/libreborn_media.so:ro" y2-emulator:322 timeout 130s qemu-arm -cpu cortex-a7 -E LD_BIND_NOW=1 /stock/ld-linux-armhf.so.3 --inhibit-cache --library-path /stock "/build/reborn/target/$binary" --test-threads=1 >main-all.log 2>&1 || { tail -24 main-all.log | cut -c1-180; exit 1; }
tail -5 main-all.log
