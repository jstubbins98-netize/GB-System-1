# GB System 1

A System 1-style desktop for the original Game Boy (DMG), written in C with
[GBDK-2020](https://github.com/gbdk-2020/gbdk-2020). This is the MVP stage of the
concept: boot screen, desktop, menu bar, pointer and draggable windows, plus a
working Finder and Trash. All fonts, icons and artwork are original pixel art.

## Build

```sh
./build.sh          # downloads GBDK-2020 on first run, writes build/gbsystem1.gb
```

Load `build/gbsystem1.gb` in any Game Boy emulator (SameBoy, BGB, mGBA, Emulicious)
or flash it to an MBC5 cartridge with battery-backed SRAM.

## Controls

| Game Boy | Action                                                   |
| -------- | -------------------------------------------------------- |
| D-pad    | Move the pointer (speeds up when held)                   |
| B        | Hold for a fast pointer                                  |
| A        | Click; hold to drag windows and icons; double-click opens |
| Start    | Open the menu bar (D-pad to browse, A to choose, B to close) |
| Select   | Bring the backmost window to the front                   |

## What works

- Boot screen with a start-up chord, then a welcome box
- Dithered desktop with four patterns (Special > Desktop Pattern)
- Menu bar: system menu (About), File (Open, Close), Edit (disabled, no clipboard yet),
  View (by Icon / by Name), Special (Clean Up, Empty Trash, Desktop Pattern, Restart)
- Windows with title bar, close box, active/inactive styles, drag to move, click to focus
- Finder: GB Disk and System Folder windows, icon view and list view, icon selection,
  drag icons between windows, the desktop and onto folders
- Trash: drag items in (icon fills up), open it to drag them back, Empty Trash
- Alerts for system files and for items that can't be thrown away

## Layout

```
src/main.c      boot screen, main loop, pointer and menu input
src/finder.c    desktop, windows, icons, Trash, menu actions
src/menu.c      menu bar and pull-down menus
src/dialog.c    modal alert boxes
src/gfx.c       shadow tile map, hit-test map, proportional text renderer
src/sound.c     start-up chord and click
src/assets.c    generated from tools/gen_assets.mjs (font, tiles, icons)
tools/gen_assets.mjs   pixel art source for every tile and glyph
tools/smoke_test.py    headless PyBoy run that drives input and saves screenshots
```

## How the screen works

The display is "compact mode" from the concept: the desktop is drawn natively at
160x144. Each frame that something changes, the desktop, windows (back to front),
menu bar, open menu and dialog are composed into a 20x18 tile map in work RAM,
along with an owner map used for hit testing, then copied to VRAM.

Text uses a proportional font rendered into reserved tile strips at runtime, so
menu titles, window titles, icon labels and dialogs fit the small screen. The
256 background tiles are split into static art, per-object text strips, the menu
bar, and a scratch area shared by pull-down menus and dialogs (see `gfx.h`).

The cartridge header declares MBC5 + 32 KB battery SRAM so later stages can use it
as the "floppy disk".
