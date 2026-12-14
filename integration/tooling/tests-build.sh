set -eu
rustfmt --edition 2021 reborn/app/reborn/src/main_loop/apps.rs
bash compile.sh test --no-run >tests-build.log 2>&1 || { tail -23 tests-build.log | cut -c1-220; exit 1; }
tail -3 tests-build.log
bash compile.sh clippy --no-deps -- -D warnings >clippy.log 2>&1 || { tail -22 clippy.log; exit 1; }
tail -3 clippy.log
