# Play on Y2Linux Beta 10

The five games and Wheel Check open directly from Reborn’s app drawer. Each uses the screen, wheel and buttons. They request no extra permissions. Reborn stops music during a game and restores the queue and track position when you leave. Scores last until the app exits.

## Install from a ZIP

1. On the player, check **Settings → System → About**. Use [Y2Linux 1.0 Beta 10](https://github.com/SchulzCode/Y2Linux/releases/tag/baseline-351) for these steps. On an earlier Reborn build, use **Settings → System → Software Update** over Wi-Fi. Let the update finish before copying files.
2. Download and unzip [Y2-Apps-Beta10.zip](https://github.com/frike/y2-apps/releases/download/v1.1/Y2-Apps-Beta10.zip) on your computer. It contains an `Apps` folder, [START-HERE.txt](START-HERE.txt) and [BUILD-Y2-APPS.txt](BUILD-Y2-APPS.txt). You can keep the developer guide at the top of Internal Storage for another developer or AI assistant.
3. Connect the running player or use a card reader. Open Internal Storage or the SD card. Use File Explorer on Windows, an MTP file manager on Linux or a tool such as [OpenMTP](https://openmtp.ganeshrvel.com/) on macOS. Inside **Apps**, copy just the game folders you want. Create **Apps** if needed. Keep any existing folders. The path for Snake should be `Apps/frike-snake/manifest.json`.
4. Finish the transfer, disconnect, then **hold Back for about one second on Reborn’s Home screen**. Turn the wheel to a dimmed app, press Center and choose **Install**. Check the name and permissions. These packages should request no extra access.
5. Select the app to open it. Press **Center** to start a game, **Play** to pause or resume and **Back** to return to the drawer. Holding Back also leaves an app through Y2Linux. Repeat the last two steps for each game you want.

**Updating a game.** Replace only that game's transfer folder in `Apps`. Disconnect, hold Back on Home, then hold Center on its icon and select **Update**. Version 1.1 adds “by A.Smalko” to the five title screens and app descriptions. Wheel Check stays on 1.0. The player keeps its own installed copy across system updates. Removing an installed app also removes its saved data. You can keep or discard the transfer folder after installation.

**Coming from the old Games menu?** Old `.AppDir` folders belong to the custom Beta 9.3.69 launcher. They lack a native manifest and may show as rejected entries. Copy the new `frike-…` folders beside them. Keep any old folders you want to reuse on that launcher. The official drawer manages the new apps without a launcher patch or owner key.

## Controls

| App | Wheel or Previous / Next | Center |
| --- | --- | --- |
| Snake | Turn left or right | Hold to slow down |
| Downhill | Steer through the gates | Jump over logs |
| Maze Escape | Pick a direction | Travel to the next fork |
| Orbit Break | Move the paddle | Serve, pause or resume |
| Space Courier | Fly around the planet | Switch orbit |
| Wheel Check | Watch the counters change | Test the center button |

## Build the ZIP

Use the [official SDK](https://github.com/SchulzCode/Y2Linux/tree/baseline-351/sdk) from the Beta 10 release. On Debian 13, Ubuntu 24.04 or Ubuntu in WSL 2, run these commands from the root of the Y2 Apps checkout.

```sh
sudo apt update
sudo apt install git python3-venv gcc-arm-linux-gnueabihf libc6-dev-armhf-cross
git clone --branch baseline-351 --depth 1 https://github.com/SchulzCode/Y2Linux.git build/Y2Linux
python3 -m venv build/venv
. build/venv/bin/activate
python -m pip install "Pillow>=10"
python tools/y2linux.py prepare
python tools/y2linux.py pack build/Y2Linux/sdk
```

`prepare` generates one self-contained SDK source folder per app under `build/y2linux/src`. `pack` runs the SDK’s `y2app pack` for each one and collects the results in `build/y2linux/Apps` and `build/y2linux/Y2-Apps-Beta10.zip`. Edit the original files in `apps` or `src`, then repeat both commands. The generated folders are replaced on each build.

**Building on macOS.** With Git, Python 3 and Docker Desktop installed, use the commands from `git clone` through `prepare` above. Run the pack step in Linux from the same directory.

```sh
docker run --rm -v "$PWD:/project" -w /project debian:trixie-slim sh -ec '
  apt-get update
  apt-get install -y --no-install-recommends python3 gcc-arm-linux-gnueabihf libc6-dev-armhf-cross
  python3 tools/y2linux.py pack build/Y2Linux/sdk
'
```

To build just one prepared folder, run `python3 build/Y2Linux/sdk/y2app pack build/y2linux/src/frike-snake` on Linux. Its ZIP appears under `build/y2linux/src/frike-snake/build`. The [SDK guide](https://github.com/SchulzCode/Y2Linux/blob/baseline-351/docs/developer/APP-GUIDE.md) covers the simulator, permissions and publishing. The [owner’s guide](https://github.com/SchulzCode/Y2Linux/blob/baseline-351/docs/APPS.md) explains the drawer.
