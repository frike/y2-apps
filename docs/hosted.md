# Hosted ARM demo

**Second local build** · [Signed USB games and controls](signed-games.md). The notes below document the original two-app build. The second version adds an opener and a signed media catalog.

This is a local integration experiment for Y2Reborn Beta 9.3.69. Launch is deliberately tucked into **Settings → System → About → Version**. Selecting Version seven times opens the service menu. Enter **Diagnostics → Y2 Apps · Lab**. The public player has no such entry.

| Control | Result |
| --- | --- |
| Wheel, Previous or Next | Choose a launcher row or move the paddle |
| Center or Play | Open the highlighted app, serve or pause |
| Back | Return to the launcher, then to Diagnostics |
| Hold Back | Request that Reborn end the entire session |
| Power | End the app session and pass the event to Reborn |
| Volume | Keep Reborn’s normal volume controls |

The owner confirmed [Orbit Break running on the Y2](device-test.md) after the Mac tests. Full control and lifecycle testing on hardware remains open.

## Build the two reviewed clients

Use the Mac project prerequisites and run this from the source directory.

```sh
Y2_HOSTED=1 tools/build.sh arm
```

The output goes to `build/hosted`. The two programs are standard AppDirs. A reviewed launcher pins their desktop files, executable and icons by digest. Hosted apps need the specific display and input adapter in [src/hosted.c](../src/hosted.c). AppDir describes file layout. It cannot by itself make a general Linux desktop app work on the player.

## How Reborn hosts the session

Reborn starts a fixed executable in its read-only system tree as UID and GID 65534. It uses a Unix socket pair. The app reads 16-byte ARM Linux input events on standard input and writes complete 480 × 360 RGBA frames on standard output. Idle screens wait for an event. During play the game advances its simulation at 120 Hz and sends up to about 30 frames per second. A continuous stream would move about 20.7 MB per second before graphics upload. Device costs remain unmeasured.

Reborn sends normalized controls and keeps the original playback loop, power handling and display ownership. It presents each complete frame through the existing video texture. The launcher waits for its child and restores the selected row on normal exit. A crash ends the stream, so a partial frame cannot corrupt the next session. The host gives the launcher five seconds for its first frame and limits a session to 15 minutes. It closes the session when the screen goes dark, an alert needs attention, or the user leaves Diagnostics.

Only trusted, bundled code belongs in this prototype. A low privilege user and digest checks are useful limits. They do not isolate arbitrary programs from the Linux filesystem or network. The first version had no folder scanning, downloading or third-party installation.

## Evidence and limits

[tests/hosted.py](../tests/hosted.py) checks live frames, controls, a crash, truncated events and edited metadata in an isolated Linux test container. The matching Reborn patch includes tests of the host and the Diagnostics row. Reborn and the apps run as separate processes. The temporary launch request never goes into saved settings.

The lab contains only a local system image. No device was read or written during this build. A future signed platform update replaces the system. Plan for this entry to disappear after a successful update unless support lands upstream. Device boot, the physical display, input latency, audio coexistence, wireless settings and update recovery still require hardware qualification.
