# Y2 Apps

An experimental launcher for the Innioasis Y2, with five offline games and a wheel diagnostic. Tested on a physical Y2 running a modified build of Y2Reborn Beta 9.3.69. A native macOS preview uses the same 480 × 360 interface.

**Stock firmware cannot run these games directly.** The [Reborn integration](integration/README.md) is a development example for one specific release. With that host installed, the player picks up owner-signed games from an Apps folder over USB. A future firmware update may remove the host. This repository contains source code and tests. It includes no device image, signing key or installer.

![Orbit Break selected in the Games grid](docs/menu.png) ![Snake selected](docs/menu2.png)

**[Build your first game](starter/README.md)** · [USB games and controls](docs/signed-games.md) · [Hardware tests](docs/usb-device.md) · [Design](docs/proposal.md)

## Games on Home

The [current Reborn patch](integration/reborn-apps.patch) adds **Home → Games**. Press Center to open a 3 × 2 grid. Turn the wheel to move across the icons, then press Center to launch. Back leaves a game, then Back again returns to Home. Use **Settings → Library → Home Menu** to hide Games or hold Center and turn the wheel to move it. Press Center to place it.

![Games selected on Home](docs/home-games.png) ![Games switch in Home Menu](docs/home-menu-games.png)

These are Reborn previews with sample media. On the [physical Y2](docs/usb-device.md), the owner confirmed that Games opened on Home, a game launched and both Back presses worked. The Diagnostics shortcut remains available. Adding Games to Home requires a Reborn system change. Existing signed game packages work unchanged.

## Write a game without cloning this repository

**[Download the standalone starter](https://github.com/frike/y2-apps/raw/refs/heads/main/starter/y2-game-starter.zip)** and follow the [step-by-step guide](starter/README.md). Edit a single C file, play Star Catch on your desktop and build a Y2 package. Only the player owner needs a signing key. The guide also covers the frame, input and package formats for other languages.

## Try it on Mac

Use a Mac with Apple Command Line Tools and Python 3 installed. From the project root, run the following commands.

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
| Orbit Break | Press Space to serve, pause or resume. Move the paddle with Left and Right, A and D, the trackpad or mouse. Catch the turquoise capsule for a wider paddle and the heart for an extra life. Esc exits the game. |
| Downhill | Steer with Left and Right. Press Return to jump over logs. |
| Maze Escape | Choose a direction with the arrows and press Return to glide to the next fork. |
| Snake | Turn left or right. Hold Return to slow down. |
| Space Courier | Move around the planet with the arrows. Press Return to change orbits. |
| Wheel Check | Scroll or use Up and Down to turn. Test Left, Right, Return and Space. The four counters record button presses. Click the wheel to simulate presses. R clears the counters. |

Press Space to pause or resume. Orbit Break has six levels. The native demo is silent and keeps the best score for one app session. The launcher limits each session to 15 minutes. A timeout ends the app and returns to the menu.

[Game screen](docs/orbit.png) · [Wheel screen](docs/wheel.png) · [Test notes](docs/testing.md) · [Foreground app design](docs/proposal.md)

## Add a game

If you already have this checkout and a compatible player, follow [the single-game build instructions](docs/signed-games.md) to sign a hosted ARM game. Signing authorizes trusted native code. These applications run in separate processes under a low-privilege account without a full sandbox.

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

## Rebuild

Use Apple command line tools for the Mac build and Python 3 with Pillow 10 or later for both targets. For ARM use Zig 0.14.1 on PATH or the ziglang Python package of that version. The artwork is bundled. Regenerating the original SVG illustrations with tools/art.py is optional and requires Playwright and local Chrome.

```sh
tools/build.sh mac
tests/mac.sh
tools/build.sh arm
tests/arm.sh
```

To use a separate Python environment for Pillow, set `PIL_PYTHON` to its Python executable. The ARM test uses Docker with ARMv7 emulation and a pre-existing alpine:latest image. It runs offline as an unprivileged user with read-only mounts.

The DM Sans font is from the [DM Fonts project](https://github.com/googlefonts/dm-fonts/tree/d0520ba03bd780f5dccb3024854463d44f699b78/Sans). Its [SIL Open Font License](fonts/OFL.txt) is included in both builds. Glyphs are prepared at build time.

## Reborn integration experiment

[Hosted ARM build](docs/hosted.md) · [Settings and update study](docs/developer-setup.md)

The public firmware cannot launch an AppDir from a music card. The local build opens the same launcher from **Games** and **Diagnostics → Y2 Apps · Lab**. Reborn and the foreground client use a private socket. Reborn owns the display, controls and audio. No SSH key is required. The launcher retains both bundled AppDirs and discovers owner-signed games on internal storage and microSD.

The normal ARM target remains a standalone development tool. Its `--probe` checks the framebuffer and the input names. Its interactive mode requires exclusive display access and refuses to run as root. The first lab used `build/hosted`. The USB-capable lab uses `build/usb` and `build/media`.

The owner confirmed that Orbit Break ran on an Innioasis Y2. The [hardware test record](docs/device-test.md) covers the verified backup, system write and remaining tests. An official update replaces the system image and can remove local additions.
