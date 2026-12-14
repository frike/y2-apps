FROM debian:trixie-slim
RUN dpkg --add-architecture armhf && apt-get update -qq && DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends \
 build-essential gcc-arm-linux-gnueabihf libc6-dev-armhf-cross pkg-config python3 xz-utils ca-certificates e2fsprogs file git \
 libasound2-dev:armhf libdbus-1-dev:armhf libdrm-dev:armhf libgbm-dev:armhf libegl-dev:armhf libgles-dev:armhf libsqlite3-dev:armhf
