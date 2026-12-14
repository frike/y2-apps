# Signed games over USB

**Writing a game in your own project?** Start with the [standalone game guide and source ZIP](../starter/README.md). It includes a desktop preview and an unsigned ARM build. The instructions below cover playing and using the full checkout.

This feature belongs to the second local build for Y2Reborn Beta 9.3.69. A player with only the original Orbit Break experiment needs the host update once. Later signed games use ordinary MTP file transfer. The host is still experimental. A future system update may remove it.

## Play

On the Home build, choose **Games**. To hide it or move it, go to **Settings → Library → Home Menu**. Press Center to toggle visibility. Hold Center to pick up the row, turn the wheel and press Center to place it. Back cancels the move.

The original USB build and the Home build both support the service path. Open Settings → System → About. Highlight Version, press Center seven times and choose Diagnostics → Y2 Apps · Lab.

The grid shows up to six icons at once. The wheel moves left to right across each row and onto the next page. Center opens a game and another press starts the run. On the Mac use arrows, Return, Space and Esc. On the Y2, Play pauses or resumes the four new games. Back returns to the selected icon. Back again returns to the screen that opened the launcher. Hold Back to leave the entire session. Reborn's session limit is 15 minutes.

| Game | Wheel or left and right | Center during play | Ways to score |
| --- | --- | --- | --- |
| Orbit Break | Move the paddle | Serve, pause or resume | Catch the wide paddle and extra hearts. |
| Downhill | Carve across the slope | Jump | Aim for the center of consecutive gates. Jump when the log prompt turns green. Avoid trees. |
| Maze Escape | Pick an open direction at a fork | Glide to the next decision | Grab the gold key, then reach the portal. Collect every gem for 250 bonus points. |
| Snake | Turn a quarter turn relative to the head | Hold to slow down | Wrap through edges. Chain red fruit and get gold fruit for 100 points and a refill. |
| Space Courier | Fly around the planet | Change orbit | Grab a box and take it to the green beacon. Two clean timed deliveries restore a heart or give a bonus at full health. |
| Wheel Check | Test the input sensor | Check the switch | This entry is a diagnostic. |

Games are silent. Scores live for that game session. Retrying a failed stage keeps previous stages and rolls the score back to the last checkpoint. After the final stage, Replay generates a fresh run.

## From the Y2 build

These frames came from the ARM emulator at the native screen size.

| Downhill | Maze Escape |
| --- | --- |
| ![Jump on the mountain](screens/Downhill.png) | ![Carved dungeon with key and gems](screens/Maze-Escape.png) |
| **Snake** | **Space Courier** |
| ![Snake and fruit](screens/Snake.png) | ![Two orbital lanes](screens/Space-Courier.png) |

## Add a game

1. Close the launcher. Connect the running player over USB. Open **Internal Storage** in an MTP client or use an accessible microSD card.
2. Copy the whole signed game folder, for example `snake.AppDir`, into **Apps** at the top level. Avoid nesting Apps inside another Apps folder. Keep the filenames intact.
3. Finish the transfer, disconnect cleanly, and reopen **Games** or **Y2 Apps · Lab**. New games appear between Orbit Break and Wheel Check. A missing, damaged or untrusted game is skipped. Removing its folder from Apps removes the entry next session.

If games disappear after an OTA, first check whether the Diagnostics item still exists. Keep a Mac copy of the signed games. This experiment leaves the system updater and its trust settings alone. No automatic reinstallation is attempted.

## Build a new game on this Mac

The project uses the existing AppDir layout, a freedesktop entry, PNG, BMP, SHA-256 sums and a detached Ed25519 signature. AppRun must be a self-contained ARMv7 hard-float binary using [the hosted interface](../src/hosted.c). A random Linux executable cannot use the screen through this interface. The player runs native code under a low-privilege account. Only sign code you trust.

Follow [Snake](../apps/snake/app.c) for a single-file client. Put its source in `apps/<folder>/app.c`, plus `<slug>.desktop` and `<slug>.png` at 256 × 256. Put a 440 × 106 illustration at `art/<slug>.png`. Keep the main illustration in the central 70 rows. The title appears over the left side. Use a short ASCII Name of up to 19 characters and Comment of up to 21, using letters, numbers, spaces and hyphens. The lowercase slug matches the Icon field and file stems. Desktop Exec must be AppRun. The command below builds and signs just one game.

```sh
tools/build.sh game apps/snake
```

The result is `build/media/Apps/snake.AppDir`. This step requires the project build prerequisites and OpenSSL 3. Set OPENSSL to the OpenSSL 3 executable if needed. The Mac signing key defaults to `~/Library/Application Support/Y2 Apps Lab/Signing/owner.pem`. Keep a secure private backup of this key. It is absent from the source bundle, player and game packages. The corresponding public key is embedded in the installed launcher. A different signing key requires a new trusted host build. Y2_SIGNING_KEY selects a key when building your own host.

For a new device or a separate development setup, create a new Ed25519 key under a private directory, protect the file with mode 0600, and export a matching public key. Never replace the configured owner's key. Only the host build needs the public key embedded. Run `tools/build.sh usb` for the two bundled programs, opener and launcher in `build/usb`, and the four separately signed games in `build/media/Apps`. The app build scripts do not touch the system partition.

## Optional Mac transfer helper

With a working libmtp installation, compile the small helper, then verify the signed folder before copying. From the project root, substitute the actual libmtp flags if using a local library.

```sh
mkdir -p build
clang -O2 -Isrc tools/usb_copy.c $(pkg-config --cflags --libs libmtp) -o build/y2-copy
python3 tools/usb_copy.py --helper build/y2-copy copy build/media/Apps/snake.AppDir
python3 tools/usb_copy.py --helper build/y2-copy verify build/media/Apps/snake.AppDir
```

The helper checks the Y2 model and targets only Internal Storage/Apps. It reads back each uploaded file and places the signature last. Identical files are reusable. A conflict stops the transfer. To keep an older version, move it out of Apps before copying a replacement. The optional hidden .DirIcon duplicates the PNG, so the MTP helper skips it. The launcher ignores extra files.

## Trust and limits

The USB view maps to `/media/internal/music` and `/media/sd`. The foreground host explicitly starts a fixed system opener. It opens only bounded regular files with fixed names under Apps, refuses links, clears supplementary groups, drops to UID and GID 65534, and executes the fixed launcher with read-only handles. No game code or metadata is parsed with elevated privileges. No passwords, SSH or signing secrets are added.

Each scan examines at most 128 directory entries per volume and opens up to 12 complete candidate folders in total. Internal storage is scanned first. Duplicates are ignored. An AppRun can be at most 1 MiB. The launcher validates the signature on SHA256SUMS and the exact four file hashes before reading metadata or artwork. The grid uses the signed 256 × 256 RGB or RGBA PNG (8-bit, non-interlaced). Other PNG encodings use a crop of the signed banner. Keep banner.bmp for compatibility with the earlier launcher. It keeps authenticated snapshots until exit. A selected executable gets a temporary unlinked RAM file for that run. It is launched by descriptor. Scripts, shell command strings, autorun, network downloads and executable permission on removable storage are unnecessary.

The signature authenticates the signer. The low-privilege account does not provide complete isolation. Treat all signed programs as trusted native code. Scores are in memory. The launcher does not write settings, scan media tracks or install services.

[Mac and ARM project](../README.md) · [First hardware test](device-test.md) · [ARM integration](hosted.md)
