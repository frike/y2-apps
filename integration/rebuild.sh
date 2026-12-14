#!/bin/bash
# Build inside a new workspace from the recorded public files and prebuilt SDK.
set -euo pipefail
export LC_ALL=C
recipe=$(cd "$(dirname "$0")" && pwd)
source_tree=$(cd "${1:?Supply the directory containing reborn.tar.gz}" && pwd)
export LAB_OFFICIAL=$(cd "${2:?Supply the reference release directory}" && pwd)
(cd "$source_tree" && shasum -a 256 -c "$recipe/reborn.sha256")
(cd "$LAB_OFFICIAL" && shasum -a 256 -c "$recipe/release.sha256")
export HERE=$(mktemp -d "$PWD/y2-build-XXXXXXXX")
export P="$HERE/y2-apps"
echo "Local workspace $HERE"
cp -R "$recipe/tooling/." "$HERE/"
# Copy just the sources. Keep personal files, VCS data and previous builds out.
mkdir "$P"
for dir in apps art fonts src tests tools; do
    cp -R "$recipe/../$dir" "$P/$dir"
done
cd "$HERE"
mkdir reborn
tar -xzf "$source_tree/reborn.tar.gz" --strip-components=1 -C reborn
(
    export GIT_CEILING_DIRECTORIES="$(pwd -P)"
    cd reborn
    git apply "$recipe/reborn-apps.patch" "$recipe/reuse-stock-media.patch"
    if [ ! -s app/reborn/src/main_loop/apps.rs ] || ! grep -q Y2_REUSE_RELEASE_MEDIA crates/reborn-media/build.rs; then
        echo "Reborn changes missing. Stopping before the system build." >&2
        exit 1
    fi
)
"$P/tools/build.sh" usb
bash local.sh 'gzip -dc /release/rootfs.ext4.gz > orig.img
echo "6f184b9af401f30d5f8d5d6879d5aa68ee11fc04aeb860147b469d1a5d59c3ef  orig.img" | sha256sum --check
bash stock.sh >stock.log 2>&1
bash check.sh'
bash make-image.sh
bash extract.sh
bash screen.sh
USB_SYSTEM="$HERE/extracted-usb/y2-apps" sh "$P/tests/usb.sh"
echo "Offline image and tests finished in $HERE/lab-usb"
