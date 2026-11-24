# flow3ds

  Flow Free clone for the Nintendo 3DS

  - **Bottom Screen:** menu and board
  - **Top Screen:** title, level, control icons, available hints.
  - Interface in **english** and **spanish** (default = english).
  - 7 level packs (1050 levels)
  - Main menu with 4 options: **free play**, **daily puzzles**, **time trial** and **settings**.

  <img width="400" height="480" alt="Main Menu" src="screenshots/_24.11.26_19.34.13.479.png" /> <img width="400" height="480" alt="In game" src="screenshots/_24.11.26_19.34.29.008.png" />

## Controls

| Where | Control | Action |
|-------|---------|--------|
| Entire game | SELECT | Open Settings |
| Entire game | START | Leave to Home Menu |
| Menus | d-pad / touch | move / choose |
| Menus | A / B | Enter / go back |
| Level selection | L / R | Previous page / next |
| Game | Stylus | Touch a dot and drag to fill |
| Game | L / R | Previous/Next level |
| Game (win) | A | Next level (free play) / return to list (daily) / repeat (time trial) |
| Game | X | Reset level |
| Game | Y | Use a hint |
| Game | B | Return to level selection |
| Settings | d-pad / touch, A | Choose / change (Sound, Language, Colors) |

Stylus: touching a dot restarts that flow; touching a pipe trims it back to that point;
crossing another pipe cuts it; dots of a different color act as blocks; dragging backward undoes your move.
The level is completed when all flows are connected **and** the board is full.

## Game modes

- **Free play:** the packs and levels (Intro / Manias).
- **Time trial:** you choose a size (5x5, 6x6, 7x7) and a duration (30 s, 1, 2, or 4 min) and solve **as many puzzles as you can** before time runs out.
- **Daily puzzles:** There are 8 per day, each with a **random size between 5x5 and 8x8** (sizes may repeat). They are the same across all consoles for any given date (as they are generated based on the console's date). Completing all 8 earns you **1 hint**.

## Compile

1. Install **devkitPro** with `3ds-dev` (Windows: installer → "3DS Development"; Linux/macOS: `sudo dkp-pacman -S 3ds-dev`).
2. In a devkitPro terminal (MSYS2 on Windows), inside the folder:  `make`  →  `flowfree3ds.3dsx`.
3. Copy `.3dsx` to `SD:/3ds/` and open it in Homebrew Launcher.

## Credits

Flow3DS is an unofficial, fan-made clone of Flow Free, developed from scratch. It is not affiliated with, endorsed by, or sponsored by Big Duck Games.

Please support the original game!

**Third-Party Assets:**

- **Sound effects:** Sound effects also featured in the original Flow Free, obtained from a third-party sound pack. They were not extracted from the original game.

- **Roboto Medium:** Font by Google, licensed under the Apache License 2.0.

Flow3DS is a non-commercial fan project. All trademarks and rights to the original game belong to their respective owners.
