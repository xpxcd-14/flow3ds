# flow3ds

  Flow Free clone for the Nintendo 3DS

  - **Bottom Screen:** menu and board
  - **Top Screen:** title, level, control icons, available hints.
  - Interface in **english** and **spanish** (default = english).
  - 9 level packs (1320 levels!)
  - Main menu with 5 options: **free play**, **daily puzzles**, **weekly puzzles**, **time trial** and **settings**.

  <img width="400" height="480" alt="Main Menu" src="screenshots/_24.11.26_19.34.13.479.png" /><img width="400" height="480" alt="In-game" src="screenshots/_24.11.26_19.34.29.008.png" />

## Controls

- **D-Pad / Touch:** Navigate menus and select options.
- **A / B:** Enter / go back.
- **L / R:** Previous / Next level / page.
- **X:** Reset current puzzle.
- **Y:** Use a hint.
- **START:** Exit to HOME Menu.
- **SELECT:** Open Settings.
- **Stylus:** Connect / match the dots.

## Game modes

- **Free play:** the packs and levels (Intro / Manias).
- **Time trial:** you choose a size (5x5, 6x6, 7x7) and a duration (30 s, 1, 2, or 4 min) and solve **as many puzzles as you can** before time runs out.
- **Daily puzzles:** There are 2-12 per day, each with a **random size between 5x5 and 9x9**. They are the same across all consoles for any given date (as they are generated based on the console's date). Completing all earns you **1 hint**.
- **Weekly puzzles:** 30 puzzles every week. Complete all 30 to earn **5 hints**.

## Download

You can manually download both .3dsx and .cia files in the latest release, or scan the QR code below in FBI/3dsDL to install the game directly to your home menu.

<img width="256" height="256" alt="QR code" src="screenshots/qr-code.png" />

## Compile

1. Install **devkitPro** with `3ds-dev` (Windows: installer → "3DS Development"; Linux/macOS: `sudo dkp-pacman -S 3ds-dev`).
2. In a devkitPro terminal (MSYS2 on Windows), inside the folder:  `make`  →  `flowfree3ds.3dsx`.
3. Copy `.3dsx` to `SD:/3ds/` and open it in Homebrew Launcher.

## Credits

Flow3DS is an unofficial, fan-made clone of Flow Free, developed from scratch. It is not affiliated with, endorsed by, or sponsored by Big Duck Games.

[Please support the original game!](https://www.bigduckgames.com/flowfree)

**Third-Party Assets:**

- **Sound effects:** Sound effects also featured in the original Flow Free, obtained from a third-party sound pack. They were not extracted from the original game.

- **Roboto Medium:** Font by Google, licensed under the Apache License 2.0.

Flow3DS is a non-commercial fan project. All trademarks and rights to the original game belong to their respective owners.
