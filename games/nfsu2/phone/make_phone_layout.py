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

def titled(g, title, art, y, px, size, gap=5, color=None, iconcol=None):
    """A screen's title: icon + text, together in the middle (the icon goes by the text's width as it is now)."""
    text(g, "Title", (size + gap) / 2, y, title, MONO, px, color or hexc("#efffdb"), align=1, layer=-7)
    icon(g, "Title icon", 0, y, size, art, iconcol or hexc("#cef687"), layer=-7, attach=f"2 {gap:g};Title")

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

IT = {"slant": 0.2}   # the prototype's italics
SANS_B, SANS_M, MONO = "SpaceGrotesk-Bold", "SpaceGrotesk-Medium", "IBMPlexMono-SemiBold"
TXT, SUB = hexc("#edffda"), hexc("#bfd0ac")

def compact_chrome(g, title, title_icon, right_label, left_label="Select", icon_color=None):
    """The compact panel's frame, wallpaper, status bar and nav bar (321 x 428, centred)."""
    W, H = 321, 428
    shape(g, "Case", 0, 0, W, H, hexc("#111411"), hexc("#111311"), 1, (8, 8, 8, 8), layer=-10)
    shape(g, "Wallpaper", 0, 0, W - 6, H - 6, hexc("#26361c"), r=(5, 5, 5, 5), layer=-9)
    top, bot = -H / 2 + 3, H / 2 - 3
    # status bar: signal, icon + title, the walkie talkie (in a channel), battery
    shape(g, "Status bar", 0, top + 18, W - 6, 36, hexc("#10190d", 0.91), r=(5, 5, 0, 0), layer=-8)
    shape(g, "Status bar line", 0, top + 36, W - 6, 1, c((184, 237, 114), 0.35), layer=-8)
    for i, hgt in enumerate((4, 6, 9, 12)):
        shape(g, f"Signal {i + 1}", -145 + i * 5, top + 24 - hgt / 2, 3, hgt, c((199, 251, 134)), layer=-7)
    titled(g, title, title_icon, top + 18, 12, 14, 4, iconcol=icon_color)
    icon(g, "On air", 118.5, top + 18, 14, "walkie-talkie", hexc("#d3ff67"), layer=-7, showif="walkie.connected")
    shape(g, "Battery", 138, top + 18, 17, 9, hexc("#caeea7", 0), hexc("#caeea7"), 1, (2, 2, 2, 2), layer=-7)
    shape(g, "Battery level", 136.7, top + 18, 10.4, 5, hexc("#caeea7"), r=(1, 1, 1, 1), layer=-7)
    shape(g, "Battery tip", 148, top + 18, 2, 3, hexc("#caeea7"), layer=-7)
    # nav bar: LB Select ◇ RB Back / Close
    shape(g, "Nav bar", 0, bot - 17.5, W - 6, 35, hexc("#10190d", 0.94), r=(0, 0, 5, 5), layer=-8)
    shape(g, "Nav bar line", 0, bot - 35, W - 6, 1, c((184, 237, 114), 0.35), layer=-8)
    icon(g, "LB icon", -137.75, bot - 17.5, 17.5, "LB", layer=-7)
    text(g, "Select", -124, bot - 17.5, left_label, MONO, 12.9, hexc("#efffdb"), layer=-7)
    shape(g, "Diamond", 0, bot - 17.5, 6, 6, hexc("#bce889", 0), hexc("#bce889"), 1, rot=45, layer=-7)
    text(g, "Back", 146.5, bot - 17.5, right_label, MONO, 12.9, hexc("#efffdb"), align=2, layer=-7)
    icon(g, "RB icon", 90, bot - 17.5, 17.5, "RB", layer=-7, attach="2 5;Back")
    return top + 36, bot - 35          # the content area between the bars

def expand_hint(g, y1):
    """Hold [D-pad Up] expand (the compact walkie talkie's pages)."""
    hy = y1 - 14.5
    shape(g, "Hint box", 0, hy, 97, 21, hexc("#081005", 0.7), c((62, 80, 48), 0.8), 1, (6, 6, 6, 6), layer=-6)
    icon(g, "Hint icon", -6, hy, 13.5, "DPadUp", layer=-5)
    text(g, "Hint hold", -20, hy, "Hold", SANS_M, 10, SUB, align=2, layer=-5, attach="2 3;Hint icon")
    text(g, "Hint expand", 6, hy, "expand", SANS_M, 10, SUB, layer=-5, attach="1 3;Hint icon")

def walkie_rows(gg, x0, cw, ch, cy, k, sq, art, nx, npx, dpx, chev):
    """The Walkie Talkie's rows (walkie.home): "On air: <channel>" while in one (.onair), then the channels (ON: in it)."""
    shape(gg, "Box", x0 + cw / 2, cy, cw, ch, hexc("#151e10"), hexc("#79934f"), 1, (4, 4, 4, 4))
    shape(gg, "Box (selected)", x0 + cw / 2, cy, cw, ch, hexc("#34451f"), hexc("#dfff8b"), 1.5, (4, 4, 4, 4), selonly=1)
    shape(gg, "On air glow", x0 + 13 * k, cy, 12 * k, 12 * k, hexc("#d3ff67", 0.2), r=(6 * k,) * 4, showif="item.onair")
    shape(gg, "On air dot", x0 + 13 * k, cy, 8 * k, 8 * k, hexc("#d3ff67"), r=(4 * k,) * 4, showif="item.onair")
    text(gg, "On air text", x0 + 25 * k, cy, "{item}", SANS_B, 14.3 if k > 1 else 14, TXT, showif="item.onair")
    ix = x0 + (9 + sq / 2) * (1.1 if k > 1 else 1)
    shape(gg, "Icon square", ix, cy, sq, sq, c((0, 0, 0), 0.3), r=(4, 4, 4, 4), showif="!item.onair")
    icon(gg, "Icon", ix, cy, art, "waves", hexc("#d3ff67"), role="icon", showif="!item.onair")
    text(gg, "Name", nx, cy - ch * 0.16, "{item}", SANS_B, npx, TXT, role="label", showif="!item.onair")
    text(gg, "On", nx + 90, cy - ch * 0.16, "ON", MONO, npx * 0.8, hexc("#d3ff67"), showif="item.on", attach="1 7;Name")
    text(gg, "Description", nx, cy + ch * 0.2, "{item.desc}", SANS_M, dpx, SUB, showif="!item.onair")
    icon(gg, "Chevron", x0 + cw - 9 * k - chev / 2, cy, chev, "chevron", hexc("#c4f677"))

def walkie_compact_home():
    g = "Phone/Compact/Walkie Talkie"
    y0, y1 = compact_chrome(g, "Walkie Talkie", "walkie-talkie", "Close")
    gg = g + "/Channels"
    x0, cw, ch, gap = -150.5, 301, 54, 4
    top = y0 + 6
    walkie_rows(gg, x0, cw, ch, top + ch / 2, 1, 32, 20, x0 + 49, 14, 10, 12)
    grid(gg, "list:walkie.home", 1, 4, cw, 4 * ch + 3 * gap, x0, top, cw, ch, spy=gap)
    expand_hint(g, y1)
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
    icon(gg, "Mic", x0 + 18, cy, 14, "mic", hexc("#6f8a4f"), role="icon", showif="!item.far")
    icon(gg, "Mic far", x0 + 18, cy, 14, "mic", hexc("#6f8a4f", 0.45), role="icon", showif="item.far")
    text(gg, "Name", x0 + 33, cy, "{item}", SANS_M, 13, TXT, role="label", showif="!item.far", unselonly=1, **IT)
    text(gg, "Name (selected)", x0 + 33, cy, "{item}", SANS_B, 13, hexc("#e1ffa4"), selonly=1, **IT)
    text(gg, "Name far", x0 + 33, cy, "{item}", SANS_M, 13, hexc("#edffda", 0.45), showif="item.far", unselonly=1, **IT)
    text(gg, "Detail", x0 + w - 10, cy, "{item.detail}", MONO, 11, SUB, align=2, showif="!item.far")
    text(gg, "Detail far", x0 + w - 10, cy, "{item.detail}", MONO, 11, hexc("#bfd0ac", 0.45), align=2, showif="item.far")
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
    text(gb, "Label", bx + 8, by, "{item}", SANS_B, 12, TXT, align=1, role="label", showif="!item.red")
    icon(gb, "Mute icon", bx - 18, by, 12, "mic", TXT, showif="!item.red", attach="2 4;Label")
    text(gb, "Label red", bx, by, "{item}", SANS_B, 12, hexc("#ffaaa2"), align=1, showif="item.red")
    grid(gb, "list:walkie.buttons", 2, 1, 164, 30, x0 + 6, by - 15, 82, 30)
    expand_hint(g, y1)
    page(g, (321, 428), SPOT_COMPACT, "phone.compact.box", "{walkie.channel}")

