# Minesweeper + Platformer Miner (Windows XP SP1 source)

Standalone copy of **Minesweeper** from the Windows XP SP1 Entertainment
Pack source tree (`winxpsp1\ep\winmine`), with platformer mechanics added
to the normal game.

## Platformer miner

There is no separate mode. The miner is part of every normal Minesweeper
game:

- Covered squares are solid platforms; revealed squares are open space.
- The miner has gravity, horizontal movement, jumping and wall-jumping.
- Press `S` or `Down` while standing on a covered square to dig it using
  the normal Minesweeper reveal rules (numbers, flags, flood fill, mines,
  timer, win/loss all still apply).
- Revealed squares are open, so the miner can drop through a shaft it
  digs. Jump while touching a wall to wall-jump back out.
- The visible floor at the bottom catches the miner, and hard boundary
  clamps keep it inside the board.
- Mines still end the game. Flags can still be placed with the mouse.
- The mouse controls remain available as well.

Controls:

| Key | Action |
|---|---|
| `A` / `D` or `Left` / `Right` | Move |
| `Space` / `W` / `Up` | Jump |
| `S` / `Down` | Dig the square under the miner |
| `R` | Put the miner back on top of the board |
| `F2` | New game |
| `F9` | Toggle the physics readout |

Use **Help -> Miner Controls...** in the running game for the same list.

| Miner on the board | Digging a square | Jumping |
| --- | --- | --- |
| ![Miner on the board](screenshots/miner-start.png) | ![Digging](screenshots/miner-dig.png) | ![Jumping](screenshots/miner-jump.png) |

## Contents

- `winmine.c`, `grafix.c`, `pref.c`, `rtns.c`, `sound.c`, `util.c` and
  their headers - original game source.
- `miner.c`, `miner.h` - integrated platformer miner (gravity, jumping,
  cell collision, digging, rendering).
- `bmp\` - original bitmaps, icon and WAV sounds.
- `help\` - original Minesweeper help source and `winmine.hlp`.
- `winmine_build.rc` - original resources with the private NT build-system
  version includes removed.
- `port1632.h` - minimal Win32 shim for the private `port1632.h` that was
  not included in the source release (`MMain`, `MMoveTo`, `FAR`).
- `dos.h` - empty local stub for the old DOS header.
- `build.ps1` - MinGW-w64 build script.

## Build

Requires MinGW-w64 (gcc + windres), installed in a path without spaces
(the MinGW linker mishandles spaces in its own install path). The portable
toolchain used here is at `C:\Temp\mingw64\bin`:

```powershell
.\build.ps1
```

Or point at another toolchain:

```powershell
.\build.ps1 -MingwBin "C:\mingw64\bin"
```

## Run

```powershell
.\winmine.exe
```

## Notes

- This XP build uses `ShellAbout` for Help -> About, so no `aboutwep.dll`
  is required.
- The Help menu looks for `winmine.chm` (the XP HTML Help file), but the
  archive only contains `help\winmine.hlp`; help topics will not open.
- The binary uses the MinGW-w64 UCRT runtime, so it targets modern Windows
  (Windows 10/11), not a real Windows XP installation.

## Porting and integration changes

- `port1632.h` supplies the private 16-to-32-bit porting macros.
- `dos.h` is an empty local stub.
- `-std=gnu89` handles old implicit-`int` declarations; `-fcommon` restores
  the tentative-definition behavior the original code relies on.
- Trailing DOS `0x1A` EOF bytes were stripped from the text sources.
- `menu.inc` uses explicit commas for `windres`; `util.h` guards
  `ARRAYSIZE`.
- `rtns.c` adds `DigSquare()` so the miner can use the exact original
  reveal/timer/win/loss path.
- `winmine.c` uses a 30 ms miner timer and a double-buffered paint so the
  miner animates without flicker.
