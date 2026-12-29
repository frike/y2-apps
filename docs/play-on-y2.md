# Legacy Games launcher for Beta 9.3.69

**On Beta 10, [use the built-in app drawer](y2linux.md).** Skip the system update and signing instructions on this page. They apply only to the custom launcher on 9.3.69.

This guide starts with **standard Y2Reborn 1.0 Beta 9.3.69**. Part 1 adds **Games** to Home with a one-time custom system update. Part 2 adds games by copying folders. If **Home → Games** already opens the Y2 Apps grid, [skip to Part 2](#part-2-add-a-game).

| Your computer | Set up in step 2 | Install in step 4 |
| --- | --- | --- |
| Windows 11 PC, Intel or AMD | [Ubuntu in WSL 2](#windows) | [SP Flash Tool in Windows](#windows-and-linux) |
| Mac, Apple silicon or Intel | [Terminal](#macos) | [Innioasis Updater CE on the Mac](#macos-local-file) · experimental |
| Linux PC, Ubuntu 24.04 on Intel or AMD | [Terminal](#linux) | [SP Flash Tool in Linux](#windows-and-linux) |

**No Mac is required for Windows or Linux.** The full build passed on an Apple silicon Mac. The launcher and games also passed in x64 Linux under emulation. Windows WSL, Intel Mac and the manual USB procedures below still need end-to-end testing. [See the test record](testing.md#app-screens-and-setup-files).

**A failed update can leave your player unable to start.** This is an unofficial build. A later Reborn update can remove Games. Steps 2 and 3 work with the Y2 disconnected.

## Part 1. Add the Y2 Apps launcher to Y2Reborn

### 1. Check your Y2 and back up your files

- On the player, open **Settings → System → About → Version**. Continue only on an Innioasis Y2 with standard **1.0 Beta 9.3.69**. Stop on any other version, Android or a different custom build. Don’t downgrade to follow this guide.
- Connect the running player. Open **Y2 → Internal Storage** and **SD Card** if present. Use File Explorer on Windows, an MTP app such as [OpenMTP](https://openmtp.ganeshrvel.com/) on macOS or an MTP-capable file manager such as Files on Linux. Copy your files to the computer, open a few copies to check them, then disconnect.
- This saves media only. Settings, pairings and radio firmware live on **USRDATA**, which the update leaves unselected. The build cannot back up your device. Before step 4, make sure you have a verified system and settings backup and know how to restore it over USB. If you’re unsure, stop after step 3. [Read about recovery](https://github.com/SchulzCode/Y2Linux/blob/main/docs/RECOVERY-AND-UPDATES.md).

### 2. Get the tools and download Y2 Apps

Choose **one** platform below. Then continue at [Get the source](#get-the-source). Allow several gigabytes of free disk space. Keep the player unplugged.

#### Windows

1. Open **PowerShell as Administrator**. If Ubuntu 24.04 is already installed in WSL 2, skip the installation command. Otherwise run it, restart if prompted and finish creating your Ubuntu username and password.

```powershell
wsl --install -d Ubuntu-24.04
```

2. In PowerShell, run `wsl --list --verbose`. Check that `Ubuntu-24.04` shows **VERSION 2**. [Microsoft’s WSL setup](https://learn.microsoft.com/en-us/windows/wsl/install) covers setup problems.
3. Install [Docker Desktop for Windows](https://docs.docker.com/desktop/setup/install/windows-install/). Start it in Linux container mode. Under **Settings → Resources → WSL Integration**, enable **Ubuntu-24.04** and apply the change. [Docker’s WSL guide](https://docs.docker.com/desktop/features/wsl/) shows the settings.
4. Open **Ubuntu 24.04** from Start. Run these commands there. Use this Ubuntu window for all remaining build commands. Windows handles the USB connection directly.

```sh
sudo apt update
sudo apt install -y ca-certificates curl git openssl perl python3-venv unzip
cd ~
```

#### macOS

1. Install [Docker Desktop for your Mac’s chip](https://docs.docker.com/desktop/setup/install/mac-install/) and [Homebrew](https://brew.sh/). Start Docker Desktop and wait for it to finish starting.
2. Open **Terminal**. If asked, finish installing Apple’s Command Line Tools. Run these lines in the same window.

```sh
brew install python@3.14 openssl@3
export PATH="$(brew --prefix python@3.14)/libexec/bin:$(brew --prefix openssl@3)/bin:$PATH"
cd ~
```

#### Linux

1. On Ubuntu 24.04 x64, install [Docker Engine](https://docs.docker.com/engine/install/ubuntu/) and [configure access for your user](https://docs.docker.com/engine/install/linux-postinstall/). Membership in the Docker group grants root-level privileges. Use a trusted local machine.
2. In **Terminal**, install the build tools and ARM emulation support.

```sh
sudo apt update
sudo apt install -y ca-certificates curl git openssl perl python3-venv unzip qemu-user-static binfmt-support
cd ~
```

#### Get the source

**Already have this project?** In the same terminal, enter the folder containing `README.md`, `integration` and `tools`. Go straight to [Check your setup](#check-your-setup). In WSL use a copy inside your Ubuntu home folder so Linux can preserve permissions.

**From the source ZIP** — Copy the ZIP into your home folder. On Windows run `explorer.exe .` in Ubuntu to open the Linux home folder and copy the ZIP there. Run the following in Ubuntu or Terminal. Adjust the archive and folder names if your download uses `y2-apps-main`.

```sh
unzip "Y2 Apps - source.zip"
cd y2-apps
```

**From GitHub** — If you don’t have the ZIP or a local copy, run these commands.

```sh
git clone https://github.com/frike/y2-apps.git
cd y2-apps
```

#### Check your setup

Run this in the project folder as your normal user before downloading firmware.

```sh
bash integration/prepare.sh --check
```

Expect `Build prerequisites found. No update was built.` If the script is missing, get a source copy that includes this guide and the script. For other errors, [check the troubleshooting table](../integration/README.md#troubleshooting).

### 3. Build the update and the games

Leave the Y2 disconnected. In the project folder run this command.

```sh
bash integration/prepare.sh
```

It downloads and checks the matching Reborn files, builds the launcher, signs your games and runs the emulator tests. It creates a private signing key the first time. [Back up your key privately](../integration/README.md#owner-key) so you can add more games later.

**Wait for `Ready. No changes were made to your player.`** If you don’t see it, [fix the error](../integration/README.md#troubleshooting) and rerun step 3. Never install a partial build.

The command prints the paths to two folders. Use both from the same successful run.

| Folder | Contents |
| --- | --- |
| `local-update` | The three files for step 4. Keep them together. |
| `Apps` | Four signed game folders for Part 2. Keep these on the computer for now. |

- **Windows** — Paste the path printed for File Explorer into its address bar. If you see only Linux paths, run `explorer.exe .` in Ubuntu and follow the printed path from `build` onward. Copy **local-update** and **Apps** into a new Windows folder, such as `Downloads\Y2Apps`. Use these Windows copies below.
- **macOS** — In Finder press **Shift + Command + G**, paste the printed folder path and press Return.
- **Linux** — Press **Ctrl + L** in Files and paste the printed path.

**After copying to Windows**, open the Windows copy of `local-update` in File Explorer. Type `powershell` in the address bar and press Enter. Run this command and compare each [SHA-256 checksum](https://learn.microsoft.com/en-us/powershell/module/microsoft.powershell.utility/get-filehash) with the build output. Uppercase and lowercase letters count as equal. Stop if any file is missing or differs.

```powershell
Get-FileHash -Algorithm SHA256 -Path .\BOOTIMG.img, .\MT6582_preserve_data_scatter.txt, .\Y2ROOT.img | Format-List Path, Hash
```

### 4. Install the launcher update

Leave the Y2 unplugged. Charge it first, keep the computer awake and use a reliable USB data cable. Confirm your backup and recovery plan. [Y2Linux’s update procedure](https://github.com/SchulzCode/Y2Linux/blob/main/docs/INSTALL.md#updating) uses the profile named **`MT6582_preserve_data_scatter.txt`**. Open it only from this run’s **local-update** folder.

The folder contains that profile and exactly two images.

| Partition | File |
| --- | --- |
| BOOTIMG | `BOOTIMG.img` |
| ANDROID | `Y2ROOT.img` |

**Stop if the files differ or the tool requests a reset, format, partition-table change or another partition.** USRDATA and RECOVERY must stay unselected. The first-install profile can erase settings and radio firmware. Never load a file from `original` or `official.zip`.

#### Windows and Linux

1. Open **SP Flash Tool v5.2032** with its bundled `MTK_AllInOne_DA.bin`. [Innioasis Updater CE](https://innioasis.app/sp-flash-tool.html) has an **SP Flash Tool** button on x64 PCs that opens the tool directly. Confirm the [version Y2Linux requires](https://github.com/SchulzCode/Y2Linux/blob/main/docs/INSTALL.md#what-you-need) before continuing. On Windows run the Windows app outside WSL.
2. Open **Download** and set the mode to **Download Only**. Check **Download-Agent** points to `MTK_AllInOne_DA.bin`.
3. Beside **Scatter-loading File**, click **Choose** and select `local-update/MT6582_preserve_data_scatter.txt`. Compare the selected rows and paths with the table. Only **BOOTIMG** and **ANDROID** should be checked.
4. On the Y2, choose **Power → Shut Down**. Wait until it is fully off. Click **Download**, then connect the powered-off Y2 directly by USB without pressing any buttons.
5. Keep it connected until the green **Download OK** confirmation. Continue to [step 5](#5-start-the-player-and-open-orbit-break).

#### macOS local file

This experimental route uses [Innioasis Updater CE 2.5.6.5](https://github.com/y1-community/Innioasis-Updater/releases/tag/2.5.6.5). Its Mac interface accepts a local scatter file. This specific update has not been installed through that interface. If the checks below aren’t available, stop and use the [Windows or Linux procedure](#windows-and-linux) with the same `local-update` folder.

1. Open **Innioasis Updater**. Select **Device Model → Y2** and **Local File**. Use **Browse File** to choose `local-update/MT6582_preserve_data_scatter.txt`. Avoid the online firmware catalogue.
2. Check the selection against the table above. Require **Keep my settings** or **Keep my settings and media**. Stop if preservation is unavailable, the selected files can’t be confirmed, or the updater proposes a different installation first.
3. With the Y2 still unplugged, choose **Power → Shut Down** on the player. Choose **Install** in the updater and review its confirmation. Connect the powered-off Y2 only when prompted.
4. Leave it connected until **Flash Complete**.

If either tool reports a write failure, save the error and follow its recovery guidance. Avoid trying a different profile or formatting the player.

### 5. Start the player and open Orbit Break

- After the success confirmation, unplug the Y2 and press Power. Check your library and settings before adding games.
- On Home, select **Games** and press **Center**. You should see **Orbit Break** and **Wheel Check**.
- Select **Orbit Break**, press **Center** to open it and **Center** again to serve. Turn the wheel to move. Press **Back** twice to return Home.

![Games selected on the Reborn Home screen](home-games.png)

## Part 2. Add a game

Use normal USB file transfer for this part. Close the firmware updater. **The Y2 stays on.** Once you have signed game folders, you can copy them from any of the three platforms.

1. **Find your games.** Open the `Apps` folder from Part 1. Pick one or more of `snake.AppDir`, `downhill.AppDir`, `maze-escape.AppDir` and `space-courier.AppDir`. For a different game, use a folder [signed with your original key](signed-games.md#build-a-new-game).
2. **Connect the running player.** Exit Games and leave the Y2 on Home. Connect by USB. Open **Y2 → Internal Storage** in Windows File Explorer, [OpenMTP](https://openmtp.ganeshrvel.com/) on Mac or an MTP-capable Linux file manager. You can also use the top level of the microSD card.
3. **Open or create the Apps folder.** Put it directly inside Internal Storage or at the top of the card. If there is already a copy of the game, move that copy to your computer first.
4. **Copy each complete game folder into Apps.** For Snake, open the folder on the player and check that the path is `Apps/snake.AppDir/AppRun`. Keep the other files alongside it. Avoid `Apps/Apps`. Wait for copying to finish, then disconnect cleanly.
5. **Play.** Open **Home → Games**. Turn the wheel to Snake, press **Center** to open it and press **Center** again to start. Turn to steer, hold Center to slow down and press Play to pause. Back returns to the grid. [See controls for every game](signed-games.md#play).

### If something is missing

- **No Games on Home.** Look in **Settings → Library → Home Menu** and enable Games if listed. If the row is absent, check that you installed the custom update. A standard Reborn update can replace it.
- **Only Orbit Break and Wheel Check appear.** Exit and reopen Games after copying. Check the [six files in each game folder](signed-games.md#add-a-game) and use the games from your own build. Folders made with a different signing key are skipped.
- **Lost the folder paths.** Open `build` inside the project, then the `host-…` folder from the successful run and its `y2-build-…` folder. You’ll find `local-update` and `Apps` together.

## Using an AI assistant

Give an assistant with access to your computer the project folder and the following request. Keep your signing key and player backups private.

> Read `docs/play-on-y2.md` in this project. Identify my OS and ask me to confirm the model, exact Reborn version and whether Home → Games opens the Y2 Apps grid. If it already does, use Part 2 only. Otherwise follow steps 1–3 for my platform, including `--check`. Keep the player disconnected during the build. Never display or upload keys or backups. Stop on any error or mismatch. Show the build result, both output paths, checksum results and selected partitions. Confirm my backup and recovery plan and wait for my explicit permission before writing to the player. Walk me through the physical steps. After installing, have me check Home → Games, Orbit Break and both Back presses before adding Snake. Report what passed and what remains untested.
