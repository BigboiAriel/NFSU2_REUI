#!/usr/bin/env python3
"""Builds the Bayview Mobile phone's REUI menu pages (phone_layout.txt) from the prototype's measurements.

Pages are laid out in the prototype's own pixels (the compact panel 321 x 428, the mini / large screen 428 x 321,
centred on the screen) and framed into their spots on a 2560 x 1440 screen (1 REUI unit = 3 px there): the multiplayer
mod can move them live with the values phone.compact.box / phone.mini.box / phone.large.box ("cx cy w h", units).

Fonts (REUI\\fonts): SpaceGrotesk-Bold, SpaceGrotesk-Medium, IBMPlexMono-SemiBold. Icons (REUI\\vector\\phone): the
phone's SVGs (vector/phone in this folder).
Page names (UniPad's Phone controls go by them): Phone/Mini/<x> and Phone/Compact/<x> are small (LB / RB, you keep
driving), Phone/Large/<x> large (A / B); a hold of D-pad Up switches Phone/Large/<x> and Phone/Compact/<x>.
Usage: make_phone_layout.py [out.txt]
"""
import sys

LIME = (202, 244, 138)           # the icons' / accents' lime (#caf48a)
OUT = []

def c(rgb, a=1.0):
    return f"{rgb[0]/255:.4f} {rgb[1]/255:.4f} {rgb[2]/255:.4f} {a:g}"
def hexc(h, a=1.0):
    h = h.lstrip('#'); return c((int(h[0:2], 16), int(h[2:4], 16), int(h[4:6], 16)), a)

def elem(group, kind, name, x, y, w, h, color, extra, scale=1.0, layer=0, **kw):
    lines = ["", "[element]", "mode=menus", f"type={kind}", f"name={name}", "anchor=4", f"x={x:g}", f"y={y:g}", f"w={w:g}",
             f"h={h:g}", f"scale={scale:g}", f"color={color}", "visible=1", f"group={group}"]
    if layer: lines.append(f"layer={layer}")
    lines += extra
    for k, v in kw.items(): lines.append(f"{k}={v}")
    OUT.append("\n".join(lines))

def shape(group, name, x, y, w, h, fill, stroke=None, sw=0.0, r=(0, 0, 0, 0), layer=0, **kw):
    elem(group, "shape", name, x, y, w, h, stroke or fill, [f"shape={r[0]:g} {r[1]:g} {r[2]:g} {r[3]:g} {sw:g}", f"fill={fill}"], layer=layer, **kw)

EM = 1.25   # a CSS font size is the em; ImGui's font size is the line (about 1.25 em for these fonts)
def text(group, name, x, y, txt, font, px, color, align=0, layer=0, **kw):
    elem(group, "text", name, x, y, 0, 32, color, [f"font={font}", f"text={txt}", f"align={align}"], scale=px * EM / 32, layer=layer, **kw)

def icon(group, name, x, y, size, art, color="1 1 1 1", layer=0, **kw):
    elem(group, "image", name, x, y, size, size, color, [f"texture=vec:phone/{art}", "pack=", "uv=0 0 1 1"], layer=layer, **kw)

def page(group, box, to, token, title="", sel=None):
    OUT.append("\n".join(["", "[page]", f"group={group}", "start=0", f"selcolor={1 if sel else 0} {sel or '1 1 1 1'}", "dedicated=1"]
                         + ([f"title={title}"] if title else [])
                         + [f"frame=0 0 {box[0]:g} {box[1]:g}", f"frameto={to[0]:g} {to[1]:g} {to[2]:g} {to[3]:g}", "frameclip=1", f"frametoken={token}"]))

def grid(group, bind, cols, rows, gw, gh, gx, gy, cellw, cellh, spy=0.0, total=0):
    OUT.append("\n".join(["", "[widget]", f"group={group}", "type=grid", f"bind={bind}",
                          f"grid={cols} {rows} {gw:g} {gh:g} {gx:g} {gy:g} {cellw:g} {cellh:g} 1 0 0 0 0 {spy:g} {total} 0",
                          "num=0 1 0.05 0"]))

# spots on a 2560 x 1440 screen, in units from its centre (prototype: compact 360x480 at (68, 883), mini 480x360 at
# (68, 1003), large 1600x1200 at (480, 120))
SPOT_COMPACT = (-344.0, 134.333, 120.0, 160.0)
SPOT_MINI = (-324.0, 154.333, 160.0, 120.0)
SPOT_LARGE = (0.0, 0.0, 533.333, 400.0)

