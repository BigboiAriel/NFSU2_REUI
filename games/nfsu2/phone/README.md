# Bayview Mobile phone pages

The phone from the Bayview Mobile prototype, rebuilt as REUI menu pages. `make_phone_layout.py` writes
`phone_layout.txt` from the prototype's measurements; `check_pages.sh` draws every page with the screenshot harness
(tools/harness) so they can be compared with the prototype without starting the game.

- Pages are laid out in the prototype's own pixels (compact panel 321 x 428, mini / large screen 428 x 321) and
  framed into their spots (page frames): `phone.compact.box`, `phone.mini.box`, `phone.large.box` move them live.
- Data comes from the multiplayer mod as values (see samples/values.txt): live lists `walkie.home`,
  `walkie.players`, `phone.apps` (label, `.icon`, and fields read by `{item.<field>}`), plus `walkie.channel`,
  `walkie.info`, `walkie.mute`, `walkie.connected`.
- Game files: copy `vector/phone/` to `<game>\REUI\vector\phone\` and the fonts (SpaceGrotesk-Bold / -Medium,
  IBMPlexMono-SemiBold, OFL) to `<game>\REUI\fonts\`, and `phone_layout.txt` to `<game>\REUI\`.
- Getting the pages into the layout: with no `Phone/...` pages in the layout yet, REUI adds the ones in
  `REUI\phone_layout.txt` when the game starts (Save in the editor keeps them). After regenerating the file, the menu
  editor's **Import pages** button (Menus mode; a name alone means the REUI folder) brings the new version in,
  replacing pages of the same names with everything in them. The harness takes `--import <file>` to do the same.

Built so far: Walkie Talkie compact (channels; a channel with Mute / Leave) and the mini main menu.

## Matching the prototype (2026-12-22)
The pages were redrawn from the prototype's measurements. What they use in REUI's core (all off unless a layout asks):
- text `slant=0.2` (italic); `attach=1 gap;Name` starts after another element's end, `attach=2 gap;Name` ends before its
  start (title icons, tags after names); `fit=pad;Name` a box as wide as a text; grids `gpages=1` (tiles past cols x rows
  on pages side by side; pieces with `role=empty` in free places; `{menu.page}` / `{menu.pages}`, show-if
  `menu.pageprev` / `menu.pagenext`).
- list fields: tags `.boxed` / `.theirs`, buttons `.look` (icon / off / plain / red) + `.icon`, walkie.home `.onair`.
