#!/bin/bash
set -eu
cd /build/reborn
export CARGO_TARGET_ARMV7_UNKNOWN_LINUX_GNUEABIHF_LINKER=/build/linker CC_armv7_unknown_linux_gnueabihf=arm-linux-gnueabihf-gcc AR_armv7_unknown_linux_gnueabihf=arm-linux-gnueabihf-ar PKG_CONFIG_ALLOW_CROSS=1 PKG_CONFIG_LIBDIR=/usr/lib/arm-linux-gnueabihf/pkgconfig:/usr/share/pkgconfig CFLAGS_armv7_unknown_linux_gnueabihf='-mtune=cortex-a7 -mfpu=neon-vfpv4 -mfloat-abi=hard' CARGO_TARGET_ARMV7_UNKNOWN_LINUX_GNUEABIHF_RUSTFLAGS='-C target-cpu=cortex-a7 -C link-arg=-Wl,-z,relro,-z,now' REBORN_BUILD_ID='db91c21-games-home' CARGO_HOME=/build/cargo Y2_REUSE_RELEASE_MEDIA=1
cargo "${1:-build}" --offline --locked --release --target armv7-unknown-linux-gnueabihf --bin reborn "${@:2}"