SANS_B, SANS_M, MONO = "SpaceGrotesk-Bold", "SpaceGrotesk-Medium", "IBMPlexMono-SemiBold"
TXT, SUB = hexc("#edffda"), hexc("#bfd0ac")

def compact_chrome(g, title, title_icon, right_label):
    """The compact panel's frame, wallpaper, status bar and nav bar (321 x 428, centred)."""
    W, H = 321, 428
    shape(g, "Case", 0, 0, W, H, hexc("#111411"), hexc("#111311"), 1, (8, 8, 8, 8), layer=-10)
    shape(g, "Wallpaper", 0, 0, W - 6, H - 6, hexc("#26361c"), r=(5, 5, 5, 5), layer=-9)
    top, bot = -H / 2 + 3, H / 2 - 3
    # status bar: signal, icon + title, battery
    shape(g, "Status bar", 0, top + 17.5, W - 6, 35, hexc("#10190d", 0.91), r=(5, 5, 0, 0), layer=-8)
    shape(g, "Status bar line", 0, top + 35, W - 6, 1, c((184, 237, 114), 0.35), layer=-8)
    for i, hgt in enumerate((4, 6, 9, 12)):
        shape(g, f"Signal {i + 1}", -146 + i * 5, top + 23.5 - hgt / 2, 3, hgt, c((199, 251, 134)), layer=-7)
    text(g, "Title", 9, top + 17.5, title, MONO, 12, hexc("#efffdb"), align=1, layer=-7)
    icon(g, "Title icon", -52, top + 17.5, 14, title_icon, layer=-7)
    shape(g, "Battery", 139, top + 17.5, 17, 9, hexc("#caeea7", 0), hexc("#caeea7"), 1, (2, 2, 2, 2), layer=-7)
    shape(g, "Battery level", 137.5, top + 17.5, 11, 5, hexc("#caeea7"), r=(1, 1, 1, 1), layer=-7)
    shape(g, "Battery tip", 149, top + 17.5, 2, 3, hexc("#caeea7"), layer=-7)
    # nav bar: LB Select ◇ RB Back / Close
    shape(g, "Nav bar", 0, bot - 17.5, W - 6, 35, hexc("#10190d", 0.94), r=(0, 0, 5, 5), layer=-8)
    shape(g, "Nav bar line", 0, bot - 35, W - 6, 1, c((184, 237, 114), 0.35), layer=-8)
    icon(g, "LB icon", -141, bot - 17.5, 19, "LB", layer=-7)
    text(g, "Select", -128, bot - 17.5, "Select", MONO, 13, hexc("#efffdb"), layer=-7)
    shape(g, "Diamond", 0, bot - 17.5, 6, 6, hexc("#bce889", 0), hexc("#bce889"), 1, rot=45, layer=-7)
    text(g, "Back", 146, bot - 17.5, right_label, MONO, 13, hexc("#efffdb"), align=2, layer=-7)
    icon(g, "RB icon", 146 - len(right_label) * 8.1 - 12, bot - 17.5, 19, "RB", layer=-7)
    return top + 35, bot - 35          # the content area between the bars

def walkie_compact_home():
    g = "Phone/Compact/Walkie Talkie"
    y0, y1 = compact_chrome(g, "Walkie Talkie", "walkie-talkie", "Close")
    # the channel boxes: a grid of the mod's list walkie.home (label, .icon, .desc), the large app's rounded boxes
    gg = g + "/Channels"
    x0, cw, ch, gap = -151.5, 303, 54, 4
    top = y0 + 6
    cy = top + ch / 2
    shape(gg, "Box", 0, cy, cw, ch, hexc("#151e10"), hexc("#79934f"), 1, (4, 4, 4, 4))
    shape(gg, "Box (selected)", 0, cy, cw, ch, hexc("#34451f"), hexc("#dfff8b"), 1.5, (4, 4, 4, 4), selonly=1)
    shape(gg, "Icon square", x0 + 8 + 16, cy, 32, 32, c((0, 0, 0), 0.3), r=(4, 4, 4, 4))
    icon(gg, "Icon", x0 + 8 + 16, cy, 20, "waves", role="icon")
    text(gg, "Name", x0 + 48, cy - 7, "{item}", SANS_B, 14, TXT, role="label")
    text(gg, "Description", x0 + 48, cy + 9, "{item.desc}", SANS_M, 10, SUB)
    icon(gg, "Chevron", x0 + cw - 12, cy, 12, "chevron")
    grid(gg, "list:walkie.home", 1, 4, cw, 4 * ch + 3 * gap, x0, top, cw, ch, spy=gap)
    # hint: Hold [D-pad Up] expand
    hy = y1 - 15
    shape(g, "Hint box", 0, hy, 112, 19, hexc("#081005", 0.7), c((62, 80, 48), 0.8), 1, (6, 6, 6, 6), layer=-6)
    text(g, "Hint hold", -33, hy, "Hold", SANS_M, 10, SUB, align=2, layer=-5)
    icon(g, "Hint icon", -20, hy, 15, "DPadUp", layer=-5)
    text(g, "Hint expand", -10, hy, "expand", SANS_M, 10, SUB, layer=-5)
    page(g, (321, 428), SPOT_COMPACT, "phone.compact.box", "Walkie Talkie")

