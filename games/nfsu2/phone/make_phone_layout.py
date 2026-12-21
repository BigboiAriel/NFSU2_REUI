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

def compact_chrome(g, title, title_icon, right_label, left_label="Select", icon_color="1 1 1 1"):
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
    icon(g, "Title icon", -52, top + 17.5, 14, title_icon, icon_color, layer=-7)
    shape(g, "Battery", 139, top + 17.5, 17, 9, hexc("#caeea7", 0), hexc("#caeea7"), 1, (2, 2, 2, 2), layer=-7)
    shape(g, "Battery level", 137.5, top + 17.5, 11, 5, hexc("#caeea7"), r=(1, 1, 1, 1), layer=-7)
    shape(g, "Battery tip", 149, top + 17.5, 2, 3, hexc("#caeea7"), layer=-7)
    # nav bar: LB Select ◇ RB Back / Close
    shape(g, "Nav bar", 0, bot - 17.5, W - 6, 35, hexc("#10190d", 0.94), r=(0, 0, 5, 5), layer=-8)
    shape(g, "Nav bar line", 0, bot - 35, W - 6, 1, c((184, 237, 114), 0.35), layer=-8)
    icon(g, "LB icon", -141, bot - 17.5, 19, "LB", layer=-7)
    text(g, "Select", -128, bot - 17.5, left_label, MONO, 13, hexc("#efffdb"), layer=-7)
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

# ---- the large screen (428 x 321, framed into SPOT_LARGE): measured from the prototype's gameplay preview (1600 x 1200
# on a 2560 x 1440 screen); X / Y below are the prototype's pixels from the screen's top left
def LX(x): return x - 214
def LY(y): return y - 160.5
BG_L = hexc("#162211")
def large_chrome(g, title, title_icon, right_label, hint=True, nav=True):
    """The large app screen: case, status bar (BAYVIEW, icon + title, HOLD [D-pad Up] COMPACT, battery), A / B nav bar."""
    W, H = 428, 321
    shape(g, "Case", 0, 0, W + 6, H + 6, hexc("#0e100d"), hexc("#2e3a26"), 1, (8, 8, 8, 8), layer=-10)
    shape(g, "Screen", 0, 0, W, H, BG_L, r=(4, 4, 4, 4), layer=-9)
    shape(g, "Status bar", 0, LY(22.7), W, 45.4, hexc("#121c0e"), r=(4, 4, 0, 0), layer=-8)
    shape(g, "Status bar line", 0, LY(45.4), W, 1, c((184, 237, 114), 0.35), layer=-8)
    for i, hgt in enumerate((6, 9, 12, 15)):
        shape(g, f"Signal {i + 1}", LX(19.7 + i * 5), LY(29.6 - hgt / 2), 3.5, hgt, c((199, 251, 134)), layer=-7)
    text(g, "Carrier", LX(41.5), LY(22.4), "BAYVIEW", MONO, 12.7, hexc("#efffdb"), layer=-7)
    icon(g, "Title icon", LX(162), LY(22.4), 13, title_icon, hexc("#cef687"), layer=-7)
    text(g, "Title", LX(174), LY(22.4), title, MONO, 12.6, hexc("#efffdb"), layer=-7)
    if hint:
        hc = c((202, 238, 167), 0.5)
        text(g, "Hint hold", LX(320), LY(22.4), "HOLD", MONO, 7.7, hc, layer=-7)
        icon(g, "Hint icon", LX(345), LY(22.4), 10, "DPadUp", c((255, 255, 255), 0.6), layer=-7)
        text(g, "Hint compact", LX(353), LY(22.4), "COMPACT", MONO, 7.7, hc, layer=-7)
    shape(g, "Battery", LX(401.7), LY(22.4), 19, 9.5, hexc("#caeea7", 0), hexc("#caeea7"), 1, (2, 2, 2, 2), layer=-7)
    shape(g, "Battery level", LX(400), LY(22.4), 13, 5.5, hexc("#caeea7"), r=(1, 1, 1, 1), layer=-7)
    shape(g, "Battery tip", LX(412.5), LY(22.4), 2, 3.5, hexc("#caeea7"), layer=-7)
    if not nav: return
    # nav bar: (A) Select  ◇  (B) Back
    shape(g, "Nav bar", 0, LY(309), W, 24, hexc("#111a0d"), r=(0, 0, 4, 4), layer=-8)
    shape(g, "Nav bar line", 0, LY(297), W, 1, c((184, 237, 114), 0.35), layer=-8)
    icon(g, "A icon", LX(21.3), LY(309), 18, "A", layer=-7)
    text(g, "Select", LX(35), LY(309), "Select", MONO, 11.8, hexc("#efffdb"), layer=-7)
    shape(g, "Diamond", 0, LY(309), 6, 6, hexc("#bce889", 0), hexc("#bce889"), 1, rot=45, layer=-7)
    text(g, "Back", LX(414), LY(309), right_label, MONO, 11.8, hexc("#efffdb"), align=2, layer=-7)
    icon(g, "B icon", LX(414) - len(right_label) * 7.1 - 12, LY(309), 18, "B", layer=-7)


