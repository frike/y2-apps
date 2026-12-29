# Local validation

## Official app drawer on Beta 10

On 29 December 2026 the player owner confirmed installation and play on a physical Y2 running stock Beta 10 for Snake, Downhill, Maze Escape, Space Courier, Orbit Break and Wheel Check. The six folders were copied to Internal Storage over MTP. Both readbacks matched all 30 files. The four older AppDirs were left in place. The player received no custom firmware or launcher during this test.

The [build](y2linux.md#build-the-zip) used the unmodified Y2Linux SDK at `baseline-351`. On an Apple silicon Mac the source preparation ran locally and the SDK build and tests ran in Debian 13 under Docker. Star Catch was built and tested separately under emulation.

After packaging, run these checks on Debian with the SDK in `build/Y2Linux/sdk`.

```sh
sudo apt install build-essential qemu-user libc6-dev-armhf-cross
python3 tests/y2linux.py build/Y2Linux/sdk
```

The [test](../tests/y2linux.py) compares the ZIP with all six folders, checks manifests and permissions, runs each packaged ARM executable under QEMU, and compares its opening frame pixel for pixel with the SDK simulator. Scripted inputs exercise wheel and button events, screen off, wake, pause, resume, Back and a platform exit. The simulator runs with address and undefined behaviour checks. Sleep and wake were tested in simulation. Persistence across a later system update is documented by Y2Linux and still needs a hardware check here.

## Game credits in 1.1

The owner updated all five games through the Beta 10 app drawer and confirmed their new titles on the Y2. The 25 game files and the developer guide on Internal Storage matched the local copies byte for byte.

The five games keep the IDs from version 1.0. Their title screens and descriptions show “by A.Smalko”. Wheel Check and the starter retain their previous descriptions. The game tests check for the credit in the executable and manifest, smooth text at the title position, and agreement between ARM and SDK title frames. The ZIP test compares the included guide with [BUILD-Y2-APPS.txt](BUILD-Y2-APPS.txt). The guide’s Wheel Demo example generated three simulator frames and a working ARM package using the Beta 10 SDK.

## App screens and setup files

Run `tools/build.sh mac` and `sh tests/mac.sh` for the six bundled apps and the starter. The [frame test](../tests/app_frames.c) checks opaque pixels, the in-app palette, stable opening frames, the scoreboard on pause, exact resumption and the wheel reset. It samples the shades along text edges in titles, prompts and pause headings. Each of the six score digits must contain both solid strokes and smooth edges. Inspect new artwork at 480 × 360 as well.

The [starter test](../tests/starter.py) checks that changing only the case of the name leaves the title screen identical and that a 19-character name fits. It also checks the generated SDK project. Both captured legacy launcher screens matched the previous versions byte for byte.

Run `python3 tests/prepare.py` and `python3 tests/stage_update.py` with Python 3.11 or newer. The first suite substitutes local commands for Docker and downloads. It checks the supported host names, both Rust SDK choices, a failed prerequisite and the check-only path. The second covers file selection, preservation of an existing output, mismatched versions, incorrect hashes and short or oversized images.

| [Player setup](play-on-y2.md) | What was tested |
| --- | --- |
| Apple silicon Mac | A clean project copy with a temporary home and a cached Docker builder ran `--check`, downloaded and checked the pinned release, generated a key, rebuilt Reborn and passed the ARM emulator tests. All three update checksums matched after staging. A separate Snake build reproduced the original signature. |
| Linux x86-64 | The source ZIP was extracted in an Ubuntu 24.04 x64 container. All seven setup and staging tests passed. A separate emulated Linux x64 build produced the launcher and six apps with Python 3.12 and Zig 0.14.1. Snake reproduced its signature on a second build. All six apps passed the ARM launcher tests. The full x86-64 firmware build remains unverified. |
| Windows WSL 2 and Intel Mac | The platform and SDK selection tests use fixtures. A complete run on each OS remains unverified. |
| USB installation | The [physical player test](usb-device.md) used a separate installation procedure. The manual SP Flash Tool and Mac Updater CE steps in this guide still need a device test. The Mac menu labels were checked against Updater CE 2.5.6.5. |

Local checks cannot establish the firmware version on a connected player or create a backup of its settings.

## Standalone game starter

The [starter](../starter/README.md) was unpacked into an independent temporary directory on macOS. Its native tests and desktop input loop ran with a headless SDL display. The ARM build produced an unsigned game and two separately signed packages using disposable test keys. In an isolated ARM emulator the USB launcher skipped the unsigned game and the package from an unrelated signer. The accepted game showed the same initial RGB pixels as its ARM preview, handled controls and pause, then returned to the selected icon. Star Catch has not been installed on a physical Y2.

After editing shared files, rebuild the download with `python3 tools/starter.py`. Use `python3 tools/starter.py --check` to verify every file against the sources. With the starter dependencies and OpenSSL 3 installed, run `python3 tests/starter.py`. Add `--launcher` to exercise the USB launcher with the prebuilt `y2-emulator:322` image and Docker ARM emulation.

## Games on the Reborn Home screen

The patched Beta 9.3.69 ARMv7 build passed 145 core, 403 UI and 176 main executable tests under emulation. Ten tests were skipped by these default runs. A separate isolated run exercised both normally skipped foreground tests with the actual launcher, including the two Back presses, a long Back press, Power and a disconnected client. The UI tests cover menu order, visibility, selection, the focused row and the original Diagnostics route. The [Home](home-games.png) and [Home Menu](home-menu-games.png) images use Reborn's preview renderer with fixture media.

On a disposable library, the stock build and Home build retained all 57 settings, the SQLite track ID and session schema 3. A second round trip preserved a moved, hidden Games row through a stock boot. This test covers local state compatibility. OTA behavior remains untested.

## Signed arcade build

All six entries opened their own Mac windows, processed controls and returned to their original icon. The additional built-in entry test also handled a seventh program. Real ARMv7 executables ran under Linux emulation with simulated MTP-only permissions. Tests covered owner signatures, each file changed, absent or symlinked, internal storage and microSD, duplicate packages, an interrupted copy, control forwarding, pause, return, a child crash and rescan. The emulator writes a diagnostic for an unlinked file descriptor. The test removes that exact diagnostic before reading the frame. The device code contains no such filter.

Run `sh tests/campaign.sh` for simulated runs with address and undefined-behavior sanitizers. A route solver cleared all 600 mazes. Simulated skiing cleared all 500 courses. Greedy players cleared 594 of 596 attempted Snake stages and 488 of 498 courier stages. Losses are possible. These runs check reachability and rules, not how difficult they feel to a child. The package tests use `sh tests/usb.sh` with the local offline ARM emulator image.

## Rendering measurements on a Mac

Tested on an Apple Silicon Mac. The launcher and each app run in separate processes. The launcher clears its pending selection and restores keyboard focus on return. No player was connected.

## Rendering

In a local comparison, the median CPU cost per game frame fell from 23.24 to 2.30 microseconds. The benchmark uses seven runs of 6,000 frames per version, compiled with Clang -O2. Each frame advances physics twice and calls the software renderer. This excludes the Cocoa window, GPU presentation, physical display, input latency and sound. It does not measure device frame rate or battery life.

The comparison uses the original renderer from local commit `55b0fa6` and the optimized build. Both run the same tests/bench.c input sequence. The interface changed between builds. The static scene is now cached between hits and score changes, and stars stay still. The cache uses one additional 480 × 360 × 4 byte buffer. The Linux adapter writes only the affected spans on each scanline.

In tests/pixels.c, 3,200 frames of incremental rendering and simulated scanout matched a forced complete redraw of the same scene byte for byte. The mean fraction of screen pixels written was 4.78% in that sequence. The test passed with address and undefined behavior sanitizers. Actual traffic depends on the number of moving objects and full refreshes.

## Reproduce

After building both targets, run these from the project root.

```sh
tests/mac.sh
tests/arm.sh
python3 tests/extra.py
python3 tests/icons.py
"build/mac-check/Y2 Apps.app/Contents/MacOS/Y2Apps"
```

- The Mac tests check all six apps and the starter, play all six Orbit Break levels, check rendering and run the benchmark. Disposable copies test altered descriptions, changed images and executables, missing folders, unsafe file modes, symlinks and unlisted apps.
- The ARM tests run both built-in apps through the launcher, play all six levels and check synthetic wheel inputs and keys. The display test compares every pixel of the opening frame in RGB565 and 32-bit colour with padded rows, then compares incremental updates against a full redraw. The display probe stops as expected in the container. During headless tests only, the emulator can retry execution with the same verified descriptor kept open across exec.
- The extra test uses a renamed copy of Wheel Check to confirm a seventh entry loads across two pages. It builds a separate Cocoa test bundle. Running that binary opens the windows and drives a short sequence of events inside them. It checks launching both apps, moving and pausing, testing controls, returning to the launcher, and stopping idle frame timers.
- The grid test checks targets, arrow keys, moving to a partial page and returning, and the fallback grid when no USB games are present. The icon test builds the USB thumbnail decoder for Mac and checks all six images against their source pixels. It needs Pillow and Zig 0.14.1. Set `ZIG_PYTHON` if ziglang is installed in a separate environment.
- The Mac animation timer runs only for motion and brief button feedback. Linux uses poll to wait for input on still screens, with a five-second shutdown check. The foreground session ends after 15 minutes or when the user leaves the app.