def LX(x): return x - 214
def LY(y): return y - 160.5
def status_bar(g, title, title_icon, hint=False, inset=0, fill=None):
    """The mini / large screen's status bar: signal, BAYVIEW, icon + title in the middle, HOLD [D-pad Up] COMPACT, the
    walkie talkie (in a channel), battery."""
    y = LY(22.9)
    shape(g, "Status bar", 0, LY(inset + (45.4 - inset) / 2), 428 - 2 * inset, 45.4 - inset, fill or hexc("#121c0e"), r=(4, 4, 0, 0), layer=-8)
    shape(g, "Status bar line", 0, LY(45.4), 428 - 2 * inset, 1, c((184, 237, 114), 0.35), layer=-8)
    for i, hgt in enumerate((4.1, 6.1, 9.2, 12.2)):
        shape(g, f"Signal {i + 1}", LX(19.7 + i * 5.07), LY(29 - hgt / 2), 3.1, hgt, c((199, 251, 134)), layer=-7)
    text(g, "Carrier", LX(41.5), y, "BAYVIEW", MONO, 12.3, hexc("#efffdb"), layer=-7)
    titled(g, title, title_icon, y, 12.3, 14.3)
    if hint:
        hc = c((202, 238, 167), 0.5)
        icon(g, "Hint icon", LX(327.1), y, 11.4, "DPadUp", c((255, 255, 255), 0.6), layer=-7)
        text(g, "Hint hold", LX(318), y, "HOLD", MONO, 7.2, hc, align=2, layer=-7, attach="2 3;Hint icon")
        text(g, "Hint compact", LX(336), y, "COMPACT", MONO, 7.2, hc, layer=-7, attach="1 3;Hint icon")
    icon(g, "On air", LX(381.4), y, 14.3, "walkie-talkie", hexc("#d3ff67"), layer=-7, showif="walkie.connected")
    shape(g, "Battery", LX(401.2), y, 17.3, 9.2, hexc("#caeea7", 0), hexc("#caeea7"), 1, (2, 2, 2, 2), layer=-7)
    shape(g, "Battery level", LX(400), y, 10.6, 5.1, hexc("#caeea7"), r=(1, 1, 1, 1), layer=-7)
    shape(g, "Battery tip", LX(411.2), y, 1.8, 3.4, hexc("#caeea7"), layer=-7)

def mini_nav(g, left_label, right_label):
    y = LY(293)
    shape(g, "Nav bar", 0, y, 422, 54, hexc("#10190d", 0.94), r=(0, 0, 5, 5), layer=-8)
    shape(g, "Nav bar line", 0, LY(266), 422, 1, c((184, 237, 114), 0.35), layer=-8)
    icon(g, "LB icon", LX(21.4), y, 19.3, "LB", layer=-7)
    text(g, "Left", LX(37), y, left_label, MONO, 14.3, hexc("#efffdb"), layer=-7)
    shape(g, "Diamond", 0, y, 6.5, 6.5, hexc("#bce889", 0), hexc("#bce889"), 1, rot=45, layer=-7)
    text(g, "Right", LX(416.3), y, right_label, MONO, 14.3, hexc("#efffdb"), align=2, layer=-7)
    icon(g, "RB icon", LX(366), y, 19.3, "RB", layer=-7, attach="2 6;Right")

def mini_chrome(g, title, title_icon, left_label, right_label):
    """The mini phone's frame (428 x 321): case, wallpaper, status bar, LB / RB nav bar."""
    W, H = 428, 321
    shape(g, "Case", 0, 0, W, H, hexc("#111411"), hexc("#111311"), 1, (8, 8, 8, 8), layer=-10)
    shape(g, "Wallpaper", 0, 0, W - 6, H - 6, hexc("#26361c"), r=(5, 5, 5, 5), layer=-9)
    status_bar(g, title, title_icon, inset=3, fill=hexc("#10190d", 0.91))
    mini_nav(g, left_label, right_label)
    return LY(45.4), LY(266)

def mini_main_menu():
    """The mini phone's main menu: pages of 3 x 2 app tiles (the mod's list phone.apps: label, .icon); Left / Right past
    the edge turns the page, a free place shows its outline."""
    g = "Phone/Mini/Main menu"
    mini_chrome(g, "Main Menu", "grid", "Select", "Home")
    text(g, "Heading", LX(31.6), LY(60.3), "MAIN MENU", MONO, 12.2, hexc("#efffdb"), layer=-7)
    text(g, "Page", LX(396.4), LY(60.3), "PAGE {menu.page}/{menu.pages}", MONO, 12.2, hexc("#efffdb"), align=2, layer=-7)
    for side, x, art in (("prev", 12, "chevron-left"), ("next", 416, "chevron")):
        shape(g, f"Page {side} box", LX(x), LY(165.5), 15, 28, hexc("#151e10"), hexc("#93af67"), 1, (4, 4, 4, 4), layer=-7, showif=f"menu.page{side}")
        icon(g, f"Page {side}", LX(x), LY(165.5), 10, art, hexc("#edffda"), layer=-6, showif=f"menu.page{side}")
    gg = g + "/Apps"
    x0, gw, gap, ch = LX(31.6), 364.8, 4.05, 89.7
    cw = (gw - 2 * gap) / 3
    top = LY(73.7)
    cx, cy = x0 + cw / 2, top + ch / 2
    r5 = (5, 5, 5, 5)
    shape(gg, "Free place", cx, cy, cw, ch, hexc("#161f11", 0.4), hexc("#93af67", 0.35), 1, r5, role="empty")
    shape(gg, "Tile", cx, cy, cw, ch, hexc("#161f11", 0.91), hexc("#93af67"), 1, r5)
    shape(gg, "Tile (selected)", cx, cy, cw, ch, hexc("#c4ef61"), hexc("#ecffa1"), 1, r5, selonly=1,
          fillgrad=f"1 90 0;0 {hexc('#dfff82')};1 {hexc('#a8de40')}")
    icon(gg, "Icon", cx, top + 37.8, 29.6, "inbox", hexc("#c4f677"), role="icon", unselonly=1)
    icon(gg, "Icon (selected)", cx, top + 37.8, 29.6, "inbox", c((35, 55, 13)), role="icon", selonly=1)
    text(gg, "Name", cx, top + 60, "{item}", SANS_B, 14.3, hexc("#f0ffdc"), align=1, role="label")
    OUT.append("\n".join(["", "[widget]", f"group={gg}", "type=grid", "bind=list:phone.apps",
                          f"grid=3 2 {gw:g} {2 * ch + gap:g} {x0:g} {top:g} {cw:g} {ch:g} 1 0 0 0 {gap:g} {gap:g} 0 0", "gpages=1", "num=0 1 0.05 0"]))
    page(g, (428, 321), SPOT_MINI, "phone.mini.box", "Main Menu", sel=c((27, 41, 13)))

