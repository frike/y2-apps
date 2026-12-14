#!/bin/bash
set -eu
for t in $(sed -n 's|.*(\(target/.*deps/reborn_.*\))$|\1|p' ui-build.log); do
    case "$t" in
      *deps/reborn_ui-*) log=ui-all.log; directory=reborn-ui;;
      *deps/reborn_core-*) log=core-all.log; directory=reborn-core;;
      *) exit 2;;
    esac
    docker run --rm --pull never --user 65534:65534 --network none --read-only --tmpfs /tmp:rw,noexec,nosuid,nodev,size=160m --cap-drop ALL --security-opt no-new-privileges -v "$HERE/reborn:/build/reborn:ro" -w "/build/reborn/crates/$directory" -v "$HERE/stock-lib:/stock:ro" y2-emulator:322 timeout 135s qemu-arm -cpu cortex-a7 -E LD_BIND_NOW=1 /stock/ld-linux-armhf.so.3 --inhibit-cache --library-path /stock "/build/reborn/$t" --test-threads=3 >"$log" 2>&1 || {
        tail -16 "$log" | cut -c1-180
        exit 1
    }
    grep -Eq '^test result: ok. [1-9]' "$log"
    tail -3 "$log"
done
