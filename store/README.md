# Y2Reborn store sources

Each folder is a complete SDK project for one game by A.Smalko. The [v1.1 release](https://github.com/frike/y2-apps/releases/tag/v1.1) has the ready-to-install ZIP.

| Game | Source folder | Wheel | Center during play |
| --- | --- | --- | --- |
| Snake | [frike-snake](frike-snake) | Turn | Hold to slow down |
| Downhill | [frike-downhill](frike-downhill) | Steer | Jump |
| Maze Escape | [frike-maze-escape](frike-maze-escape) | Choose a direction | Travel to the next fork |
| Space Courier | [frike-space-courier](frike-space-courier) | Fly around the planet | Switch orbits |
| Orbit Break | [frike-orbit-break](frike-orbit-break) | Move the paddle | Serve, pause or resume |

## Check a game

Set up the [Y2Linux SDK](https://github.com/SchulzCode/Y2Linux/blob/main/docs/developer/APP-GUIDE.md). From the root of this checkout, run the following commands with the path to your SDK.

```sh
SDK=/path/to/Y2Linux/sdk
python3 "$SDK/y2app" check store/frike-snake
python3 "$SDK/y2app" sim store/frike-snake --shots build/shots/frike-snake
```

Each game uses API 2 and requests no additional permissions. The simulator captures the title and gameplay using that game's `screenshots.txt`.

## How this matches v1.1

The folders come from `python3 tools/y2linux.py prepare` at [v1.1](https://github.com/frike/y2-apps/tree/v1.1). For the [store importer](https://github.com/SchulzCode/Y2Reborn/blob/main/docs/APP-STORE.md), `arcade.inc` becomes `arcade_loop.h` and `draw.inc` becomes `draw.h`. The includes follow those names. Each folder keeps only the title graphics it uses and supplies its own description and screenshot sequence. The game rules, controls, IDs and versions match the release.

## Licenses

Each game's original code and artwork are under the MIT license in its `LICENSE` file. Chakra Petch remains under the SIL Open Font License in `LICENSE-font.txt`. The Y2Linux SDK notice is in `LICENSE-sdk.txt`.