def walkie_compact_channel():
    """A channel: info line + players (mic, name, distance / volume / state) in the see-through box, Mute / Leave under it."""
    g = "Phone/Compact/Walkie Talkie channel"
    y0, y1 = compact_chrome(g, "{walkie.channel}", "walkie-talkie", "Back")
    gg = g + "/Players"
    x0, w, rh = -151.5, 303, 32
    info_y = y0 + 6 + 11
    rows = 6
    box_h = 22 + rows * rh
    shape(g, "List box", 0, y0 + 6 + box_h / 2, w, box_h, hexc("#081005", 0.7), c((62, 80, 48), 0.8), 1, (6, 6, 6, 6), layer=-6)
    text(g, "Info", x0 + 10, info_y, "{walkie.info}", MONO, 10, SUB, layer=-5)
    shape(g, "Info line", 0, y0 + 6 + 22, w, 1, hexc("#2b3624"), layer=-5)
    top = y0 + 6 + 22
    cy = top + rh / 2
    shape(gg, "Row (selected)", 0, cy, w - 2, rh - 1, hexc("#34451f"), hexc("#dfff8b"), 1, selonly=1)
    shape(gg, "Row line", 0, top + rh - 0.5, w - 2, 1, hexc("#2b3624"))
    icon(gg, "Mic", x0 + 18, cy, 14, "mic", role="icon")
    text(gg, "Name", x0 + 34, cy, "{item}", SANS_B, 13, TXT, role="label")
    text(gg, "Detail", x0 + w - 10, cy, "{item.detail}", MONO, 11, SUB, align=2)
    grid(gg, "list:walkie.players", 1, rows, w, rows * rh, x0, top, w, rh)
    # Mute / Leave: a grid of the mod's list walkie.buttons (label, .red; its pick and .action do the rest), reached by
    # going down from the last player
    by = y0 + 6 + box_h + 4 + 13
    gb = g + "/Buttons"
    bx = x0 + 6 + 38
    shape(gb, "Button", bx, by, 76, 26, hexc("#151e10"), hexc("#79934f"), 1, (4, 4, 4, 4), showif="!item.red")
    shape(gb, "Button red", bx, by, 76, 26, hexc("#1e1310"), hexc("#9c5a52"), 1, (4, 4, 4, 4), showif="item.red")
    shape(gb, "Button (selected)", bx, by, 76, 26, hexc("#34451f"), hexc("#dfff8b"), 1.5, (4, 4, 4, 4), selonly=1, showif="!item.red")
    shape(gb, "Button red (selected)", bx, by, 76, 26, hexc("#4a1f1a"), hexc("#ff8a80"), 1.5, (4, 4, 4, 4), selonly=1, showif="item.red")
    text(gb, "Label", bx, by, "{item}", SANS_B, 12, TXT, align=1, role="label", showif="!item.red")
    text(gb, "Label red", bx, by, "{item}", SANS_B, 12, hexc("#ffaaa2"), align=1, showif="item.red")
    grid(gb, "list:walkie.buttons", 2, 1, 164, 30, x0 + 6, by - 15, 82, 30)
    page(g, (321, 428), SPOT_COMPACT, "phone.compact.box", "{walkie.channel}")

