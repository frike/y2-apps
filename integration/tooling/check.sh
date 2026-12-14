set -eu
cd /build/reborn
rustfmt --edition 2021 --config skip_children=true app/reborn/src/main_loop{.rs,/apps.rs,/render.rs} crates/reborn-ui/src/{diagnostics,actions,lib}.rs
cd ..
bash compile.sh >compile4.log 2>&1 || { tail -18 compile4.log | cut -c1-260; exit 1; }
tail -2 compile4.log
