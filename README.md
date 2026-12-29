# Y2 Apps

Five games by A.Smalko and a wheel tester for the Innioasis Y2.

## [Download Y2-Apps-Beta10.zip](https://github.com/frike/y2-apps/releases/download/v1.1/Y2-Apps-Beta10.zip)

1. **Check your Y2.** Open **Settings → System → About**. Make sure you have **Y2Reborn 1.0 Beta 10**.
2. **Unzip and copy.** Open the ZIP above. Copy the folders inside **Apps** into **Internal Storage → Apps** on your Y2. Create **Apps** if needed.
3. **Install and play.** Unplug the Y2. Hold **Back** on Home for one second. Pick a game, choose **Install**, then open it and press **Center**.

For Snake, the file should end up at `Internal Storage/Apps/frike-snake/manifest.json`. [Help with USB, SD cards and updates](docs/y2linux.md).

**Updating?** Replace the matching folders, then hold **Center** on each installed game and choose **Update**. The five games are version 1.1. Wheel Check stays on 1.0.

![Snake at the orchard](docs/screens/Snake-Start.png) ![Downhill at the mountain](docs/screens/Downhill-Start.png)

Turn the wheel to steer. Press **Play** to pause or resume and **Back** to leave. Music stops during a game. Reborn restores your queue and position when you leave. Games are silent and keep your score for the session. No extra permissions are required.

[Screenshots](docs/app-style.md) · [Controls](docs/y2linux.md#controls) · [Test results](docs/testing.md) · [Y2Linux app guide](https://github.com/SchulzCode/Y2Linux/blob/baseline-351/docs/APPS.md)

## Make your own game

The ZIP includes [BUILD-Y2-APPS.txt](docs/BUILD-Y2-APPS.txt). Keep it at the top of Internal Storage for the next developer or AI assistant. It links to the Beta 10 SDK and walks through building, testing and installing an app from scratch.

[Download the standalone starter](starter/y2-game-starter.zip) and follow [the guide](starter/README.md). Edit Star Catch in C, try it on your computer, then run `python game.py sdk` to prepare a project for the [official Y2Linux SDK](https://github.com/SchulzCode/Y2Linux/blob/baseline-351/docs/developer/APP-GUIDE.md). You can share a folder directly without a store account or an owner key.

## Try it on Mac

Install Apple Command Line Tools and Python 3. Download and extract [the project source](https://github.com/frike/y2-apps/archive/refs/heads/main.zip) or use your existing copy. Open Terminal in the folder containing `tools` and run the following commands.

```sh
python3 -m venv build/venv
. build/venv/bin/activate
python3 -m pip install "Pillow>=10"
tools/build.sh mac
open "build/mac/Y2 Apps.app"
```

Left, Right and scrolling move one icon at a time. Up and Down move between rows. Click an icon or press Return to open it. Esc goes back. The grid remembers the selected icon until you leave the launcher.

| App | Controls |
| --- | --- |
| Orbit Break | Press Return or Space to serve, pause or resume. Move the paddle with Left and Right, A and D, the trackpad or mouse. Catch the turquoise power-up for a wider paddle and the heart for an extra life. Esc exits the game. |
| Downhill | Steer with Left and Right. Press Return to jump over logs. |
| Maze Escape | Choose a direction with the arrows and press Return to glide to the next fork. |
| Snake | Turn left or right. Hold Return to slow down. |
| Space Courier | Move around the planet with the arrows. Press Return to change orbits. |
| Wheel Check | Scroll or use Up and Down to turn. Test Left, Right, Return and Space. The four counters record button presses. Click the wheel to simulate presses. R clears the counters. |

Press Space to pause or resume. Orbit Break has six levels. The native demo is silent and keeps the best score for one app session.

[Game screen](docs/orbit.png) · [Wheel screen](docs/wheel.png) · [Test notes](docs/testing.md) · [Foreground app design](docs/proposal.md)

## Developer reference

The [native adapter](src/y2linux.c) maps SDK events to the shared game code. It presents 480 × 360 frames, waits when idle and pauses active games on wake. [Prepare and package](docs/y2linux.md#build-the-zip) generates one SDK project per app. [The simulator and ARM tests](tests/y2linux.py) check the same code used on the player.

### Legacy custom launcher for Beta 9.3.69

The old Home → Games patch and signed AppDirs are for this version only. If you already have this custom launcher, see the [legacy setup](docs/play-on-y2.md), [signed game guide](docs/signed-games.md) and [original hardware report](docs/usb-device.md). For current firmware use the [native packages](docs/y2linux.md).

### Bundled Mac and development apps

The demo uses a narrow subset of [AppDir](https://docs.appimage.org/reference/appdir.html) and the [freedesktop desktop entry](https://specifications.freedesktop.org/desktop-entry/latest/recognized-keys.html). Include only apps you trust. The launcher runs each program with your user permissions. There is no sandbox.

A developer can add a self-contained app at build time without changing the launcher source. Supply an absolute path, or a path relative to the project root.

```sh
tools/build.sh mac /path/to/Example.AppDir
```

Use a native Mach-O executable for the Mac or an ARMv7 hard-float Linux executable for the ARM build. Each package needs these four regular files.

```text
Example.AppDir/
    AppRun
    example.desktop
    example.png
    .DirIcon
```

The example desktop file looks like this.

```ini
[Desktop Entry]
Type=Application
Name=Example
Exec=AppRun
Icon=example
Terminal=false
Categories=Utility;
```

Use a 256 × 256 PNG. Copy it byte for byte to .DirIcon. Use lowercase letters, digits and hyphens in the icon name and match the desktop filename. The demo supports up to 32 entries with short ASCII names. The launcher calls the local AppRun directly and ignores extra files. Use the same binary with the `--self-test` argument for a quick, headless check. The launcher's self-test executes each included app with this argument.

The local build pins SHA-256 digests of the four files. The launcher checks them at startup and again before launch. New folders on a card cannot authorize themselves. These checks cover accidental changes and ordinary file substitution. They do not authenticate the author or protect against an attacker able to change the build or the running process. Keep the bundle private. The Mac implementation starts a process by path after checking it. Linux starts the verified file descriptor.

### Rebuild the desktop and standalone test programs

These commands are for developers testing on a computer. For the files you install on your player, use the [native build](docs/y2linux.md#build-the-zip).

Use Apple command line tools for the Mac build and Python 3 with Pillow 10 or later for both targets. For ARM use Zig 0.14.1 on PATH or the ziglang Python package of that version. The artwork is bundled. Regenerating the original SVG illustrations with tools/art.py is optional and requires Playwright and local Chrome.

```sh
tools/build.sh mac
tests/mac.sh
tools/build.sh arm
tests/arm.sh
```

To use a separate Python environment for Pillow, set `PIL_PYTHON` to its Python executable. The ARM test uses Docker with ARMv7 emulation and a pre-existing alpine:latest image. It runs offline as an unprivileged user with read-only mounts.

The apps use [Chakra Petch](https://github.com/google/fonts/tree/main/ofl/chakrapetch). The launcher uses [DM Sans](https://github.com/googlefonts/dm-fonts/tree/d0520ba03bd780f5dccb3024854463d44f699b78/Sans). Both builds prepare the glyphs at build time and include the SIL Open Font License for [Chakra Petch](fonts/ChakraPetch-OFL.txt) and [DM Sans](fonts/OFL.txt).
