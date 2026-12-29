# Make a game for the Innioasis Y2

**[Download the standalone starter ZIP](https://github.com/frike/y2-apps/raw/refs/heads/main/starter/y2-game-starter.zip)** · [Read the example](game.c) · [See the build script](game.py)

Start with **Star Catch**, a three-level game about steering a ship to catch falling stars. The ZIP includes the game, screen and input code, artwork, font and build tools. You can play on your computer and build an ARM game without cloning Y2 Apps, owning a player or getting a signing key.

![Star Catch running in the desktop preview](preview.png)

**On Y2Linux Beta 10**, use the built-in app drawer. Steps 1–3 take you from the desktop preview to a folder you can copy to your player. The SDK builds the game without a custom system image or signing key.

## 1. Play on your computer

Use macOS, Linux or [Ubuntu in WSL 2 on Windows](https://learn.microsoft.com/en-us/windows/wsl/install). You need Python 3.10 or later, `venv` and a C compiler named `cc`. On macOS the Xcode Command Line Tools supply the compiler. On Ubuntu run `sudo apt update` and `sudo apt install -y build-essential python3-venv openssl unzip`. Windows users should work inside the Ubuntu home folder. The preview window needs [WSL GUI support](https://learn.microsoft.com/en-us/windows/wsl/tutorials/gui-apps).

Extract the ZIP and open a terminal in `y2-game-starter`, next to `game.py`. Review downloaded code before running it. The preview runs native code with your account's permissions.

```sh
python3 -m venv .venv
. .venv/bin/activate
python -m pip install "Pillow>=10" "pygame-ce>=2.5.5"
python game.py test
python game.py play
```

The test prints `rules, input, pause and exit OK` and saves `build/preview.png`. It works without a graphical desktop or pygame. The play command opens a window. Start with Enter, then move one lane right to catch the first star. Time the magnet to catch a star one lane away. Watch its recharge bar.

| Action | Desktop | Y2 |
| --- | --- | --- |
| Start, resume or retry | Enter | Center |
| Move | Left, Right or scroll | Previous, Next or wheel |
| Use the magnet during play | Enter | Center |
| Pause or resume | Space | Play |
| Exit | Esc | Back |

## 2. Make the game yours

Open [game.c](game.c). Change `198 - 30 * level` in `fall_time()` to `258 - 30 * level`. Each star will take half a second longer to land. Run `python game.py play` again.

| Function in `game.c` | What to put there |
| --- | --- |
| `start_level()` | Reset positions, lives and timers. Level numbers start at 1. |
| `steer(delta, wheel)` | Move on a button press or signed wheel delta. Clockwise is positive. |
| `special()` | Handle a Center press while playing. |
| `advance()` | Update one simulation tick, 120 ticks per second. Use `earn(n)`, `finish()` and `stop("Reason")` for outcomes. |
| `title_scene()` | Draw the opening illustration in rows 0–262. The title follows the name in your desktop file. |
| `draw_game()` | Paint the current state. Drawing can happen less often than simulation. |
| `rules_test()` | Check a rule of your own game. Return true for success. |

The shared code handles start, pause, Back, level transitions and scoring. Keep the playfield between y = 35 and 337 on the 480 × 360 canvas. The top left is (0, 0). Helpers include `rect(x,y,w,h,color)`, `circle(x,y,r,color)` and `middle(x,baseline,BODY,"Hello",color)`. Colors use `0xRRGGBB`. Bundle any in-game assets into the executable. Games cannot assume their package directory is the current directory.

**Give your game its own identity.** Rename [star-catch.desktop](star-catch.desktop) to your game's ID followed by `.desktop`. Keep one desktop file. For example, `moon-hop.desktop` would contain these lines.

```ini
[Desktop Entry]
Type=Application
Name=Moon Hop
Comment=Leap over craters
Exec=AppRun
Icon=moon-hop
Terminal=false
Categories=Game;ArcadeGame;
```

- Use the same ID in `Icon` and the filename. Use 1–32 lowercase ASCII letters, digits or hyphens, starting with a letter or digit. Pick a unique ID and keep it for updates. The bundled IDs `orbit-break` and `wheel-check` and their display names are reserved.
- Use a unique `Name` of up to 19 characters and a `Comment` of up to 21. Use ASCII letters, digits, spaces or hyphens, LF line endings and no spaces around `=`.
- Replace `icon.png` with a 256 × 256 PNG. Keep the exported icon under 128 KiB. Only the legacy launcher needs `banner.png`, a 440 × 106 PNG with the illustration on the right and space for the title on the left.

## 3. Build for the official Beta 10 drawer

Run `python game.py sdk` in the same environment after each edit. It generates an independent SDK project under `build/y2linux/<id>`. Edit your original sources, since the next export replaces that generated folder. Use your own ID in place of `star-catch` below.

On Debian, Ubuntu or Ubuntu in WSL 2, get the SDK and compiler once.

```sh
sudo apt update
sudo apt install git gcc-arm-linux-gnueabihf libc6-dev-armhf-cross
git clone --branch baseline-351 --depth 1 https://github.com/SchulzCode/Y2Linux.git build/Y2Linux
```

Then build the player package.

```sh
python build/Y2Linux/sdk/y2app pack build/y2linux/star-catch
```

On macOS, you can also copy the generated `star-catch` folder into a Linux environment and run the [official SDK](https://github.com/SchulzCode/Y2Linux/blob/baseline-351/docs/developer/APP-GUIDE.md) there.

Extract the ZIP printed by the tool. Copy its `Apps/star-catch` folder into **Apps** on Internal Storage or the SD card. Disconnect, hold **Back** on Home, choose **Star Catch → Install** and open the game. It requests no extra permissions. Press Center to start and Back to leave.

For the format in other languages, see [Programs on Y2Linux](https://github.com/SchulzCode/Y2Linux/blob/baseline-351/docs/developer/PROGRAMS.md). The remaining sections apply only to the old custom Games launcher.

## Legacy Beta 9.3.69 · Build an AppDir

Activate the same virtual environment. Install Zig once, then build whenever the source changes.

```sh
python -m pip install ziglang==0.14.1
python game.py arm
```

For the unchanged sample the result is `build/unsigned/star-catch.AppDir/`. This is a development build. The launcher skips it until the player owner signs a build with the matching key. To use your own Zig 0.14.1 executable, set `ZIG` to its path.

**Sharing with a player owner** · Share `game.c`, your `.desktop` file, `icon.png`, `banner.png` and any other source you wrote, with the version of the starter you used. Include rights and credits for your work. The owner can review those files and rebuild in a clean starter directory. Never ask for a player's private key. Keep the Chakra Petch license in `fonts/ChakraPetch-OFL.txt` with redistributed font assets.

## Legacy launcher · Sign and copy

Use the same key that you used to prepare the Y2 Apps update. The launcher checks its signature before starting a game. Review the code first. Signed games run as native programs without a full sandbox.

Use OpenSSL 3. Run this from the extracted starter folder with your Python environment active. The command selects the default key for macOS, Linux or Ubuntu in WSL 2. If you set `Y2_SIGNING_KEY` to the absolute path of your own key, it takes precedence. The command rebuilds the game and verifies the signature.

```sh
key="$HOME/.config/y2-apps/owner.pem"
if [ "$(uname -s)" = Darwin ]; then
    key="$HOME/Library/Application Support/Y2 Apps Lab/Signing/owner.pem"
    export OPENSSL="$(brew --prefix openssl@3)/bin/openssl"
fi
python game.py sign --key "${Y2_SIGNING_KEY:-$key}"
```

1. Close Games. With the Y2 switched on, connect it by USB and open Internal Storage in a file transfer app that supports MTP, or use its microSD card.
2. Copy the complete folder from `build/signed/` into `Apps` at the top level. For the sample, check that `Apps/star-catch.AppDir/AppRun` exists. Move an old version out of Apps before replacing it. Keep the original until the new one works.
3. Finish the transfer, disconnect cleanly and reopen **Home → Games**. Choose the game and press Center twice. Back returns to the selected icon.

Only the signed folder goes on the player. Keep your source, virtual environment and signing key on the computer. No system update is needed to add a game to a compatible installation.

## Legacy launcher · Troubleshooting

| Symptom | First check |
| --- | --- |
| No Games on Home | Check Settings → Library → Home Menu. If Games is missing there too, check that Y2 Apps is installed. A standard Reborn update can remove it. |
| The game is missing | Reopen Games. Check the folder depth, six filenames, matching owner key, unique name and ID. The launcher considers up to 12 complete USB packages across both volumes. |
| The game disappeared after editing | Rebuild and sign again. Editing any of the four signed files invalidates the package. |
| Build reports a missing Python module | Activate `.venv` in the starter directory and use `python -m pip` from that environment. |
| The game exits or the screen freezes | Run `python game.py test`. Check the game loop and keep all output off stdout during a hosted session. The host can end a session after 15 minutes. |

## Legacy launcher · Reference for other languages

You can implement the same contract with another toolchain. The [C adapter](https://github.com/frike/y2-apps/blob/main/src/hosted.c) is included in the ZIP. A game runs as a foreground process with a Unix socket on stdin and stdout. Reborn owns the display, power and volume controls.

- **Video** · Send complete 480 × 360 frames in row-major RGBA8888 order, 691,200 bytes per frame, alpha 255. Handle partial writes. Send a frame promptly on launch, then update at about 30 fps during motion. Wait for input on still screens. Keep logs off stdout.
- **Input** · Read exactly 16 bytes per event. The little-endian layout is `<IIHHi` with two zero timestamps, type, code and signed value. Type 2, code 8 is the wheel. Type 1 delivers Center (28), Back (158), Next (163), Play (164) and Previous (165). Values are 1 for press and 0 for release. Exit cleanly on Back or a closed connection.
- **Packaging** · Each `<id>.AppDir` contains these six regular files. Use the exact filenames. Extra files are unnecessary.

| File in signing order | Contract |
| --- | --- |
| `AppRun` | Static ARMv7 Cortex-A7 Linux hard-float ELF32 little-endian executable, at most 1 MiB |
| `<id>.desktop` | Desktop entry as shown above, at most 2 KiB |
| `<id>.png` | 256 × 256 non-interlaced 8-bit RGB or RGBA PNG, at most 128 KiB |
| `banner.bmp` | 440 × 106 uncompressed indexed BMP with a 256-color palette, 47,718 bytes |
| `SHA256SUMS` | For each of the first four files in this order, write lowercase SHA-256 hex, two spaces, the basename and LF, including the final LF |
| `SHA256SUMS.sig` | Raw 64-byte Ed25519 signature over the exact bytes of `SHA256SUMS` |

This interface is experimental and specific to the modified player. See the [launcher design](https://github.com/frike/y2-apps/blob/main/docs/proposal.md) for what might change.
