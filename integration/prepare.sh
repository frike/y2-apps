#!/bin/bash
set -euo pipefail
export LC_ALL=C
project=$(cd "$(dirname "$0")/.." && pwd -P)
cd "$project"

fail() {
    echo "$1" >&2
    exit 1
}

echo "Checking the build tools. Leave the player disconnected."
case "$(uname -s):$(uname -m)" in
    Darwin:arm64|Darwin:x86_64|Linux:x86_64|Linux:aarch64) ;;
    *) fail "Use macOS Terminal, Linux or Ubuntu in WSL 2 on a 64-bit Intel, AMD or ARM computer." ;;
esac
if [ -n "${WSL_DISTRO_NAME:-}" ]; then
    case "$project" in
        /mnt/[a-z]/*) fail "In WSL, extract or clone the project in your Linux home directory, then run it there." ;;
    esac
fi
for file in tools/build.sh integration/tooling/linker; do
    [ -x "$file" ] || fail "Missing or non-executable $file. Follow the ZIP or Git instructions in step 2."
done
for cmd in python3 git docker curl shasum unzip; do
    command -v "$cmd" >/dev/null || fail "Missing $cmd. See step 2 in docs/play-on-y2.md."
done
engine=$(docker info --format '{{.OSType}}' 2>/dev/null) || fail "Start Docker and check that docker info works in this terminal."
[ "$engine" = linux ] || fail "Switch Docker to Linux containers, then retry."
python3 -c 'import sys; sys.exit(sys.version_info < (3, 11))' || fail "Python 3.11 or newer is required."
python3 -c 'import ensurepip, venv' 2>/dev/null || fail "Install Python with venv support. See step 2 in docs/play-on-y2.md."
if [ -z "${OPENSSL:-}" ]; then
    OPENSSL=openssl
    for candidate in /opt/homebrew/opt/openssl@3/bin/openssl /usr/local/opt/openssl@3/bin/openssl; do
        if [ -x "$candidate" ]; then OPENSSL=$candidate; break; fi
    done
fi
export OPENSSL
"$OPENSSL" version | grep -q '^OpenSSL 3\.' || fail "Install OpenSSL 3 or set OPENSSL to its full path."
if command -v zig >/dev/null && [ "$(zig version)" != 0.14.1 ]; then
    fail "This project needs Zig 0.14.1. Remove the other zig from PATH for this Terminal session."
fi
if [ "$#" -gt 0 ]; then
    [ "$#" -eq 1 ] && [ "$1" = --check ] || fail "Usage: bash integration/prepare.sh [--check]"
    echo "Build prerequisites found. No update was built."
    exit 0
fi

python3 -m venv build/venv
. build/venv/bin/activate
export PIL_PYTHON="$VIRTUAL_ENV/bin/python3"
python3 -m pip install "Pillow>=10" "ziglang==0.14.1"

work=$(mktemp -d "$project/build/host-XXXXXXXX")
if ! docker image inspect y2-emulator:322 >/dev/null 2>&1; then
    echo "Preparing the build tools in Docker."
    (
        cd "$work"
        cp -R "$project/integration/tooling" sdk
        cd sdk
        echo 'bc95841fd1cb55c72b389db91659e90a5ff541a89ce03eb6e7033747d4a0afe5  rust.toml' | shasum -a 256 -c -
        docker build -t y2-local-cross:322 - < Dockerfile
        case "$(docker image inspect y2-local-cross:322 --format '{{.Architecture}}')" in
            arm64) rust_host=aarch64-unknown-linux-gnu ;;
            amd64) rust_host=x86_64-unknown-linux-gnu ;;
            *) fail "Expected an arm64 or amd64 Linux builder." ;;
        esac
        python3 fetch_rust.py "$rust_host"
        docker build --network none -t y2-rust:322 downloads
        docker build -t y2-emulator:322 - < Dockerfile.qemu
    )
fi

echo "Downloading and verifying the Reborn and Y2Linux files."
cd "$work"
mkdir source release
base=https://github.com/SchulzCode/Y2Linux/releases/download/baseline-322
package=Y2Linux-1.0.0-beta.9.3.69-first-install
curl -fsSL --retry 2 https://codeload.github.com/SchulzCode/Y2Reborn/tar.gz/db91c21b9bc976b7e03f406efdc2a9247e70a96f -o source/reborn.tar.gz
for file in manifest.json manifest.sig rootfs.ext4.gz; do
    curl -fsSL --retry 2 "$base/$file" -o "release/$file"
done
curl -fsSL --retry 2 "$base/$package.zip" -o official.zip
echo '27f699f45fa9ce4cc1565901ad5104eec68b9f09ab9eeedc78fac16c081e6343  official.zip' | shasum -a 256 -c -
unzip -q official.zip -d original "$package/BOOTIMG.img" "$package/SHA256SUMS" \
    "$package/manifest.json" "$package/MT6582_*scatter.txt" \
    "$package/metadata/readback-plan.json" "$package/metadata/storage-addressing.json"

if [ -z "${Y2_SIGNING_KEY:-}" ]; then
    Y2_SIGNING_KEY=$(cd "$project/tools" && python3 -c 'from sign import DEFAULT; print(DEFAULT)')
    export Y2_SIGNING_KEY
    if [ ! -e "$Y2_SIGNING_KEY" ] && [ ! -L "$Y2_SIGNING_KEY" ]; then
        (
            set -C
            umask 077
            mkdir -p "$(dirname "$Y2_SIGNING_KEY")"
            "$OPENSSL" genpkey -algorithm Ed25519 > "$Y2_SIGNING_KEY"
        )
    fi
fi
[ -f "$Y2_SIGNING_KEY" ] || fail "Check the path to your existing signing key."
echo "Building Reborn, signing the games and testing them in the emulator."
bash "$project/integration/rebuild.sh" "$work/source" "$work/release"
set -- "$work"/y2-build-*
[ "$#" -eq 1 ] && [ -d "$1/lab-usb" ] || fail "Cannot locate the checked build."
python3 "$project/tools/stage_update.py" "$work/original/$package" "$1/lab-usb"
cp -R "$1/y2-apps/build/media/Apps" "$1/Apps"
echo "Update file checksums (SHA-256)"
(cd "$1/local-update" && shasum -a 256 BOOTIMG.img MT6582_preserve_data_scatter.txt Y2ROOT.img)
echo "Ready. No changes were made to your player."
echo "Update folder (Part 1)"
echo "$1/local-update"
echo "Games folder (Part 2)"
echo "$1/Apps"
if [ -n "${WSL_DISTRO_NAME:-}" ] && command -v wslpath >/dev/null; then
    echo "Open this folder in Windows File Explorer"
    wslpath -w "$1"
fi
