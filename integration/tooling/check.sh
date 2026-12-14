set -eu
cd /build/reborn
rustfmt --edition 2021 --config skip_children=true --check \
    app/reborn/src/main_loop{.rs,/apps.rs,/apps_tests.rs,/render.rs} \
    app/reborn/src/bin/reborn-preview.rs crates/reborn-core/src/home.rs \
    crates/reborn-ui/src/{diagnostics,actions,lib,tests}.rs
cd ..
bash compile.sh >compile4.log 2>&1 || { tail -18 compile4.log | cut -c1-260; exit 1; }
tail -2 compile4.log
