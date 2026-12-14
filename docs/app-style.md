# App artwork

The games take their visual cues from printed arcade cabinets. A bold title, a single illustrated scene and a short instruction fit on the Y2’s 480 × 360 screen. During play the illustration gives way to the field. The wheel diagnostic borrows the lettering and colours for a marked dial and counters.

| Snake | Downhill |
| --- | --- |
| ![Snake and a red apple in the orchard](screens/Snake-Start.png) | ![Skier carving down the mountain](screens/Downhill-Start.png) |
| **Maze Escape** | **Space Courier** |
| ![Explorer holding a key under a stone arch](screens/Maze-Escape-Start.png) | ![Courier climbing above a ringed planet](screens/Space-Courier-Start.png) |
| **Orbit Break** | **Wheel Check** |
| ![Brick wall and live aim guide against the setting sun](screens/Orbit-Break-Start.png) | ![Wheel dial and counters](wheel.png) |

These are native ARM emulator frames. See [the boards during play](signed-games.md#from-the-y2-build) and [the pause screen](screens/Snake-Pause.png).

## Drawing another screen

- **Colour.** Use deep green ink `#112725` and ivory `#FFF3D4` for text and control strips. Gold `#FFBD38` marks scores and pickups. Vermilion `#FF5938` draws attention to lives and hazards. Mint `#62DFB1` signals progress. Give each world its own background colours. Leave purple out of the app palette.
- **Type.** Set all text in the bundled DM Sans. Give a game title a heavy weight, a dark outline and a short shadow so it stays legible over the scene. Keep prompts in sentence case and use fixed-width digits for live counters. Use the same letter shapes on the pause and results screens.
- **Space.** Reserve the first 35 rows for the score and objective, and the last 22 for controls. Keep the centre clear during play. Pair colour with a change of shape, a symbol or a word. A locked exit, for example, has a padlock.
- **Art.** Start with a silhouette that reads at native size. Use blocks of colour, hard shadows and a few bright highlights. Save the largest illustration for the title screen. Orbit Break keeps the paddle and projected serve visible before launch.
- **Implementation.** [The font generator](../tools/type.py) draws titles at three times the display size and scales them down once at build time to smooth the edges. The player blends the saved masks over the scene. In the [starter](../starter/README.md), changing `Name` in the desktop file and rebuilding also updates the title.
- **Layout.** Use [the app drawing helpers](../src/pocket.h) for lettering, sprites and controls. The [game loop](../src/arcade.inc) handles start, pause and results. Define `TITLE_SCENE` and supply `static void title_scene(void)` for custom art above row 263. Without it, the opening screen shows the game board with the start prompt. The launcher and its icons have their own artwork.

[Build a game](../starter/README.md) · [Run it on a player](play-on-y2.md)
