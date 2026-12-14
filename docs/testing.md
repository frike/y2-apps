# Local validation

## Signed arcade build

All six entries opened their own Mac windows, processed controls and returned to their original launcher row. The additional built-in entry test also handled a seventh program. Real ARMv7 executables ran under Linux emulation with simulated MTP-only permissions. Tests covered owner signatures, each file changed, absent or symlinked, internal storage and microSD, duplicate packages, an interrupted copy, control forwarding, pause, return, a child crash and rescan. The emulator writes a diagnostic for an unlinked file descriptor. The test removes that exact diagnostic before reading the frame. The device code contains no such filter.

Run `sh tests/campaign.sh` for simulated runs with address and undefined-behavior sanitizers. A route solver cleared all 600 mazes. Simulated skiing cleared all 500 courses. Greedy players cleared 594 of 596 attempted Snake stages and 488 of 498 courier stages. Losses are possible. These runs check reachability and rules, not how difficult they feel to a child. The package tests use `sh tests/usb.sh` with the local offline ARM emulator image.

## Original two-app measurements

Tested on an Apple Silicon Mac. The two apps run in separate processes. The launcher clears its pending selection and restores keyboard focus on return. No player was connected.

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
"build/mac-check/Y2 Apps.app/Contents/MacOS/Y2Apps"
```

- The Mac tests run both apps, play all six levels, check rendering and run the benchmark. Disposable copies test altered descriptions, changed images and executables, missing folders, unsafe file modes, symlinks and unlisted apps.
- The ARM tests run both apps through the launcher, play all six levels and check synthetic wheel inputs, keys and 16-bit and 32-bit framebuffer writes with padded rows. The display probe fails as expected in the container. During headless tests only, the emulator can retry execution with the same verified descriptor kept open across exec.
- The extra test uses a renamed copy of Wheel Check to confirm a third entry loads on the next page. It builds a separate Cocoa test bundle. Running that binary opens the windows and drives a short sequence of events inside them. It checks launching both apps, moving and pausing, testing controls, returning to the launcher, and stopping idle frame timers.
- The Mac animation timer runs only for motion and brief button feedback. Linux uses poll to wait for input on still screens, with a five-second shutdown check. The foreground session ends after 15 minutes or when the user leaves the app.
