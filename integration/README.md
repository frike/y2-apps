# Y2 Arcade source and host build

For the existing USB-capable player, follow [the one-game build instructions](../docs/signed-games.md). Rebuilding the system is only needed to change the host or its signing authority. No private key, backup, personal device image or device flashing scripts are included.

The product change is in [reborn-apps.patch](reborn-apps.patch). The [separate build adjustment](reuse-stock-media.patch) selects the existing FFmpeg bridge when Y2_REUSE_RELEASE_MEDIA is set. The normal upstream build still compiles the media bridge. Both patches were checked against [Y2Reborn db91c21](https://github.com/SchulzCode/Y2Reborn/tree/db91c21b9bc976b7e03f406efdc2a9247e70a96f). [Reborn’s license](Reborn-LICENSE) accompanies the patch.

The [app sources](../README.md) include the hosted, Mac and standalone adapters. Only the hosted variant is placed into the system image. See [the adapter notes](../docs/hosted.md) and [the integration test](../tests/hosted.py).

The Home build (`db91c21-games-home`) adds a **Games** row before Settings and keeps the Diagnostics entry. Both paths use the same fixed opener. The session ends if Reborn changes screens. The existing `home_order` and `home_hidden` lists store any user changes. No settings migration is required. The [settings test](tooling/roundtrip.py) checks a customized menu across switches between this build and stock Reborn.

## Local environment

The test machine was an Apple Silicon Mac with Docker Desktop, ARMv7 binary emulation, Git, Python 3, Pillow, Zig 0.14.1, and Rust 1.99.0 in a Linux ARM64 builder. This procedure reuses the official kernel, platform binaries, codecs and dynamic libraries. It compiles Reborn and the app package. The [full platform build](https://github.com/SchulzCode/Y2Linux/blob/main/docs/BUILDING.md) has different prerequisites.

The prebuilt local image is named `y2-emulator:322`. Its three build recipes are included in [tooling](tooling). A developer recreating that environment can use the following commands in a disposable copy of this directory. The SDK setup downloads Debian and Rust packages using the included extract of the Rust 1.99 release metadata. The rebuild itself runs with networking off in the containers.

```sh
cd tooling
docker build --progress plain -t y2-local-cross:322 - < Dockerfile
echo 'bc95841fd1cb55c72b389db91659e90a5ff541a89ce03eb6e7033747d4a0afe5  rust.toml' | shasum -a 256 -c -
python3 fetch_rust.py aarch64-unknown-linux-gnu
docker build --network none -t y2-rust:322 downloads
docker build -t y2-emulator:322 - < Dockerfile.qemu
cd ..
```

Use the release files only after checking their provenance. The recipe checks the recorded SHA-256 values before unpacking. The [signature check record](official-checks.txt) covers the original upstream files only.

## Owner key

This recipe uses a private Ed25519 key on your computer. Reuse your own configured key when rebuilding for the same player. Set Y2_SIGNING_KEY to an absolute path for another development key. Anyone who signs a package with that key is authorizing native code. Only a public verifier goes into the local host. The generated system image is a local engineering artifact. Keep it separate from the official update workflow.

## Inputs and run

Use an empty working directory and supply the paths to two separate input directories.

- The source directory contains [the matching source archive](https://codeload.github.com/SchulzCode/Y2Reborn/tar.gz/db91c21b9bc976b7e03f406efdc2a9247e70a96f) named `reborn.tar.gz`. See [the recorded digest](reborn.sha256).
- The release directory contains only `manifest.json`, `manifest.sig` and `rootfs.ext4.gz` from [baseline 322](https://github.com/SchulzCode/Y2Linux/releases/tag/baseline-322). See [the three digests](release.sha256).

```sh
bash /path/to/y2-apps/integration/rebuild.sh /path/to/source-archive /path/to/release-files
```

The [recipe](rebuild.sh) prints a new temporary working directory under the current directory. Each build has its own files. Pillow may use a separate interpreter selected by PIL_PYTHON. The cross linker uses the original system’s dynamic libraries with Debian ARM headers and startup objects. The build reuses the read-only release inputs and creates a fresh ext4 file inside an offline container.

The recipe runs an image comparison, a settings round trip, extraction and an interaction test. The additional suite drivers are preserved in tooling. From the newly created build directory, set HERE to its absolute path, P to its y2-apps directory and LAB_OFFICIAL to the original release directory. The optional test commands are below. The host interaction tests use a private, read-only container and allow the emulator to change UID and GID and terminate its own child.

```sh
export HERE="$PWD" P="$PWD/y2-apps" LAB_OFFICIAL=/path/to/release-files
bash local.sh 'bash tests-build.sh && bash ui-tests.sh'
bash suites.sh
bash main-suite.sh
bash runtests.sh
```

Compare the per-file hashes in comparison.json across builds. The ext4 directory metadata and timestamps can vary. The patch excludes persistent state and the packaging code has no access to the player. The builder signs the four AppDirs with OpenSSL 3. It does not sign a firmware update or install anything on a device.