def party_large():
    """Party (large): the banner (name · members / 6, who leads; the Living mod's party.banner / .sub), the members
    (party.rows: blip, name, LEAD tag, status, distance; A opens a member's page), the buttons (party.buttons: Create
    party / Invite players / Leave party in red) and the last result (party.note)."""
    g = "Phone/Large/Party"
    large_chrome(g, "Party", "party", "Back", hint=False, nav=False)
    W = 428
    shape(g, "Back", 0, LY((45.9 + 297) / 2), W, 297 - 45.9, hexc("#141e0f", 0.85), layer=-8)
    x0, w = LX(17), W - 34
    bh = 36
    by = LY(51.8 + bh / 2)
    shape(g, "Banner", 0, by, w, bh, hexc("#1b2614"), hexc("#627b45"), 1, (4, 4, 4, 4), layer=-6)
    text(g, "Banner name", x0 + 8, by - 7, "{party.banner}", SANS_B, 11.2, hexc("#d8ff8b"), layer=-5)
    text(g, "Banner sub", x0 + 8, by + 8, "{party.sub}", SANS_M, 9.6, SUB, layer=-5)
    gg = g + "/Members"
    top = LY(51.8 + bh + 4.8)
    rh, gap = 25.6, 3.2
    cy = top + rh / 2
    shape(gg, "Row", 0, cy, w, rh, hexc("#151e10"), hexc("#3e5030"), 1, (4, 4, 4, 4))
    shape(gg, "Row (selected)", 0, cy, w, rh, hexc("#34451f"), hexc("#dfff8b"), 1.5, (4, 4, 4, 4), selonly=1)
    icon(gg, "Blip", x0 + 12, cy, 8, "dot", "1 1 1 1", role="icon")
    text(gg, "Name", x0 + 24, cy, "{item}", SANS_B, 11.2, TXT, role="label")
    shape(gg, "Lead tag", x0 + 128, cy, 26, 11, hexc("#d3ff67"), r=(2, 2, 2, 2), showif="item.tag")
    text(gg, "Lead", x0 + 128, cy, "{item.tag}", MONO, 7.2, hexc("#1b290d"), align=1, showif="item.tag")
    text(gg, "Status", x0 + 150, cy, "{item.status}", SANS_M, 9.6, SUB)
    text(gg, "Distance", x0 + w - 8, cy, "{item.dist}", MONO, 9.6, SUB, align=2)
    grid(gg, "list:party.rows", 1, 5, w, 5 * rh + 4 * gap, x0, top, w, rh, spy=gap)
    text(g, "Note", x0, LY(258), "{party.note}", MONO, 9.6, SUB, layer=-5)
    gb = g + "/Buttons"
    bw2, bh2 = (w - 5) / 2, 24
    by2 = LY(280)
    bx2 = x0 + bw2 / 2
    shape(gb, "Button", bx2, by2, bw2, bh2, hexc("#151e10"), hexc("#79934f"), 1, (4, 4, 4, 4), showif="!item.red")
    shape(gb, "Button red", bx2, by2, bw2, bh2, hexc("#1e1310"), hexc("#9c5a52"), 1, (4, 4, 4, 4), showif="item.red")
    shape(gb, "Button (selected)", bx2, by2, bw2, bh2, hexc("#34451f"), hexc("#dfff8b"), 1.5, (4, 4, 4, 4), selonly=1, showif="!item.red")
    shape(gb, "Button red (selected)", bx2, by2, bw2, bh2, hexc("#4a1f1a"), hexc("#ff8a80"), 1.5, (4, 4, 4, 4), selonly=1, showif="item.red")
    icon(gb, "Plus", bx2 - 52, by2, 11, "plus", hexc("#d3ff67"), showif="item.plain")
    text(gb, "Label", bx2 + 4, by2, "{item}", SANS_B, 11, TXT, align=1, role="label", showif="!item.red")
    text(gb, "Label red", bx2, by2, "{item}", SANS_B, 11, hexc("#ffaaa2"), align=1, showif="item.red")
    grid(gb, "list:party.buttons", 2, 1, w, bh2 + 2, x0, by2 - bh2 / 2 - 1, bw2 + 5, bh2 + 2)
    large_nav_ab(g)
    page(g, (428, 321), SPOT_LARGE, "phone.large.box", "Party")

