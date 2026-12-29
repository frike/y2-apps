# Signed games for the legacy Beta 9.3.69 launcher

**For Beta 10 use [the built-in app drawer](y2linux.md).** Each game has its own folder and needs no owner key.

**Starting with standard Reborn?** [Set up Games on your Y2 first](play-on-y2.md). Once **Home → Games** opens, you can copy game folders over USB. [Part 2 of the player guide](play-on-y2.md#part-2-add-a-game) walks through installing the four games you already prepared.

## Play

On Home, choose **Games**. Turn the wheel to select an icon. Press **Center** to open a game and press it again to start. Press **Play** to pause or resume. Press **Back** to return to the selected icon and again for Home. Hold Back to leave Games in one step.

The grid shows up to six icons per page. Turn the wheel past the last icon to reach the next page. A session lasts up to 15 minutes. Games are silent and keep scores only until you exit.

| Game | Wheel or left and right | Center during play | Ways to score |
| --- | --- | --- | --- |
| Orbit Break | Move the paddle | Serve, pause or resume | Catch the wide paddle and extra hearts. |
| Downhill | Carve across the slope | Jump | Aim for the center of consecutive gates. Jump when the log prompt turns green. Avoid trees. |
| Maze Escape | Pick an open direction at a fork | Glide to the next decision | Grab the gold key, then reach the portal. Collect every gem for 250 bonus points. |
| Snake | Turn a quarter turn relative to the head | Hold to slow down | Wrap through edges. Chain red fruit and get gold fruit for 100 points and a refill. |
| Space Courier | Fly around the planet | Change orbit | Grab a box and take it to the green beacon. Two clean timed deliveries restore a heart or give a bonus at full health. |
| Wheel Check | Test the input sensor | Check the switch | This entry is a diagnostic. |

In Downhill, Maze Escape, Snake and Space Courier, a retry restores the score at the start of the stage. Replay starts a fresh run after the last stage.

## From the Y2 build

These frames came from the ARM emulator at the native screen size.

| Downhill | Maze Escape |
| --- | --- |
| ![Jump on the mountain](screens/Downhill.png) | ![Carved dungeon with key and gems](screens/Maze-Escape.png) |
| **Snake** | **Space Courier** |
| ![Snake and fruit](screens/Snake.png) | ![Two orbital lanes](screens/Space-Courier.png) |

## Add a game

With the player on Home, connect it via USB. Copy the complete signed folder into `Apps` at the top level of Internal Storage or the microSD card. Here is what a complete Snake installation looks like.

```text
Apps/
  snake.AppDir/
    AppRun
    snake.desktop
    snake.png
    banner.bmp
    SHA256SUMS
    SHA256SUMS.sig
```

These six files are required. An additional hidden `.DirIcon` is fine. If you see `Apps/Apps` or `Apps/snake.AppDir/snake.AppDir`, move the game folder up one level. Wait for the transfer to finish, disconnect cleanly and reopen **Home → Games**.

To update a game, move the old folder to your computer first. Keep it until the replacement works. To remove the game, move its folder out of Apps. A Reborn system update may remove the Games menu. Keep the signed folders and your signing key backed up separately.

## Build a new game

The [one-time launcher setup](play-on-y2.md#part-1-add-the-y2-apps-launcher-to-y2reborn) already prepares the four games shown above. Use these commands for later changes to a game. **Orbit Break and Wheel Check are part of the system** and use the system update path.

Use the same account and computer as Part 1. Open Ubuntu on Windows or Terminal on macOS and Linux. Go to the project folder with `cd ~/y2-apps` if you followed the Git instructions. Part 1 created `build/venv` and your [private signing key](../integration/README.md#owner-key). If you used a custom key, set `Y2_SIGNING_KEY` to that file’s absolute path in this session.

```sh
. build/venv/bin/activate
if [ "$(uname -s)" = Darwin ]; then
    export OPENSSL="$(brew --prefix openssl@3)/bin/openssl"
fi
tools/build.sh game apps/snake
```

Wait for `Signed and verified snake.AppDir`. This command produces one signed game folder under `build/media/Apps`. On Windows run `(cd build/media/Apps && explorer.exe .)` from Ubuntu to open it. Copy the complete game folder as described [above](#add-a-game).

| To build | Use this source folder | Copy this folder from `build/media/Apps` |
| --- | --- | --- |
| Snake | `apps/snake` | `snake.AppDir` |
| Downhill | `apps/downhill` | `downhill.AppDir` |
| Maze Escape | `apps/maze` | `maze-escape.AppDir` |
| Space Courier | `apps/courier` | `space-courier.AppDir` |

If you’re using a different computer or WSL distribution, restore your [original signing key](../integration/README.md#owner-key) first. Use Python 3.11 or newer, OpenSSL 3 and Zig 0.14.1. From the project folder recreate the Python environment before running the build commands above.

```sh
python3 -m venv build/venv
. build/venv/bin/activate
python3 -m pip install "Pillow>=10" "ziglang==0.14.1"
```

### Write your own game

Use [the standalone starter](../starter/README.md) to create a game outside this project. For a game in this repository, follow [Snake](../apps/snake/app.c). Put the source in `apps/<folder>/app.c`, the desktop entry in `<slug>.desktop` and a 256 × 256 icon in `<slug>.png` alongside it. Add a 440 × 106 illustration at `art/<slug>.png`.

Use an ASCII Name of up to 19 characters and Comment of up to 21, using letters, numbers, spaces and hyphens. The lowercase slug matches the Icon field and file stems. Desktop Exec must be `AppRun`. The program must be a self-contained ARMv7 hard-float binary using [the display and input interface](../src/hosted.c). Only sign code you trust.

## Optional Mac transfer helper

For automatic verification, use the commands below after building Snake in the same terminal. They require the C compiler, `pkg-config`, libmtp and OpenSSL 3. Close other MTP clients first. The first two lines derive a public key for verification from the private key you already have.

```sh
key="${Y2_SIGNING_KEY:-$HOME/Library/Application Support/Y2 Apps Lab/Signing/owner.pem}"
"$OPENSSL" pkey -in "$key" -pubout -out build/owner.pub
clang -O2 -Isrc tools/usb_copy.c $(pkg-config --cflags --libs libmtp) -o build/y2-copy
python3 tools/usb_copy.py --helper build/y2-copy --public-key build/owner.pub copy build/media/Apps/snake.AppDir
python3 tools/usb_copy.py --helper build/y2-copy --public-key build/owner.pub verify build/media/Apps/snake.AppDir
```

The helper checks the Y2 model and targets only Internal Storage/Apps. It reads back each uploaded file and places the signature last. Identical files are reusable. A conflict stops the transfer. To keep an older version, move it out of Apps before copying a replacement. The optional hidden .DirIcon duplicates the PNG, so the MTP helper skips it. The launcher ignores extra files.

## Trust and limits

The USB view maps to `/media/internal/music` and `/media/sd`. The foreground host explicitly starts a fixed system opener. It opens only bounded regular files with fixed names under Apps, refuses links, clears supplementary groups, drops to UID and GID 65534, and executes the fixed launcher with read-only handles. No game code or metadata is parsed with elevated privileges. No passwords, SSH or signing secrets are added.

Each scan examines at most 128 directory entries per volume and opens up to 12 complete candidate folders in total. Internal storage is scanned first. Duplicates are ignored. An AppRun can be at most 1 MiB. The launcher validates the signature on SHA256SUMS and the exact four file hashes before reading metadata or artwork. The grid uses the signed 256 × 256 RGB or RGBA PNG (8-bit, non-interlaced). Other PNG encodings use a crop of the signed banner. The signature covers banner.bmp, so keep it in the package. The launcher keeps authenticated snapshots until exit. A selected executable gets a temporary unlinked RAM file for that run. It is launched by descriptor. Scripts, shell command strings, autorun, network downloads and executable permission on removable storage are unnecessary.

The signature authenticates the signer. The low-privilege account does not provide complete isolation. Treat all signed programs as trusted native code. Scores are in memory. The launcher does not write settings, scan media tracks or install services.

[Player guide](play-on-y2.md) · [Project](../README.md) · [Developer reference](hosted.md)