# ---- the large screen (428 x 321, framed into SPOT_LARGE): measured from the prototype's gameplay preview (1600 x 1200
# on a 2560 x 1440 screen); X / Y below are the prototype's pixels from the screen's top left
BG_L = hexc("#162211")
def large_chrome(g, title, title_icon, right_label="Back", hint=False, nav=True, left="Select"):
    """The large app screen: case, status bar, A / B nav bar."""
    W, H = 428, 321
    shape(g, "Case", 0, 0, W + 6, H + 6, hexc("#0e100d"), hexc("#2e3a26"), 1, (8, 8, 8, 8), layer=-10)
    shape(g, "Screen", 0, 0, W, H, BG_L, r=(4, 4, 4, 4), layer=-9)
    status_bar(g, title, title_icon, hint)
    if nav: large_nav_ab(g, left, right_label)

RX, RW = LX(18.1), 391.9            # the large screens' rows: their left edge, width
R4 = (4, 4, 4, 4)
def person_row(gg, top, tag_dark, tag_col, right="{item.dist}"):
    """A row of the Players / Party lists: blip, name, its tag right after it (.tag: in a box while .ours / the leader,
    plain while .theirs), what they're doing, and something on the right."""
    rh = 26.1
    cy = top + rh / 2
    shape(gg, "Row", RX + RW / 2, cy, RW, rh, hexc("#151e10"), hexc("#3e5030"), 1.25, R4)
    shape(gg, "Row (selected)", RX + RW / 2, cy, RW, rh, hexc("#34451f"), hexc("#dfff8b"), 1.5, R4, selonly=1)
    icon(gg, "Blip", LX(29.7), cy, 8.2, "dot", "1 1 1 1", role="icon")
    text(gg, "Name", LX(40.3), cy, "{item}", SANS_B, 11.4, TXT, role="label")
    shape(gg, "Tag box", LX(100), cy, 30, 11.2, tag_col, r=R4, showif="item.boxed", attach="1 5;Name", fit="4;Tag")
    text(gg, "Tag", LX(100), cy, "{item.tag}", MONO, 8.2, tag_dark, showif="item.boxed", attach="1 9;Name")
    text(gg, "Their tag", LX(100), cy, "{item.tag}", MONO, 8.2, SUB, showif="item.theirs", attach="1 5;Name")
    text(gg, "Status", LX(140), cy, "{item.status}", SANS_M, 9.9, SUB, showif="!item.tag", attach="1 6.6;Name")
    text(gg, "Status (boxed)", LX(140), cy, "{item.status}", SANS_M, 9.9, SUB, showif="item.boxed", attach="1 6.6;Tag box")
    text(gg, "Status (theirs)", LX(140), cy, "{item.status}", SANS_M, 9.9, SUB, showif="item.theirs", attach="1 6.6;Their tag")
    text(gg, "Right", RX + RW - 7.5, cy, right, MONO, 9.8, SUB, align=2)