def party_invite_large():
    """Invite players (large): the session's players who aren't in your party (party.inv: blip, name, another party's
    tag, Invite / Invited... / In a party / Full); A invites (party.inv.pick)."""
    g = "Phone/Large/Party invite"
    large_chrome(g, "Party", "party", "Back", hint=False, nav=False)
    W = 428
    shape(g, "Back", 0, LY((45.9 + 297) / 2), W, 297 - 45.9, hexc("#141e0f", 0.85), layer=-8)
    x0, w = LX(17), W - 34
    by = LY(51.8 + 12.8)
    shape(g, "Title bar", 0, by, w, 25.6, hexc("#1b2614"), hexc("#627b45"), 1, (4, 4, 4, 4), layer=-6)
    text(g, "Title", 0, by, "Invite players", SANS_B, 12.8, hexc("#e1ffa4"), align=1, layer=-5)
    text(g, "What", x0 + 2, LY(87), "{party.inv.title}", SANS_M, 9.6, SUB, layer=-5)
    text(g, "Empty", 0, LY(160), "{party.inv.empty}", SANS_M, 11.2, SUB, align=1, layer=-5)
    gg = g + "/List"
    top = LY(97)
    rh, gap = 25.6, 3.2
    cy = top + rh / 2
    shape(gg, "Row", 0, cy, w, rh, hexc("#151e10"), hexc("#3e5030"), 1, (4, 4, 4, 4))
    shape(gg, "Row (selected)", 0, cy, w, rh, hexc("#34451f"), hexc("#dfff8b"), 1.5, (4, 4, 4, 4), selonly=1)
    icon(gg, "Blip", x0 + 12, cy, 8, "dot", "1 1 1 1", role="icon")
    text(gg, "Name", x0 + 24, cy, "{item}", SANS_B, 11.2, TXT, role="label")
    text(gg, "Their party", x0 + 150, cy, "{item.tag}", MONO, 8.8, hexc("#5ad8e6"))
    text(gg, "State", x0 + w - 8, cy, "{item.state}", MONO, 9.6, hexc("#d8ff8b"), align=2)
    text(g, "Note", x0, LY(285), "{party.note}", MONO, 9.6, SUB, layer=-5)
    rows = int((LY(276) - top + gap) // (rh + gap))
    grid(gg, "list:party.inv", 1, rows, w, rows * rh + (rows - 1) * gap, x0, top, w, rh, spy=gap)
    large_nav_ab(g)
    page(g, (428, 321), SPOT_LARGE, "phone.large.box", "Invite players")

def invite_mini():
    """A party invite (mini pop-up, 6 s; UniPad opens it): who invited you to which party; hold Left to join, hold
    Right to decline; LB opens the Inbox, RB later (UniPad: party.popup.from / .name, the time left .fill 0..1, the
    hold .hold 0..1 while .holding)."""
    g = "Phone/Mini/Invite"
    y0, y1 = mini_chrome(g, "Party", "party", "Inbox", "Later")
    x0, w = -214 + 3 + 17, 428 - 6 - 34
    cy = (y0 + y1) / 2
    shape(g, "Card", 0, cy - 6, w, 124, hexc("#1b2614"), hexc("#627b45"), 1, (4, 4, 4, 4), layer=-6)
    icon(g, "Icon", x0 + 22, cy - 48, 18, "party", hexc("#d3ff67"), layer=-5)
    text(g, "Heading", x0 + 40, cy - 48, "Party invite", SANS_B, 15, hexc("#d8ff8b"), layer=-5)
    text(g, "From", x0 + 14, cy - 22, "{party.popup.from} invited you to", SANS_M, 13, TXT, layer=-5)
    text(g, "Name", x0 + 14, cy - 2, "{party.popup.name}", SANS_B, 14, hexc("#e1ffa4"), layer=-5)
    icon(g, "Left", x0 + 22, cy + 26, 16, "DPadLeft", layer=-5)
    text(g, "Accept", x0 + 34, cy + 26, "Hold to join", MONO, 11, hexc("#d8ff8b"), layer=-5)
    icon(g, "Right", x0 + w - 22, cy + 26, 16, "DPadRight", layer=-5)
    text(g, "Decline", x0 + w - 34, cy + 26, "Hold to decline", MONO, 11, hexc("#ffaaa2"), align=2, layer=-5)
    shape(g, "Hold", 0, cy + 42, w - 28, 3, hexc("#d3ff67"), r=(1.5, 1.5, 1.5, 1.5), layer=-5, bind="party.popup.hold", bindkind=1, bindrange="0 1", showif="party.popup.holding")
    shape(g, "Time track", 0, cy + 52, w - 28, 4, hexc("#2b3624"), r=(2, 2, 2, 2), layer=-6)
    shape(g, "Time left", 0, cy + 52, w - 28, 4, hexc("#5ad8e6"), r=(2, 2, 2, 2), layer=-5, bind="party.popup.fill", bindkind=1, bindrange="0 1")
    page(g, (428, 321), SPOT_MINI, "phone.mini.box", "Party invite")

def walkie_large_home():
    g = "Phone/Large/Walkie Talkie"
    large_chrome(g, "Walkie Talkie", "walkie-talkie", "Back")
    gg = g + "/Channels"
    x0, cw, ch, pitch = LX(18.5), 390.5, 49, 55.5
    top = LY(55)
    cy = top + ch / 2
    shape(gg, "Box", x0 + cw / 2, cy, cw, ch, hexc("#151e10"), hexc("#79934f"), 1, (4, 4, 4, 4))
    shape(gg, "Box (selected)", x0 + cw / 2, cy, cw, ch, hexc("#34451f"), hexc("#dfff8b"), 1.5, (4, 4, 4, 4), selonly=1)
    shape(gg, "Icon square", x0 + 27.5, cy, 35, 35, c((0, 0, 0), 0.3), r=(4, 4, 4, 4))
    icon(gg, "Icon", x0 + 27.5, cy, 20, "waves", hexc("#d3ff67"), role="icon")
    text(gg, "Name", LX(72.8), cy - 8.5, "{item}", SANS_B, 15.9, TXT, role="label")
    text(gg, "Description", LX(72.8), cy + 9.5, "{item.desc}", SANS_M, 12.4, SUB)
    icon(gg, "Chevron", LX(391.6), cy, 13, "chevron", hexc("#c4f677"))
    grid(gg, "list:walkie.home", 1, 4, cw, 3 * pitch + ch, x0, top, cw, ch, spy=pitch - ch)
    page(g, (428, 321), SPOT_LARGE, "phone.large.box", "Walkie Talkie")

def walkie_large_channel():
    """A channel, large: title, info line, You, the players (mic, name, distance, volume bar / state), Mute / Leave, tip."""
    g = "Phone/Large/Walkie Talkie channel"
    large_chrome(g, "{walkie.channel}", "walkie-talkie", "Back")
    W = 428
    line = hexc("#2b3624")
    text(g, "Channel", LX(18.5), LY(54.3), "{walkie.channel}", SANS_B, 11.5, hexc("#d8ff8b"), layer=-5)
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
    text(g, "You", LX(36.4), yc, "You", SANS_B, 9.7, hexc("#e1ffa4"), layer=-5)
    text(g, "You dash", LX(254), yc, "-", MONO, 9, SUB, layer=-5)
    text(g, "You listen", LX(409.5), yc, "LISTEN", MONO, 8.9, hexc("#9fbd73"), align=2, layer=-5, showif="!walkie.muted")
    text(g, "You muted", LX(409.5), yc, "MUTED", MONO, 8.9, hexc("#ffaaa2"), align=2, layer=-5, showif="walkie.muted")
    cols(g, yc, -5)
    shape(g, "You line", 0, LY(88 + rh), W, 1, line, layer=-5)
    # the players: the mod's list walkie.players (name, .dist, .bar1-.bar10 or .state, .far)
    gg = g + "/Players"
    top = LY(88 + rh)
    rows = 5
    cy = top + rh / 2
    shape(gg, "Row (selected)", 0, cy, W + 2, rh - 1, hexc("#34451f"), hexc("#dfff8b"), 1, selonly=1)
    shape(gg, "Row line", 0, top + rh - 0.5, W, 1, line)
    icon(gg, "Mic", LX(23.5), cy, 11, "mic", hexc("#6f8a4f"), role="icon")
    text(gg, "Name", LX(36.4), cy, "{item}", SANS_M, 9.7, TXT, role="label", showif="!item.far")
    text(gg, "Name far", LX(36.4), cy, "{item}", SANS_M, 9.7, c((237, 255, 218), 0.55), showif="item.far")
    text(gg, "Name (selected)", LX(36.4), cy, "{item}", SANS_B, 9.7, hexc("#e1ffa4"), selonly=1, layer=1)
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
    by, bh, bw2 = LY(228.2), 24.4, 78
    bx2 = LX(18.5) + bw2 / 2
    shape(gb, "Button", bx2, by, bw2, bh, hexc("#151e10"), hexc("#79934f"), 1, (4, 4, 4, 4), showif="!item.red")
    shape(gb, "Button red", bx2, by, bw2, bh, hexc("#1e1310"), hexc("#9c5a52"), 1, (4, 4, 4, 4), showif="item.red")
    shape(gb, "Button (selected)", bx2, by, bw2, bh, hexc("#34451f"), hexc("#dfff8b"), 1.5, (4, 4, 4, 4), selonly=1, showif="!item.red")
    shape(gb, "Button red (selected)", bx2, by, bw2, bh, hexc("#4a1f1a"), hexc("#ff8a80"), 1.5, (4, 4, 4, 4), selonly=1, showif="item.red")
    icon(gb, "Mute icon", bx2 - 17, by, 11, "mic", showif="!item.red")
    text(gb, "Label", bx2 + 6, by, "{item}", SANS_B, 11, TXT, align=1, role="label", showif="!item.red")
    text(gb, "Label red", bx2, by, "{item}", SANS_B, 11.5, hexc("#ffaaa2"), align=1, showif="item.red")
    grid(gb, "list:walkie.buttons", 2, 1, 2 * bw2 + 5, bh + 2, LX(18.5), by - bh / 2 - 1, bw2 + 5, bh + 2)
    # the tip above the nav bar
    shape(g, "Tip band", 0, LY(284.35), W, 25.3, hexc("#10190d"), layer=-6)
    shape(g, "Tip line", 0, LY(271.7), W, 1, line, layer=-5)
    text(g, "Tip", LX(18.5), LY(283.5), "{walkie.tip}", SANS_M, 9.7, hexc("#dfe9d0"), layer=-5)
    page(g, (428, 321), SPOT_LARGE, "phone.large.box", "{walkie.channel}")

def world_map_large():
    """The World Map (large): stands in for the game's World Map screen, which the phone opens (UniPad), so the legend,
    the view, show / hide and the GPS are the game's own (UniPad's tokens map.*). Laid out as the prototype's: a header,
    a key and the legend on the left (39 %), the map on the right; nav bar X Hide / A Set GPS / B Back."""
    g = "Phone/Large/World Map"
    large_chrome(g, "World Map", "world-map", "Back", hint=False, nav=False)
    W = 428
    em = 10.7
    # header
    shape(g, "Header", 0, LY(59.3), W, 27.8, hexc("#10190d"), layer=-6)
    shape(g, "Header line", 0, LY(73.2), W, 1, hexc("#789251"), layer=-5)
    text(g, "Heading", LX(6.4), LY(59.3), "World Map", SANS_B, 13.9, hexc("#d8ff8b"), layer=-5)
    text(g, "View", LX(297.5), LY(59.3), "{map.view}", SANS_B, 12.8, TXT, align=1, layer=-5)
    # left column: key, legend
    top, bot = 73.7, 297
    shape(g, "Legend column", LX(83.5), LY((top + bot) / 2), 167, bot - top, hexc("#191f16"), layer=-6)
    shape(g, "Column line", LX(167), LY((top + bot) / 2), 1, bot - top, hexc("#617347"), layer=-5)
    shape(g, "Key", LX(83.5), LY(top + 16.4), 167, 32.8, hexc("#242c20"), layer=-5)
    shape(g, "Key line", LX(83.5), LY(top + 33.85), 167, 2.1, hexc("#0e130c"), layer=-5)
    for i, (lab, col) in enumerate((("You", "#d3ff67"), ("Rival", "#c4b1ed"))):
        cy = LY(top + 2.1 + 7.2 + i * 14.4)
        elem(g, "image", f"{lab} icon", LX(27), cy, 10, 10, hexc(col), ["texture=MINIMAP_ICON_CAR", "pack=", "uv=0 0 1 1"], layer=-4)
        text(g, f"{lab} label", LX(37.9), cy, lab, SANS_M, em, hexc("#edf4e2"), layer=-4)
    gg = g + "/Legend"
    lt, rh, rows = top + 34.9, 16.0, 11
    cy = LY(lt + rh / 2)
    shape(gg, "Row (selected)", LX(83.5), cy, 166, rh - 1, hexc("#314322"), selonly=1)
    shape(gg, "Row line", LX(83.5), LY(lt + rh - 0.65), 167, 1.3, hexc("#0e130c"))
    shape(gg, "Check line", LX(18.2), cy, 1.3, rh, hexc("#0e130c"))
    icon(gg, "Shown", LX(9.1), cy, 9, "check", hexc("#c9fa79"), role="on")
    text(gg, "Hidden", LX(9.1), cy, "-", SANS_B, em, hexc("#b5bea8"), align=1, role="off")
    elem(gg, "image", "Icon", LX(29), cy, 11, 11, "1 1 1 1", ["texture=", "pack=", "uv=0 0 1 1"], role="icon")
    text(gg, "Name", LX(39), cy, "{item}", SANS_M, em, hexc("#edf4e2"), role="label")
    text(gg, "Name (selected)", LX(39), cy, "{item}", SANS_B, em, hexc("#e1ffa4"), selonly=1, layer=1)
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
    x0, w = -151.5, 303
    text(g, "Route", x0 + 10, y0 + 6 + 11, "{gps.route}", MONO, 10, SUB, layer=-5)
    shape(g, "Route line", 0, y0 + 6 + 22, w, 1, hexc("#2b3624"), layer=-5)
    gg = g + "/Rows"
    top = y0 + 6 + 26
    ch, bh = 61, 44
    by = top + 15 + bh / 2   # the box's centre in the first cell
    text(gg, "Group", x0 + 4, top + 8, "{item.group}", MONO, 9, hexc("#8fa37a"))
    shape(gg, "Box", 0, by, w, bh, hexc("#151e10"), hexc("#3e5030"), 1, (4, 4, 4, 4))
    shape(gg, "Box (selected)", 0, by, w, bh, hexc("#34451f"), hexc("#dfff8b"), 1.5, (4, 4, 4, 4), selonly=1)
    icon(gg, "Prev", x0 + 10, by, 12, "chevron-left", hexc("#c4f677"), showif="item.multi")
    icon(gg, "Next", x0 + w - 10, by, 12, "chevron", hexc("#c4f677"), showif="item.multi")
    icon(gg, "Icon", x0 + 12, by, 15, "pin", hexc("#d3ff67"), role="icon", showif="!item.multi")
    tx = x0 + 23
    # names: a row with options (name, where, dots), one without (name, where), Clear GPS (red)
    text(gg, "Name", tx, by - 11, "{item}", SANS_B, 13, TXT, role="label", showif="item.multi")
    text(gg, "Where", tx, by + 2.5, "{item.sub}", SANS_M, 10, SUB, showif="item.multi")
    text(gg, "Name (one)", tx, by - 7, "{item}", SANS_B, 13, TXT, showif="item.single")
    text(gg, "Name (clear)", tx, by - 7, "{item}", SANS_B, 13, hexc("#ffaaa2"), showif="item.clear")
    text(gg, "Where (one)", tx, by + 6.5, "{item.sub}", SANS_M, 10, SUB, showif="!item.multi")
    text(gg, "Distance", x0 + w - 22, by - 9, "{item.dist}", MONO, 11, SUB, align=2)
    text(gg, "On", x0 + w - 70, by - 9, "ON", MONO, 9, hexc("#5ad8e6"), align=2, showif="item.set")
    for k in range(1, 9):
        shape(gg, f"Dot {k}", tx + 2 + (k - 1) * 7, by + 13, 4, 4, hexc("#4a5c38"), r=(2, 2, 2, 2), showif=f"item.dot{k}")
        shape(gg, f"Dot {k} lit", tx + 2 + (k - 1) * 7, by + 13, 4, 4, hexc("#d3ff67"), r=(2, 2, 2, 2), showif=f"item.lit{k}", layer=1)
    rows = int((y1 - top) // ch)
    grid(gg, "list:gps.rows", 1, rows, w, rows * ch, x0, top, w, ch)
    page(g, (321, 428), SPOT_COMPACT, "phone.compact.box", "Quick GPS")

def mini_chrome(g, title, title_icon, left_label, right_label):
    """The mini phone's frame (428 x 321): case, wallpaper, status bar (BAYVIEW, icon + title, battery), LB / RB nav bar."""
    W, H = 428, 321
    shape(g, "Case", 0, 0, W, H, hexc("#111411"), hexc("#111311"), 1, (8, 8, 8, 8), layer=-10)
    shape(g, "Wallpaper", 0, 0, W - 6, H - 6, hexc("#26361c"), r=(5, 5, 5, 5), layer=-9)
    top, bot = -H / 2 + 3, H / 2 - 3
    shape(g, "Status bar", 0, top + 15, W - 6, 30, hexc("#10190d", 0.91), r=(5, 5, 0, 0), layer=-8)
    shape(g, "Status bar line", 0, top + 30, W - 6, 1, c((184, 237, 114), 0.35), layer=-8)
    for i, hgt in enumerate((4, 6, 9, 12)):
        shape(g, f"Signal {i + 1}", -200 + i * 5, top + 21 - hgt / 2, 3, hgt, c((199, 251, 134)), layer=-7)
    text(g, "Carrier", -176, top + 15, "BAYVIEW", MONO, 12, hexc("#efffdb"), layer=-7)
    icon(g, "Title icon", -30, top + 15, 13, title_icon, layer=-7)
    text(g, "Title", -20, top + 15, title, MONO, 12, hexc("#efffdb"), layer=-7)
    shape(g, "Battery", 192, top + 15, 17, 9, hexc("#caeea7", 0), hexc("#caeea7"), 1, (2, 2, 2, 2), layer=-7)
    shape(g, "Battery level", 190.5, top + 15, 11, 5, hexc("#caeea7"), r=(1, 1, 1, 1), layer=-7)
    nb = 54
    shape(g, "Nav bar", 0, bot - nb / 2, W - 6, nb, hexc("#10190d", 0.94), r=(0, 0, 5, 5), layer=-8)
    shape(g, "Nav bar line", 0, bot - nb, W - 6, 1, c((184, 237, 114), 0.35), layer=-8)
    icon(g, "LB icon", -192, bot - nb / 2, 22, "LB", layer=-7)
    text(g, "Left", -176, bot - nb / 2, left_label, MONO, 14, hexc("#efffdb"), layer=-7)
    shape(g, "Diamond", 0, bot - nb / 2, 7, 7, hexc("#bce889", 0), hexc("#bce889"), 1, rot=45, layer=-7)
    text(g, "Right", 196, bot - nb / 2, right_label, MONO, 14, hexc("#efffdb"), align=2, layer=-7)
    icon(g, "RB icon", 196 - len(right_label) * 8.6 - 14, bot - nb / 2, 22, "RB", layer=-7)
    return top + 30, bot - nb

def inbox_mini():
    """The Inbox (mini): a folder bar (Left / Right: the folder; unread count), the folder's messages as rows (the game's
    own texts: UniPad's list inbox.rows - title, .icon mail / mail open, .color the folder's tone, .unread); LB opens one
    (the large message page), RB back."""
    g = "Phone/Mini/Inbox"
    y0, y1 = mini_chrome(g, "Inbox", "inbox", "Open", "Back")
    x0, w = -214 + 3 + 17, 428 - 6 - 34   # px 4%
    fy = y0 + 6 + 16
    shape(g, "Folder bar", 0, fy, w, 32, hexc("#1b2614"), hexc("#627b45"), 1, (4, 4, 4, 4), layer=-6)
    icon(g, "Folder prev", x0 + 18, fy, 13, "chevron-left", hexc("#c4f677"), layer=-5)
    icon(g, "Folder next", x0 + w - 18, fy, 13, "chevron", hexc("#c4f677"), layer=-5)
    text(g, "Folder", 0, fy, "{inbox.folder}", SANS_B, 14, hexc("#d8ff8b"), align=1, layer=-5)
    shape(g, "Unread pill", x0 + w - 36 - 38, fy, 76, 20, hexc("#27371d"), hexc("#627b45"), 1, (4, 4, 4, 4), layer=-5, showif="inbox.unread.any")
    shape(g, "Unread pill dim", x0 + w - 36 - 38, fy, 76, 20, hexc("#27371d", 0), hexc("#3e5030"), 1, (4, 4, 4, 4), layer=-5, showif="!inbox.unread.any")
    text(g, "Unread", x0 + w - 36 - 6, fy, "{inbox.unread}", MONO, 12, hexc("#e6facb"), align=2, layer=-4)
    text(g, "Empty", x0, fy + 30, "{inbox.empty}", SANS_M, 13, SUB, layer=-4)
    gg = g + "/Messages"
    top = y0 + 6 + 32 + 6
    rh, gap = 34, 6
    cy = top + rh / 2
    shape(gg, "Row", 0, cy, w, rh, hexc("#151e10"), hexc("#79934f"), 1, (4, 4, 4, 4))
    shape(gg, "Row (selected)", 0, cy, w, rh, hexc("#34451f"), hexc("#dfff8b"), 1.5, (4, 4, 4, 4), selonly=1)
    icon(gg, "Icon", x0 + 16, cy, 16, "mail", "1 1 1 1", role="icon")
    text(gg, "Subject", x0 + 32, cy, "{item}", SANS_B, 14, TXT, role="label", showif="item.unread")
    text(gg, "Subject read", x0 + 32, cy, "{item}", SANS_M, 14, TXT, showif="item.read")
    icon(gg, "Chevron", x0 + w - 12, cy, 13, "chevron", hexc("#c4f677"))
    rows = int((y1 - 6 - top + gap) // (rh + gap))
    grid(gg, "list:inbox.rows", 1, rows, w, rows * rh + (rows - 1) * gap, x0, top, w, rh, spy=gap)
    page(g, (428, 321), SPOT_MINI, "phone.mini.box", "Inbox")

def inbox_message_large():
    """An open message (large): the header (Inbox / Message), From, the title, the body - the game's own texts (UniPad:
    inbox.msg.from / .subject / .body); B back to the list."""
    g = "Phone/Large/Inbox message"
    large_chrome(g, "Inbox", "inbox", "Back", hint=False, nav=False)
    W = 428
    shape(g, "Header", 0, LY(59.3), W, 27.8, hexc("#10190d"), layer=-6)
    shape(g, "Header line", 0, LY(73.2), W, 1, hexc("#789251"), layer=-5)
    text(g, "Heading", LX(6.4), LY(59.3), "Inbox", SANS_B, 13.9, hexc("#d8ff8b"), layer=-5)
    text(g, "What", LX(297.5), LY(59.3), "Message", SANS_B, 12.8, TXT, align=1, layer=-5)
    shape(g, "Body back", 0, LY((73.7 + 297) / 2), W, 297 - 73.7, hexc("#191f16"), layer=-6)
    em = 10.7
    x = LX(9.6)
    text(g, "From label", x, LY(73.7 + 7.5 + 7), "From:", SANS_M, em, hexc("#d8efbb"), layer=-4)
    text(g, "From", x + 32, LY(73.7 + 7.5 + 7), "{inbox.msg.from}", SANS_B, em, hexc("#e1ffa4"), layer=-4)
    # (top-anchored, so a long title / body grows downwards: anchor 1 measures y from the screen's top, 240 above the centre)
    elem(g, "text", "Subject", 0, 240 + LY(73.7 + 26), W - 19.2, 32, hexc("#edf4e2"), ["font=" + SANS_B, "text={inbox.msg.subject}", "align=0", "wrap=1"], scale=12.3 * EM / 32, layer=-4, anchor=1)
    shape(g, "Subject line", 0, LY(73.7 + 50), W - 19.2, 1.3, hexc("#465638"), layer=-4)
    elem(g, "text", "Body", 0, 240 + LY(73.7 + 58), W - 19.2, 32, hexc("#edf4e2"), ["font=" + SANS_M, "text={inbox.msg.body}", "align=0", "wrap=1"], scale=em * EM / 32, layer=-4, anchor=1)
    # a Session message's buttons (a party invite: Join / Decline - UniPad's inbox.msg.actions; none for the game's)
    gb = g + "/Buttons"
    bw2, bh2 = (W - 19.2 - 5) / 2, 24
    by2, x0 = LY(280), LX(9.6)
    bx2 = x0 + bw2 / 2
    shape(gb, "Button", bx2, by2, bw2, bh2, hexc("#151e10"), hexc("#79934f"), 1, (4, 4, 4, 4), showif="!item.red")
    shape(gb, "Button red", bx2, by2, bw2, bh2, hexc("#1e1310"), hexc("#9c5a52"), 1, (4, 4, 4, 4), showif="item.red")
    shape(gb, "Button (selected)", bx2, by2, bw2, bh2, hexc("#34451f"), hexc("#dfff8b"), 1.5, (4, 4, 4, 4), selonly=1, showif="!item.red")
    shape(gb, "Button red (selected)", bx2, by2, bw2, bh2, hexc("#4a1f1a"), hexc("#ff8a80"), 1.5, (4, 4, 4, 4), selonly=1, showif="item.red")
    text(gb, "Label", bx2, by2, "{item}", SANS_B, 11, TXT, align=1, role="label", showif="!item.red")
    text(gb, "Label red", bx2, by2, "{item}", SANS_B, 11, hexc("#ffaaa2"), align=1, showif="item.red")
    grid(gb, "list:inbox.msg.actions", 2, 1, W - 19.2, bh2 + 2, x0, by2 - bh2 / 2 - 1, bw2 + 5, bh2 + 2)
    y = LY(309)
    shape(g, "Nav bar", 0, y, W, 24, hexc("#111a0d"), r=(0, 0, 4, 4), layer=-8)
    shape(g, "Nav bar line", 0, LY(297), W, 1, c((184, 237, 114), 0.35), layer=-8)
    shape(g, "Diamond", 0, y, 6, 6, hexc("#bce889", 0), hexc("#bce889"), 1, rot=45, layer=-7)
    text(g, "Back", LX(414), y, "Back", MONO, 11.8, hexc("#efffdb"), align=2, layer=-7)
    icon(g, "B icon", LX(414) - 4 * 7.1 - 12, y, 18, "B", layer=-7)
    page(g, (428, 321), SPOT_LARGE, "phone.large.box", "Inbox")

def career_large():
    """Career (large): the game's Career Status (UniPad's list career.rows: headers, label / value rows with a bar where
    the game has one, DVD covers), a page bar (Left / Right: Overall / the stage / DVD Unlocks); B back."""
    g = "Phone/Large/Career"
    large_chrome(g, "Career", "career", "Back", hint=False, nav=False)
    W = 428
    shape(g, "Back", 0, LY((45.9 + 297) / 2), W, 297 - 45.9, hexc("#141e0f", 0.85), layer=-8)
    x0, w = LX(17), W - 34
    py = 45.4 + 6.4
    by = LY(py + 12.8)
    shape(g, "Page bar", 0, by, w, 25.6, hexc("#1b2614"), hexc("#627b45"), 1, (4, 4, 4, 4), layer=-6)
    icon(g, "Page prev", x0 + 14, by, 11, "chevron-left", hexc("#c4f677"), layer=-5, showif="career.prev")
    icon(g, "Page next", x0 + w - 14, by, 11, "chevron", hexc("#c4f677"), layer=-5, showif="career.next")
    text(g, "Page", 0, by, "{career.page}", SANS_B, 11.2, hexc("#d8ff8b"), align=1, layer=-5)
    text(g, "Empty", 0, LY(170), "{career.empty}", SANS_B, 11.2, TXT, align=1, layer=-5)
    gg = g + "/Rows"
    top = LY(py + 25.6 + 4.8)
    rh, gap = 25.6, 3.2
    cy = top + rh / 2
    # a header row; a label / value row (bar optional); a DVD cover (icon, title, how to get it)
    shape(gg, "Head", 0, cy, w, rh, hexc("#0f160b"), r=(4, 4, 4, 4), showif="item.head")
    text(gg, "Head text", x0 + 6.4, cy, "{item}", SANS_B, 11.2, hexc("#d8ff8b"), showif="item.head")
    shape(gg, "Row", 0, cy, w, rh, hexc("#151e10"), hexc("#3e5030"), 1, (4, 4, 4, 4), showif="!item.head")
    shape(gg, "Row (selected)", 0, cy, w, rh, hexc("#151e10", 0), hexc("#dfff8b"), 1, (4, 4, 4, 4), selonly=1, layer=1)
    text(gg, "Label", x0 + 12.8, cy, "{item}", SANS_M, 11.2, hexc("#edf4e2"), role="label", showif="item.row")
    text(gg, "Value", x0 + w - 6.4, cy, "{item.value}", SANS_B, 11.2, hexc("#d8ff8b"), align=2, showif="item.row")
    bw = w * 0.28
    bx = x0 + w - 6.4 - 38 - bw
    shape(gg, "Bar track", bx + bw / 2, cy, bw, 4.8, hexc("#0b1208"), r=(2.4, 2.4, 2.4, 2.4), showif="item.bar")
    for k in range(1, 11):
        fw = max(bw * 0.04, bw * k / 10)
        shape(gg, f"Bar {k}", bx + fw / 2, cy, fw, 4.8, hexc("#d3ff67"), r=(2.4, 2.4, 2.4, 2.4), showif=f"item.bar{k}")
    shape(gg, "DVD icon back", x0 + 16, cy, 18, 18, c((0, 0, 0), 0.3), r=(3, 3, 3, 3), showif="item.dvd")
    icon(gg, "DVD icon", x0 + 16, cy, 11, "lock", "1 1 1 1", role="icon", showif="item.dvd")
    text(gg, "DVD title", x0 + 30, cy - 5, "{item}", SANS_B, 10, hexc("#d8ff8b"), showif="item.dvd")
    text(gg, "DVD how", x0 + 30, cy + 6, "{item.sub}", SANS_M, 9, hexc("#edf4e2"), showif="item.dvd")
    rows = int((LY(290.6) - top + gap) // (rh + gap))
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
    """Players (large): everyone in the session, nearest first (the Living mod's list players.rows: blip colour, name,
    what they're doing, distance); A opens a player's page."""
    g = "Phone/Large/Players"
    large_chrome(g, "Players", "players", "Back", hint=False, nav=False)
    W = 428
    shape(g, "Back", 0, LY((45.9 + 297) / 2), W, 297 - 45.9, hexc("#141e0f", 0.85), layer=-8)
    x0, w = LX(17), W - 34
    # header (as the prototype): the server's name (servers have none yet: a sample) with the player count / 48 on its
    # right, and what the list is
    bh = 36
    by = LY(51.8 + bh / 2)
    shape(g, "Title bar", 0, by, w, bh, hexc("#1b2614"), hexc("#627b45"), 1, (4, 4, 4, 4), layer=-6)
    text(g, "Server", x0 + 8, by - 7, "{players.server}", SANS_B, 11.2, hexc("#d8ff8b"), layer=-5)
    text(g, "Count", x0 + w - 8, by - 7, "{players.count}", MONO, 11.2, hexc("#d8ff8b"), align=2, layer=-5)
    text(g, "Subtitle", x0 + 8, by + 8, "{players.title}", SANS_M, 9.6, SUB, layer=-5)
    text(g, "Empty", 0, LY(200), "{players.empty}", SANS_M, 11.2, SUB, align=1, layer=-5)
    gg = g + "/List"
    top = LY(51.8 + bh + 4.8)
    rh, gap = 25.6, 3.2
    cy = top + rh / 2
    shape(gg, "Row", 0, cy, w, rh, hexc("#151e10"), hexc("#3e5030"), 1, (4, 4, 4, 4))
    shape(gg, "Row (selected)", 0, cy, w, rh, hexc("#34451f"), hexc("#dfff8b"), 1.5, (4, 4, 4, 4), selonly=1)
    icon(gg, "Blip", x0 + 12, cy, 8, "dot", "1 1 1 1", role="icon")
    text(gg, "Name", x0 + 24, cy, "{item}", SANS_B, 11.2, TXT, role="label")
    text(gg, "Status", x0 + 150, cy, "{item.status}", SANS_M, 9.6, SUB)
    text(gg, "Party", x0 + w - 62, cy, "{item.tag}", MONO, 8.4, hexc("#5ad8e6"), align=2)   # (PARTY: yours; else their party's name)
    text(gg, "Distance", x0 + w - 8, cy, "{item.dist}", MONO, 9.6, SUB, align=2)
    rows = int((LY(290.6) - top + gap) // (rh + gap))
    grid(gg, "list:players.rows", 1, rows, w, rows * rh + (rows - 1) * gap, x0, top, w, rh, spy=gap)
    large_nav_ab(g)
    page(g, (428, 321), SPOT_LARGE, "phone.large.box", "Players")

def player_large(g="Phone/Large/Players player", pre="players", title="Players", ticon="players", nact=2):
    """A player's page (large): name; what they're doing and where; Set GPS, Invite to party; their car as the lobby's
    player card shows it (Career Stage, car + class, the class line, Acceleration / Top Speed / Handling / Visual
    rating in 10 steps - the Living mod's carinfo.cpp); the last result."""
    large_chrome(g, title, ticon, "Back", hint=False, nav=False)
    sh = (nact - 2) * 16   # (more actions: the car's rows move down)
    W = 428
    shape(g, "Back", 0, LY((45.9 + 297) / 2), W, 297 - 45.9, hexc("#141e0f", 0.85), layer=-8)
    x0, w = LX(17), W - 34
    by = LY(51.8 + 12.8)
    shape(g, "Title bar", 0, by, w, 25.6, hexc("#1b2614"), hexc("#627b45"), 1, (4, 4, 4, 4), layer=-6)
    text(g, "Name", 0, by, "{" + pre + ".sel.name}", SANS_B, 12.8, hexc("#e1ffa4"), align=1, layer=-5)
    cy = LY(81 + 11)
    shape(g, "Card", 0, cy, w, 22, hexc("#151e10"), hexc("#3e5030"), 1, (4, 4, 4, 4), layer=-6)
    text(g, "Card text", x0 + 10, cy, "{" + pre + ".sel.card}", SANS_M, 10.4, hexc("#edf4e2"), layer=-5)
    # Set GPS / Invite to party: label left, what it does on the right
    gg = g + "/Actions"
    top = LY(107)
    bh, gap = (24, 4) if nact <= 2 else (20, 3)
    ay = top + bh / 2
    shape(gg, "Box", 0, ay, w, bh, hexc("#151e10"), hexc("#79934f"), 1, (4, 4, 4, 4))
    shape(gg, "Box (selected)", 0, ay, w, bh, hexc("#34451f"), hexc("#dfff8b"), 1.5, (4, 4, 4, 4), selonly=1)
    text(gg, "Action", x0 + 12, ay, "{item}", SANS_B, 11.2, TXT, role="label", showif="!item.red")
    text(gg, "Action red", x0 + 12, ay, "{item}", SANS_B, 11.2, hexc("#ffaaa2"), showif="item.red")
    text(gg, "What", x0 + w - 24, ay, "{item.desc}", SANS_M, 9.2, SUB, align=2)
    icon(gg, "Chevron", x0 + w - 11, ay, 10, "chevron", hexc("#c4f677"))
    grid(gg, f"list:{pre}.actions", 1, nact, w, nact * bh + (nact - 1) * gap, x0, top, w, bh, spy=gap)
    # their car
    y = LY(168 + sh)
    text(g, "Career", x0 + 2, y, "{" + pre + ".sel.career}", SANS_M, 9.6, SUB, layer=-5)
    shape(g, "Car divider", 0, LY(176 + sh), w, 1, hexc("#2b3624"), layer=-6)
    y = LY(186 + sh)
    text(g, "Car", x0 + 2, y, "{" + pre + ".sel.car}", SANS_B, 11.2, TXT, layer=-5)
    text(g, "Car class", x0 + w - 2, y, "{" + pre + ".sel.carclass}", MONO, 10.4, hexc("#d8ff8b"), align=2, layer=-5)
    text(g, "Class line", x0 + 2, LY(199 + sh), "{" + pre + ".sel.classline}", SANS_M, 8.8, SUB, layer=-5)
    tx, tw = x0 + w * 0.34, w * 0.66 - 34
    for i, (lab, k) in enumerate((("ACCELERATION", "a"), ("TOP SPEED", "t"), ("HANDLING", "h"), ("VISUAL RATING", "v"))):
        y = LY(213 + sh + i * 13)
        text(g, f"{lab.title()} label", x0 + 2, y, lab, SANS_M, 8.8, SUB, layer=-5)
        if k != "v":   # performance: one solid bar, filled to its value (0..10) - user, 2026-12-20
            shape(g, f"{lab.title()} track", tx + tw / 2, y, tw, 5, hexc("#2b3624"), r=(2.5, 2.5, 2.5, 2.5), layer=-6)
            shape(g, f"{lab.title()} fill", tx + tw / 2, y, tw, 5, hexc("#d3ff67"), r=(2.5, 2.5, 2.5, 2.5), layer=-5,
                  bind=f"{pre}.sel.fill{k}", bindkind=1, bindrange="0 10")
            text(g, f"{lab.title()} value", x0 + w - 2, y, "{" + pre + ".sel.stat" + k + "}", MONO, 9.6, hexc("#d8ff8b"), align=2, layer=-5)
            continue
        sw = (tw - 9 * 2) / 10   # the visual rating: 10 steps (as the game's 10 stars)
        for s_ in range(10):
            sx = tx + s_ * (sw + 2) + sw / 2
            shape(g, f"{lab.title()} step {s_ + 1} off", sx, y, sw, 5, hexc("#2b3624"), r=(1.5, 1.5, 1.5, 1.5), layer=-6)
            shape(g, f"{lab.title()} step {s_ + 1}", sx, y, sw, 5, hexc("#d3ff67"), r=(1.5, 1.5, 1.5, 1.5), layer=-5, showif=f"{pre}.sel.{k}{s_ + 1}")
        text(g, f"{lab.title()} value", x0 + w - 2, y, "{" + pre + ".sel.stat" + k + "}", MONO, 9.6, hexc("#d8ff8b"), align=2, layer=-5)
    text(g, "Note", x0, LY(285), "{" + pre + ".sel.note}", MONO, 9.6, SUB, layer=-5)
    large_nav_ab(g)
    page(g, (428, 321), SPOT_LARGE, "phone.large.box", "{" + pre + ".sel.name}")

walkie_compact_home()
players_large()
player_large()
player_large("Phone/Large/Party member", "party", "Party", "party", 3)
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
