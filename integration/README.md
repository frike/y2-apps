# Prepare a custom Reborn update

If your Y2 runs standard Reborn, **[start with the player guide](../docs/play-on-y2.md)**. It covers the version check, backup, computer requirements, installation and first game. This page explains the preparation command, where to find its output and what to do if it stops.

## First-time setup

Follow the setup for [Windows with WSL 2](../docs/play-on-y2.md#windows), [macOS](../docs/play-on-y2.md#macos) or [Linux](../docs/play-on-y2.md#linux). The build uses Bash, Docker with Linux containers and ARM emulation, Git, Python 3.11 or later and OpenSSL 3. On Windows run it in Ubuntu, with the project in your Linux home directory. Leave space for several gigabytes of temporary files. From the project folder run this command with the Y2 disconnected.

```sh
bash integration/prepare.sh --check
bash integration/prepare.sh
```

The first command checks local prerequisites without creating a key or downloading firmware. Continue to the second command only if the check succeeds.

[The preparation script](prepare.sh) creates a Python environment under `build/venv`, sets up the local Docker image and downloads the [matching Reborn source](https://github.com/SchulzCode/Y2Reborn/tree/db91c21b9bc976b7e03f406efdc2a9247e70a96f) and [Y2Linux 1.0 Beta 9.3.69](https://github.com/SchulzCode/Y2Linux/releases/tag/baseline-322). The release tag `baseline-322` identifies this version. The script checks the downloads before building. It uses the official first-install archive as a source of original files. **Never load the first-install profile on an existing Reborn player.**

### Owner key

Your signing key lets you approve games for your own player. The script reuses your existing key or creates one on the first run. The location depends on where you ran the build.

| Environment | Private key |
| --- | --- |
| Windows with WSL 2 | `~/.config/y2-apps/owner.pem` inside the Ubuntu distribution |
| macOS | `~/Library/Application Support/Y2 Apps Lab/Signing/owner.pem` |
| Linux | `~/.config/y2-apps/owner.pem` |

Back up `owner.pem` to a secure private location. Keep it off the Y2 and out of shared folders. The launcher contains the public half of this key and checks each game’s signature. A game built with a different key will be skipped. If you lose your key, your existing signed games still work. You will need a new custom system build to accept a different key.

If you already use a key in another location, set `Y2_SIGNING_KEY` to the absolute path of that file before running the preparation command. Use the same setting whenever you sign another game. Keep the key in your own account, with file mode `600`. In WSL store it on the Linux filesystem and back it up before replacing the distribution. Never use a private key supplied by someone else.

## Build and stage the files

The command runs these checks automatically. Wait for **Ready. No changes were made to your player.** The next two paths tell you where to find the results.

| Output | Next action |
| --- | --- |
| `local-update` | Use this folder for [Part 1, step 4](../docs/play-on-y2.md#4-install-the-launcher-update). It contains only the two images and the settings-preserving profile. Copy it from WSL to a Windows folder before opening SP Flash Tool. |
| `Apps` | Keep these four signed game folders for [Part 2](../docs/play-on-y2.md#part-2-add-a-game). |

Each successful run has its own output directory under `build/host-…/y2-build-…/`. Use the pair from the same run. Files elsewhere in the working directory are build inputs or intermediate results. Preparing the files does not connect to your player, check its version, back it up or install the update.

## Troubleshooting

| What you see | What to do |
| --- | --- |
| `No such file or directory` for `integration/prepare.sh` | In Terminal, go to the folder containing `README.md`, `integration` and `tools`. For the clone in the guide, use `cd ~/y2-apps`. |
| Docker engine unavailable | Start Docker and run `docker info` in the same terminal. Retry after it reports a server. On Windows enable WSL integration for your Ubuntu distribution in Docker Desktop. |
| Missing Python or OpenSSL | Repeat [step 2 for your OS](../docs/play-on-y2.md#2-get-the-tools-and-download-y2-apps). Check that `python3 --version` reports at least 3.11 and `openssl version` reports OpenSSL 3. For a separate installation set `OPENSSL` to its executable path. |
| Permission error or unexpected line endings | In WSL use Git or `unzip` in Ubuntu under `~`. If a trusted ZIP extractor dropped the executable bits, run `chmod +x tools/build.sh integration/tooling/linker` in the project folder. |
| ARM program reports `exec format error` | Check [Docker ARM emulation](https://docs.docker.com/build/building/multi-platform/#qemu). On Ubuntu check that the `qemu-arm` handler is enabled in `/proc/sys/fs/binfmt_misc/`. Leave the emulator tests enabled. |
| Incompatible Zig | A `zig` executable on PATH takes priority. Use 0.14.1 or remove the other version from this Terminal session’s PATH to use the included Python package. |
| Signing key error | Check the file path and permissions. Only your account should be able to read it. Keep your original key. |
| Download, checksum, patch, build or emulator error | Stop. Save the error and retry from the project directory after resolving the cause. Avoid using any partial results. A successful run must print both output paths. |

## Developer reference

[The rebuild script](rebuild.sh) checks [source](reborn.sha256) and [release](release.sha256) hashes, unpacks Reborn into a new workspace and applies [the Home menu and app changes](reborn-apps.patch). A [separate build adjustment](reuse-stock-media.patch) selects the release FFmpeg bridge when `Y2_REUSE_RELEASE_MEDIA` is set. [Reborn’s license](Reborn-LICENSE) accompanies the patch.

The [Docker recipes](tooling) use the Rust SDK for the Linux image’s CPU, either x86-64 or ARM64. Both target the Y2’s ARMv7 processor. The first run fetches Debian packages and the Rust SDK. Once the image is present, the build containers run offline. The builder reuses the release kernel, platform binaries and dynamic libraries, compiles Reborn, embeds Orbit Break and Wheel Check, and signs the four additional games. It checks the resulting filesystem, exercises settings changes against disposable data and runs the ARM emulator tests.

[The staging tool](../tools/stage_update.py) checks the original partition profiles, boot image and custom system image against the build report. It creates a separate `local-update` directory and refuses to replace an existing one. The [release verification record](official-checks.txt) covers the original upstream files only. The custom system image is unsigned. Game signatures authorize individual games only.

For additional tests, open the printed `y2-build-…` directory in Terminal. Its parent contains the `release` directory used below.

```sh
export HERE="$PWD" P="$PWD/y2-apps" LAB_OFFICIAL="$(dirname "$PWD")/release"
bash local.sh 'bash tests-build.sh && bash ui-tests.sh'
bash suites.sh
bash main-suite.sh
bash runtests.sh
```

Compare the per-file hashes in `lab-usb/comparison.json` across builds. Directory metadata and timestamps can vary. See [the app interface](../docs/hosted.md) and [test coverage](../docs/testing.md).
