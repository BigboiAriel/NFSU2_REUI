# reui_shot: REUI pages to PNG, no game, no GPU

A Linux build of `core/` with a software renderer (`gfx_soft.cpp`, `raster.cpp`) and a small stand-in for the Windows
calls the core makes (`compat/windows.h`). It loads a layout file, opens a menu page (or shows a HUD mode as the
editor's Test does), presses menu buttons if asked, and writes the frame as a PNG. For checking pages in a loop
(the phone, HUD layouts) without starting NFSU2.

```
tools/harness/build.sh
tools/harness/build/reui_shot --layout <layout.txt> --out shot.png --size 2560x1440 \
    [--page "<menu page>" | --mode 0] [--tokens values.txt] [--fonts <dir of .ttf/.otf>] \
    [--input "down,down,accept"] [--list]
```

- `--tokens`: `key=value` lines answering `{key}` in texts (live lists: `<key>.count`, `<key>.N`, `<key>.N.icon`).
- `--fonts`: TrueType / OpenType files used as the layout's fonts, by file name (no game FEng fonts here).
- Shapes are made on the CPU (as Joy Ride's backend); the game's textures aren't there (images from game packs draw
  nothing).
