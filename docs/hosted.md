# How Reborn runs a Y2 app

For installation, follow [the player guide](play-on-y2.md). For new games, use [the standalone starter](../starter/README.md). This page describes the interface between the custom Reborn build and each app.

## What happens when you choose Games

Reborn keeps control of the display and buttons. Choosing **Home → Games** starts the [system opener](../src/open_apps.c), which looks in `Apps` on Internal Storage and the microSD card. It passes read-only file handles to the [launcher](../src/menu.c) after dropping privileges. The launcher checks the signature and file hashes of each game, displays the accepted entries alongside Orbit Break and Wheel Check, and starts the chosen app.

| Control | Result |
| --- | --- |
| Wheel, Previous or Next | Move the selection or steer during play |
| Center | Launch an app or use its primary action |
| Play | Pause or resume a game |
| Back | Return to the grid, then Home |
| Hold Back | End the session |
| Power | End the session and pass the event to Reborn |
| Volume | Keep Reborn’s normal volume controls |

## How Reborn hosts the session

The launcher and apps run under UID and GID 65534. Reborn uses a Unix socket pair. The [app adapter](../src/hosted.c) reads 16-byte ARM Linux input events on standard input and writes complete 480 × 360 RGBA frames on standard output. Idle screens wait for an event. During play the game advances its simulation at 120 Hz and sends up to about 30 frames per second. A continuous stream would move about 20.7 MB per second before graphics upload.

Reborn sends normalized controls and keeps the original playback loop, power handling and display ownership. It presents each complete frame through the existing video texture. The launcher waits for its child and restores the selection on normal exit. A crash ends the stream so a partial frame cannot corrupt the next session. Reborn allows five seconds for the first frame and limits a session to 15 minutes.

## Build targets for developers

- [The preparation command](../integration/README.md) runs `tools/build.sh usb` inside a clean copy of the project. This produces the launcher and built-in apps under `build/usb`, and the separately signed games under `build/media/Apps`. The command also compiles Reborn and prepares the files described in the player guide.
- [The single-game command](signed-games.md#build-a-new-game) builds a signed game for a player that already has Games.
- `Y2_HOSTED=1 tools/build.sh arm` builds clients for interface testing under `build/hosted`. The standalone `tools/build.sh arm` target requires exclusive access to a Linux framebuffer and input devices. Neither target installs Games on a Y2.

## Evidence and limits

[The interface tests](../tests/hosted.py) check frames, controls, a crash, truncated events and edited metadata. [The USB suite](../tests/usb.py) exercises signature checks, launches games and verifies return to the grid. The [hardware report](usb-device.md) covers a physical Y2. The low-privilege account provides limited isolation. Sign only code you trust. Input latency, audio coexistence and recovery after updates need further testing.
