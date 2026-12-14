set -eu
source ./cross.env
cd /build/reborn
cargo clippy --locked --offline --release --target armv7-unknown-linux-gnueabihf --no-deps -p reborn-ui -p reborn-media --lib -- -D warnings >/build/lint-ui.log 2>&1 || { tail -16 /build/lint-ui.log; exit 1; }
cargo test --locked --offline --release --target armv7-unknown-linux-gnueabihf --no-run -p reborn-ui -p reborn-core --lib >/build/ui-build.log 2>&1 || { tail -16 /build/ui-build.log; exit 1; }
for t in $(sed -n 's|.*(\(target/.*deps/reborn_.*\))$|\1|p' /build/ui-build.log); do
  case $t in
    *deps/reborn_ui-*) filter=(home root_is_a_small_music_player_menu diagnostics_is_the_only_technical_subtree diagnostic_export_is_distinct the_service_menu); out=/build/ui-tests.log;;
    *deps/reborn_core-*) filter=(home session_checkpoint settings_survive saved_queue); out=/build/core-tests.log;;
    *) exit 2;;
  esac
  timeout 40s qemu-arm -cpu cortex-a7 -E LD_BIND_NOW=1 /build/stock-lib/ld-linux-armhf.so.3 --inhibit-cache --library-path /build/stock-lib "$t" --test-threads=1 "${filter[@]}" >"$out" 2>&1 || { tail -20 "$out"; exit 1; }
  grep -Eq 'test result: ok. [1-9]' "$out"
  tail -8 "$out"
done
test -s /build/ui-tests.log && test -s /build/core-tests.log