def person_grid(gg, bind, top, bottom):
    rh, gap = 26.1, 3.25
    rows = int((bottom - top + gap) // (rh + gap))
    grid(gg, bind, 1, rows, RW, rows * rh + (rows - 1) * gap, RX, top, RW, rh, spy=gap)

def banner(g, name, sub):
    by = LY(54.2 + 39.7 / 2)
    shape(g, "Banner", RX + RW / 2, by, RW, 39.7, hexc("#1b2614"), hexc("#627b45"), 1.25, R4, layer=-6)
    text(g, "Banner name", LX(25.6), LY(68), name, SANS_B, 11.4, hexc("#d8ff8b"), layer=-5, **IT)
    text(g, "Banner sub", LX(25.6), LY(82), sub, SANS_M, 9.8, SUB, layer=-5)

def buttons(gb, bind, cols, top, h, w=RW, x=RX, gap=4.8, rows=1, px=11.4):
    """A grid of the prototype's buttons: icon + label in the middle (.look = icon), see-through while it can't be used
    (.look = off), a label alone (plain) or in red (red)."""
    bw = (w - (cols - 1) * gap) / cols
    cx, cy = x + bw / 2, top + h / 2
    shape(gb, "Button", cx, cy, bw, h, hexc("#151e10"), hexc("#79934f"), 1.25, R4)
    shape(gb, "Button (selected)", cx, cy, bw, h, hexc("#34451f"), hexc("#dfff8b"), 1.5, R4, selonly=1)
    for look, a, art in (("icon", 1.0, True), ("off", 0.4, True), ("plain", 1.0, False), ("red", 1.0, False)):
        lab = f"Label ({look})"
        text(gb, lab, cx + (9.5 if art else 0), cy, "{item}", SANS_B, px, hexc("#ffaaa2") if look == "red" else hexc("#edffda", a), align=1, showif=f"item.look={look}")
        if art: icon(gb, f"Icon ({look})", cx - 40, cy, 13, "plus", hexc("#d3ff67", a), role="icon", showif=f"item.look={look}", attach=f"2 6;{lab}")
    grid(gb, bind, cols, rows, w, rows * h + (rows - 1) * gap, x, top, bw, h, spy=gap)
    OUT[-1] = OUT[-1].replace(f"1 0 0 0 0 {gap:g} 0 0", f"1 0 0 0 {gap:g} {gap:g} 0 0")

def party_large():
    """Party (large): the banner (name · members / 6, who leads; the Living mod's party.banner / .sub), the members
    (party.rows; A opens a member's page), the buttons (party.buttons) and the last result (party.note)."""
    g = "Phone/Large/Party"
    large_chrome(g, "Party", "party")
    banner(g, "{party.banner}", "{party.sub}")
    gg = g + "/Members"
    top = LY(98.8)
    person_row(gg, top, hexc("#1b290d"), hexc("#d3ff67"))
    person_grid(gg, "list:party.rows", top, LY(243))
    text(g, "Note", RX, LY(244.5), "{party.note}", MONO, 9, SUB, layer=-5)
    buttons(g + "/Buttons", "list:party.buttons", 2, LY(253.5), 35.9)
    page(g, (428, 321), SPOT_LARGE, "phone.large.box", "Party")

def party_invite_large():
    """Invite players (large): the session's players who aren't in your party (party.inv: blip, name, another party's
    name, what they're doing; Invite / Invited... / In a party / Full); A invites (party.inv.pick)."""
    g = "Phone/Large/Party invite"
    large_chrome(g, "Invite players", "party")
    text(g, "What", RX, LY(60.3), "{party.inv.title}", SANS_M, 9.8, SUB, layer=-5)
    text(g, "Empty", 0, LY(160), "{party.inv.empty}", SANS_M, 11.2, SUB, align=1, layer=-5)
    gg = g + "/List"
    top = LY(71.3)
    person_row(gg, top, hexc("#0d1a1d"), hexc("#5ad8e6"), "{item.state}")
    person_grid(gg, "list:party.inv", top, LY(278))
    text(g, "Note", RX, LY(287), "{party.note}", MONO, 9, SUB, layer=-5)
    page(g, (428, 321), SPOT_LARGE, "phone.large.box", "Invite players")

def invite_mini():
    """A party invite (mini pop-up, 6 s; UniPad opens it), as the prototype's invite: which party, from whom, the time
    left, and what holding Left / Right does, filling as it's held. (LB still opens the Inbox, RB puts it off.)"""
    g = "Phone/Mini/Invite"
    shape(g, "Case", 0, 0, 428, 321, hexc("#111411"), hexc("#111311"), 1, (8, 8, 8, 8), layer=-10)
    shape(g, "Screen", 0, 0, 422, 315, hexc("#0e1510"), hexc("#3e5030", 0.6), 1, (5, 5, 5, 5), layer=-9)
    x0, w = LX(22.3), 383.4
    text(g, "Heading", x0, LY(27), "PARTY INVITE", MONO, 12.2, hexc("#5ad8e6"), layer=-5)
    text(g, "Name", x0, LY(53), "{party.popup.name}", SANS_B, 20.4, hexc("#e1ffa4"), layer=-5, **IT)
    text(g, "From", x0, LY(77), "From {party.popup.from}", SANS_M, 14.3, SUB, layer=-5)
    shape(g, "Time track", 0, LY(98.5), w, 6, hexc("#2b3624"), r=(3, 3, 3, 3), layer=-6)
    shape(g, "Time left", 0, LY(98.5), w, 6, hexc("#5ad8e6"), r=(3, 3, 3, 3), layer=-5, bind="party.popup.fill", bindkind=1, bindrange="0 1")
    bw, y = 187.6, LY(278.5)
    for side, bx, off, col, word in (("Left", LX(116.1), -15.4, "#d3ff67", "to accept"), ("Right", LX(311.9), -17.4, "#ffaaa2", "to decline")):
        shape(g, f"{side} fill", bx, y, bw, 48.9, hexc(col, 0.28), r=R4, layer=-6, bind=f"party.popup.hold{side.lower()}", bindkind=1, bindrange="0 1")
        shape(g, f"{side} button", bx, y, bw, 48.9, hexc(col, 0), hexc(col), 1, R4, layer=-5)
        icon(g, f"{side} icon", bx + off, y, 19.3, f"DPad{side}", layer=-4)
        text(g, f"{side} hold", bx - 40, y, "Hold", SANS_B, 14.3, hexc(col), align=2, layer=-4, attach=f"2 5;{side} icon")
        text(g, f"{side} what", bx, y, word, SANS_B, 14.3, hexc(col), layer=-4, attach=f"1 5;{side} icon")
    page(g, (428, 321), SPOT_MINI, "phone.mini.box", "Party invite")

def walkie_large_home():
    g = "Phone/Large/Walkie Talkie"
    large_chrome(g, "Walkie Talkie", "walkie-talkie", hint=True)
    gg = g + "/Channels"
    ch, pitch = 49.4, 55.5
    top = LY(54.2)
    walkie_rows(gg, RX, RW, ch, top + ch / 2, 1.02, 35.9, 22.4, LX(72.9), 15.7, 13.4, 15.7)
    grid(gg, "list:walkie.home", 1, 4, RW, 3 * pitch + ch, RX, top, RW, ch, spy=pitch - ch)
    page(g, (428, 321), SPOT_LARGE, "phone.large.box", "Walkie Talkie")

def walkie_large_channel():
    """A channel, large: title, info line, You, the players (mic, name, distance, volume bar / state), Mute / Leave, tip."""
    g = "Phone/Large/Walkie Talkie channel"
    large_chrome(g, "{walkie.channel}", "walkie-talkie", hint=True)
    W = 428
    line = hexc("#2b3624")
    text(g, "Channel", LX(18.5), LY(57.3), "{walkie.channel}", SANS_B, 11.4, hexc("#d8ff8b"), layer=-5, **IT)
    shape(g, "Channel line", 0, LY(69), W, 1, line, layer=-5)
    text(g, "Info", LX(18.5), LY(78.4), "{walkie.info.large}", MONO, 9, SUB, layer=-5)
    shape(g, "Info line", 0, LY(88), W, 1, line, layer=-5)
    rh = 19.4
    def cols(gr, cy, layer=0):
        shape(gr, "Column line 1", LX(246.5), cy, 1, rh * 0.7, line, layer=layer)
        shape(gr, "Column line 2", LX(339.5), cy, 1, rh * 0.7, line, layer=layer)
    # You (not a list item: it can't be picked)
    yc = LY(88 + rh / 2)
    icon(g, "You mic", LX(23.5), yc, 11, "mic", hexc("#6f8a4f"), layer=-5)
    text(g, "You", LX(36.4), yc, "You", SANS_B, 9.8, hexc("#e1ffa4"), layer=-5, **IT)
    text(g, "You dash", LX(254), yc, "-", MONO, 9, SUB, layer=-5)
    text(g, "You listen", LX(409.5), yc, "LISTEN", MONO, 8.9, hexc("#9fbd73"), align=2, layer=-5, showif="!walkie.muted")
    text(g, "You muted", LX(409.5), yc, "MUTED", MONO, 8.9, hexc("#ffaaa2"), align=2, layer=-5, showif="walkie.muted")
    cols(g, yc, -5)
    shape(g, "You line", 0, LY(88 + rh), W, 1, line, layer=-5)
    # the players: the mod's list walkie.players (name, .dist, .bar1-.bar10 or .state, .far)
    gg = g + "/Players"
    top = LY(88 + rh)
    rows = 6
    cy = top + rh / 2
    shape(gg, "Row (selected)", 0, cy, W + 2, rh - 1, hexc("#34451f"), hexc("#dfff8b"), 1, selonly=1)
    shape(gg, "Row line", 0, top + rh - 0.5, W, 1, line)
    icon(gg, "Mic", LX(23.5), cy, 11, "mic", hexc("#6f8a4f"), role="icon")
    text(gg, "Name", LX(36.4), cy, "{item}", SANS_M, 9.8, hexc("#edf4e2"), role="label", showif="!item.far", unselonly=1, **IT)
    text(gg, "Name far", LX(36.4), cy, "{item}", SANS_M, 9.8, c((237, 255, 218), 0.5), showif="item.far", unselonly=1, **IT)
    text(gg, "Name (selected)", LX(36.4), cy, "{item}", SANS_B, 9.8, hexc("#e1ffa4"), selonly=1, layer=1, **IT)
    cols(gg, cy)
    text(gg, "Distance", LX(254), cy, "{item.dist}", MONO, 9.1, SUB)
    text(gg, "State", LX(409.5), cy, "{item.state}", MONO, 8.9, SUB, align=2)
    bx, bw = LX(346), 63
    shape(gg, "Bar track", bx + bw / 2, cy, bw, 4, hexc("#0b1208"), r=(2, 2, 2, 2), showif="item.bar")
    for k in range(1, 11):
        fw = max(bw * 0.06, bw * k / 10)
        shape(gg, f"Bar {k}", bx + fw / 2, cy, fw, 4, hexc("#d3ff67"), r=(2, 2, 2, 2), showif=f"item.bar{k}")
    grid(gg, "list:walkie.players", 1, rows, W, rows * rh, -W / 2, top, W, rh)
    # Mute / Leave (the list walkie.buttons, as on the compact page)
    gb = g + "/Buttons"
    by, bh, bw2 = LY(248), 24.4, 78
    bx2 = LX(18.5) + bw2 / 2
    shape(gb, "Button", bx2, by, bw2, bh, hexc("#151e10"), hexc("#79934f"), 1, (4, 4, 4, 4), showif="!item.red")
    shape(gb, "Button red", bx2, by, bw2, bh, hexc("#1e1310"), hexc("#9c5a52"), 1, (4, 4, 4, 4), showif="item.red")
    shape(gb, "Button (selected)", bx2, by, bw2, bh, hexc("#34451f"), hexc("#dfff8b"), 1.5, (4, 4, 4, 4), selonly=1, showif="!item.red")
    shape(gb, "Button red (selected)", bx2, by, bw2, bh, hexc("#4a1f1a"), hexc("#ff8a80"), 1.5, (4, 4, 4, 4), selonly=1, showif="item.red")
    icon(gb, "Mute icon", bx2 - 17, by, 11, "mic", showif="!item.red")
    text(gb, "Label", bx2 + 6, by, "{item}", SANS_B, 11, TXT, align=1, role="label", showif="!item.red")
    text(gb, "Label red", bx2, by, "{item}", SANS_B, 11.5, hexc("#ffaaa2"), align=1, showif="item.red")
    grid(gb, "list:walkie.buttons", 2, 1, 2 * bw2 + 5, bh + 2, LX(18.5), by - bh / 2 - 1, bw2 + 5, bh + 2)
    page(g, (428, 321), SPOT_LARGE, "phone.large.box", "{walkie.channel}")

def world_map_large():
    """The World Map (large): stands in for the game's World Map screen, which the phone opens (UniPad), so the legend,
    the view, show / hide and the GPS are the game's own (UniPad's tokens map.*). Laid out as the prototype's: a header,
    a key and the legend on the left (39 %), the map on the right; nav bar X Hide / A Set GPS / B Back."""
    g = "Phone/Large/World Map"
    large_chrome(g, "World Map", "world-map", nav=False)
    W = 428
    em = 10.7
    # header
    shape(g, "Header", 0, LY(59.3), W, 27.8, hexc("#10190d"), layer=-6)
    shape(g, "Header line", 0, LY(73.2), W, 1, hexc("#789251"), layer=-5)
    text(g, "Heading", LX(6.4), LY(59.3), "World Map", SANS_B, 13.8, hexc("#d8ff8b"), layer=-5, **IT)
    text(g, "View", LX(297.5), LY(59.3), "{map.view}", SANS_B, 12.8, TXT, align=1, layer=-5, **IT)
    # left column: key, legend
    top, bot = 73.7, 297
    shape(g, "Legend column", LX(83.5), LY((top + bot) / 2), 167, bot - top, hexc("#191f16"), layer=-6)
    shape(g, "Column line", LX(167), LY((top + bot) / 2), 1, bot - top, hexc("#617347"), layer=-5)
    shape(g, "Key", LX(83.5), LY(top + 16.4), 167, 32.8, hexc("#242c20"), layer=-5)
    shape(g, "Key line", LX(83.5), LY(top + 33.85), 167, 2.1, hexc("#0e130c"), layer=-5)
    for i, (lab, col) in enumerate((("You", "#d3ff67"), ("Rival", "#c4b1ed"))):
        cy = LY(top + 2.1 + 7.2 + i * 14.4)
        elem(g, "image", f"{lab} icon", LX(27), cy, 10, 10, hexc(col), ["texture=MINIMAP_ICON_CAR", "pack=", "uv=0 0 1 1"], layer=-4)
        text(g, f"{lab} label", LX(37.9), cy, lab, SANS_M, em, hexc("#edf4e2"), layer=-4, **IT)
    gg = g + "/Legend"
    lt, rh, rows = top + 34.9, 16.0, 11
    cy = LY(lt + rh / 2)
    shape(gg, "Row (selected)", LX(83.5), cy, 166, rh - 1, hexc("#314322"), selonly=1)
    shape(gg, "Row line", LX(83.5), LY(lt + rh - 0.65), 167, 1.3, hexc("#0e130c"))
    shape(gg, "Check line", LX(18.2), cy, 1.3, rh, hexc("#0e130c"))
    icon(gg, "Shown", LX(9.1), cy, 9, "check", hexc("#c9fa79"), role="on")
    text(gg, "Hidden", LX(9.1), cy, "-", SANS_B, em, hexc("#b5bea8"), align=1, role="off")
    elem(gg, "image", "Icon", LX(29), cy, 11, 11, "1 1 1 1", ["texture=", "pack=", "uv=0 0 1 1"], role="icon")
    text(gg, "Name", LX(39), cy, "{item}", SANS_M, em, hexc("#edf4e2"), role="label", unselonly=1, **IT)
    text(gg, "Name (selected)", LX(39), cy, "{item}", SANS_B, em, hexc("#e1ffa4"), selonly=1, layer=1, **IT)
    shape(gg, "Row outline (selected)", LX(83.5), cy, 166, rh, hexc("#314322", 0), hexc("#dfff8b"), 1, selonly=1, layer=1)
    grid(gg, "list:map.legend", 1, rows, 167, rows * rh, LX(0), LY(lt), 167, rh)
    # the map: the game's own (REUI's world map element: the track map, its icons, the selected place's ring)
    shape(g, "Map back", LX(297.5), LY((top + bot) / 2), 261, bot - top, hexc("#111c18"), layer=-6)
    side = bot - top
    elem(g, "image", "Map (world map)", LX(297.5), LY((top + bot) / 2), side, side, "1 1 1 1", ["texture=", "pack=", "uv=0 0 1 1", "worldmap=1", "mapblip=1", "mapplayer=1"], layer=-3)
    # nav bar: (X) Hide  (A) Set GPS  (B) Back
    y = LY(309)
    shape(g, "Nav bar", 0, y, W, 24, hexc("#111a0d"), r=(0, 0, 4, 4), layer=-8)
    shape(g, "Nav bar line", 0, LY(297), W, 1, c((184, 237, 114), 0.35), layer=-8)
    icon(g, "X icon", LX(21.3), y, 18, "X", layer=-7)
    text(g, "Hide", LX(35), y, "{map.toggle.action}", MONO, 11.8, hexc("#efffdb"), layer=-7)
    icon(g, "A icon", -38, y, 18, "A", layer=-7)
    text(g, "GPS", -26, y, "{map.gps.short}", MONO, 11.8, hexc("#efffdb"), layer=-7)
    text(g, "Back", LX(414), y, "Back", MONO, 11.8, hexc("#efffdb"), align=2, layer=-7)
    icon(g, "B icon", LX(414) - 4 * 7.1 - 12, y, 18, "B", layer=-7)
    page(g, (428, 321), SPOT_LARGE, "phone.large.box", "World Map")

def prompt_large():
    """The phone's prompt (large): a box over the page under it (opened over it), in the prototype's prompt style - a
    small header, a title, the question, the options as rows; A select, B back. Stands in for the game's Yes / No dialogs
    while a phone page is up (UniPad): the question {dialog.text}, the options Yes / No (dialog.yes / dialog.no). Other
    prompts can fill {prompt.header} / {prompt.title}."""
    g = "Phone/Large/Prompt"
    W = 428
    top, bot = 45.9, 297
    shape(g, "Dim", 0, LY((top + bot) / 2), W, bot - top, hexc("#050803", 0.77), layer=-9)
    bw, bh = 402, 136
    cy = LY((top + bot) / 2)
    y0 = cy - bh / 2
    shape(g, "Box", 0, cy, bw, bh, hexc("#121b0e"), hexc("#a9d267"), 1, (4, 4, 4, 4), layer=-8)
    x0 = -bw / 2 + 16
    text(g, "Header", x0, y0 + 13, "{prompt.header}", MONO, 9, hexc("#9fbd73"), layer=-7)
    text(g, "Title", x0, y0 + 30, "{prompt.title}", SANS_B, 14, hexc("#e1ffa4"), layer=-7)
    elem(g, "text", "Question", 0, y0 + 56, bw - 32, 32, TXT, ["font=" + SANS_M, "text={dialog.text}", "align=0", "wrap=1"], scale=11.5 * EM / 32, layer=-7)
    # the options: rows (tiles bound to the dialog's answers)
    gg = g + "/Options"
    rw, rh, gap = bw - 32, 24, 3
    rt = y0 + bh - 8 - 2 * rh - gap
    ry = rt + rh / 2
    shape(gg, "Row line", 0, ry + rh / 2 - 0.5, rw, 1, hexc("#2b3624"))
    shape(gg, "Row (selected)", 0, ry, rw, rh, hexc("#34451f"), hexc("#dfff8b"), 1, selonly=1)
    text(gg, "Label", x0 + 8, ry, "{item}", SANS_M, 11.5, TXT, role="label")
    text(gg, "Label (selected)", x0 + 8, ry, "{item}", SANS_B, 11.5, hexc("#e1ffa4"), selonly=1, layer=1)
    OUT.append("\n".join(["", "[widget]", f"group={gg}", "type=grid",
                          f"grid=1 2 {rw:g} {2 * rh + gap:g} {x0:g} {rt:g} {rw:g} {rh:g} 1 0 0 0 0 {gap:g} 0 0",
                          "tile=Yes", "tbind=dialog.yes", "tile=No", "tbind=dialog.no", "num=0 1 0.05 0"]))
    # its own nav bar over the page's: (A) Select  ◇  (B) Back
    y = LY(309)
    shape(g, "Nav bar", 0, y, W, 24, hexc("#111a0d"), r=(0, 0, 4, 4), layer=-6)
    shape(g, "Nav bar line", 0, LY(297), W, 1, c((184, 237, 114), 0.35), layer=-6)
    icon(g, "A icon", LX(21.3), y, 18, "A", layer=-5)
    text(g, "Select", LX(35), y, "Select", MONO, 11.8, hexc("#efffdb"), layer=-5)
    shape(g, "Diamond", 0, y, 6, 6, hexc("#bce889", 0), hexc("#bce889"), 1, rot=45, layer=-5)
    text(g, "Back", LX(414), y, "Back", MONO, 11.8, hexc("#efffdb"), align=2, layer=-5)
    icon(g, "B icon", LX(414) - 4 * 7.1 - 12, y, 18, "B", layer=-5)
    page(g, (428, 321), SPOT_LARGE, "phone.large.box", "{prompt.title}")

def quick_gps():
    """Quick GPS (compact, hold D-pad Down): the route line, then the destinations as rows (UniPad's list gps.rows: a
    group header, the current option's name, where it is, its distance, dots for the options); Left / Right change a
    row's option, LB sets the GPS (or clears it), RB closes. UniPad drives it; you keep driving."""
    g = "Phone/Compact/Quick GPS"
    y0, y1 = compact_chrome(g, "Quick GPS", "pin", "Close", left_label="{gps.pick}", icon_color=hexc("#5ad8e6"))
    x0, w = -150.5, 301
    text(g, "Route", LX(14) + 53.5, -163, "{gps.route}", MONO, 10, SUB, layer=-5)
    gg = g + "/Rows"
    top = 69 - 214
    ch, bh = 63.5, 44
    by = top + 17.5 + bh / 2   # the box's centre in the first cell
    text(gg, "Group", x0 + 4, top + 8.7, "{item.group}", MONO, 9, hexc("#8fa37a"))
    shape(gg, "Box", 0, by, w, bh, hexc("#151e10"), hexc("#3e5030"), 1, (4, 4, 4, 4))
    shape(gg, "Box (selected)", 0, by, w, bh, hexc("#34451f"), hexc("#dfff8b"), 1.5, (4, 4, 4, 4), selonly=1)
    icon(gg, "Prev", x0 + 13, by, 12, "chevron-left", hexc("#c4f677"), showif="item.multi")
    icon(gg, "Next", x0 + w - 13, by, 12, "chevron", hexc("#c4f677"), showif="item.multi")
    icon(gg, "Icon", x0 + 14, by, 15, "pin", hexc("#d3ff67"), role="icon", showif="!item.multi")
    tx = x0 + 25
    # names: a row with options (name, where, dots), one without (name, where), Clear GPS (red)
    text(gg, "Name", tx, by - 9.2, "{item}", SANS_B, 13, TXT, role="label", showif="item.multi")
    text(gg, "Where", tx, by + 6.7, "{item.sub}", SANS_M, 10, SUB, showif="item.multi")
    text(gg, "Name (one)", tx, by - 7, "{item}", SANS_B, 13, TXT, showif="item.single")
    text(gg, "Name (clear)", tx, by - 7, "{item}", SANS_B, 13, hexc("#ffaaa2"), showif="item.clear")
    text(gg, "Where (one)", tx, by + 6.5, "{item.sub}", SANS_M, 10, SUB, showif="!item.multi")
    text(gg, "Distance", x0 + w - 25, by - 9.3, "{item.dist}", MONO, 11, SUB, align=2)
    text(gg, "On", x0 + w - 70, by - 9.3, "ON", MONO, 9, hexc("#5ad8e6"), align=2, showif="item.set", attach="2 6;Distance")
    for k in range(1, 9):
        shape(gg, f"Dot {k}", tx + 2 + (k - 1) * 7, by + 17, 4, 4, hexc("#4a5c38"), r=(2, 2, 2, 2), showif=f"item.dot{k}")
        shape(gg, f"Dot {k} lit", tx + 2 + (k - 1) * 7, by + 17, 4, 4, hexc("#d3ff67"), r=(2, 2, 2, 2), showif=f"item.lit{k}", layer=1)
    rows = int((y1 - top) // ch)
    grid(gg, "list:gps.rows", 1, rows, w, rows * ch, x0, top, w, ch)
    page(g, (321, 428), SPOT_COMPACT, "phone.compact.box", "Quick GPS")

def inbox_mini():
    """The Inbox (mini): a folder bar (Left / Right: the folder; unread count), the folder's messages as rows (the game's
    own texts: UniPad's list inbox.rows - title, .icon mail / mail open, .color the folder's tone, .unread, .time an
    invite's seconds left); LB opens one (the large message page), RB back."""
    g = "Phone/Mini/Inbox"
    mini_chrome(g, "Inbox", "inbox", "Open", "Back")
    shape(g, "Body back", 0, LY((45.9 + 265.8) / 2), 422, 265.8 - 45.9, hexc("#141e0f", 0.85), layer=-8)
    x0, w = RX, RW
    fy = LY(71.5)
    shape(g, "Folder bar", 0, fy, w, 34.6, hexc("#1b2614"), hexc("#627b45"), 1, R4, layer=-6)
    icon(g, "Folder prev", LX(37.5), fy, 14.3, "chevron-left", hexc("#c4f677"), layer=-5)
    icon(g, "Folder next", LX(390.5), fy, 14.3, "chevron", hexc("#c4f677"), layer=-5)
    text(g, "Folder", 0, fy, "{inbox.folder}", SANS_B, 14.2, hexc("#d8ff8b"), align=1, layer=-5)
    text(g, "Unread", LX(367), fy, "{inbox.unread}", MONO, 12.2, hexc("#e6facb"), align=2, layer=-4)
    for cond, bg, bd in (("inbox.unread.any", 1, "#627b45"), ("!inbox.unread.any", 0, "#3e5030")):
        shape(g, "Unread pill" + (" dim" if not bg else ""), LX(334), fy, 73, 18.3, hexc("#27371d", bg), hexc(bd), 1, R4, layer=-5, showif=cond, fit="6;Unread", attach="2 -6;Pill end")
    shape(g, "Pill end", LX(367.5), fy, 1, 1, hexc("#000000", 0), r=(0, 0, 0, 0), layer=-9)
    text(g, "Empty", x0 + 2, LY(110), "{inbox.empty}", SANS_M, 13, SUB, layer=-4)
    gg = g + "/Messages"
    rh, gap, rows = 38, 4.6, 4
    top = LY(94.9)
    cy = top + rh / 2
    shape(gg, "Row", 0, cy, w, rh, hexc("#151e10"), hexc("#79934f"), 1, R4)
    shape(gg, "Row (selected)", 0, cy, w, rh, hexc("#34451f"), hexc("#dfff8b"), 1.5, R4, selonly=1)
    icon(gg, "Icon", LX(35.4), cy, 16.3, "mail", "1 1 1 1", role="icon")
    text(gg, "Subject", LX(51.7), cy, "{item}", SANS_B, 14.3, TXT, role="label", showif="item.unread")
    text(gg, "Subject read", LX(51.7), cy, "{item}", SANS_M, 14.3, TXT, showif="item.read")
    text(gg, "Time left", LX(375), cy, "{item.time}", MONO, 11.1, SUB, align=2, showif="item.time")
    icon(gg, "Chevron", LX(393), cy, 14.3, "chevron", hexc("#c4f677"))
    grid(gg, "list:inbox.rows", 1, rows, w, rows * rh + (rows - 1) * gap, x0, top, w, rh, spy=gap)
    page(g, (428, 321), SPOT_MINI, "phone.mini.box", "Inbox")

def inbox_message_large():
    """An open message (large): the header (Inbox / Message), From, the title, the body - the game's own texts (UniPad:
    inbox.msg.from / .subject / .body); a Session invite's card with its buttons (inbox.msg.invite / .card / .closes,
    inbox.msg.actions); B back to the list."""
    g = "Phone/Large/Inbox message"
    large_chrome(g, "Message", "inbox", nav=False)
    W = 428
    shape(g, "Header", 0, LY(59.5), W, 27.8, hexc("#10190d"), layer=-6)
    shape(g, "Header line", 0, LY(73.3), W, 1, hexc("#789251"), layer=-5)
    text(g, "Heading", LX(9), LY(59.3), "Inbox", SANS_B, 13.8, hexc("#d8ff8b"), layer=-5, **IT)
    text(g, "What", LX(297), LY(59.3), "Message", SANS_B, 12.8, TXT, align=1, layer=-5, **IT)
    shape(g, "Body back", 0, LY((73.7 + 297) / 2), W, 297 - 73.7, hexc("#191f16"), layer=-6)
    em = 10.7
    x = LX(10.6)
    text(g, "From label", x, LY(88), "From:", SANS_M, em, hexc("#d8efbb"), layer=-4, **IT)
    text(g, "From", x + 32, LY(88), "{inbox.msg.from}", SANS_B, em, hexc("#e1ffa4"), layer=-4, attach="1 4;From label", **IT)
    # (top-anchored, so a long title / body grows downwards: anchor 1 measures y from the screen's top, 240 above the centre)
    elem(g, "text", "Subject", 0, 240 + LY(100), W - 21.2, 32, hexc("#edf4e2"), ["font=" + SANS_B, "text={inbox.msg.subject}", "align=0", "wrap=1"], scale=12.3 * EM / 32, layer=-4, anchor=1, **IT)
    shape(g, "Subject line", 0, LY(123.8), W - 21.2, 1.3, hexc("#465638"), layer=-4)
    elem(g, "text", "Body", 0, 240 + LY(130), W - 21.2, 32, hexc("#edf4e2"), ["font=" + SANS_M, "text={inbox.msg.body}", "align=0", "wrap=1"], scale=em * EM / 32, layer=-4, anchor=1, **IT)
    # a Session message (a party invite): its card
    cw = W - 21.2
    inv = dict(showif="inbox.msg.invite")
    shape(g, "Card", 0, LY(243), cw, 78, hexc("#10202a"), hexc("#5ad8e6"), 1, (3.2,) * 4, layer=-5, **inv)
    text(g, "Card title", LX(19.1), LY(218), "{inbox.msg.card}", SANS_B, 10.6, hexc("#bff3fa"), layer=-4, **inv)
    text(g, "Card time", LX(19.1), LY(235.5), "{inbox.msg.closes}", SANS_M, 10.6, hexc("#edf4e2"), layer=-4, **inv)
    gb = g + "/Buttons"
    bw, bh, gap = 192.3, 26, 5.3
    cx, cy = LX(19.1) + bw / 2, LY(263)
    R3 = (2.6,) * 4
    shape(gb, "Join", cx, cy, bw, bh, hexc("#d3ff67"), r=R3, showif="!item.red")
    shape(gb, "Decline", cx, cy, bw, bh, hexc("#10202a", 0), hexc("#79934f"), 1, R3, showif="item.red")
    shape(gb, "Outline (selected)", cx, cy, bw + 4, bh + 4, hexc("#f4ffd0", 0), hexc("#f4ffd0"), 1.6, (4, 4, 4, 4), selonly=1, layer=1)
    text(gb, "Label", cx, cy, "{item}", SANS_B, 10.6, hexc("#1b290d"), align=1, showif="!item.red")
    text(gb, "Label decline", cx, cy, "{item}", SANS_B, 10.6, hexc("#efffdb"), align=1, showif="item.red")
    grid(gb, "list:inbox.msg.actions", 2, 1, 2 * bw + gap, bh, LX(19.1), cy - bh / 2, bw, bh)
    OUT[-1] = OUT[-1].replace("1 0 0 0 0 0 0 0", f"1 0 0 0 {gap:g} 0 0 0")
    y = LY(309)
    shape(g, "Nav bar", 0, y, W, 24, hexc("#111a0d"), r=(0, 0, 4, 4), layer=-8)
    shape(g, "Nav bar line", 0, LY(297), W, 1, c((184, 237, 114), 0.35), layer=-8)
    icon(g, "A icon", LX(21.3), y, 18, "A", layer=-7, **inv)
    text(g, "Select", LX(35), y, "Select", MONO, 11.8, hexc("#efffdb"), layer=-7, **inv)
    shape(g, "Diamond", 0, y, 6, 6, hexc("#bce889", 0), hexc("#bce889"), 1, rot=45, layer=-7)
    text(g, "Back", LX(414), y, "Back", MONO, 11.8, hexc("#efffdb"), align=2, layer=-7)
    icon(g, "B icon", LX(370), y, 18, "B", layer=-7, attach="2 5;Back")
    page(g, (428, 321), SPOT_LARGE, "phone.large.box", "Inbox")

def career_large():
    """Career (large): the game's Career Status (UniPad's list career.rows: headers, label / value rows with a bar where
    the game has one, DVD covers), a page bar (Left / Right: Overall / the stage / DVD Unlocks); B back."""
    g = "Phone/Large/Career"
    large_chrome(g, "Career", "career", nav=False)
    W = 428
    shape(g, "Back", 0, LY((45.9 + 297) / 2), W, 297 - 45.9, hexc("#141e0f", 0.85), layer=-8)
    x0, w = RX, RW
    by = LY(68.2)
    shape(g, "Page bar", RX + RW / 2, by, w, 28.1, hexc("#1b2614"), hexc("#627b45"), 1.25, R4, layer=-6)
    icon(g, "Page prev", x0 + 15.5, by, 11.4, "chevron-left", hexc("#c4f677"), layer=-5, showif="career.prev")
    icon(g, "Page next", x0 + w - 15.5, by, 11.4, "chevron", hexc("#c4f677"), layer=-5, showif="career.next")
    text(g, "Page", RX + RW / 2, by, "{career.page}", SANS_B, 11.4, hexc("#d8ff8b"), align=1, layer=-5, **IT)
    text(g, "Empty", 0, LY(170), "{career.empty}", SANS_B, 11.4, TXT, align=1, layer=-5, **IT)
    gg = g + "/Rows"
    top = LY(87.2)
    rh, gap = 26.1, 3.25
    cy, mid = top + rh / 2, RX + RW / 2
    # a header row; a label / value row (bar optional); the Visual Rating (10 stars); a DVD cover (icon, title, how to get it)
    shape(gg, "Head", mid, cy, w, rh - 3, hexc("#0f160b"), r=R4, showif="item.head")
    text(gg, "Head text", x0 + 7, cy, "{item}", SANS_B, 11.4, hexc("#d8ff8b"), showif="item.head", **IT)
    shape(gg, "Row", mid, cy, w, rh, hexc("#151e10"), hexc("#3e5030"), 1.25, R4, showif="!item.head")
    shape(gg, "Row (selected)", mid, cy, w, rh, hexc("#151e10", 0), hexc("#dfff8b"), 1, R4, selonly=1, layer=1)
    text(gg, "Label", x0 + 14, cy, "{item}", SANS_M, 11.4, hexc("#edf4e2"), role="label", showif="item.row", **IT)
    text(gg, "Value", x0 + w - 7.5, cy, "{item.value}", SANS_B, 11.4, hexc("#d8ff8b"), align=2, showif="item.row", **IT)
    text(gg, "Stars label", x0 + 7.5, cy, "{item}", SANS_B, 11.4, hexc("#d8ff8b"), showif="item.stars", **IT)
    for k in range(1, 11):
        sx = x0 + w - 7.5 - (10.5 - k) * 11.4
        icon(gg, f"Star {k} off", sx, cy, 11, "star", hexc("#2b3624"), showif="item.stars")
        icon(gg, f"Star {k}", sx, cy, 11, "star", hexc("#d3ff67"), showif=f"item.star{k}")
    bw = 102.8
    bx = LX(270.2)
    shape(gg, "Bar track", bx + bw / 2, cy, bw, 4.9, hexc("#0b1208"), r=(2.4, 2.4, 2.4, 2.4), showif="item.bar")
    for k in range(1, 11):
        fw = max(bw * 0.04, bw * k / 10)
        shape(gg, f"Bar {k}", bx + fw / 2, cy, fw, 4.9, hexc("#d3ff67"), r=(2.4, 2.4, 2.4, 2.4), showif=f"item.bar{k}")
    shape(gg, "DVD icon back", x0 + 16, cy, 18, 18, c((0, 0, 0), 0.3), r=(3, 3, 3, 3), showif="item.dvd")
    icon(gg, "DVD icon", x0 + 16, cy, 11, "lock", "1 1 1 1", role="icon", showif="item.dvd")
    text(gg, "DVD title", x0 + 30, cy - 5, "{item}", SANS_B, 10, hexc("#d8ff8b"), showif="item.dvd", **IT)
    text(gg, "DVD how", x0 + 30, cy + 6, "{item.sub}", SANS_M, 9, hexc("#edf4e2"), showif="item.dvd", **IT)
    rows = int((LY(294) - top + gap) // (rh + gap))
    grid(gg, "list:career.rows", 1, rows, w, rows * rh + (rows - 1) * gap, x0, top, w, rh, spy=gap)
    y = LY(309)
    shape(g, "Nav bar", 0, y, W, 24, hexc("#111a0d"), r=(0, 0, 4, 4), layer=-8)
    shape(g, "Nav bar line", 0, LY(297), W, 1, c((184, 237, 114), 0.35), layer=-8)
    text(g, "Pages", LX(21), y, "< > Page", MONO, 11.8, hexc("#efffdb"), layer=-7)
    shape(g, "Diamond", 0, y, 6, 6, hexc("#bce889", 0), hexc("#bce889"), 1, rot=45, layer=-7)
    text(g, "Back", LX(414), y, "Back", MONO, 11.8, hexc("#efffdb"), align=2, layer=-7)
    icon(g, "B icon", LX(414) - 4 * 7.1 - 12, y, 18, "B", layer=-7)
    page(g, (428, 321), SPOT_LARGE, "phone.large.box", "Career")

def large_nav_ab(g, left="Select", right="Back"):
    y = LY(309)
    shape(g, "Nav bar", 0, y, 428, 24, hexc("#111a0d"), r=(0, 0, 4, 4), layer=-8)
    shape(g, "Nav bar line", 0, LY(297), 428, 1, c((184, 237, 114), 0.35), layer=-8)
    icon(g, "A icon", LX(21.3), y, 18, "A", layer=-7)
    text(g, "Select", LX(35), y, left, MONO, 11.8, hexc("#efffdb"), layer=-7)
    shape(g, "Diamond", 0, y, 6, 6, hexc("#bce889", 0), hexc("#bce889"), 1, rot=45, layer=-7)
    text(g, "Back", LX(414), y, right, MONO, 11.8, hexc("#efffdb"), align=2, layer=-7)
    icon(g, "B icon", LX(414) - len(right) * 7.1 - 12, y, 18, "B", layer=-7)

def players_large():
    """Players (large): you, then everyone in the session, nearest first (the Living mod's list players.rows: blip
    colour, name, party tag, what they're doing, distance); A opens a player's page."""
    g = "Phone/Large/Players"
    large_chrome(g, "Players", "players")
    # (servers have no names yet: a sample; the count is out of 48)
    banner(g, "{players.server} · {players.count}", "{players.title}")
    text(g, "Empty", 0, LY(200), "{players.empty}", SANS_M, 11.2, SUB, align=1, layer=-5)
    gg = g + "/List"
    top = LY(98.8)
    person_row(gg, top, hexc("#0d1a1d"), hexc("#5ad8e6"))
    person_grid(gg, "list:players.rows", top, LY(294))
    page(g, (428, 321), SPOT_LARGE, "phone.large.box", "Players")

def player_large(g="Phone/Large/Players player", pre="players", ticon="players", nact=2):
    """A player's page (large), their name as its title: a card (blip, car + class, what they're doing and where), the
    buttons (Players: Set GPS over Invite to party; a party member: side by side), their car as the lobby's player card
    shows it (the Living mod's carinfo.cpp), the last result."""
    large_chrome(g, "{" + pre + ".sel.name}", ticon)
    k = lambda f: "{" + pre + ".sel." + f + "}"
    shape(g, "Card", RX + RW / 2, LY(54.2 + 39.7 / 2), RW, 39.7, hexc("#151e10"), hexc("#3e5030"), 1.25, R4, layer=-6)
    icon(g, "Blip", LX(32.1), LY(74), 13, "dot", layer=-5, tint=f"{pre}.sel.color")
    text(g, "Card car", LX(45.1), LY(68), k("car"), SANS_B, 11.4, hexc("#efffdb"), layer=-5)
    text(g, "Card class", LX(120), LY(68), k("c"), MONO, 10.1, hexc("#d8ff8b"), layer=-5, attach="1 4;Card car")
    text(g, "Card text", LX(45.1), LY(82), k("card"), SANS_M, 9.8, SUB, layer=-5)
    bh = 31
    if nact == 2: buttons(g + "/Actions", f"list:{pre}.actions", 1, LY(98.8), bh, rows=2, gap=4)
    else: buttons(g + "/Actions", f"list:{pre}.actions", 3, LY(98.8), bh, px=10.6)
    oy = 0 if nact == 2 else -24
    y = lambda v: LY(v + oy)
    text(g, "Career", RX, y(174.5), k("career"), SANS_M, 9.8, SUB, layer=-5)
    shape(g, "Car divider", RX + RW / 2, y(184), RW, 1.25, hexc("#2b3624"), layer=-6)
    text(g, "Car", RX, y(195), k("car"), SANS_B, 10.6, hexc("#efffdb"), layer=-5, **IT)
    text(g, "Car class", RX + RW, y(195), k("carclass"), MONO, 10.6, hexc("#d8ff8b"), align=2, layer=-5)
    text(g, "Class line", RX, y(208.5), k("classline"), SANS_M, 9, SUB, layer=-5)
    tx, tw = LX(156.7), 221.1
    for i, (lab, q) in enumerate((("ACCELERATION", "a"), ("TOP SPEED", "t"), ("HANDLING", "h"), ("VISUAL RATING", "v"))):
        yy, nm = y(224.5 + i * 14.6), lab.title()
        text(g, f"{nm} label", RX, yy, lab, SANS_M, 9, SUB, layer=-5)
        text(g, f"{nm} value", RX + RW, yy, k("stat" + q), MONO, 8.8, hexc("#d8ff8b"), align=2, layer=-5)
        if q != "v":   # performance: one solid bar, filled to its value (0..10) - user, 2026-12-20
            shape(g, f"{nm} track", tx + tw / 2, yy, tw, 4.9, hexc("#2b3624"), r=(2.4,) * 4, layer=-6)
            shape(g, f"{nm} fill", tx + tw / 2, yy, tw, 4.9, hexc("#d3ff67"), r=(2.4,) * 4, layer=-5, bind=f"{pre}.sel.fill{q}", bindkind=1, bindrange="0 10")
            continue
        sw = (tw - 9 * 2) / 10   # the visual rating: 10 steps (user, 2026-12-20: segmented for now)
        for s_ in range(10):
            sx = tx + s_ * (sw + 2) + sw / 2
            shape(g, f"{nm} step {s_ + 1} off", sx, yy, sw, 4.9, hexc("#2b3624"), r=(1.5,) * 4, layer=-6)
            shape(g, f"{nm} step {s_ + 1}", sx, yy, sw, 4.9, hexc("#d3ff67"), r=(1.5,) * 4, layer=-5, showif=f"{pre}.sel.{q}{s_ + 1}")
    text(g, "Note", RX, LY(287), k("note"), MONO, 9, SUB, layer=-5)
    page(g, (428, 321), SPOT_LARGE, "phone.large.box", "{" + pre + ".sel.name}")

walkie_compact_home()
players_large()
player_large()
player_large("Phone/Large/Party member", "party", "party", 3)
party_large()
party_invite_large()
invite_mini()
career_large()
inbox_mini()
inbox_message_large()
world_map_large()
prompt_large()
quick_gps()
walkie_large_home()
walkie_large_channel()
walkie_compact_channel()
mini_main_menu()
out = sys.argv[1] if len(sys.argv) > 1 else "phone_layout.txt"
with open(out, "w") as f:
    f.write("# NFSU2 overlay (UI editor): one layout per game mode\nshow=1\nmenufade=0\n" + "\n".join(OUT) + "\n")
print(out)