def mini_main_menu():
    """The mini phone's main menu: 3 x 2 app tiles (the mod's list phone.apps: label, .icon), status bar, nav bar."""
    g = "Phone/Mini/Main menu"
    W, H = 428, 321
    shape(g, "Case", 0, 0, W, H, hexc("#111411"), hexc("#111311"), 1, (8, 8, 8, 8), layer=-10)
    shape(g, "Wallpaper", 0, 0, W - 6, H - 6, hexc("#26361c"), r=(5, 5, 5, 5), layer=-9)
    top, bot = -H / 2 + 3, H / 2 - 3
    shape(g, "Status bar", 0, top + 15, W - 6, 30, hexc("#10190d", 0.91), r=(5, 5, 0, 0), layer=-8)
    shape(g, "Status bar line", 0, top + 30, W - 6, 1, c((184, 237, 114), 0.35), layer=-8)
    for i, hgt in enumerate((4, 6, 9, 12)):
        shape(g, f"Signal {i + 1}", -200 + i * 5, top + 21 - hgt / 2, 3, hgt, c((199, 251, 134)), layer=-7)
    text(g, "Carrier", -176, top + 15, "BAYVIEW", MONO, 12, hexc("#efffdb"), layer=-7)
    icon(g, "Title icon", -40, top + 15, 13, "grid", layer=-7)
    text(g, "Title", -30, top + 15, "Main Menu", MONO, 12, hexc("#efffdb"), layer=-7)
    shape(g, "Battery", 192, top + 15, 17, 9, hexc("#caeea7", 0), hexc("#caeea7"), 1, (2, 2, 2, 2), layer=-7)
    shape(g, "Battery level", 190.5, top + 15, 11, 5, hexc("#caeea7"), r=(1, 1, 1, 1), layer=-7)
    text(g, "Heading", -186, top + 44, "MAIN MENU", MONO, 11, hexc("#d8ff8b"), layer=-7)
    text(g, "Page", 186, top + 44, "PAGE {phone.menu.page}", MONO, 11, hexc("#d8ff8b"), align=2, layer=-7)
    nb = 54   # the mini nav bar: 17% of the screen
    shape(g, "Nav bar", 0, bot - nb / 2, W - 6, nb, hexc("#10190d", 0.94), r=(0, 0, 5, 5), layer=-8)
    shape(g, "Nav bar line", 0, bot - nb, W - 6, 1, c((184, 237, 114), 0.35), layer=-8)
    icon(g, "LB icon", -192, bot - nb / 2, 22, "LB", layer=-7)
    text(g, "Select", -176, bot - nb / 2, "Select", MONO, 14, hexc("#efffdb"), layer=-7)
    shape(g, "Diamond", 0, bot - nb / 2, 7, 7, hexc("#bce889", 0), hexc("#bce889"), 1, rot=45, layer=-7)
    text(g, "Home", 196, bot - nb / 2, "Home", MONO, 14, hexc("#efffdb"), align=2, layer=-7)
    icon(g, "RB icon", 196 - 4 * 8.6 - 14, bot - nb / 2, 22, "RB", layer=-7)
    gg = g + "/Apps"
    x0, gw, gap = -186, 360, 6
    cw = (gw - 2 * gap) / 3; ch = 76
    top_g = top + 58
    cx, cy = x0 + cw / 2, top_g + ch / 2
    shape(gg, "Tile", cx, cy, cw, ch, hexc("#151e10"), hexc("#79934f"), 1, (4, 4, 4, 4))
    shape(gg, "Tile (selected)", cx, cy, cw, ch, hexc("#cdfa73"), hexc("#e3ff9c"), 1, (4, 4, 4, 4), selonly=1)
    icon(gg, "Icon", cx, cy - 10, 26, "inbox", role="icon")
    icon(gg, "Icon (selected)", cx, cy - 10, 26, "inbox", c((35, 55, 13)), role="icon", selonly=1)
    text(gg, "Name", cx, cy + 20, "{item}", SANS_B, 13, TXT, align=1, role="label")
    OUT.append("\n".join(["", "[widget]", f"group={gg}", "type=grid", "bind=list:phone.apps",
                          f"grid=3 2 {gw:g} {2 * ch + gap:g} {x0:g} {top_g:g} {cw:g} {ch:g} 1 0 0 0 {gap:g} {gap:g} 0 0", "num=0 1 0.05 0"]))
    page(g, (428, 321), SPOT_MINI, "phone.mini.box", "Main Menu", sel=c((35, 55, 13)))

walkie_compact_home()
walkie_compact_channel()
mini_main_menu()
out = sys.argv[1] if len(sys.argv) > 1 else "phone_layout.txt"
with open(out, "w") as f:
    f.write("# NFSU2 overlay (UI editor): one layout per game mode\nshow=1\nmenufade=0\n" + "\n".join(OUT) + "\n")
print(out)
