# Y2 Apps

Add **Games** to the Home screen of an Innioasis Y2 running **Reborn 1.0 Beta 9.3.69**. Turn the wheel to pick a game, press Center to open it and press Back to return to your music.

## [Install Y2 Apps on your player](docs/play-on-y2.md)

Choose your setup in step 2 · [Windows with WSL 2](docs/play-on-y2.md#windows) · [macOS](docs/play-on-y2.md#macos) · [Linux](docs/play-on-y2.md#linux). You can also [give the guide to an AI assistant](docs/play-on-y2.md#using-an-ai-assistant).

### Part 1. Add the Y2 Apps launcher to Y2Reborn

This one-time setup adds **Games** to the Home screen on a player running standard Reborn.

1. [Check your version and back up your files](docs/play-on-y2.md#1-check-your-y2-and-back-up-your-files).
2. [Get the tools and download Y2 Apps](docs/play-on-y2.md#2-get-the-tools-and-download-y2-apps).
3. [Build the update and the games](docs/play-on-y2.md#3-build-the-update-and-the-games).
4. [Install the launcher update](docs/play-on-y2.md#4-install-the-launcher-update).
5. [Open Home → Games and play Orbit Break](docs/play-on-y2.md#5-start-the-player-and-open-orbit-break).

**Before you install** — The manual USB installation procedures are experimental. An interruption can leave the player unable to start. A later Reborn update may remove Games. You can [try all six apps on a Mac](#try-it-on-mac) without changing your player.

### Part 2. Add games over USB

Once you can open **Home → Games**, [copy the four prepared game folders](docs/play-on-y2.md#part-2-add-a-game) while the player is on. The grid below shows all six apps after the transfer.

![Orbit Break selected in the Games grid](docs/menu.png) ![Snake selected](docs/menu2.png)

[Screenshots](docs/app-style.md) · [Game controls](docs/signed-games.md#play) · [Make your own game](starter/README.md)

## Games on Home

After setup, **Home → Games** opens a grid with Orbit Break and Wheel Check. To show or hide Games, open **Settings → Library → Home Menu**, highlight Games and press Center. To move it, hold Center, turn the wheel and press Center to place it.

![Games selected on Home](docs/home-games.png) ![Games switch in Home Menu](docs/home-menu-games.png)

## Write a game without cloning this repository

**[Download the standalone starter](https://github.com/frike/y2-apps/raw/refs/heads/main/starter/y2-game-starter.zip)** and follow the [step-by-step guide](starter/README.md). Edit a single C file, play Star Catch on your desktop and build a Y2 package. Only the player owner needs a signing key. The guide also covers the frame, input and package formats for other languages.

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

Press Space to pause or resume. Orbit Break has six levels. The native demo is silent and keeps the best score for one app session. On the Y2, Reborn limits a Games session to 15 minutes.

[Game screen](docs/orbit.png) · [Wheel screen](docs/wheel.png) · [Test notes](docs/testing.md) · [Foreground app design](docs/proposal.md)

## Developer reference

To build one game for a Y2 that already has Games, follow [the single-game instructions](docs/signed-games.md#build-a-new-game). Sign only code you trust. Apps run as a low-privilege user without a full sandbox.

[Build details](integration/README.md) · [How Reborn runs an app](docs/hosted.md) · [Hardware test report](docs/usb-device.md) · [Design](docs/proposal.md)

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

These commands are for developers testing on a computer. For the files you install on your player, use [Part 1 of the guide](docs/play-on-y2.md#part-1-add-the-y2-apps-launcher-to-y2reborn).

Use Apple command line tools for the Mac build and Python 3 with Pillow 10 or later for both targets. For ARM use Zig 0.14.1 on PATH or the ziglang Python package of that version. The artwork is bundled. Regenerating the original SVG illustrations with tools/art.py is optional and requires Playwright and local Chrome.

```sh
tools/build.sh mac
tests/mac.sh
tools/build.sh arm
tests/arm.sh
```

To use a separate Python environment for Pillow, set `PIL_PYTHON` to its Python executable. The ARM test uses Docker with ARMv7 emulation and a pre-existing alpine:latest image. It runs offline as an unprivileged user with read-only mounts.

The apps use [Chakra Petch](https://github.com/google/fonts/tree/main/ofl/chakrapetch). The launcher uses [DM Sans](https://github.com/googlefonts/dm-fonts/tree/d0520ba03bd780f5dccb3024854463d44f699b78/Sans). Both builds prepare the glyphs at build time and include the SIL Open Font License for [Chakra Petch](fonts/ChakraPetch-OFL.txt) and [DM Sans](fonts/OFL.txt).
