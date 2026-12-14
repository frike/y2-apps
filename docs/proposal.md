# Foreground applications on the Y2

The experiment asks how a user can temporarily give an offline native application the screen and controls, then return to the music player. The existing [Y2Linux developer guide](https://github.com/SchulzCode/Y2Linux/blob/main/docs/developer/README.md) and [maintainer discussion](https://github.com/SchulzCode/Y2Reborn/issues/226) are the starting points.

## What runs where

1. A local [Reborn patch](../integration/reborn-apps.patch) starts an explicit session from Diagnostics. Reborn owns the display and input devices and retains its media loop, volume buttons and power handling.
2. A small [opener](../src/open_apps.c) obtains read-only handles for a bounded set of package files and drops privileges. The [launcher](../src/menu.c) verifies owner signatures, lists the games and runs only the selected entry.
3. Each [hosted client](../src/hosted.c) reads normalized controls as ARM Linux input events and sends complete 480 × 360 RGBA frames over a Unix socket. Idle screens sleep. Back returns to the selected launcher row. Holding Back asks Reborn to end the session.
4. A crashed child ends the whole stream so a partial frame cannot be interpreted as the next application.

## Evidence and tradeoffs

On a physical player the first build ran Orbit Break. With the updated host installed, four more games were copied over MTP and played from the launcher. See [the device report](usb-device.md) and [test coverage](testing.md). The screenshots are from emulation.

This is a trusted-code experiment. Signatures verify origin, while a separate process improves fault isolation. Filesystem, network and resource access still need stronger limits for a general third-party distribution system. Full 30 fps output moves about 20.7 MB per second before texture upload. Battery life, sustained frame pacing, playback continuity and updates need further testing on hardware.

## Open design question

Could a standalone app request a foreground session and receive Back, suspend and shutdown events through an existing platform interface? The current experiment requires a release-specific change to Reborn. A small Wheel Check example could exercise such an interface without requiring a game, package catalog or permanent service.
