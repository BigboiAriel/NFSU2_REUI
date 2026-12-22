// UI editor menus (UniPad) - included by uied.cpp after Elem / the layout. See uied.h "menus".
//
// A menu is a custom menu page (the editor's menu bar): a group of its own, sub menus being groups inside it. Its
// rows are grids and carousels (groups directly inside it made widgets): tiles drawn per cell from the pieces of
// the first one, with roles - label, value (a slider / picker tile's value), fill + tab (slider), arrowL / arrowR
// (picker; a carousel's ends), bindicon, icon (the tile's picture), gtab / gtrack (its scroller) - and anywhere in
// the page: desc (the selected tile's description). Pieces marked "selected tile only" show on the selected tile.
// (2026-11-03: the older menus - groups ticked "menu page", one-row widgets (button / slider / picker / highlight
// rows), the widget kit and its templates, page scrolling / columns / highlight - were taken out: grids and
// carousels replaced them. Layouts with them load: old pages become custom menus, the rest is left out.)

// a row's group name from a label: "/" would make it a group inside a group (then it isn't a row of the page)
static std::string RowName(std::string label) {
    for (auto& c : label) if (c == '/' || c == '\\') c = '-';
    while (!label.empty() && label.back() == ' ') label.pop_back();
    while (!label.empty() && label[0] == ' ') label.erase(0, 1);
    return label;
}

// the menu tools show while the Menus workspace is the one being edited
static bool MenuWs() { return menuMode || IsMenus(g_editMode); }

// (button / slider / picker: the kinds of tile; highlight: an older one-row widget, only so its layouts still read)
enum WType { W_NONE = 0, W_BUTTON, W_SLIDER, W_PICKER, W_HIGHLIGHT, W_GRID, W_CAROUSEL, W_LISTBOX, W_NTYPES };
static const char* kWKey[] = { "none", "button", "slider", "picker", "highlight", "grid", "carousel", "listbox" };

struct Widget {
    std::string group;
    int type = W_BUTTON;
    std::string bind;                    // Setting key ("" = its own value / action)
    std::string desc;                    // shown by the page's description text while selected
    std::string action;                  // buttons: "page:<group>", "back", "close" ("" = nothing)
    std::vector<std::string> choices;    // pickers with no setting
    float min = 0, max = 1, step = 0.05f, value = 0;   // own value (unbound): number, or choice index
    // grids: its pieces are one cell (the top-left one), repeated cols x rows across gw x gh units (cell = gw / cols by
    // gh / rows), from gx, gy (the top-left cell's corner); scalePieces: the cell's pieces stretch from their own size
    // (refW x refH) to the cell's. More items than cols x rows scroll up and down. Items: a choice setting (bind), or
    // choices ("label;icon;action" each), or bind "list:<key>" (values <key>.count, <key>.N, <key>.N.icon).
    int cols = 4, rows = 3;
    float gw = 400, gh = 240, gx = -200, gy = -120, refW = 100, refH = 80;
    bool scalePieces = true;
    int startAt = 0;                     // where it sits on its origin: left (0) = its left edge on it, centre (1) = its middle,
                                         // right (2) = its right edge; always centred on it up and down. Short rows line up the same way.
    float ox = 0, oy = 0; bool hasOrigin = false;   // the origin (units); old layouts: worked out from where the grid is
    float spX = 0, spY = 0;              // spacing between tiles across / down (units): tiles shrink to keep the grid's size
    int totalRows = 0;                   // rows of tiles there are (more than the visible rows: it scrolls); 0 = the visible rows
    bool rowSpace = true;                // its slider / picker pieces are laid out across the whole row (older layouts: across a tile, converted on load)
    // Its tiles (no live list): one per cell, top-left to bottom-right, cols x total rows. Each is a little widget of its
    // own - a button (bind: an action setting, or action), a slider (bind: a number setting, or its own min / max / step /
    // value) or a picker (bind: a choice setting, or its own choices / value) - with its label, icon and description.
    std::vector<Widget> tiles;
    std::string label, icon;             // (a tile's)
    // Carousels: a grid's tiles on one row, cols of them on screen at once (gw x gh), totalRows of them in all; left /
    // right scroll the row (as the game's icon menus: the pause menu). centred: the selected tile stays in the middle
    // slot (the row slides under it); otherwise the cursor moves and the row scrolls at the edges. wrap: past the last
    // comes the first. Its "left arrow" / "right arrow" pieces stay at their own places (light up when pressed); its
    // scroller tab moves across its track.
    bool centred = true, wrap = false;
    bool selStill = true;                // carousel: the selected tile's highlight (its "selected tile only" pieces) stays in
                                         // its slot while the tiles slide into it (as the game's pause menu); off: it rides the tile
    float unselScale = 0.85f;            // carousel: the size of the tiles not selected (their pieces, about the tile's middle;
                                         // in between while sliding), 1 = the same as the selected one
    bool vertical = false;               // carousel: its tiles in one column (rows of them on screen), up / down scroll it
                                         // (the game's Body Parts list)
    float stagger = 0;                   // grids: each tile's In waits this much longer than the one before (ms; 0: together)
    bool paged = false;                  // grids: tiles past cols x rows go on pages side by side (left / right past the edge
                                         // turns the page, up / down stays on it), not on rows below; its pieces with the role
                                         // "empty" show in a page's free places
    std::string moveCmd;                 // grids: a host command run as the cursor moves ({tile}: where to; Joy Ride: the movie's
                                         // own list follows - "fe:@mcRowControlArea.mcRowControl.setIndex({tile})", which plays its sound)
};
static int CarSlots(const Widget& w) { return std::max(1, w.vertical ? w.rows : w.cols); }   // (a carousel's slots on screen)
static bool GridLike(const Widget& w) { return w.type == W_GRID || w.type == W_CAROUSEL || w.type == W_LISTBOX; }   // (tiles, drawn per cell)
// A list box: a grid of one column whose rows scroll up / down (the game's performance parts list) - its rows on screen,
// all its items below; up / down arrows (roles arrowU / arrowD, always shown; arrowUon / arrowDon: only lit) light as
// the cursor pushes the list past that end.
// a tile's size (the grid's width / height less the spacing, shared out) and the step from one tile to the next
static float GCellW(const Widget& w) { int c = std::max(1, w.cols); return std::max(1.f, (w.gw - (c - 1) * w.spX) / c); }
static float GCellH(const Widget& w) { int r = std::max(1, w.rows); return std::max(1.f, (w.gh - (r - 1) * w.spY) / r); }
static float GPitchX(const Widget& w) { return GCellW(w) + w.spX; }
static float GPitchY(const Widget& w) { return GCellH(w) + w.spY; }
// The origin: left / centre / right puts the grid's left edge / middle / right edge on it, and its middle is always on it
// up and down. GridPlace moves the grid (and its pieces) there.
static void GridOrigin(Widget& w) {   // (a grid without one yet: where it is now)
    if (w.hasOrigin) return;
    w.ox = w.gx + std::max(0, std::min(2, w.startAt)) * 0.5f * w.gw; w.oy = w.gy + w.gh / 2; w.hasOrigin = true;
}
static void GridPlace(Widget& w) {
    GridOrigin(w);
    float tx = w.ox - std::max(0, std::min(2, w.startAt)) * 0.5f * w.gw, ty = w.oy - w.gh / 2;
    float dx = tx - w.gx, dy = ty - w.gy;
    if (dx == 0 && dy == 0) return;
    for (auto& e : MenuElems()) if (InGroup(e.group, w.group)) { e.x += dx; e.y += dy; }
    w.gx = tx; w.gy = ty; g_dirty = true;
}
struct Page {
    std::string group;
    bool start = false;                  // opened by the menu key
    bool useSel = true; float selCol[4] = { 202 / 255.f, 244 / 255.f, 138 / 255.f, 1.f };   // selected row's label / value
    std::string selTok; float selTokA = 1;   // (the selected colour from a colour token: its colour, times selTokA)
    bool dedicated = true;               // a custom menu (all are now; saved for older builds)
    bool pauseMenu = false;              // opened instead of the game's pause menu (by the menu driver, UniPad)
    bool pauseOptions = false;           // opened instead of the pause menu's Options screen (Audio / Display / Gameplay / Player)
    bool confirm = false;                // opened instead of the game's Yes / No confirm dialogs ({dialog.text}: its question)
    bool worldMap = false;               // opened instead of the game's World Map (UniPad drives the game's own with its buttons)
    bool raceDialog = false;             // opened instead of the race start dialog (UI_EngageRaceDialog: Accept / Decline)
    bool raceDialogMp = false;           // ... in a multiplayer session (COOP / SOLO / race settings)
    bool garage = false;                 // opened instead of the garage menu ("The Garage": UI_CareerCrib)
    bool carSelect = false;              // ... the garage's Car Select (UI_CareerCarSelect: the game keeps the controls)
    bool parts = false;                  // ... the garage's Change Parts menu (UI_ChooseCustomizeCategory, from the garage)
    bool perfParts = false;              // ... its Performance Parts menu (UI_ChoosePerformanceCategory)
    bool specialties = false;            // ... its Specialties menu (UI_ICEMAIN)
    bool perfUpgrade = false;            // ... a performance category's upgrade menu (UI_ChoosePerformancePackage + its parts list)
    bool rimBrands = false;              // ... Body Parts' Rims: its rim brand menu (UI_ChooseRimBrand)
    bool bodyParts = false;              // ... Body Parts' browser at its categories (UI_GenericParts_Browser: the game keeps the controls)
    bool neon = false;                   // ... Specialties' Neon: its menu (UI_CustomNeonMain)
    bool trackSelect = false;            // ... its track select (UI_QRTrackSelect; the game keeps the controls)
    bool paintMenu = false;              // ... the Graphics Shop menu before it (UI_ChoosePaintCategory: Paint, Vinyls...)
    bool vinylLayer = false;             // ... its Vinyls: the vinyl layers (UI_ChooseVinylLayer; the game keeps the controls)
    bool decalShop = false;              // ... its Decals: the decal shop (UI_DecalMain: locations, then their slots; the game keeps the controls)
    bool paint = false;                  // ... the paint shop (UI_Paint: its categories, then their swatches; the game keeps the controls)
    bool quickRace = false;              // ... the main menu's Quick Race menu (UI_QRModeSelect: the race types)
    bool qrCarSelect = false;            // ... the main menu's Customize / Quick Race car select (the game keeps the controls)
    bool createProfile = false;          // ... its Create Profile name entry (the game keeps the keys: typing, Enter, Esc)
    bool memCard = false;                // ... the memory card screen (MC_Main: loading / saving, its messages and prompts)
    bool loadList = false;               // ... the Load / Save game list (MC_List: the profiles; the game keeps the controls)
    bool careerMenu = false;             // ... the main menu's Career menu (UI_StartCareer: Resume / New / Load...)
    bool mainMenu = false;               // ... the front end's main menu (UI_Main: Career, Quick Race...)
    bool careerMap = false;              // ... the garage's World Map (UI_CareerWorldMap: replaying won events; the game keeps the controls)
    bool iceParts = false;               // ... a specialty's parts (UI_IcePartsOverlay / UI_NeonPartsOverlay: the game keeps the controls)
    std::vector<std::pair<std::string, std::string>> feSwaps;   // out of the world (the garage, the front end): colour
                                         // tokens swapped on this menu and its sub menus (from -> to: hud.shade -> Menu.grey.1)
    std::string title;                   // header text: what "page: header text" pieces and {page.title} show on it
    std::vector<std::pair<std::string, std::string>> prompts;   // its button prompts (button key, label): the glyph bar's
                                         // {page.prompt.N} / list:page.prompt; none: its parent menu's
    std::vector<std::string> shared;     // shared pieces (groups: the glyph bar, the performance bar...) drawn over this menu
                                         // and its sub menus, with what its parent menus show
    std::string startTile;               // a value naming the tile it opens on (the game's own list's: "flash:_level0.feScreen.mStartingIndex")
    std::string standIn;                 // a game screen it opens in place of (the host's key: Joy Ride's Flash screen,
                                         // "jra_menus/hangoutmainmenu"); "" none. The host opens / closes it (MenuPageFor)
    bool gameKeeps = false;              // the game keeps the controls: the host feeds it none (its own list moves, plays its
                                         // sounds, picks); the page shows it (a live list's <key>.sel) - MenuGameKeeps
    std::string backCmd;                 // a host command for back (Joy Ride: "fe:..." - the calls the screen's own back makes);
                                         // "": back stays the game's - MenuBackCommand
    bool hideGame = false;               // the game's own screen is hidden while the page is up (Joy Ride: _level0.feScreen) -
                                         // the page does it all - MenuHidesGame
    // Frame (2026-12-20, the phone): the page is laid out in a box of its own (frame: centre x, y and size in layout
    // units from the screen centre) and drawn moved and scaled into another box - frameTo, or the value of the token
    // frameTok ("cx cy w h", so a mod switches it live: the phone's mini / large / compact spots). Uniform scale
    // (fits the box); frameClip: nothing of it drawn outside the box.
    bool framed = false; float frame[4] = {0, 0, 320, 240}; float frameTo[4] = {0, 0, 320, 240};
    std::string frameTok; bool frameClip = true;
};
static std::vector<Widget> g_widgets;
static std::vector<Page> g_pages;

std::vector<Setting> settings;
std::function<void(int)> menuSound;
std::function<void()> menuChanged;

static Widget* WidgetOf(const std::string& g) { for (auto& w : g_widgets) if (w.group == g) return &w; return nullptr; }
static Page* PageOf(const std::string& g) { for (auto& p : g_pages) if (p.group == g) return &p; return nullptr; }
// Header text (2026-11-08): a menu's title, typed in its right-click menu. A text with the role "page: header text"
// shows the title of the menu on screen instead of its own text (its own when that menu has none); {page.title} puts it
// into any text. Shared pieces show the menu they're drawn over; so a header in a linked group needs no change per menu.
static const Page* g_titlePage = nullptr;   // the menu being drawn (its shared pieces too); null: the element's own menu
static std::string OwnerPage(const std::string& g);
// Button prompts (2026-11-09): a menu's (its right-click menu) - "South: Select", "East: Back"... - for the glyph bar:
// {page.prompt.count}, {page.prompt.N} its label, {page.prompt.N.icon} the button's icon (icon:auto:<button>, as an
// image's texture), {page.prompt.N.button}; a grid's live list "page.prompt". A menu with none has its parent menu's.
// Shared pieces show the prompts of the menu on screen.
static std::string ParentMenu(const std::string& page);
static const Page* PromptPage(const std::string& group) {
    const Page* p = g_titlePage;
    if (!p) { std::string pg = OwnerPage(group); p = pg.empty() ? nullptr : PageOf(pg); }
    while (p && p->prompts.empty()) { std::string up = ParentMenu(p->group); p = up.empty() ? nullptr : PageOf(up); }
    return p;
}
static bool PageToken(const std::string& key, std::string& v) {
    const Page* p = PromptPage(g_tokGroup);
    int n = p ? (int)p->prompts.size() : 0;
    if (key == "page.prompt.count") { v = std::to_string(n); return true; }
    if (key.compare(0, 12, "page.prompt.") != 0) return false;
    int i = atoi(key.c_str() + 12);
    size_t dot = key.find('.', 12);
    std::string what = dot == std::string::npos ? std::string() : key.substr(dot + 1);
    v.clear();
    if (i < 1 || i > n) return true;   // (no such prompt: blank - "show only while page.prompt.N" hides its pieces)
    const auto& pr = p->prompts[i - 1];
    v = what.empty() ? pr.second : what == "icon" ? "icon:auto:" + pr.first : what == "button" ? pr.first : std::string();
    return true;
}
static std::string TitleFor(const std::string& group) {
    std::string pg = OwnerPage(group);
    const Page* p = g_titlePage ? g_titlePage : pg.empty() ? nullptr : PageOf(pg);
    std::string t = p ? p->title : std::string();
    // a title with values in it ({gm.upgrade.title}: the category picked)
    if (t.find('{') != std::string::npos && t.find("{page.") == std::string::npos) t = Expand(t);
    return t;
}
// The page a group belongs to: itself or the nearest group around it that's a page ("" = none). A custom menu can sit
// inside another (a sub menu: "Pause 1/Unipad Options"); its pieces are its own, not the menu around it's.
static std::string OwnerPage(const std::string& g) { for (std::string x = g; !x.empty(); x = GroupParent(x)) if (PageOf(x)) return x; return std::string(); }
static std::string ParentMenu(const std::string& page) { return OwnerPage(GroupParent(page)); }   // the menu a sub menu is in ("" = top level)
// Shared pieces (2026-11-05/06): groups a menu shows over itself and all of its sub menus - the glyph bar, the performance
// bar... - drawn on top of the page and not as a part of the page they live in (usually the "Shared" menu): one copy,
// edited in one place. A sub menu adds its own to its parent menus'.
struct SharedUse { std::string group, from; };   // (from: the menu that switched it on)
static std::vector<SharedUse> PageShared(const std::string& page) {
    std::vector<std::string> chain;
    for (std::string x = page; !x.empty(); x = ParentMenu(x)) chain.push_back(x);
    std::vector<SharedUse> v;
    for (auto it = chain.rbegin(); it != chain.rend(); ++it)   // (the top menu's first: under a sub menu's own)
        if (Page* p = PageOf(*it)) for (auto& g : p->shared) {
            bool dup = false; for (auto& u : v) dup |= u.group == g;
            if (!dup && !g.empty()) v.push_back({g, *it});
        }
    return v;
}
// the token swaps a page takes out of the world: its own and its parent menus' (a sub menu's own win)
static std::vector<std::pair<std::string, std::string>> PageSwaps(const std::string& page) {
    std::vector<std::pair<std::string, std::string>> v;
    for (std::string x = page; !x.empty(); x = ParentMenu(x))
        if (Page* p = PageOf(x)) for (auto& s : p->feSwaps) {
            bool had = false; for (auto& o : v) had |= o.first == s.first;
            if (!had) v.push_back(s);
        }
    return v;
}
static bool OutOfWorld() { std::string v; return tokens && tokens("in_world", v) && v.empty(); }   // (host: the game state isn't 6)
static bool IsShared(const std::string& g) {   // (in a group some menu shows as a shared piece)
    for (auto& p : g_pages) for (auto& x : p.shared) if (!x.empty() && InGroup(g, x)) return true;
    return false;
}
static Setting* SettingOf(const std::string& k) { if (k.empty()) return nullptr; for (auto& s : settings) if (s.key == k) return &s; return nullptr; }
static void Snd(int s) { if (menuSound) menuSound(s); }
// the widget an element belongs to: its group or the nearest group around it that's a widget
static Widget* WidgetFor(const std::string& eg) {
    for (std::string g = eg; !g.empty(); g = GroupParent(g)) if (Widget* w = WidgetOf(g)) return w;
    return nullptr;
}
// renames / copies / deletes follow the groups
static void MenuRebase(const std::string& from, const std::string& to) {
    LinksRebase(from, to);   // (linked groups follow theirs)
    for (auto& p : g_pages) for (auto& x : p.shared) if (!x.empty() && InGroup(x, from)) x = CleanGroup(to + x.substr(from.size()));   // (shared pieces follow their group)
    for (auto& w : g_widgets) if (InGroup(w.group, from)) w.group = CleanGroup(to + w.group.substr(from.size()));
    for (auto& p : g_pages) if (InGroup(p.group, from)) p.group = CleanGroup(to + p.group.substr(from.size()));
    auto follow = [&](Widget& w) { if (w.action.compare(0, 5, "page:") == 0 && InGroup(w.action.substr(5), from)) w.action = "page:" + CleanGroup(to + w.action.substr(5 + from.size())); };
    for (auto& w : g_widgets) { follow(w); for (auto& t : w.tiles) follow(t); }
}
static void MenuCopy(const std::string& from, const std::string& to) {
    std::vector<Widget> add; for (auto& w : g_widgets) if (InGroup(w.group, from)) { Widget c = w; c.group = to + w.group.substr(from.size()); add.push_back(c); }
    for (auto& w : add) g_widgets.push_back(w);
}
static void MenuForget(const std::string& g) {
    g_widgets.erase(std::remove_if(g_widgets.begin(), g_widgets.end(), [&](const Widget& w) { return InGroup(w.group, g); }), g_widgets.end());
    g_pages.erase(std::remove_if(g_pages.begin(), g_pages.end(), [&](const Page& p) { return InGroup(p.group, g); }), g_pages.end());
}

// ---------------------------------------------------------------- values
static bool g_menuValDirty = false;   // an unbound widget's own value changed (saved with the layout on close)
static bool g_menuOtherEdits = false; // ... while other editor changes were unsaved: then it isn't saved on its own
static float WGet(const Widget& w) { Setting* s = SettingOf(w.bind); return s && s->get ? s->get() : w.value; }
static void WSet(Widget& w, float v) {
    if (Setting* s = SettingOf(w.bind)) { if (s->set) s->set(v); if (menuChanged) menuChanged(); }
    else { if (!g_menuValDirty) g_menuOtherEdits = g_dirty; w.value = v; g_dirty = true; g_menuValDirty = true; }
}
static void WRange(const Widget& w, float& lo, float& hi, float& st) {
    if (Setting* s = SettingOf(w.bind)) { lo = s->min; hi = s->max; st = s->step; }
    else { lo = w.min; hi = w.max; st = w.step; }
    if (hi <= lo) hi = lo + 1; if (st <= 0) st = (hi - lo) / 20;
}
static float WFrac(const Widget& w) { float lo, hi, st; WRange(w, lo, hi, st); return std::max(0.f, std::min(1.f, (WGet(w) - lo) / (hi - lo))); }
static std::vector<std::string> WChoices(const Widget& w) {
    if (Setting* s = SettingOf(w.bind)) if (s->choices) return s->choices();
    return w.choices;
}
static std::string WText(const Widget& w) {
    if (w.type == W_PICKER) {
        auto c = WChoices(w); if (c.empty()) return "-";
        int i = (int)lroundf(WGet(w)); i = ((i % (int)c.size()) + (int)c.size()) % (int)c.size();
        return c[i];
    }
    if (w.type == W_SLIDER) {
        Setting* s = SettingOf(w.bind);
        if (s && s->format) return s->format(WGet(w));
        char b[24]; snprintf(b, sizeof b, "%d%%", (int)lroundf(WFrac(w) * 100)); return b;
    }
    return "";
}

// ---------------------------------------------------------------- page structure
struct Row { Widget* w; float y, x; };
constexpr float kBand = 6.f;   // rows this close in height are side by side (columns)
// a row's height: its label's, else the middle of its texts, else of all its elements
static float RowY(const Widget& w) {
    float sum = 0; int n = 0, nt = 0; float st = 0;
    for (auto& e : MenuElems()) {
        if (!InGroup(e.group, w.group)) continue;
        if (e.role == "label") return e.y;
        if (e.type == E_TEXT) { st += e.y; ++nt; }
        sum += e.y; ++n;
    }
    return nt ? st / nt : n ? sum / n : 0.f;
}
// a row's place across: its label's, else the middle of its pieces
static float RowX(const Widget& w) {
    float lo = 1e9f, hi = -1e9f;
    for (auto& e : MenuElems()) {
        if (!InGroup(e.group, w.group)) continue;
        if (e.role == "label") return e.x;
        lo = std::min(lo, e.x); hi = std::max(hi, e.x);
    }
    return lo <= hi ? (lo + hi) / 2 : 0.f;
}
// rows top to bottom, side-by-side ones left to right
static std::vector<Row> PageRows(const Page& p) {
    std::vector<Row> r;
    for (auto& w : g_widgets)
        if (GroupParent(w.group) == p.group && GridLike(w) && !IsShared(w.group)) r.push_back({ &w, RowY(w), RowX(w) });
    std::stable_sort(r.begin(), r.end(), [](const Row& a, const Row& b) { return fabsf(a.y - b.y) > kBand ? a.y < b.y : a.x < b.x; });
    return r;
}
// Grid moves. dy: -1 up / +1 down -> the nearest line of rows that way (wrapping on a fresh press), the one closest
// across; dx: -1 / +1 -> the next row on the same line (-1 if none).
static int MoveSel(const std::vector<Row>& r, int cur, int dy, int dx, bool wrap) {
    int n = (int)r.size(); if (!n) return -1;
    const Row& c = r[cur];
    if (dx) {
        int best = -1; float bd = 1e9f;
        for (int i = 0; i < n; ++i)
            if (i != cur && fabsf(r[i].y - c.y) <= kBand && (r[i].x - c.x) * dx > 0.5f && fabsf(r[i].x - c.x) < bd) { bd = fabsf(r[i].x - c.x); best = i; }
        return best;
    }
    // the nearest line that way, or (wrapping) the farthest the other way
    float lineY = 0; bool found = false;
    for (auto& o : r) {
        float d = (o.y - c.y) * dy;
        if (d > kBand && (!found || d < (lineY - c.y) * dy)) { lineY = o.y; found = true; }
    }
    if (!found) {
        if (!wrap) return cur;
        for (auto& o : r) if (!found || (o.y - lineY) * -dy > 0) { lineY = o.y; found = true; }
    }
    int best = cur; float bd = 1e9f;
    for (int i = 0; i < n; ++i)
        if (fabsf(r[i].y - lineY) <= kBand && fabsf(r[i].x - c.x) < bd) { bd = fabsf(r[i].x - c.x); best = i; }
    return best;
}
// ---------------------------------------------------------------- runtime
static struct MenuState {
    bool open = false;
    std::vector<std::string> stack;      // pages opened, the last is shown
    std::vector<int> selStack;           // selected row on each
    std::vector<bool> over;              // each: opened over the one under it (drawn on top of it, which stays shown)
    int sel = 0;                         // the selected row (grid / carousel)
    bool was[6] = {}; double held[6] = {}, next[6] = {};
    double flashL = 0, flashR = 0, flashU = 0, flashD = 0, t = 0;
    std::map<std::string, int> lastDir;   // each list box: the cursor's last move (-1 up, 1 down)
    std::string capturing;   // the binding row (its group) waiting for an input; looked up each time, as the widget
                             // list can be replaced (undo, reload, duplicate...) while it waits
    struct GridSt { int sel = -1, top = 0; float scroll = 0; bool locked = false; int wantCol = -1; int pressTile = -1; double pressAt = -100; std::string startStamp; };   // each grid's cursor (item), top row,
                             // shown scroll; locked: left / right change its slider / picker tile (B lets go)
    std::map<std::string, GridSt> grids;
    bool moved = false;      // the cursor was moved since the page opened (a page's start tile stops following then)
} g_menu;
// Fades (menuFade seconds; 0 = none): a page fades in as the menu opens, out as it closes (the game showing through),
// and pages cross-fade when one opens another / goes back. customMenus off: no page stands in for the game's menus
// (pause, its Options, the Yes / No dialogs, the World Map) - the game's own show; the menu key's page still opens.
float menuFade = 0.15f;
bool customMenus = true;
static double g_menuOpenAt = -100;   // when the page now shown came up
static struct { std::string page, under; int sel = 0, underSel = 0; double at = -100; bool on = false; } g_fadeOut;   // the page fading out (and the one it was over)
static void FadeOutNow() {
    if (g_menu.stack.empty()) return;
    g_fadeOut.page = g_menu.stack.back(); g_fadeOut.sel = g_menu.sel; g_fadeOut.at = ImGui::GetTime(); g_fadeOut.on = menuFade > 0;
    bool ov = g_menu.stack.size() > 1 && !g_menu.over.empty() && g_menu.over.back();
    g_fadeOut.under = ov ? g_menu.stack[g_menu.stack.size() - 2] : std::string();
    g_fadeOut.underSel = ov && !g_menu.selStack.empty() ? g_menu.selStack.back() : 0;
}

// ---------------------------------------------------------------- grids
// (a live list's item: <key>.N.color "r g b" tints its icon piece, <key>.N.on "1" / "0" shows its "item on" / "item
// off" pieces - neither when it has none; <key>.N.locked "1" shows its "locked" pieces - a padlock - and only then)
static const float kOffAlpha = 60 / 255.f;   // an "off" live list item's icon and label (the game's World Map legend: 0x496920)
struct GItem { std::string label, icon, action, value, key; int tile = -1;   // key: a live list item's value name (<list>.N; its fields <list>.N.<field>)
    float tint[3] = {1, 1, 1}; bool hasTint = false; int on = -1; bool locked = false; };
// a piece only for slider / picker tiles: laid out across the grid's whole row (those tiles take a row of their own), so
// changing the columns doesn't squeeze it
static bool RowPiece(const Elem& e) { return e.tileKinds && !(e.tileKinds & ~6); }
static bool GridHasTiles(const Widget& w) { return w.bind.empty(); }   // (not a live list / a choice setting)
static int GridTileCount(const Widget& w) {
    if (w.type == W_CAROUSEL) return std::max(1, w.totalRows);   // (a carousel: totalRows = its tiles)
    return std::max(1, w.cols) * std::max(1, w.totalRows > 0 ? w.totalRows : w.rows);
}
static std::string TileName(int i) { return "Button " + std::to_string(i + 1); }
static void GridFitTiles(Widget& w) {   // a tile for every cell (more are kept: rows taken away and put back keep theirs)
    if (!GridLike(w)) return;
    for (int n = GridTileCount(w); (int)w.tiles.size() < n;) { Widget t; t.type = W_BUTTON; t.label = TileName((int)w.tiles.size()); w.tiles.push_back(t); }
}
static Widget* GridTile(Widget& w, int i) {
    if (!GridHasTiles(w) || i < 0 || i >= GridTileCount(w)) return nullptr;
    GridFitTiles(w); return &w.tiles[i];
}
static std::string TileKey(const Widget& g, int tile) { return g.group + "\x01" + std::to_string(tile); }
static std::vector<GItem> GridItemsAll(const Widget& w);
static std::vector<GItem> GridItems(const Widget& w) {   // the items the grid has room for (total rows)
    auto v = GridItemsAll(w);
    if (w.totalRows > 0) { size_t cap = (size_t)w.totalRows * (w.type == W_CAROUSEL ? 1 : std::max(1, w.cols)); if (v.size() > cap) v.resize(cap); }
    return v;
}
static std::vector<GItem> GridItemsAll(const Widget& w) {
    std::vector<GItem> v;
    if (w.bind == "list:page.prompt") {   // the menu's button prompts (the one on screen's, for a shared piece)
        if (const Page* p = PromptPage(w.group))
            for (auto& pr : p->prompts) { GItem it; it.label = pr.second; it.icon = "icon:auto:" + pr.first; v.push_back(it); }
        return v;
    }
    if (w.bind.compare(0, 5, "list:") == 0) {   // another mod's / REUI's values
        std::string key = w.bind.substr(5), s;
        int n = tokens && tokens(key + ".count", s) ? atoi(s.c_str()) : 0;
        for (int i = 1; i <= std::min(n, 1000); ++i) {
            GItem it; std::string k = key + "." + std::to_string(i); it.key = k;
            if (tokens) {
                tokens(k, it.label); tokens(k + ".icon", it.icon); tokens(k + ".value", it.value);
                std::string c, o; int r, g, b;
                if (tokens(k + ".color", c) && sscanf(c.c_str(), "%d %d %d", &r, &g, &b) == 3) { it.tint[0] = r / 255.f; it.tint[1] = g / 255.f; it.tint[2] = b / 255.f; it.hasTint = true; }
                if (tokens(k + ".on", o) && !o.empty()) it.on = o != "0";
                if (tokens(k + ".locked", o) && !o.empty()) it.locked = o != "0";
                tokens(k + ".action", it.action);
                if (it.action.compare(0, 7, "page:~/") == 0)   // (a page beside the grid's own: the phone's Phone/Large/x and Phone/Compact/x share their lists)
                    it.action = "page:" + GroupParent(OwnerPage(w.group)) + it.action.substr(6);
            }
            if (it.action.empty()) it.action = w.action;   // (the grid's own: a host command, {tile} the item picked)
            v.push_back(it);
        }
        return v;
    }
    if (Setting* st = SettingOf(w.bind)) { if (st->choices) for (auto& c : st->choices()) v.push_back({c, "", ""}); return v; }   // (older grids)
    for (int i = 0, n = GridTileCount(w); i < n; ++i) {   // its tiles
        GItem it; it.tile = i;
        if (i < (int)w.tiles.size()) { const Widget& t = w.tiles[i]; it.label = t.label; it.icon = t.icon; it.action = t.action; }
        else it.label = TileName(i);
        v.push_back(it);
    }
    return v;
}
// Older layouts: a grid's items ("label;icon;action" choices) become its tiles ("Item N" -> "Button N"); grids always
// stretch their pieces to the tile now.
static void GridMigrate(Widget& w) {
    if (!GridLike(w)) return;
    if (!w.rowSpace) {   // slider / picker pieces laid out across a tile (squeezed when columns were added): spread back across the row
        float f = w.refW > 0.5f ? w.gw / w.refW : 1.f;
        if (!w.group.empty() && fabsf(f - 1.f) > 0.001f)
            for (auto& e : MenuElems()) if (InGroup(e.group, w.group) && RowPiece(e)) {
                e.x = w.gx + (e.x - w.gx) * f;
                if (e.type != E_TEXT || e.w > 0) e.w *= f;
            }
        w.rowSpace = true;
    }
    if (!w.scalePieces) { w.refW = GCellW(w); w.refH = GCellH(w); w.scalePieces = true; }
    if (!w.bind.empty() || !w.tiles.empty() || w.choices.empty()) { w.choices.clear(); GridFitTiles(w); return; }
    for (auto& c : w.choices) {
        Widget t; t.type = W_BUTTON;
        size_t a = c.find(';'), b = a == std::string::npos ? a : c.find(';', a + 1);
        t.label = c.substr(0, a);
        if (a != std::string::npos) t.icon = c.substr(a + 1, b == std::string::npos ? std::string::npos : b - a - 1);
        if (b != std::string::npos) t.action = c.substr(b + 1);
        if (t.label.compare(0, 5, "Item ") == 0 && t.label.size() > 5 && t.label.find_first_not_of("0123456789", 5) == std::string::npos) t.label = "Button " + t.label.substr(5);
        w.tiles.push_back(t);
    }
    w.choices.clear();
    GridFitTiles(w);
    // the first tile's label piece (the editor shows the pieces themselves as the first tile)
    if (!w.group.empty())
        for (auto& e : MenuElems()) if (InGroup(e.group, w.group) && e.type == E_TEXT && e.role == "label" && e.text.find('{') == std::string::npos) e.text = w.tiles[0].label;
}
// Where each item sits: tiles fill the rows left to right, but with more than one column a slider / picker tile takes a
// whole row of its own (the row before it ends early; the next tile starts a new row).
struct GSlot { int row = 0, col = 0, span = 1; };
static bool GridWide(const Widget& w, int i) {
    return w.type == W_GRID && w.cols > 1 && GridHasTiles(w) && i >= 0 && i < (int)w.tiles.size() && (w.tiles[i].type == W_SLIDER || w.tiles[i].type == W_PICKER);
}
static std::vector<GSlot> GridLayout(const Widget& w, int n) {
    std::vector<GSlot> v; v.reserve(n);
    int cols = std::max(1, w.cols), r = 0, c = 0;
    if (w.type == W_CAROUSEL) { for (int i = 0; i < n; ++i) v.push_back(w.vertical ? GSlot{i, 0, 1} : GSlot{0, i, 1}); return v; }   // (one row / column)
    if (w.type == W_GRID && w.paged) {
        const int per = cols * std::max(1, w.rows);
        for (int i = 0; i < n; ++i) v.push_back({i % per / cols, i / per * cols + i % cols, 1});
        return v;
    }
    for (int i = 0; i < n; ++i) {
        if (GridWide(w, i)) { if (c > 0) { ++r; c = 0; } v.push_back({r, 0, cols}); ++r; continue; }
        v.push_back({r, c, 1});
        if (++c >= cols) { c = 0; ++r; }
    }
    return v;
}
static int GridRowsOf(const std::vector<GSlot>& L) { int r = 0; for (auto& s : L) r = std::max(r, s.row + 1); return r; }
static bool GridPaged(const Widget& w) { return w.type == W_GRID && w.paged; }
// how many cells a row's tiles are moved across (a short row, starting from the centre / right)
static float GridRowShift(const Widget& w, const std::vector<GSlot>& L, int row) {
    if (GridPaged(w)) return 0.f;
    int cols = std::max(1, w.cols), in = 0;
    for (auto& s : L) if (s.row == row) in += s.span;
    return in <= 0 ? 0.f : (cols - std::min(cols, in)) * 0.5f * std::max(0, std::min(2, w.startAt));
}
static void GridKeepVisible(const Widget& w, MenuState::GridSt& st, int count);
// a live list whose selection another mod keeps (<key>.sel: the game's own list): its cursor always shows
static bool GridGameSel(const Widget& w) {
    std::string sv;
    return w.bind.compare(0, 5, "list:") == 0 && tokens && tokens(w.bind.substr(5) + ".sel", sv) && !sv.empty();
}
// a live list another mod says isn't in use now (<key>.focus "0": the game's controls are on another list): no cursor
static bool GridFocusOff(const Widget& w) {
    std::string sv;
    return w.bind.compare(0, 5, "list:") == 0 && tokens && tokens(w.bind.substr(5) + ".focus", sv) && sv == "0";
}
// each grid's last pick (its group): a menu opened again (backing out of the one it opened - the game's screens come and
// go, each opening the menu afresh) starts on the tile picked, as the game's own menus do
static std::map<std::string, int> g_tileMemory;
static MenuState::GridSt& GridState(const Widget& w, int count) {
    auto& st = g_menu.grids[w.group];
    bool first = st.sel < 0;
    if (first) {   // first look: on the setting's value, scrolled to it
        Setting* s = SettingOf(w.bind);
        st.sel = s && s->get ? (int)lroundf(s->get()) : w.bind.empty() ? (int)lroundf(w.value) : 0;
        auto mem = g_tileMemory.find(w.group);
        if (mem != g_tileMemory.end() && !(s && s->get) && (w.bind.empty() || w.bind.compare(0, 5, "list:") == 0)) st.sel = mem->second;
    }
    std::string sv;   // a live list whose selection another mod keeps: <key>.sel
    if (w.bind.compare(0, 5, "list:") == 0 && tokens && tokens(w.bind.substr(5) + ".sel", sv) && !sv.empty()) {
        int s2 = atoi(sv.c_str());
        if (s2 != st.sel || first) {
            if (!first && w.type == W_LISTBOX) { int d = s2 < st.sel ? -1 : 1; g_menu.lastDir[w.group] = d; (d < 0 ? g_menu.flashU : g_menu.flashD) = g_menu.t; }
            st.sel = s2; GridKeepVisible(w, st, count); if (first) st.scroll = (float)st.top;
        }
    }
    // a live list that starts each new set of items on a tile of its own (<key>.start "N@stamp": a new stamp - the game's
    // next prompt, say - puts the cursor on item N again; the page keeps the controls otherwise)
    if (w.bind.compare(0, 5, "list:") == 0 && tokens && tokens(w.bind.substr(5) + ".start", sv) && !sv.empty()) {
        size_t at = sv.find('@');
        std::string stamp = at == std::string::npos ? std::string() : sv.substr(at + 1);
        if (stamp != st.startStamp) { st.startStamp = stamp; st.sel = atoi(sv.c_str()); GridKeepVisible(w, st, count); if (first) st.scroll = (float)st.top; }
    }
    st.sel = std::max(0, std::min(std::max(0, count - 1), st.sel));
    if (first) { GridKeepVisible(w, st, count); st.scroll = (float)st.top; }
    return st;
}
static int Mod(int a, int n) { return n > 0 ? ((a % n) + n) % n : 0; }
static void GridKeepVisible(const Widget& w, MenuState::GridSt& st, int count) {
    if (w.type == W_CAROUSEL) {
        // centred: top is the tile in the middle slot (counting on past the ends while wrapping, so the row slides the
        // short way); otherwise the first tile on screen
        if (w.centred) { if (Mod(st.top, std::max(1, count)) != st.sel || (!w.wrap && st.top != st.sel)) st.top = st.sel; return; }
        int vis = CarSlots(w);
        if (st.sel < st.top) st.top = st.sel;
        if (st.sel >= st.top + vis) st.top = st.sel - vis + 1;
        st.top = std::max(0, std::min(std::max(0, count - vis), st.top));
        return;
    }
    int rows = std::max(1, w.rows);
    if (GridPaged(w)) { st.top = st.sel >= 0 && st.sel < count ? st.sel / (rows * std::max(1, w.cols)) : 0; return; }   // (its page)
    auto L = GridLayout(w, count);
    int total = GridRowsOf(L), r = st.sel >= 0 && st.sel < count ? L[st.sel].row : 0;
    if (r < st.top) st.top = r;
    if (r >= st.top + rows) st.top = r - rows + 1;
    st.top = std::max(0, std::min(std::max(0, total - rows), st.top));
}
// an arrow inside the grid: true if it moved there (false: at the edge - the page takes it)
static bool g_moveHeld = false;   // (MenuFrame) the move is a held button's repeat: a grid that wraps stops at its end
static bool GridMove(Widget& w, int dx, int dy) {
    auto items = GridItems(w); int n = (int)items.size();
    if (!n) return false;
    auto& st = GridState(w, n);
    if (w.type == W_CAROUSEL) {   // left / right only (up / down: the page's); a vertical one: up / down only
        int along = w.vertical ? dy : dx, across = w.vertical ? dx : dy;
        if (across || !along) return false;
        dx = along;
        int to = st.sel + dx;
        if ((to < 0 || to >= n) && !w.wrap) return false;
        if (w.centred) {
            if (st.top < 0 || st.top >= n) { int k = (int)floorf((float)st.top / n) * n; st.top -= k; st.scroll -= (float)k; }   // (back in range: same place)
            st.top = (st.sel == Mod(st.top, n) ? st.top : st.sel) + dx; st.sel = Mod(st.top, n);
        } else { st.sel = Mod(to, n); GridKeepVisible(w, st, n); }
        (dx < 0 ? g_menu.flashL : g_menu.flashR) = g_menu.t;
        Snd(w.vertical ? (dx < 0 ? SND_UP : SND_DOWN) : dx < 0 ? SND_LEFT : SND_RIGHT);
        return true;
    }
    auto L = GridLayout(w, n);
    const GSlot& cs = L[st.sel];
    int ns = st.sel;
    if (dx) {   // the tile beside it on its row (a whole-row tile has none)
        ns = -1;
        for (int i = 0; i < n; ++i) if (L[i].row == cs.row && L[i].col == cs.col + dx) ns = i;
        if (ns < 0 && w.wrap && !g_moveHeld && w.type != W_LISTBOX) {   // (wraps: the other end of its row)
            int best = -1;
            for (int i = 0; i < n; ++i) if (L[i].row == cs.row && i != st.sel && (best < 0 || (dx > 0 ? L[i].col < L[best].col : L[i].col > L[best].col))) best = i;
            ns = best;
        }
        if (ns < 0 && GridPaged(w)) {   // (the next page has nothing on this row: its nearest tile)
            int best = 1 << 30;
            for (int i = 0; i < n; ++i) if (L[i].col == cs.col + dx) { int d = abs(L[i].row - cs.row); if (d < best) { best = d; ns = i; } }
        }
        if (ns < 0) return false;
        st.wantCol = -1;
    }
    if (dy) {
        int nr = cs.row + dy;
        if ((nr < 0 || nr >= GridRowsOf(L)) && (w.wrap || GridPaged(w)) && !g_moveHeld && GridRowsOf(L) > 1) nr = nr < 0 ? GridRowsOf(L) - 1 : 0;   // (wraps: top <-> bottom)
        if (nr < 0 || nr >= GridRowsOf(L)) return false;
        if (w.type == W_LISTBOX) { g_menu.lastDir[w.group] = dy < 0 ? -1 : 1; (dy < 0 ? g_menu.flashU : g_menu.flashD) = g_menu.t; }
        // the same column on screen (short rows can be moved across; a whole-row tile keeps the column you came from)
        float vis = cs.span > 1 ? (st.wantCol >= 0 ? (float)st.wantCol : 0.f) : cs.col + GridRowShift(w, L, cs.row);
        if (cs.span == 1) st.wantCol = (int)lroundf(vis);
        float best = 1e9f;
        for (int i = 0; i < n; ++i) {
            if (L[i].row != nr || (GridPaged(w) && L[i].col / std::max(1, w.cols) != cs.col / std::max(1, w.cols))) continue;   // (paged: on its page)
            float lo = L[i].col + GridRowShift(w, L, nr), d = vis < lo ? lo - vis : vis > lo + L[i].span - 1 ? vis - (lo + L[i].span - 1) : 0.f;
            if (d < best) { best = d; ns = i; }
        }
    }
    st.sel = ns; GridKeepVisible(w, st, n);
    g_menu.moved = true;
    if (!w.moveCmd.empty() && menuMove) menuMove(w.moveCmd, ns);   // (the game's own list follows: its sound)
    else Snd(dy < 0 ? SND_UP : dy > 0 ? SND_DOWN : dx < 0 ? SND_LEFT : SND_RIGHT);
    return true;
}
static void MenuGo(const std::string& page, bool over = false);
static void MenuBack();
void MenuClose();
static void GridAccept(Widget& w) {
    auto items = GridItems(w); int n = (int)items.size();
    if (!n) { Snd(SND_ERROR); return; }
    auto& st = GridState(w, n);
    const GItem& it = items[st.sel];
    st.pressTile = st.sel; st.pressAt = ImGui::GetTime();   // (its pieces' Press clips)
    if (it.locked) { Snd(SND_ERROR); return; }   // (a locked item: nothing happens, as the game's - its "can't" sound)
    g_tileMemory[w.group] = st.sel;   // (back here later: on this tile)
    if (!it.action.empty() && menuAction && it.action.compare(0, 5, "page:") != 0 && it.action != "back" && it.action != "close"
        && menuAction(it.action)) return;   // the host's own (Joy Ride: the game's row command - it plays its own sound)
    if (Widget* t = GridTile(w, it.tile)) {
        if (t->type == W_SLIDER || t->type == W_PICKER) {   // A takes hold of it: left / right change it until B
            if (t->type == W_PICKER && WChoices(*t).empty()) { Snd(SND_ERROR); return; }
            st.locked = true; Snd(SND_ACCEPT); return;
        }
        if (Setting* s = SettingOf(t->bind)) {
            if (s->kind == 3 && s->beginCapture && s->capture) { Snd(SND_ACCEPT); s->beginCapture(); g_menu.capturing = TileKey(w, it.tile); return; }
            if (s->run) { Snd(SND_ACCEPT); s->run(); return; }
        }
    }
    // a choice setting bound to the grid gets the item picked (a live list: the setting "list:<key>", or <key>.pick); an item
    // that also opens a page (its .action) opens it after (the phone: the mod learns which channel, then the channel page opens)
    {
        Setting* s = SettingOf(w.bind);
        if (!(s && s->set) && w.bind.compare(0, 5, "list:") == 0) s = SettingOf(w.bind.substr(5) + ".pick");   // (gm.items.pick: the game menu's item)
        if (s && s->set) {
            s->set((float)st.sel); if (menuChanged) menuChanged();
            bool more = (it.action.compare(0, 5, "page:") == 0 && PageOf(it.action.substr(5))) || it.action == "back" || it.action == "close";
            if (!more) { Snd(SND_ACCEPT); return; }   // (the phone's Leave: the mod leaves the channel, then back)
        }
    }
    if (it.action.compare(0, 5, "page:") == 0 && PageOf(it.action.substr(5))) { Snd(SND_ACCEPT); MenuGo(it.action.substr(5)); return; }
    if (it.action == "back") { MenuBack(); return; }
    if (it.action == "close") { Snd(SND_BACK); MenuClose(); return; }
    if (w.bind.empty() && it.action.empty()) { WSet(w, (float)st.sel); Snd(SND_ACCEPT); return; }   // its own value: the item picked
    Snd(SND_ERROR);
}
// a piece copied per tile (not: a scroller's tab / track; a carousel's arrows, which stay at the row's ends)
static bool GridPiece(const Elem& e) {
    if (e.role == "gtab" || e.role == "gtrack" || e.role == "moreU" || e.role == "moreD") return false;
    if (e.role == "arrowL" || e.role == "arrowR") { Widget* w = WidgetFor(e.group); if (w && w->type == W_CAROUSEL) return false; }
    if (e.role == "arrowU" || e.role == "arrowD" || e.role == "arrowUon" || e.role == "arrowDon") { Widget* w = WidgetFor(e.group); if (w && w->type == W_LISTBOX) return false; }
    return true;
}
// ---- tile kinds: 1 button, 2 slider, 4 picker, 8 binding (a button changing a binding setting)
static std::map<std::string, int> g_tileSel;   // the tile picked in each grid's panel (outlined; the editor's first tile shows its kind)
static int TileBit(const Widget* t) {
    if (!t) return 1;
    if (t->type == W_SLIDER) return 2;
    if (t->type == W_PICKER) return 4;
    Setting* s = SettingOf(t->bind); return s && s->kind == 3 ? 8 : 1;
}
// a grid piece on a tile of that kind: its own "shows on" kinds, then by role (value text: sliders / pickers; fill bar +
// tab: sliders; arrows: pickers; binding icon: bindings)
static bool TileShows(const Elem& e, int bit) {
    if (e.tileKinds && !(e.tileKinds & bit)) return false;
    if (e.role == "value" && !(bit & 6)) return false;
    if ((e.role == "fill" || e.role == "tab") && bit != 2) return false;
    if ((e.role == "arrowL" || e.role == "arrowR") && bit != 4) return false;
    if (e.role == "bindicon" && bit != 8) return false;
    return true;
}
// The editor's menu bar: the custom menu being edited ("" = none: everything shows). Only its pieces are shown / listed.
static std::string g_menuEd;
static bool MenuEdOff(const std::string& group) {
    if (!MenuWs()) return false;
    if (g_menuEd.empty()) {   // none picked: the rest of the layout (custom menus show only when picked)
        for (auto& p : g_pages) if (p.dedicated && InGroup(group, p.group)) return true;
        return false;
    }
    Page* p = PageOf(g_menuEd);
    if (!p || !p->dedicated) { g_menuEd.clear(); return false; }   // (gone: undo, reload)
    return !InGroup(group, g_menuEd) || OwnerPage(group) != g_menuEd;   // (its sub menus' pieces are theirs)
}
// a group as the editor shows it while a custom menu is being edited: the menu is the page, not a group ("" = the menu)
static std::string RelGroup(const std::string& g) {
    if (!MenuWs() || g_menuEd.empty() || !InGroup(g, g_menuEd)) return g;
    return g == g_menuEd ? std::string() : g.substr(g_menuEd.size() + 1);
}
// a group for something new / moved while a custom menu is being edited: inside that menu ("" -> the menu itself)
static std::string IntoMenu(const std::string& g) {
    if (g_menuEd.empty() || !MenuEdOff(g)) return g;
    return g.empty() ? g_menuEd : CleanGroup(g_menuEd + "/" + g);
}
// the editor: a grid's pieces are its first tile as the panel's picked tile would show it (the others are hidden); with a
// custom menu picked in the menu bar, everything outside it is hidden
// a grid's cutter piece whose tiles were drawn this frame or the last: its tiles' copies cut outside it instead (g_tileCuts)
static bool GridCutterTemplate(const Elem& o) {
    if (o.type != E_SHAPE || !o.cut || o.group.empty() || g_tileCuts.empty()) return false;
    Widget* w = WidgetFor(o.group);
    if (!w || !GridLike(*w) || !GridPiece(o)) return false;
    auto it = g_tileCuts.find(w->group);
    return it != g_tileCuts.end() && ImGui::GetFrameCount() - it->second.frame <= 1;
}
static bool GridPieceOff(const Elem& e) {
    if (MenuEdOff(e.group)) return true;
    if (!MenuWs() || e.group.empty()) return false;
    Widget* w = WidgetFor(e.group);
    if (!w || !GridLike(*w) || !GridHasTiles(*w) || !GridPiece(e)) return false;
    auto it = g_tileSel.find(w->group);
    int ts = it == g_tileSel.end() ? 0 : it->second;
    return !TileShows(e, TileBit(ts >= 0 && ts < (int)w->tiles.size() ? &w->tiles[ts] : nullptr));
}
static bool GridHasKind(const Widget& w, int bit) {   // the pieces that make that kind of tile (fill bar / arrows / binding icon)
    const char* a = bit == 2 ? "fill" : bit == 4 ? "arrowL" : bit == 8 ? "bindicon" : nullptr;
    const char* b = bit == 4 ? "arrowR" : a;
    if (!a) return true;
    for (auto& e : MenuElems()) if (InGroup(e.group, w.group) && (e.role == a || e.role == b) && TileShows(e, bit)) return true;
    return false;
}
// the pieces a new kind of tile gets (as the older UniPad menu rows had them: Steering Deadzone, Active Gamepad, Steering Binding)
static std::vector<Elem> KindDefault(int bit, float& x0, float& x1) {
    std::vector<Elem> v;
    auto text = [&](const char* name, float x, const char* t, const char* font, int align, const char* role, float c, int layer) {
        Elem e; e.type = E_TEXT; e.name = name; e.anchor = 4; e.x = x; e.y = 0; e.w = 0; e.h = 64; e.text = t; e.font = font; e.align = align;
        e.role = role; e.layer = layer; for (int i = 0; i < 3; ++i) e.col[i] = c; e.col[3] = 1; v.push_back(e);
    };
    auto img = [&](const char* name, float x, float y, float w, float h, const char* tex, const char* role, int layer) {
        Elem e; e.type = E_IMAGE; e.name = name; e.anchor = 4; e.x = x; e.y = y; e.w = w; e.h = h; e.tex = tex; e.role = role; e.layer = layer;
        v.push_back(e); return &v.back();
    };
    if (bit != 8) text("Label", -270, "Label", "conduitmditc_tt21i", 0, "label", 1, 2);
    if (bit == 2) {
        x0 = 53.2f; x1 = 198.8f;
        img("bar outline", 126, 4, 234.9f, 32, "U2_TEMP_SLIDERBG", "", 2)->col[3] = 0.88f;
        Elem* f = img("bar", 53.2f, 0, 0, 5.75f, "WHITE16X16_PURE_WHITE", "fill", 6); f->col[0] = 0.388f; f->col[1] = 0.698f; f->col[2] = 0.133f;
        img("slider", 53.2f, 3, 16, 16, "U2_SLIDERBAR_TAB", "tab", 9);
        text("value", 32, "0%", "conduitmditc_tt14i", 1, "value", 0.753f, 1);
    } else if (bit == 4) {
        Elem* l = img("Arrow", -2.93f, 0, 24, 24, "U2_MENU_ARROW", "arrowL", 2); l->u0 = l->v0 = 1; l->u1 = l->v1 = 0; l->col[3] = 0.588f; l->selOnly = true;
        Elem* r = img("Arrow", 252, 0, 24, 24, "U2_MENU_ARROW", "arrowR", 2); r->col[3] = 0.588f; r->selOnly = true;
        text("value", 124.66f, "Value", "conduitmditc_tt21i", 1, "value", 1, 2);
    } else {
        text("Label", -164, "Label", "conduitmditc_tt21i", 1, "label", 1, 2);
        img("icon (follows the controller)", -72, 0, 32, 32, "icon:auto:LeftStick", "bindicon", 9);
    }
    return v;
}
// A grid gets pieces for a new kind of tile: the built-in row's pieces, laid across the tile (their row's width spread
// over the tile less a margin, bars stretched with it, the rest their own size; up / down from the row's label), shown on
// that kind only. The grid's own label / icon pieces aren't shown on it then.
static void GridAddKind(Widget& w, int bit) {
    if (bit == 1 || w.group.empty()) return;
    float x0 = 0, x1 = 0;
    std::vector<Elem> src = KindDefault(bit, x0, x1);
    if (src.empty()) return;
    // the row: across, its pieces' extent; up / down, its label
    float bl = 1e9f, br = -1e9f, ly = 0; bool hasLabel = false;
    for (auto& e : src) {
        if (e.role == "label" && !hasLabel) { ly = e.y; hasLabel = true; }
        if (e.role == "fill") { bl = std::min(bl, x0); br = std::max(br, x1); continue; }
        Elem c = e; ImVec2 sz = ElemSize(c);
        float ax = (e.type == E_TEXT && e.w <= 0) ? e.align * 0.5f : (e.anchor % 3) * 0.5f;
        bl = std::min(bl, e.x - ax * sz.x); br = std::max(br, e.x - ax * sz.x + sz.x);
    }
    if (!hasLabel) { float sum = 0; for (auto& e : src) sum += e.y; ly = sum / src.size(); }
    float cw = w.refW > 0.5f ? w.refW : GCellW(w), ch = w.refH > 0.5f ? w.refH : GCellH(w);
    if (bit == 2 || bit == 4) cw = w.gw;   // (sliders / pickers: across the whole row)
    float m = cw * 0.04f, k = (cw - 2 * m) / std::max(1.f, br - bl);
    auto mapX = [&](float x) { return w.gx + m + (x - bl) * k; };
    float cy = w.gy + ch / 2;
    const char* kn = bit == 2 ? "Slider: " : bit == 4 ? "Picker: " : "Binding: ";
    std::string first = w.tiles.empty() ? std::string("{item}") : w.tiles[0].label;
    // bindings: as the Gamepad Bindings rows - the label (centred, as there) and the icon at their own distance apart,
    // the pair centred in the tile, everything at fixed places (so the icons line up down the column)
    float bindDx = w.gx + cw / 2 - (bl + br) / 2;
    for (auto& e : src) {
        Elem c = e;
        c.group = w.group; c.kit.clear(); c.tileKinds = bit; c.visible = true; c.name = kn + e.name;
        c.y = cy + (e.y - ly);
        float ax = (e.anchor % 3) * 0.5f;
        if (bit == 8) c.x = e.x + bindDx;
        else if (e.role == "fill") { c.w = (x1 - x0) * k; c.x = mapX(x0) + ax * c.w; }
        else if (e.role == "tab") c.x = mapX(x0);
        else {
            c.x = mapX(e.x);
            if (e.type != E_TEXT && e.w > 3 * e.h) c.w = e.w * k;   // (bars stretch across with the row)
        }
        if (c.role == "label") c.text = first;
        MenuElems().push_back(c);
    }
    for (auto& e : MenuElems())   // the grid's own label / icon: not on this kind
        if (InGroup(e.group, w.group) && e.tileKinds != bit && (e.role == "label" || e.role == "icon") && (e.tileKinds == 0 || (e.tileKinds & bit)))
            e.tileKinds = (e.tileKinds ? e.tileKinds : 15) & ~bit;
    g_dirty = true;
}
// the binding waiting for an input: a row (its group) or a grid's tile ("<grid>\x01<tile>")
static Widget* CaptureWidget() {
    size_t k = g_menu.capturing.find('\x01');
    if (k == std::string::npos) return WidgetOf(g_menu.capturing);
    Widget* g = WidgetOf(g_menu.capturing.substr(0, k));
    return g ? GridTile(*g, atoi(g_menu.capturing.c_str() + k + 1)) : nullptr;
}
// a binding's icon piece: the icon of what it's bound to, or "???" pulsing while it waits (in the font of the group's
// text). false: nothing more to draw
static bool BindIcon(ImDrawList* dl, Elem& e, Setting* bs, bool waiting, const std::string& group) {
    if (waiting) {
        int fi = -1;
        for (auto& o : MenuElems()) if (o.type == E_TEXT && InGroup(o.group, group)) { if (o.fontIdx == -2) o.fontIdx = FindFont(o.font); fi = o.fontIdx; if (o.role == "label") break; }
        if (fi < 0) fi = FindFont("conduitmditc_tt21i");
        if (fi >= 0) {
            ImVec2 a, b; ElemRect(e, a, b);
            const Font& f = g_fonts[fi];
            float k = (b.y - a.y) / std::max(1, f.line);
            float tw = TextWidth(f, "???") * k;
            bool blink = fmod(g_menu.t, 0.8) < 0.55;
            float c[4] = { e.col[0], e.col[1], e.col[2], e.col[3] * (blink ? 1.f : 0.45f) };
            DrawText(dl, f, ImVec2((a.x + b.x - tw) / 2, a.y), k, Col(c), "???", 0, 0);
        }
        return false;
    }
    int id = bs->icon ? bs->icon() : -1;
    if (id < 0 || id >= (int)iconKeys.size()) return false;
    e.tex = "icon:auto:" + iconKeys[id]; e.texIdx = -3;
    return true;
}
// The grid's cells: its pieces copied per item, moved by the cell pitch (and stretched to the cell). on: the grid is the
// page's selected row (its cursor shows). preview: the editor's ghost cells (sample items, the first cell left out, faded).
static void DrawGrid(ImDrawList* dl, const Page* p, Widget& w, bool on, float scrollDy, bool preview) {
    auto items = GridItems(w);
    int cols = std::max(1, w.cols), rows = std::max(1, w.rows);
    if (preview && items.empty())   // (an empty grid: sample items to see it by)
        for (int i = 0; i < cols * rows; ++i) items.push_back({"Button " + std::to_string(i + 1), "", ""});
    int n = (int)items.size();
    if (!n) { if (!preview) { TileCuts& tc = g_tileCuts[w.group]; tc.frame = ImGui::GetFrameCount(); tc.cuts.clear(); } return; }   // (no tiles: no cuts - nor its template's)
    MenuState::GridSt dummy; dummy.sel = 0;
    MenuState::GridSt& st = preview ? dummy : GridState(w, n);
    if (on && !preview && GridFocusOff(w)) on = false;
    float px = GPitchX(w), py = GPitchY(w);   // (tile to tile: a tile plus the spacing)
    float sx = w.scalePieces && w.refW > 0.5f ? GCellW(w) / w.refW : 1.f, sy = w.scalePieces && w.refH > 0.5f ? GCellH(w) / w.refH : 1.f;
    auto& els = MenuElems();
    std::vector<int> order; for (int i : DrawOrder(els)) if (InGroup(els[i].group, w.group) && els[i].visible && GridPiece(els[i])) order.push_back(i);
    if (order.empty()) return;
    const bool paged = GridPaged(w) && !preview;
    const int real = n;   // (paged: the free places of its last page come after, for its "empty" pieces)
    if (paged) { const int per = cols * rows; while (n % per) { items.push_back(GItem()); ++n; } }
    // slider tiles: the fill piece (as laid out in the first tile) is the bar's full length; the tab moves along it
    const Elem* fillPc = nullptr;
    for (int i : order) if (els[i].role == "fill" && els[i].w > 0.5f) { fillPc = &els[i]; break; }
    auto L = GridLayout(w, n);
    float cwid = GCellW(w);
    // rows partly scrolled in or out are cut at the grid's top / bottom
    ImVec2 ga, gb;
    { Elem box; box.type = E_IMAGE; box.anchor = els[order[0]].anchor; float ax = (box.anchor % 3) * 0.5f, ay = (box.anchor / 3) * 0.5f;
      box.w = w.gw; box.h = w.gh; box.x = w.gx + ax * w.gw; box.y = w.gy + ay * w.gh + scrollDy; ElemRect(box, ga, gb); }
    float scroll = preview ? 0.f : st.scroll;
    // cutters outside the grid (they still cut its tiles' shapes)
    std::vector<Elem> outerCut, tileCuts;
    if (g_drawList) for (auto& o : *g_drawList) if (o.type == E_SHAPE && o.cut && o.visible && !InGroup(o.group, w.group)) outerCut.push_back(o);
    // where each tile is drawn (cells across / down from the first): a grid's visible rows; a carousel's slots
    struct At { int idx; float ox, oy, pos = 0; };
    std::vector<At> at;
    bool car = w.type == W_CAROUSEL;
    bool vert = car && w.vertical;
    int slots = car ? CarSlots(w) : cols;
    float lead = car && !preview && w.centred ? (slots - 1) * 0.5f : 0.f;
    // the highlight staying put: the slot the selected tile comes to rest in (not where it is while sliding)
    bool selStill = car && w.selStill && !preview;
    float restAt = selStill ? ((w.centred ? 0.f : (float)(st.sel - st.top)) + lead) : 0.f;
    float restOx = vert ? 0.f : restAt * px, restOy = vert ? restAt * py : 0.f;
    bool selDrawn = false;
    if (car) {
        // centred: the tile scroll is on sits in the middle slot; otherwise scroll is the first slot's tile. Wrapping, the
        // ends meet (copies a row-length away fill the slots past them).
        for (int idx = 0; idx < n; ++idx)
            for (int k = (w.wrap && !preview ? -1 : 0); k <= (w.wrap && !preview ? 1 : 0); ++k) {
                float pos = idx + k * n - scroll + lead;
                if (pos <= -1.f || pos >= (float)slots) continue;
                if (preview && idx == 0) continue;   // (the pieces themselves are the first slot)
                at.push_back({idx, vert ? 0.f : pos * px, vert ? pos * py : 0.f, pos});
            }
        if (selStill) {   // (the selected tile off the row mid-slide: still its highlight, the tile itself out of sight)
            bool any = false; for (auto& a : at) any |= a.idx == st.sel;
            if (!any && st.sel >= 0 && st.sel < n) at.push_back({st.sel, vert ? 0.f : -100000.f, vert ? -100000.f : 0.f, 0.f});
        }
        if (vert) {   // (tiles sliding in / out are cut half a gap past the end slots)
            float pad = w.spY * 0.5f + 1.f, k = (gb.y - ga.y) / std::max(1.f, w.gh);
            dl->PushClipRect(ImVec2(-10000, ga.y - pad * k), ImVec2(10000, gb.y + pad * k), true);
        } else {
            float pad = w.spX * 0.5f + 1.f;
            dl->PushClipRect(ImVec2(ga.x - pad * (gb.x - ga.x) / std::max(1.f, w.gw), -10000), ImVec2(gb.x + pad * (gb.x - ga.x) / std::max(1.f, w.gw), 10000), true);
        }
    } else if (paged) {   // its pages slide across
        for (int idx = 0; idx < n; ++idx) {
            const float cx = L[idx].col - scroll * cols;
            if (cx > -1.f && cx < (float)cols) at.push_back({idx, cx * px, L[idx].row * py});
        }
        dl->PushClipRect(ImVec2(ga.x - 2, -10000), ImVec2(gb.x + 2, 10000), true);
    } else {
        int r0 = (int)floorf(scroll), r1 = r0 + rows + (scroll != (float)r0 ? 1 : 0);
        std::map<int, float> shift; for (int r = r0; r < r1; ++r) shift[r] = GridRowShift(w, L, r);
        for (int idx = 0; idx < n; ++idx) {
            const GSlot& sl = L[idx]; int r = sl.row;
            if (r < r0 || r >= r1) continue;
            if (preview && idx == 0 && shift[r] == 0 && sl.span == 1) continue;   // (the pieces themselves are the first cell, unless it's moved / widened)
            at.push_back({idx, (sl.col + shift[r]) * px, (r - scroll) * py});
        }
        if (GridRowsOf(L) > rows || scroll != 0.f) dl->PushClipRect(ImVec2(-10000, ga.y - 2), ImVec2(10000, gb.y + 2), true);
        else dl->PushClipRect(ImVec2(-100000, -100000), ImVec2(100000, 100000), true);   // (it doesn't scroll: tiles may reach past it)
    }
    for (const At& a : at) {
            int idx = a.idx;
            const GSlot& sl = L[idx];
            // a whole-row tile: its pieces spread across the row (places, and bars / boxes stretched; the rest keep their size)
            float sxp = sl.span > 1 && w.refW > 0.5f ? (sl.span * cwid + (sl.span - 1) * w.spX) / w.refW : sx;
            bool cur = on && !preview && idx == st.sel;
            const GItem& it = items[idx];
            // a tile: its kind decides which pieces it shows (value text: sliders / pickers; fill + tab: sliders; arrows: pickers)
            const Widget* t = it.tile >= 0 && it.tile < (int)w.tiles.size() ? &w.tiles[it.tile] : nullptr;
            int kind = it.tile < 0 ? -1 : t ? t->type : W_BUTTON;
            std::string val = t && kind != W_BUTTON ? WText(*t) : std::string();
            Setting* bs = t && kind == W_BUTTON ? SettingOf(t->bind) : nullptr; if (bs && bs->kind != 3) bs = nullptr;   // a binding tile
            bool waiting = bs && !preview && g_menu.capturing == TileKey(w, it.tile);
            float ox = a.ox, oy = a.oy;
            // a carousel's tiles not selected: smaller (unselected size), by how far each is from where the selected one is now
            float uk = 1.f;
            if (car && !preview && fabsf(w.unselScale - 1.f) > 0.001f) {
                float selPos = (w.centred ? (float)st.top : (float)st.sel) - scroll + lead;
                float d = std::min(1.f, fabsf(a.pos - selPos));
                uk = 1.f + (w.unselScale - 1.f) * d;
            }
            const float ucx = w.gx + GCellW(w) * 0.5f + ox, ucy = w.gy + GCellH(w) * 0.5f + oy + scrollDy;   // (the tile's middle)
            // pieces after the label's text: moved by how much longer / shorter this tile's label is than the piece's own
            float afterDx = 0;
            for (int i : order) {
                const Elem& L = els[i];
                if (L.role != "label" || L.type != E_TEXT || (kind >= 0 && !TileShows(L, TileBit(t)))) continue;
                bool any = false; for (int j : order) if (els[j].afterLabel) any = true;
                if (!any || L.text.find('{') != std::string::npos) break;
                Elem raw = L, now = L; now.text = it.label;
                float grow = ElemSize(now).x - ElemSize(raw).x;   // (units; its right edge moves by the part not centred / right of it)
                afterDx = L.w > 0 ? 0.f : grow * (1.f - L.align * 0.5f);
                break;
            }
            // this tile's pieces, placed; drawn together after, so its shapes are cut by its own cutters (each tile its own
            // copies), as well as by cutters outside the grid
            std::vector<Elem> tileEls; std::vector<std::pair<int, bool>> tileSrc;
            bool selHere = cur && !(selStill && selDrawn);   // (wrapping copies of the selected tile: one highlight)
            if (cur && selStill) selDrawn = true;
            for (int i : order) {
                Elem& src = els[i];
                if ((src.role == "empty") != (idx >= real)) continue;
                if (src.selOnly && !selHere) continue;
                if (src.unselOnly && cur) continue;
                if ((src.tileParity == 1 && idx % 2 == 1) || (src.tileParity == 2 && idx % 2 == 0)) continue;   // (striped rows)
                if ((src.role == "on" && it.on != 1) || (src.role == "off" && it.on != 0)) continue;   // (a live list item's state)
                if (src.role == "lock" && !it.locked && !preview) continue;   // (a locked item's padlock)
                if (kind >= 0 && !TileShows(src, TileBit(t))) continue;
                if (cur && src.selOnly && src.anim) {   // the selection's animation (a pulsing glow): from the start on each move -
                    static std::map<const Elem*, int> lastSel;   // unless the highlight stays put (it loops on, unbroken)
                    auto ls = lastSel.find(&src);
                    if (ls == lastSel.end() || (ls->second != idx && !selStill) || src.shownSince < 0) src.shownSince = ImGui::GetTime();
                    lastSel[&src] = idx;
                }
                Elem e = src;
                anim::CopyLoad(src, idx, e);   // (its clips go on from last frame)
                {   // {tile}: this tile's number (0 = the first) in its show-if, text and texture; {i} in its show-if the
                    // item's number from 1, as a live list's keys count them (<key>.{i}.installed)
                    auto put = [&](std::string& x) { for (size_t k; (k = x.find("{tile}")) != std::string::npos;) x.replace(k, 6, std::to_string(idx)); };
                    if (e.showIf.find("{tile}") != std::string::npos) put(e.showIf);
                    for (size_t k; (k = e.showIf.find("{i}")) != std::string::npos;) e.showIf.replace(k, 3, std::to_string(idx + 1));
                    if (e.text.find("{tile}") != std::string::npos) put(e.text);
                    for (size_t k; (k = e.text.find("{i}")) != std::string::npos;) e.text.replace(k, 3, std::to_string(idx + 1));   // ({key.{i}.players})
                    if (e.tex.find("{tile}") != std::string::npos) { put(e.tex); e.texIdx = -1; }
                }
                bool rowP = RowPiece(src);   // (slider / picker pieces: already laid out across the row)
                bool wideP = e.type != E_TEXT && e.w > 3 * e.h;   // (a bar / box: stretches across a whole-row tile)
                float kp = rowP ? 1.f : sxp;
                e.x = w.gx + (e.x - w.gx) * kp + (selStill && src.selOnly ? restOx : ox) + (e.afterLabel ? afterDx : 0.f);
                e.y = w.gy + (e.y - w.gy) * sy + (selStill && src.selOnly ? restOy : oy) + scrollDy;
                if (e.type != E_TEXT) { if (e.afterLabel) { e.w *= std::min(sx, sy); e.h *= std::min(sx, sy); } else if (!rowP) { e.w *= wideP ? sxp : sx; e.h *= sy; } }   // (icons after the text keep their shape)
                else { if (e.w > 0 && !rowP) e.w *= sxp; }   // (text keeps its size)
                if (uk != 1.f && !src.selOnly && e.type != E_TEXT) { e.x = ucx + (e.x - ucx) * uk; e.y = ucy + (e.y - ucy) * uk; e.w *= uk; e.h *= uk; }
                if (kind == W_SLIDER && t && fillPc && (e.role == "fill" || e.role == "tab")) {
                    float kf = RowPiece(*fillPc) ? 1.f : sxp;
                    float fillW = fillPc->w * kf, fillL = w.gx + (fillPc->x - w.gx) * kf - (fillPc->anchor % 3) * 0.5f * fillW;
                    float f = WFrac(*t), ax = (e.anchor % 3) * 0.5f;
                    if (e.role == "fill") { e.w = f * fillW; e.x = fillL + ox + ax * e.w; if (e.w < 0.5f) continue; }
                    else e.x = fillL + ox + f * fillW + (ax - 0.5f) * e.w;
                }
                if (kind == W_PICKER && cur && st.locked && (e.role == "arrowL" || e.role == "arrowR")) {
                    double ft = e.role == "arrowL" ? g_menu.flashL : g_menu.flashR;
                    if (g_menu.t - ft < 0.15) e.col[3] = 1.f;   // lights up when pressed
                }
                if (e.type == E_TEXT) {
                    auto put = [&](const char* tok, const std::string& v) { for (size_t k; (k = e.text.find(tok)) != std::string::npos;) e.text.replace(k, strlen(tok), v); };
                    if (e.role == "label" && e.text.find('{') == std::string::npos) e.text = it.label;
                    if (e.role == "value" && kind >= 0 && e.text.find('{') == std::string::npos) e.text = val;
                    if (e.role == "value" && kind < 0 && e.text.find('{') == std::string::npos) e.text = it.value;   // (a live list item's <key>.N.value)
                    // a live list item's own fields (2026-12-20, the phone's lobby rows): {item.<field>} = <list>.N.<field>
                    if (!it.key.empty()) for (size_t k0; (k0 = e.text.find("{item.")) != std::string::npos;) {
                        size_t k1 = e.text.find('}', k0); if (k1 == std::string::npos) break;
                        std::string fv; if (tokens) tokens(it.key + e.text.substr(k0 + 5, k1 - k0 - 5), fv);
                        e.text.replace(k0, k1 - k0 + 1, fv);
                    }
                    put("{item}", it.label); put("{value}", kind < 0 ? it.value : val); put("{i}", std::to_string(idx + 1)); put("{count}", std::to_string(n));   // (a live list: its item's <key>.N.value)
                    if (bs) { put("{binding}", bs->label); put("{input}", waiting ? std::string("???") : bs->current ? bs->current() : std::string()); }
                    if (cur && p && p->useSel && (e.role == "label" || e.role == "value")) {
                        memcpy(e.col, p->selCol, sizeof e.col);
                        if (!p->selTok.empty()) if (ColorToken* t = TokenOf(p->selTok)) { memcpy(e.col, t->col, sizeof e.col); e.col[3] = Clamp01f(t->col[3] * p->selTokA); }
                    }
                    if (it.on == 0 && e.role == "label") e.col[3] *= kOffAlpha;   // (an "off" live list item: see-through, as the game's)
                }
                // its picture: the tile's icon; a binding tile without one (and binding icon pieces): what it's bound to
                bool ownTex = e.role == "icon" || e.role == "bindicon";
                if (bs && e.role == "icon" && it.icon.empty()) e.w = e.h = std::min(e.w, e.h);   // (a controller icon: square)
                if (bs && (e.role == "bindicon" || (e.role == "icon" && it.icon.empty()))) { if (!BindIcon(dl, e, bs, waiting, w.group)) continue; }
                else if (e.role == "icon" && e.type == E_SHAPE) {   // (a shape as the icon: drawn always, the item's colour on its fill - a paint swatch)
                    if (it.hasTint) for (int q = 0; q < 3; ++q) e.fillCol[q] *= it.tint[q];
                    if (it.on == 0) e.col[3] *= kOffAlpha;
                }
                else if (e.role == "icon") {
                    if (it.icon.empty()) continue;
                    e.tex = it.icon; e.texIdx = -2;
                    if (it.hasTint) for (int q = 0; q < 3; ++q) e.col[q] *= it.tint[q];
                    if (it.on == 0) e.col[3] *= kOffAlpha;   // (an "off" live list item: see-through, as the game's)
                }
                if (preview) e.col[3] *= 0.45f;
                if (!ownTex) e.texIdx = src.texIdx;
                e.fontIdx = src.fontIdx;
                // show-if on the item's own field: item.<field> / !item.<field> -> <list>.N.<field> (a HOST / PARTY tag per row)
                if (!it.key.empty()) { size_t q = e.showIf.compare(0, 5, "item.") == 0 ? 0 : e.showIf.compare(0, 6, "!item.") == 0 ? 1 : std::string::npos;
                    if (q != std::string::npos) e.showIf = e.showIf.substr(0, q) + it.key + e.showIf.substr(q + 4); }
                tileEls.push_back(e); tileSrc.push_back({i, ownTex});
            }
            std::vector<Elem> cutList = tileEls;
            if (!preview) for (auto& t : tileEls) if (t.type == E_SHAPE && t.cut && t.visible) tileCuts.push_back(t);   // (they cut outside the grid too)
            bool anyShape = false; for (auto& t : tileEls) anyShape |= t.type == E_SHAPE;
            if (anyShape) for (auto& o : outerCut) cutList.push_back(o);
            std::vector<Elem>* was = g_drawList;
            g_drawList = &cutList;
            {   // its pieces' clips: Focus / Unfocus / Selected follow this tile being picked, Press its accept, In its stagger
                const bool pressed = !preview && idx == st.pressTile && ImGui::GetTime() - st.pressAt < 0.2;
                g_tileCtx = TileCtx{ true, cur, pressed, w.stagger * (float)idx };
            }
            g_inTileDraw = true;
            for (size_t q = 0; q < tileEls.size(); ++q) {
                Elem& e = cutList[q]; Elem& src = els[tileSrc[q].first];   // (in the draw list: its group's motion finds it)
                DrawElem(dl, e, false);
                if (!tileSrc[q].second) src.texIdx = e.texIdx;
                src.fontIdx = e.fontIdx;
                anim::CopySave(src, idx, e);
            }
            g_inTileDraw = false;
            g_tileCtx = TileCtx();
            g_drawList = was;
    }
    dl->PopClipRect();
    if (!preview) { TileCuts& tc = g_tileCuts[w.group]; tc.frame = ImGui::GetFrameCount(); tc.cuts.swap(tileCuts); }
}
// ---- the editor's view of a grid
// each cell the editor shows (cols x rows, short rows shifted): its box on screen, or a piece's copy in it
static void GridEachCell(Widget& w, const Elem* piece, const std::function<void(ImVec2, ImVec2)>& fn) {
    int cols = std::max(1, w.cols), rows = std::max(1, w.rows);
    int n = (int)GridItems(w).size(); if (!n || (w.type == W_CAROUSEL && n < CarSlots(w))) n = std::max(n, cols * rows);
    float px = GPitchX(w), py = GPitchY(w), cw = GCellW(w), ch = GCellH(w);
    float sx = w.scalePieces && w.refW > 0.5f ? cw / w.refW : 1.f, sy = w.scalePieces && w.refH > 0.5f ? ch / w.refH : 1.f;
    int anchor = 4;
    for (auto& e : MenuElems()) if (InGroup(e.group, w.group) && GridPiece(e)) { anchor = e.anchor; break; }
    float ax = (anchor % 3) * 0.5f, ay = (anchor / 3) * 0.5f;
    auto L = GridLayout(w, n);
    for (int idx = 0; idx < n; ++idx) {
            const GSlot& sl = L[idx];
            if (sl.row >= rows || (w.type == W_CAROUSEL && idx >= CarSlots(w))) break;   // (a carousel: its slots)
            float ox = (sl.col + GridRowShift(w, L, sl.row)) * px, oy = sl.row * py;
            float spanW = sl.span * cw + (sl.span - 1) * w.spX, sxp = sl.span > 1 && w.refW > 0.5f ? spanW / w.refW : sx;
            ImVec2 a, b;
            if (piece) {
                Elem e = *piece;
                bool wideP = e.type != E_TEXT && e.w > 3 * e.h, rowP = RowPiece(e);
                if (rowP && sl.span == 1 && w.cols > 1) continue;   // (slider / picker pieces: on whole-row tiles only)
                float kp = rowP ? 1.f : sxp;
                e.x = w.gx + (e.x - w.gx) * kp + ox; e.y = w.gy + (e.y - w.gy) * sy + oy;
                if (!rowP) { if (e.type != E_TEXT) { e.w *= wideP ? sxp : sx; e.h *= sy; } else { if (e.w > 0) e.w *= sxp; } }   // (text keeps its size)
                ElemRect(e, a, b);
            } else {
                Elem box; box.type = E_IMAGE; box.anchor = anchor; box.w = spanW; box.h = ch;
                box.x = w.gx + ox + ax * spanW; box.y = w.gy + oy + ay * ch;
                ElemRect(box, a, b);
            }
            fn(a, b);
    }
}
static bool GridBox(Widget& w, ImVec2& a, ImVec2& b) {   // the whole grid on screen
    a = ImVec2(1e9f, 1e9f); b = ImVec2(-1e9f, -1e9f);
    GridEachCell(w, nullptr, [&](ImVec2 ca, ImVec2 cb) { a.x = std::min(a.x, ca.x); a.y = std::min(a.y, ca.y); b.x = std::max(b.x, cb.x); b.y = std::max(b.y, cb.y); });
    return b.x > a.x;
}
// The grid follows its pieces when they all move together (a group drag / nudge / move), not when they're rearranged
// inside the cell. A grid changed some other way (undo, reload) is just taken as it is.
static void GridFollow() {
    struct Seen { std::vector<ImVec2> at; float gx = 0, gy = 0; };
    static std::map<std::string, Seen> last;
    for (auto& w : g_widgets) {
        if (!GridLike(w)) continue;
        Seen now; now.gx = w.gx; now.gy = w.gy;
        for (auto& e : MenuElems()) if (InGroup(e.group, w.group)) now.at.push_back(ImVec2(e.x, e.y));
        auto it = last.find(w.group);
        if (it != last.end() && !now.at.empty() && it->second.at.size() == now.at.size() && it->second.gx == w.gx && it->second.gy == w.gy) {
            float dx = now.at[0].x - it->second.at[0].x, dy = now.at[0].y - it->second.at[0].y;
            if (dx != 0 || dy != 0) {
                bool together = true;
                for (size_t i = 0; i < now.at.size() && together; ++i)
                    if (fabsf(now.at[i].x - it->second.at[i].x - dx) > 0.01f || fabsf(now.at[i].y - it->second.at[i].y - dy) > 0.01f) together = false;
                if (together) { GridOrigin(w); w.gx += dx; w.gy += dy; w.ox += dx; w.oy += dy; now.gx = w.gx; now.gy = w.gy; }
            }
        }
        last[w.group] = now;
    }
}
// a grid's own scroller: the tab along the track by the scroll
static bool GridScroller(Widget& w, Elem& e) {
    auto items = GridItems(w); int n = (int)items.size();
    if (w.type == W_CAROUSEL) {
        if (e.role == "arrowL" || e.role == "arrowR") {   // at their own places; light up when pressed
            double ft = e.role == "arrowL" ? g_menu.flashL : g_menu.flashR;
            if (g_menu.open && g_menu.t - ft < 0.15) e.col[3] = 1.f;
            return true;
        }
        if (e.role != "gtab" || n < 2) return true;   // (the track; a tab with one tile stays as placed)
        if (w.vertical) {   // (down its track)
            float t = 0, b = 0; bool tr = false;
            for (auto& o : MenuElems()) if (InGroup(o.group, w.group) && o.role == "gtrack") { ImVec2 sz = ElemSize(o); float c = o.y - (o.anchor / 3) * 0.5f * sz.y + sz.y * 0.5f; t = c - sz.y / 2; b = c + sz.y / 2; tr = true; }
            if (!tr) return true;
            auto& st = GridState(w, n);
            float half = ElemSize(e).y / 2, f = (float)st.sel / (float)(n - 1);
            e.y = t + half + (b - t - 2 * half) * f + ((e.anchor / 3) * 0.5f - 0.5f) * 2 * half;
            return true;
        }
        float l = 0, r = 0; bool track = false;
        for (auto& o : MenuElems()) if (InGroup(o.group, w.group) && o.role == "gtrack") { ImVec2 sz = ElemSize(o); float c = o.x - (o.anchor % 3) * 0.5f * sz.x + sz.x * 0.5f; l = c - sz.x / 2; r = c + sz.x / 2; track = true; }
        if (!track) return true;
        auto& st = GridState(w, n);
        float half = ElemSize(e).x / 2, f = (float)st.sel / (float)(n - 1);
        e.x = l + half + (r - l - 2 * half) * f + ((e.anchor % 3) * 0.5f - 0.5f) * 2 * half;
        return true;
    }
    int rows = std::max(1, w.rows), total = GridRowsOf(GridLayout(w, n));
    if (e.role == "moreU" || e.role == "moreD") {   // (a grid's / list box's "more that way" arrows: shown while rows are off screen there)
        auto& st = GridState(w, n);
        return e.role == "moreU" ? st.top > 0 : st.top + rows < total;
    }
    if (w.type == W_LISTBOX && (e.role == "arrowU" || e.role == "arrowD" || e.role == "arrowUon" || e.role == "arrowDon")) {
        bool up = e.role[5] == 'U';
        auto& st = GridState(w, n);
        auto ld = g_menu.lastDir.find(w.group);
        int dir = ld == g_menu.lastDir.end() ? 0 : ld->second;
        // lit: the cursor at that end of the rows on screen, got there going that way (the next press scrolls the list)
        int r = st.sel - st.top;
        bool lit = n > 0 && (up ? (dir < 0 && r == 0) : (dir > 0 && (r == rows - 1 || st.sel == n - 1)));
        if (e.role.size() > 6) return lit;   // (the lit ones)
        if (g_menu.t - (up ? g_menu.flashU : g_menu.flashD) < 0.15) e.col[3] = 1.f;   // (lights up as it's pressed)
        return true;
    }
    // a live list that's a window on a longer one the game holds (its <key>.total items, from <key>.top): the scroller by those
    int extTotal = -1; float extTop = 0;
    if (w.bind.compare(0, 5, "list:") == 0 && tokens) {
        std::string tv, pv, k = w.bind.substr(5);
        if (tokens(k + ".total", tv) && !tv.empty()) { extTotal = atoi(tv.c_str()); if (tokens(k + ".top", pv)) extTop = (float)atof(pv.c_str()); }
    }
    if (extTotal >= 0) total = extTotal;
    if (e.role == "gtrack") return total > rows;
    if (total <= rows) return false;
    float trTop = 0, trBot = 0; bool track = false;
    for (auto& o : MenuElems()) if (InGroup(o.group, w.group) && o.role == "gtrack") { trTop = o.y - o.h / 2; trBot = o.y + o.h / 2; track = true; }
    if (!track) return true;
    auto& st = GridState(w, n);
    float half = e.h / 2, f = (extTotal >= 0 ? extTop : st.scroll) / (float)(total - rows);
    e.y = trTop + half + (trBot - trTop - 2 * half) * std::max(0.f, std::min(1.f, f));
    return true;
}
// the pieces' box -> where the grid starts and the cell's own size (a group just made a grid: one cell as it is)
static void GridFromPieces(Widget& w) {
    float lo[2] = {1e9f, 1e9f}, hi[2] = {-1e9f, -1e9f};
    for (auto& e : MenuElems()) {
        if (!InGroup(e.group, w.group) || !GridPiece(e)) continue;
        ImVec2 sz = ElemSize(e);
        float ax = (e.type == E_TEXT && e.w <= 0) ? e.align * 0.5f : (e.anchor % 3) * 0.5f, ay = (e.anchor / 3) * 0.5f;
        float l = e.x - ax * sz.x, t = e.y - ay * sz.y;
        lo[0] = std::min(lo[0], l); lo[1] = std::min(lo[1], t); hi[0] = std::max(hi[0], l + sz.x); hi[1] = std::max(hi[1], t + sz.y);
    }
    if (lo[0] > hi[0]) return;
    w.gx = lo[0]; w.gy = lo[1]; w.refW = std::max(1.f, hi[0] - lo[0]); w.refH = std::max(1.f, hi[1] - lo[1]);
    w.gw = w.refW * std::max(1, w.cols) + (std::max(1, w.cols) - 1) * w.spX; w.gh = w.refH * std::max(1, w.rows) + (std::max(1, w.rows) - 1) * w.spY;
    w.hasOrigin = false; GridOrigin(w);
    g_dirty = true;
}

std::vector<std::string> MenuPages() { std::vector<std::string> v; for (auto& p : g_pages) v.push_back(p.group); return v; }
std::string MenuPausePage() { if (customMenus) for (auto& p : g_pages) if (p.pauseMenu) return p.group; return std::string(); }
std::string MenuPauseOptionsPage() { if (customMenus) for (auto& p : g_pages) if (p.pauseOptions) return p.group; return std::string(); }
std::string MenuConfirmPage() { if (customMenus) for (auto& p : g_pages) if (p.confirm) return p.group; return std::string(); }
std::string MenuWorldMapPage() { if (customMenus) for (auto& p : g_pages) if (p.worldMap) return p.group; return std::string(); }
std::string MenuRaceDialogPage() { if (customMenus) for (auto& p : g_pages) if (p.raceDialog) return p.group; return std::string(); }
std::string MenuRaceDialogMpPage() { if (customMenus) for (auto& p : g_pages) if (p.raceDialogMp) return p.group; return std::string(); }
std::string MenuGaragePage() { if (customMenus) for (auto& p : g_pages) if (p.garage) return p.group; return std::string(); }
std::string MenuCarSelectPage() { if (customMenus) for (auto& p : g_pages) if (p.carSelect) return p.group; return std::string(); }
std::string MenuPartsPage() { if (customMenus) for (auto& p : g_pages) if (p.parts) return p.group; return std::string(); }
std::string MenuPerfPartsPage() { if (customMenus) for (auto& p : g_pages) if (p.perfParts) return p.group; return std::string(); }
std::string MenuPerfUpgradePage() { if (customMenus) for (auto& p : g_pages) if (p.perfUpgrade) return p.group; return std::string(); }
std::string MenuRimBrandsPage() { if (customMenus) for (auto& p : g_pages) if (p.rimBrands) return p.group; return std::string(); }
std::string MenuNeonPage() { if (customMenus) for (auto& p : g_pages) if (p.neon) return p.group; return std::string(); }
std::string MenuLoadListPage() { if (customMenus) for (auto& p : g_pages) if (p.loadList) return p.group; return std::string(); }
std::string MenuTrackSelectPage() { if (customMenus) for (auto& p : g_pages) if (p.trackSelect) return p.group; return std::string(); }
std::string MenuPaintMenuPage() { if (customMenus) for (auto& p : g_pages) if (p.paintMenu) return p.group; return std::string(); }
std::string MenuVinylLayerPage() { if (customMenus) for (auto& p : g_pages) if (p.vinylLayer) return p.group; return std::string(); }
std::string MenuDecalShopPage() { if (customMenus) for (auto& p : g_pages) if (p.decalShop) return p.group; return std::string(); }
std::string MenuPaintPage() { if (customMenus) for (auto& p : g_pages) if (p.paint) return p.group; return std::string(); }
std::string MenuQuickRacePage() { if (customMenus) for (auto& p : g_pages) if (p.quickRace) return p.group; return std::string(); }
std::string MenuQrCarSelectPage() { if (customMenus) for (auto& p : g_pages) if (p.qrCarSelect) return p.group; return std::string(); }
std::string MenuCreateProfilePage() { if (customMenus) for (auto& p : g_pages) if (p.createProfile) return p.group; return std::string(); }
std::string MenuMemCardPage() { if (customMenus) for (auto& p : g_pages) if (p.memCard) return p.group; return std::string(); }
std::string MenuCareerMenuPage() { if (customMenus) for (auto& p : g_pages) if (p.careerMenu) return p.group; return std::string(); }
std::string MenuMainMenuPage() { if (customMenus) for (auto& p : g_pages) if (p.mainMenu) return p.group; return std::string(); }
std::string MenuCareerMapPage() { if (customMenus) for (auto& p : g_pages) if (p.careerMap) return p.group; return std::string(); }
std::string MenuIcePartsPage() { if (customMenus) for (auto& p : g_pages) if (p.iceParts) return p.group; return std::string(); }
std::string MenuBodyPartsPage() { if (customMenus) for (auto& p : g_pages) if (p.bodyParts) return p.group; return std::string(); }
std::string MenuSpecialtiesPage() { if (customMenus) for (auto& p : g_pages) if (p.specialties) return p.group; return std::string(); }
bool MenuIsOpen() { return g_menu.open; }
std::function<bool(const std::string& action)> menuAction;
std::function<void(const std::string& cmd, int tile)> menuMove;
std::vector<std::string> standInKeys;
std::string MenuPageFor(const std::string& key) {
    if (customMenus && !key.empty()) for (auto& p : g_pages) if (p.standIn == key) return p.group;
    return std::string();
}
static Page* MenuPage() { return g_menu.stack.empty() ? nullptr : PageOf(g_menu.stack.back()); }
static void MenuGo(const std::string& page, bool over) {
    if (!g_menu.stack.empty()) { if (!over) FadeOutNow(); g_menu.selStack.push_back(g_menu.sel); }   // (another page: cross-fade; over one: it stays)
    g_menuOpenAt = ImGui::GetTime();
    g_menu.stack.push_back(page); g_menu.over.push_back(over && g_menu.stack.size() > 1); g_menu.sel = 0;
}
// a page opened over the one shown (a dialog over the World Map): drawn on top of it, which stays shown under it; Back
// (or MenuPopOver) returns to it. Not open: opens it as usual.
bool MenuOpenOver(const std::string& page) {
    if (!g_menu.open) return MenuOpen(page);
    if (page.empty() || !PageOf(page)) return false;
    MenuGo(page, true);
    for (auto& b : g_menu.was) b = true;   // (the press that brought it doesn't act on it)
    for (auto& x : g_menu.next) x = 1e9;
    return true;
}
// the page on top (shown / taking the input); "" = none
std::string MenuTopPage() { return g_menu.open && !g_menu.stack.empty() ? g_menu.stack.back() : std::string(); }
// the page on top, if it was opened over another: closed, back to that one (quietly); false if not
bool MenuPopOver() {
    if (!g_menu.open || g_menu.stack.size() < 2 || g_menu.over.empty() || !g_menu.over.back()) return false;
    FadeOutNow(); g_fadeOut.under.clear();   // (only it fades; the one under stays)
    g_menu.stack.pop_back(); g_menu.over.pop_back();
    g_menu.sel = g_menu.selStack.empty() ? 0 : g_menu.selStack.back(); if (!g_menu.selStack.empty()) g_menu.selStack.pop_back();
    for (auto& b : g_menu.was) b = true;
    for (auto& x : g_menu.next) x = 1e9;
    return true;
}
bool MenuOpen(const std::string& page) {
    std::string p = page;
    if (p.empty()) { for (auto& pg : g_pages) if (pg.start) p = pg.group; if (p.empty() && !g_pages.empty()) p = g_pages[0].group; }
    if (p.empty() || !PageOf(p)) return false;
    if (g_state == 0) { g_state = 1; std::thread(Scan).detach(); }
    if (g_state != 2) return false;   // textures / fonts still being read: it couldn't be drawn
    g_menu = MenuState(); g_menu.open = true;
    for (auto& b : g_menu.was) b = true;   // the key / button that opened it doesn't act until let go
    for (auto& x : g_menu.next) x = 1e9;   // nor repeat
    MenuGo(p);
    return true;
}
void MenuClose() {
    if (!g_menu.open) return;
    FadeOutNow();
    g_menu.open = false; g_menu.stack.clear(); g_menu.selStack.clear(); g_menu.over.clear(); g_menu.capturing.clear();
    if (g_menuValDirty) {   // own values of unbound widgets: saved, unless that would also save other unsaved edits
        if (!g_menuOtherEdits) Save();
        else Log("menu: a value changed; not saved on its own because the editor has other unsaved changes (Save there)");
        g_menuValDirty = false;
    }
}
static void MenuBack() {
    Snd(SND_BACK);
    bool ov = !g_menu.over.empty() && g_menu.over.back();
    if (g_menu.stack.size() > 1) { FadeOutNow(); if (ov) g_fadeOut.under.clear(); else g_menuOpenAt = ImGui::GetTime(); }   // (back a page: cross-fade; from one over it: just that fades)
    else { MenuClose(); return; }
    g_menu.stack.pop_back(); if (!g_menu.over.empty()) g_menu.over.pop_back();
    g_menu.sel = g_menu.selStack.empty() ? 0 : g_menu.selStack.back(); if (!g_menu.selStack.empty()) g_menu.selStack.pop_back();
}
static void MenuAccept(Widget& w) { if (GridLike(w)) GridAccept(w); }
// a slider / picker tile taken hold of: left / right change it
static void MenuChange(Widget& w, int dir, double heldFor) {
    if (w.type == W_PICKER) {
        auto c = WChoices(w); if (c.size() < 2) { Snd(SND_ERROR); return; }
        int n = (int)c.size(), i = (int)lroundf(WGet(w));
        WSet(w, (float)(((i + dir) % n + n) % n));   // wraps
        (dir < 0 ? g_menu.flashL : g_menu.flashR) = g_menu.t;
        Snd(dir < 0 ? SND_LEFT : SND_RIGHT);
    } else if (w.type == W_SLIDER) {
        float lo, hi, st; WRange(w, lo, hi, st);
        if (heldFor > 1.2) st *= 4; else if (heldFor > 0.6) st *= 2;   // held: faster
        float v = WGet(w), nv = std::max(lo, std::min(hi, roundf((v + dir * st - lo) / st) * st + lo));
        if (fabsf(nv - v) < 1e-6f) return;   // at the end: quiet
        WSet(w, nv);
        Snd(dir < 0 ? SND_SLIDE_LEFT : SND_SLIDE_RIGHT);
    }
}
// the selected tile of the open page's selected grid (-1: none); and setting it (a host bringing the cursor back to where
// the game's own menu was left)
// the open page's paged grid: menu.page (from 1), menu.pages, and menu.pageprev / menu.pagenext ("1" with a page that way)
static bool GridPageToken(const std::string& key, std::string& v) {
    if (key != "menu.page" && key != "menu.pages" && key != "menu.pageprev" && key != "menu.pagenext") return false;
    v.clear();
    if (!g_menu.open || g_menu.stack.empty()) return true;
    for (auto& w : g_widgets) {
        if (!GridPaged(w) || OwnerPage(w.group) != g_menu.stack.back()) continue;
        const int n = (int)GridItems(w).size(), per = std::max(1, w.cols) * std::max(1, w.rows), pages = std::max(1, (n + per - 1) / per);
        auto it = g_menu.grids.find(w.group);
        const int at = it == g_menu.grids.end() ? 0 : std::max(0, std::min(pages - 1, it->second.top));
        v = key == "menu.page" ? std::to_string(at + 1) : key == "menu.pages" ? std::to_string(pages) : key == "menu.pageprev" ? (at > 0 ? "1" : "") : (at + 1 < pages ? "1" : "");
        return true;
    }
    return false;
}
int MenuSelectedTile() {
    Page* p = g_menu.open ? MenuPage() : nullptr; if (!p) return -1;
    auto rows = PageRows(*p);
    if (rows.empty() || g_menu.sel < 0 || g_menu.sel >= (int)rows.size() || !GridLike(*rows[g_menu.sel].w)) return -1;
    auto items = GridItems(*rows[g_menu.sel].w);
    return items.empty() ? -1 : GridState(*rows[g_menu.sel].w, (int)items.size()).sel;
}
bool MenuGameKeeps() { Page* p = g_menu.open ? MenuPage() : nullptr; return p && p->gameKeeps; }
std::string MenuBackCommand() { Page* p = g_menu.open ? MenuPage() : nullptr; return p ? p->backCmd : std::string(); }
bool MenuHidesGame() { Page* p = g_menu.open ? MenuPage() : nullptr; return p && p->hideGame; }
void MenuPressed() {   // the game took a press: the selected tile's Press clips (a page the game keeps the controls of)
    Page* p = g_menu.open ? MenuPage() : nullptr; if (!p) return;
    auto rows = PageRows(*p);
    if (rows.empty() || g_menu.sel < 0 || g_menu.sel >= (int)rows.size() || !GridLike(*rows[g_menu.sel].w)) return;
    Widget& w = *rows[g_menu.sel].w;
    auto items = GridItems(w); if (items.empty()) return;
    auto& st = GridState(w, (int)items.size());
    st.pressTile = st.sel; st.pressAt = ImGui::GetTime();
}
void MenuSelectTile(int tile) {
    Page* p = g_menu.open ? MenuPage() : nullptr; if (!p) return;
    auto rows = PageRows(*p);
    if (rows.empty() || g_menu.sel < 0 || g_menu.sel >= (int)rows.size() || !GridLike(*rows[g_menu.sel].w)) return;
    Widget& w = *rows[g_menu.sel].w;
    auto items = GridItems(w); if (items.empty()) return;
    auto& st = GridState(w, (int)items.size());
    st.sel = std::max(0, std::min((int)items.size() - 1, tile));
    GridKeepVisible(w, st, (int)items.size()); st.scroll = (float)st.top;
}
void MenuFrame(const MenuInput& in, double dt) {
    if (!g_menu.open) return;
    Page* p = MenuPage(); if (!p) { MenuClose(); return; }
    g_menu.t += dt;
    if (!p->startTile.empty() && !g_menu.moved && ImGui::GetTime() - g_menuOpenAt < 2.0) {   // (where the game's own list starts)
        std::string v;
        if (tokens && tokens(p->startTile, v) && !v.empty() && isdigit((unsigned char)v[0])) {
            const int want = atoi(v.c_str());
            if (want != MenuSelectedTile()) MenuSelectTile(want);
        }
    }
    auto rows = PageRows(*p);
    int n = (int)rows.size();
    if (n) g_menu.sel = std::max(0, std::min(n - 1, g_menu.sel));
    // a live list another mod says isn't in use now (<key>.focus "0"), or may not take the cursor (<key>.take "0": still drawn
    // as the game's - the paint shop's categories while our swatch grid has it), can't have the cursor: on another row, and
    // not moved to
    auto usable = [&](int i) {
        if (i < 0 || i >= n || GridFocusOff(*rows[i].w)) return false;
        std::string tv; const Widget& w = *rows[i].w;
        if (w.bind.compare(0, 5, "list:") == 0 && GridLike(w) && GridItems(w).empty()) return false;   // (an empty live list: the phone's channel with nobody in it)
        return !(w.bind.compare(0, 5, "list:") == 0 && tokens && tokens(w.bind.substr(5) + ".take", tv) && tv == "0");
    };
    if (n && !usable(g_menu.sel)) for (int i = 0; i < n; ++i) if (usable(i)) { g_menu.sel = i; break; }
    if (!g_menu.capturing.empty()) {   // a binding row is waiting for an input: nothing else moves
        Widget* cw = CaptureWidget();
        Setting* s = cw ? SettingOf(cw->bind) : nullptr;
        int r = s && s->capture ? s->capture(dt) : -1;   // (the row went away meanwhile: cancelled)
        if (r != 0) {
            g_menu.capturing.clear();
            Snd(r > 0 ? SND_ACCEPT : SND_BACK);
            for (auto& b : g_menu.was) b = true;     // the input just used doesn't also act on the menu
            for (auto& x : g_menu.next) x = 1e9;
            if (r > 0 && menuChanged) menuChanged();
        }
        return;
    }
    // a grid's slider / picker tile taken hold of (A): left / right change it, B lets go; nothing else moves meanwhile
    Widget* lockG = n && GridLike(*rows[g_menu.sel].w) ? rows[g_menu.sel].w : nullptr;
    MenuState::GridSt* lockSt = nullptr; Widget* lockT = nullptr;
    if (lockG) {
        auto items = GridItems(*lockG);
        auto& gs = GridState(*lockG, (int)items.size());
        if (gs.locked) {
            lockSt = &gs;
            lockT = items.empty() ? nullptr : GridTile(*lockG, items[gs.sel].tile);
            if (!lockT || (lockT->type != W_SLIDER && lockT->type != W_PICKER)) { gs.locked = false; lockSt = nullptr; lockT = nullptr; }
        }
    }
    // presses, and repeats while held: 0.35 s, then every 0.09 s (sliders 0.06 s)
    bool now[6] = { in.up, in.down, in.left, in.right, in.accept, in.back };
    bool fire[6] = {};
    for (int i = 0; i < 6; ++i) {
        if (now[i] && !g_menu.was[i]) { fire[i] = true; g_menu.held[i] = 0; g_menu.next[i] = 0.35; }
        else if (now[i] && i < 4) {
            g_menu.held[i] += dt;
            bool slider = lockT && lockT->type == W_SLIDER && i >= 2;
            if (g_menu.held[i] >= g_menu.next[i]) { fire[i] = true; g_menu.next[i] += slider ? 0.06 : 0.09; }
        }
        g_menu.was[i] = now[i];
    }
    for (auto& kv : g_menu.grids) {   // grids scroll smoothly to their top row
        auto& st = kv.second;
        st.scroll += ((float)st.top - st.scroll) * (float)std::min(1.0, dt * 16);
        if (fabsf(st.scroll - (float)st.top) < 0.01f) st.scroll = (float)st.top;
    }
    if (lockT) {
        if (fire[5]) { lockSt->locked = false; Snd(SND_BACK); return; }   // B: free to move again (not back a page)
        for (int k = 0; k < 2; ++k) if (fire[2 + k]) MenuChange(*lockT, k ? 1 : -1, g_menu.held[2 + k]);
        return;
    }
    if (fire[5]) { MenuBack(); return; }
    if (!n) return;
    if (GridLike(*rows[g_menu.sel].w)) {   // arrows move inside the grid first; at its edge the page takes them
        Widget& gw = *rows[g_menu.sel].w;
        for (int k = 0; k < 4; ++k) if (fire[k]) g_moveHeld = g_menu.held[k] > 0;   // (a press wraps; holding stops at the end)
        if (fire[0] && GridMove(gw, 0, -1)) fire[0] = false;
        if (fire[1] && GridMove(gw, 0, 1)) fire[1] = false;
        if (fire[2] && GridMove(gw, -1, 0)) fire[2] = false;
        if (fire[3] && GridMove(gw, 1, 0)) fire[3] = false;
    }
    if (fire[0] || fire[1]) {
        int d = fire[1] ? 1 : -1;
        bool repeat = g_menu.held[fire[1] ? 1 : 0] > 0;   // a press wraps, holding stops at the end
        int ns = MoveSel(rows, g_menu.sel, d, 0, !repeat);
        if (ns >= 0 && ns != g_menu.sel && usable(ns)) { g_menu.sel = ns; Snd(d > 0 ? SND_DOWN : SND_UP); }
    }
    // left / right past a grid's edge: the grid beside it
    for (int k = 0; k < 2; ++k) {
        if (!fire[2 + k]) continue;
        int dir = k ? 1 : -1;
        int ns = MoveSel(rows, g_menu.sel, 0, dir, false);
        if (ns >= 0 && usable(ns)) { g_menu.sel = ns; Snd(dir < 0 ? SND_LEFT : SND_RIGHT); }
    }
    if (fire[4]) MenuAccept(*rows[g_menu.sel].w);
}

// The page as shown: its grids / carousels drawn per tile, the description text the selected tile's, the rest as they
// are. sel < 0: nothing selected (editor).
static void DrawMenuPage(ImDrawList* dl, const Page& p, int sel) {
    auto rows = PageRows(p);
    int n = (int)rows.size();
    if (sel >= n) sel = n - 1;
    std::map<const Widget*, int> rowIdx; for (int i = 0; i < n; ++i) rowIdx[rows[i].w] = i;
    std::string desc = sel >= 0 && n ? rows[sel].w->desc : "";
    if (sel >= 0 && n && (GridHasTiles(*rows[sel].w) || rows[sel].w->bind.compare(0, 5, "list:") == 0)) {   // its selected tile's (a live list's: its item's name)
        Widget& g = *rows[sel].w; auto items = GridItems(g);
        if (!items.empty()) {
            const GItem& cur = items[GridState(g, (int)items.size()).sel];
            Widget* t = GridTile(g, cur.tile);
            if (t) desc = t->desc;
            else if (g.bind.compare(0, 5, "list:") == 0) desc = cur.label;   // (a live list's item: its name)
        }
    }
    std::set<const Widget*> gridsDrawn;
    auto& els = MenuElems();
    g_drawList = &els;   // (shapes find their cutters here)
    for (int i : DrawOrder(els)) {
        Elem& src = els[i];
        if (!InGroup(src.group, p.group) || !src.visible || OwnerPage(src.group) != p.group) continue;   // (not its sub menus' pieces)
        if (IsShared(src.group)) continue;   // (a shared piece: drawn over the menus that show it, DrawShared)
        Elem e = src;
        Widget* w = WidgetFor(e.group);
        auto it = w ? rowIdx.find(w) : rowIdx.end();
        if (it != rowIdx.end()) {   // a grid / carousel: its tiles, all at once where its first piece is drawn; its scroller / arrows as themselves
            bool on = it->second == sel;
            if (GridPiece(e)) { if (e.type != E_MOTION && gridsDrawn.insert(w).second) DrawGrid(dl, &p, *w, on || GridGameSel(*w), 0, false); continue; }   // (at its lowest drawn piece's layer: a motion isn't drawn)
            if (!GridScroller(*w, e)) continue;
        } else if (e.role == "desc") {
            if (sel >= 0) e.text = desc;
        }
        e.texIdx = src.texIdx; e.fontIdx = src.fontIdx;
        anim::CopyLoad(src, -1, e);   // (its clips go on from last frame; In again when the page comes back)
        DrawElem(dl, e, false);
        src.texIdx = e.texIdx; src.fontIdx = e.fontIdx;   // keep what it looked up
        src.shownSince = e.shownSince; src.playWas = e.playWas;   // (and when its animation started: play on / show only while)
        anim::CopySave(src, -1, e);
    }
}
// the shared pieces a page shows (its own and its parent menus'), over it. skipIn: not those inside this group (the
// editor: the menu being edited draws its own)
static void DrawShared(ImDrawList* dl, const Page& p, const std::string& skipIn = std::string()) {
    auto use = PageShared(p.group);
    if (use.empty()) return;
    std::set<const Widget*> gridsDrawn;
    auto& els = MenuElems();
    g_drawList = &els;
    for (int i : DrawOrder(els)) {
        Elem& src = els[i];
        if (!src.visible) continue;
        bool in = false; for (auto& u : use) in |= InGroup(src.group, u.group);
        if (!in || (!skipIn.empty() && InGroup(src.group, skipIn))) continue;
        Widget* w = WidgetFor(src.group);
        if (w && GridLike(*w) && GridPiece(src)) { if (src.type != E_MOTION && gridsDrawn.insert(w).second) DrawGrid(dl, &p, *w, GridGameSel(*w), 0, false); continue; }
        Elem e = src;
        if (w && GridLike(*w) && !GridScroller(*w, e)) continue;   // (its scroller: the tab along the track; its arrows)
        DrawElem(dl, e, false);
        src.texIdx = e.texIdx; src.fontIdx = e.fontIdx; src.shownSince = e.shownSince; src.playWas = e.playWas;
    }
}
// A framed page's box on screen now (pixels): where its own box goes. false: not framed (or a bad box).
static bool PageFrameTo(const Page& p, float out[4]) {
    if (!p.framed || p.frame[2] <= 0.f || p.frame[3] <= 0.f) return false;
    float d[4] = {p.frameTo[0], p.frameTo[1], p.frameTo[2], p.frameTo[3]};
    std::string v;
    if (!p.frameTok.empty() && tokens && tokens(p.frameTok, v) && !v.empty()) sscanf(v.c_str(), "%f %f %f %f", &d[0], &d[1], &d[2], &d[3]);
    if (d[2] <= 0.f || d[3] <= 0.f) return false;
    memcpy(out, d, sizeof d); return true;
}
// Moves / scales what a framed page drew (vertices from v0, draw commands from c0) from its own box into its frame box,
// and clips it to that box.
static void ApplyPageFrame(ImDrawList* dl, const Page& p, int v0, int c0) {
    float d[4]; if (!PageFrameTo(p, d)) return;
    ImVec2 ds = ImGui::GetIO().DisplaySize; float k = Unit();
    float s = std::min(d[2] / p.frame[2], d[3] / p.frame[3]);
    ImVec2 from(ds.x * 0.5f + p.frame[0] * k, ds.y * 0.5f + p.frame[1] * k), to(ds.x * 0.5f + d[0] * k, ds.y * 0.5f + d[1] * k);
    auto xf = [&](ImVec2 q) { return ImVec2(to.x + (q.x - from.x) * s, to.y + (q.y - from.y) * s); };
    for (int i = v0; i < dl->VtxBuffer.Size; ++i) dl->VtxBuffer[i].pos = xf(dl->VtxBuffer[i].pos);
    ImVec2 ba(to.x - p.frame[2] * 0.5f * k * s, to.y - p.frame[3] * 0.5f * k * s), bb(to.x + p.frame[2] * 0.5f * k * s, to.y + p.frame[3] * 0.5f * k * s);
    for (int i = std::max(0, c0); i < dl->CmdBuffer.Size; ++i) {
        ImDrawCmd& c = dl->CmdBuffer[i];
        ImVec2 a = xf(ImVec2(c.ClipRect.x, c.ClipRect.y)), b = xf(ImVec2(c.ClipRect.z, c.ClipRect.w));
        if (p.frameClip) { a.x = std::max(a.x, ba.x); a.y = std::max(a.y, ba.y); b.x = std::min(b.x, bb.x); b.y = std::min(b.y, bb.y); }
        c.ClipRect = ImVec4(a.x, a.y, std::max(a.x, b.x), std::max(a.y, b.y));
    }
    // later draws (the next page, the rest of the frame) start from a fresh command with the list's own clip rect
    dl->AddDrawCmd();
}
// while the menu is open it's all that's drawn (a page fading out after it closed is drawn under the rest)
static bool DrawMenu(ImDrawList* dl) {
    double now = ImGui::GetTime(); float F = std::max(0.001f, menuFade);
    auto drawA = [&](const Page& p, int sel, float a, bool bar) {   // (bar: with its shared pieces)   // the page at an opacity: its vertices' alpha scaled
        if (a <= 0.003f) return;
        int v0 = dl->VtxBuffer.Size;
        float fr[4]; bool framed = PageFrameTo(p, fr);
        if (framed) dl->AddDrawCmd();   // (its own commands, so their clip rects can be moved with it)
        int c0 = dl->CmdBuffer.Size - 1;
        static std::vector<std::pair<std::string, std::string>> sw;   // (out of the world: its colour swaps, its shared pieces too)
        sw = OutOfWorld() ? PageSwaps(p.group) : std::vector<std::pair<std::string, std::string>>();
        g_tokSwap = sw.empty() ? nullptr : &sw;
        g_titlePage = &p;   // (its header text: on its shared pieces too)
        DrawMenuPage(dl, p, sel);
        if (bar) DrawShared(dl, p);   // (the page on top: its shared pieces)
        g_titlePage = nullptr;
        g_tokSwap = nullptr;
        if (framed) ApplyPageFrame(dl, p, v0, c0);
        if (a < 0.999f) for (int i = v0; i < dl->VtxBuffer.Size; ++i) {
            ImU32& c = dl->VtxBuffer[i].col;
            c = (c & ~IM_COL32_A_MASK) | ((ImU32)(((c >> IM_COL32_A_SHIFT) & 0xFF) * a) << IM_COL32_A_SHIFT);
        }
    };
    if (g_fadeOut.on) {
        float k = (float)((now - g_fadeOut.at) / F);
        if (k >= 1 || menuFade <= 0) g_fadeOut.on = false;
        else {
            if (Page* up = g_fadeOut.under.empty() ? nullptr : PageOf(g_fadeOut.under)) drawA(*up, g_fadeOut.underSel, 1 - k, false);
            if (Page* pp = PageOf(g_fadeOut.page)) drawA(*pp, g_fadeOut.sel, 1 - k, true);
        }
    }
    if (!g_menu.open) return false;
    Page* p = MenuPage(); if (!p) return false;
    // pages opened over others: the ones under them first (as they were left)
    size_t n = g_menu.stack.size(), base = n - 1;
    while (base > 0 && base < g_menu.over.size() && g_menu.over[base]) --base;
    for (size_t i = base; i + 1 < n; ++i)
        if (Page* up = PageOf(g_menu.stack[i])) drawA(*up, i < g_menu.selStack.size() ? g_menu.selStack[i] : 0, 1.f, false);
    drawA(*p, g_menu.sel, menuFade > 0 ? std::min(1.f, (float)((now - g_menuOpenAt) / F)) : 1.f, true);
    return true;
}

// ---------------------------------------------------------------- authoring
static const char* kRoleKey[] = { "", "label", "value", "fill", "tab", "arrowL", "arrowR", "desc", "bindicon", "icon", "gtab", "gtrack", "on", "off", "title", "lock", "moreU", "moreD" };
static const char* kRoleName[] = { "(none)", "label", "value text", "slider fill bar", "slider tab", "left arrow", "right arrow",
                                   "page: description text", "binding icon (??? while waiting)", "item icon", "scroller tab", "scroller track",
                                   "live list: item on (a tick)", "live list: item off (a cross)", "page: header text", "live list: item locked (a padlock)",
                                   "grid: more rows above (shown while scrolled down)", "grid: more rows below (shown while there are)" };

// ---------------------------------------------------------------- authoring panels
static void ElemMenuProps(Elem& e) {
    if (!MenuWs()) return;
    const int nRoles = (int)(sizeof kRoleKey / sizeof kRoleKey[0]);
    int r = 0; for (int i = 0; i < nRoles; ++i) if (e.role == kRoleKey[i]) r = i;
    ImGui::SetNextItemWidth(170);
    if (ImGui::Combo("role", &r, kRoleName, nRoles)) { e.role = kRoleKey[r]; g_dirty = true; }
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("What this piece does in its menu row (or page):\n"
        "label / value text: the tile's name / its setting; both take the page's selected colour.\n"
        "slider fill bar / tab: sized / moved by the value. Arrows: a picker's (light up when pressed); a carousel's ends.\n"
        "The label shows the item ({item} / {i} / {count} in any text), the item icon is its picture.\n"
        "page: description text - on the page itself: the selected tile's description.\n"
        "page: header text - the menu's title (its right-click menu: Header text); its own text where the menu has none.\n"
        "  {page.title} puts the title into any text. In a shared / linked group it's the title of the menu on screen.");
    Widget* inGrid = WidgetFor(e.group); bool tile = inGrid && GridLike(*inGrid);
    if (tile) {
        ImGui::SameLine(); if (ImGui::Checkbox("selected tile only", &e.selOnly)) { if (e.selOnly) e.unselOnly = false; g_dirty = true; }
        ImGui::SameLine(); if (ImGui::Checkbox("other tiles only", &e.unselOnly)) { if (e.unselOnly) e.selOnly = false; g_dirty = true; }
    }
    if (tile && ImGui::IsItemHovered()) ImGui::SetTooltip("Drawn on the selected tile only (a highlight that follows the cursor, the picker arrows).");
    Widget* gw = WidgetFor(e.group);
    if (gw && GridLike(*gw) && GridHasTiles(*gw) && GridPiece(e)) {   // a grid's piece: the kinds of tile it's on
        ImGui::TextUnformatted("shows on"); 
        static const char* kn[] = {"buttons", "sliders", "pickers", "bindings"};
        int mask = e.tileKinds ? e.tileKinds : 15;
        for (int i = 0; i < 4; ++i) {
            ImGui::SameLine(); bool on = (mask >> i) & 1;
            if (ImGui::Checkbox(kn[i], &on)) { mask = on ? mask | (1 << i) : mask & ~(1 << i); e.tileKinds = mask == 15 ? 0 : mask; g_dirty = true; }
        }
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("The kinds of tile this piece is drawn on (by role too: value text on sliders / pickers,\nfill bar + tab on sliders, arrows on pickers, binding icon on bindings).");
        {
            static const char* kPar[] = { "every tile", "1st, 3rd, 5th...", "2nd, 4th, 6th..." };
            ImGui::SetNextItemWidth(150);
            if (ImGui::Combo("on##tpar", &e.tileParity, kPar, 3)) g_dirty = true;
            if (ImGui::IsItemHovered()) ImGui::SetTooltip("Every tile, or every other one (striped rows).");
        }
        if (ImGui::Checkbox("after the label's text", &e.afterLabel)) g_dirty = true;
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("Moves with the end of each tile's label: it keeps its distance from the text as laid out\nhere (a binding's icon just right of its name).");
    }
}
// The grid resized (width / height / columns / rows): with "stretch pieces" on, the first cell's pieces are resized to
// the new cell about the grid's top-left (so in the editor they stay the cell as it'll be drawn); its scroller keeps
// its place beside the grid and its height along it.
static void GridResize(Widget& w, float ngw, float ngh, int ncols, int nrows, float nspX, float nspY) {
    ncols = std::max(1, std::min(32, ncols)); nrows = std::max(1, std::min(32, nrows));
    ngw = std::max(4.f, ngw); ngh = std::max(4.f, ngh);
    nspX = std::max(0.f, nspX); nspY = std::max(0.f, nspY);
    float opx = GCellW(w), opy = GCellH(w);   // (tile sizes, before and after)
    float npx = std::max(1.f, (ngw - (ncols - 1) * nspX) / ncols), npy = std::max(1.f, (ngh - (nrows - 1) * nspY) / nrows);
    // (a grid whose pieces were made for another cell size, drawn stretched: they're made the cell's size first)
    float bx = w.scalePieces && w.refW > 0.5f ? opx / w.refW : 1.f, by = w.scalePieces && w.refH > 0.5f ? opy / w.refH : 1.f;
    float kx = w.scalePieces && opx > 0.01f ? npx / opx * bx : 1.f, ky = w.scalePieces && opy > 0.01f ? npy / opy * by : 1.f;
    float ngx = w.gx;   // (resized from its top-left here; then placed on its origin)
    GridOrigin(w);
    float kh = w.gh > 0.01f ? ngh / w.gh : 1.f;
    for (auto& e : MenuElems()) {
        if (!InGroup(e.group, w.group)) continue;
        if (!GridPiece(e) && w.type == W_CAROUSEL && !w.vertical) {   // its arrows: with the row's ends; its scroller stays
            if (e.role == "arrowL") e.x += ngx - w.gx;
            if (e.role == "arrowR") e.x += (ngx + ngw) - (w.gx + w.gw);
            e.y = w.gy + (e.y - w.gy) * kh;
            continue;
        }
        if (!GridPiece(e)) {   // its scroller: beside the grid's right side, along its height
            e.x += (ngx + ngw) - (w.gx + w.gw); e.y = w.gy + (e.y - w.gy) * kh;
            if (e.role == "gtrack") e.h *= kh;
            continue;
        }
        if (RowPiece(e)) {   // slider / picker pieces: across the row - places follow its width, bars stretch, the rest keep their size
            float kr = w.gw > 0.01f ? ngw / w.gw : 1.f;
            e.x = ngx + (e.x - w.gx) * kr; e.y = w.gy + (e.y - w.gy) * ky;
            if (e.type == E_TEXT) { if (e.w > 0) e.w *= kr; }
            else { if (e.w > 2 * e.h) e.w *= kr; e.h *= ky; }
            continue;
        }
        e.x = ngx + (e.x - w.gx) * kx; e.y = w.gy + (e.y - w.gy) * ky;
        if (kx == 1.f && ky == 1.f) continue;
        if (e.type == E_TEXT) { if (e.w > 0) e.w *= kx; }   // (text keeps its size: only its place and box width follow the tile)
        else {
            e.w *= kx; e.h *= ky;
            if (e.type == E_SHAPE) { float kr = std::min(kx, ky); for (float& r : e.rad) r *= kr; }
        }
    }
    if (w.scalePieces) { w.refW = npx; w.refH = npy; }
    w.gx = ngx; w.gw = ngw; w.gh = ngh; w.cols = ncols; w.rows = nrows; w.spX = nspX; w.spY = nspY;
    GridPlace(w);
    g_dirty = true;
}
// a tile's "changes": buttons - an action (nothing / go back / close / open a page) or an action setting; sliders - a
// number setting or their own value; pickers - a choice setting or their own value
static void TileChanges(Widget& t, float width = 200, const char* label = "changes") {
    Setting* cur = SettingOf(t.bind);
    const bool host = !t.action.empty() && t.action.compare(0, 5, "page:") != 0 && t.action != "back" && t.action != "close";
    std::string name = cur ? (cur->kind == 3 ? "bind: " + cur->label : cur->label) : t.type != W_BUTTON ? "(its own value)" : t.action.empty() ? "(nothing)" : t.action == "back" ? "go back"
                     : t.action == "close" ? "close the menu" : host ? "a game command" : "open " + t.action.substr(5);
    int want = t.type == W_SLIDER ? 0 : t.type == W_PICKER ? 1 : 2;
    ImGui::SetNextItemWidth(width);
    if (ImGui::BeginCombo(label, name.c_str())) {
        if (t.type == W_BUTTON) {
            if (ImGui::Selectable("(nothing)", !cur && t.action.empty())) { t.bind.clear(); t.action.clear(); g_dirty = true; }
            if (ImGui::Selectable("go back", !cur && t.action == "back")) { t.bind.clear(); t.action = "back"; g_dirty = true; }
            if (ImGui::Selectable("close the menu", !cur && t.action == "close")) { t.bind.clear(); t.action = "close"; g_dirty = true; }
            for (auto& pg : g_pages) if (ImGui::Selectable(("open " + pg.group).c_str(), !cur && t.action == "page:" + pg.group)) { t.bind.clear(); t.action = "page:" + pg.group; g_dirty = true; }
            if (menuAction && ImGui::Selectable("a game command", !cur && host)) { t.bind.clear(); if (!host) t.action = "fe:"; g_dirty = true; }
            ImGui::Separator();
        } else if (ImGui::Selectable("(its own value)", !cur)) { t.bind.clear(); g_dirty = true; }
        for (auto& st : settings) {
            if (st.kind != want && !(want == 2 && st.kind == 3)) continue;
            std::string lb = st.kind == 3 ? "bind: " + st.label : st.label;
            if (ImGui::Selectable(lb.c_str(), cur == &st)) { t.bind = st.key; t.action.clear(); g_dirty = true; }
        }
        ImGui::EndCombo();
    }
    if (host && !cur) {   // the game's own calls (the host's: Joy Ride "fe:" - see its tooltip)
        static char buf[1024]; static const Widget* bufFor = nullptr;
        if (bufFor != &t || !ImGui::IsAnyItemActive()) { snprintf(buf, sizeof buf, "%s", t.action.c_str()); bufFor = &t; }
        ImGui::SetNextItemWidth(-1);
        if (ImGui::InputText("##tcmd", buf, sizeof buf)) { t.action = buf; g_dirty = true; }
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("The game's own calls, run in order when this tile is picked:\n"
            "fe:Module:method(args); ...   the movie asking the game (ExternalInterface)\n"
            "    @function(args)             a function of the screen's movie (the game calling it: exitScreen...)\n"
            "args: numbers, true / false, \"text\". {tile} is the tile's number (0 = the first).");
    }
}
// two whole-number boxes (half the row each), then the row's name
static int PInts(const char* id, int& a, int& b, const char* label, const char* tipA, const char* tipB) {
    const float half = (PFull() - 11 - 4) / 2; int ch = 0;
    ImGui::PushID(id); PIndent();
    ImGui::SetNextItemWidth(half); if (ImGui::DragInt("##a", &a, 0.05f, 0, 1000)) ch |= 1; if (tipA) PTip(tipA);
    ImGui::SameLine(0, 4); ImGui::SetNextItemWidth(half); if (ImGui::DragInt("##b", &b, 0.05f, 0, 1000)) ch |= 2; if (tipB) PTip(tipB);
    PLabel(label); ImGui::PopID();
    return ch;
}
// two number boxes with their letters (as Position / Size), then the row's name
static int PFloats(const char* id, const char* la, float& a, const char* lb, float& b, const char* label, const char* tip, float speed = 0.5f) {
    int ch = 0;
    ImGui::PushID(id);
    ImGui::AlignTextToFramePadding(); ImGui::TextUnformatted(la); ImGui::SameLine(0, 4);
    ImGui::SetNextItemWidth(kPBox); if (ImGui::DragFloat("##a", &a, speed, 0.f, 0.f, "%g")) ch |= 1; if (tip) PTip(tip);
    ImGui::SameLine(0, kPGap); ImGui::AlignTextToFramePadding(); ImGui::TextUnformatted(lb); ImGui::SameLine(0, 4);
    ImGui::SetNextItemWidth(kPBox); if (ImGui::DragFloat("##b", &b, speed, 0.f, 0.f, "%g")) ch |= 2; if (tip) PTip(tip);
    PLabel(label); ImGui::PopID();
    return ch;
}
// a grid / carousel / list box: the Widget section (after its Type)
static void GridPanel(Widget& w) {
    GridFitTiles(w);
    const bool tiles = GridHasTiles(w);
    const float full = PFull() - 11;
    if (w.type == W_CAROUSEL) {
        PIndent();
        bool vt = w.vertical;
        if (ImGui::Checkbox("vertical", &vt)) {   // (the slots turned: a column of them, the same tile size)
            float cw = GCellW(w), ch = GCellH(w); int k = CarSlots(w);
            w.vertical = vt;
            if (vt) GridResize(w, cw, ch * k + (k - 1) * w.spX, 1, k, 0, w.spX);
            else GridResize(w, cw * k + (k - 1) * w.spY, ch, k, 1, w.spY, 0);
            g_dirty = true;
        }
        PTip("Its tiles in a column; up / down scroll it (the game's Body Parts list). Its scroller tab moves down its track.");
        ImGui::SameLine(); if (ImGui::Checkbox("middle", &w.centred)) g_dirty = true;
        PTip("On: the row slides under the middle slot, the selected tile always there (the game's pause menu).\nOff: the cursor moves along the slots and the row scrolls at the ends.");
        ImGui::SameLine(); if (ImGui::Checkbox("highlight still", &w.selStill)) g_dirty = true;
        PTip("On: the selected tile's highlight (its \"selected tile only\" pieces) stays in its slot and the tiles\nslide into it (the game's pause menu). Off: the highlight rides along with the tile.");
        ImGui::SameLine(); if (ImGui::Checkbox("wraps", &w.wrap)) g_dirty = true;
        PTip("Past the last tile comes the first (and the other way).");
        int vis = CarSlots(w), total = std::max(1, w.totalRows);
        const int ch = PInts("tiles", vis, total, "Tiles (shown / in all)", "Tiles on screen at once (its length is these, with the spacing between).", "Tiles it has in all; left / right scroll through them.");
        if (ch & 1) {
            vis = std::max(1, std::min(32, vis));
            if (w.vertical) GridResize(w, w.gw, w.gh * vis / std::max(1, w.rows) + 0.f, 1, vis, w.spX, w.spY);
            else GridResize(w, w.gw * vis / std::max(1, w.cols) + 0.f, w.gh, vis, 1, w.spX, w.spY);
            GridFitTiles(w);
        }
        if (ch & 2) { w.totalRows = std::max(1, std::min(1000, total)); GridFitTiles(w); g_dirty = true; }
        const int vc = w.vertical ? 1 : w.cols, vr = w.vertical ? w.rows : 1;
        float gwv = w.gw, ghv = w.gh;
        const int sz = PFloats("size", "W", gwv, "H", ghv, "Size", "The visible slots' size (units), less the spacing, shared out; the arrows keep to its ends.");
        if (sz & 1) GridResize(w, std::max(4.f, gwv), w.gh, vc, vr, w.spX, w.spY);
        if (sz & 2) GridResize(w, w.gw, std::max(4.f, ghv), vc, vr, w.spX, w.spY);
        float sp = w.vertical ? w.spY : w.spX;
        PIndent(); ImGui::SetNextItemWidth(full);
        if (ImGui::DragFloat("##sp", &sp, 0.1f, 0.f, 400.f, "%.1f")) {
            sp = std::max(0.f, sp);
            if (w.vertical) { int r = std::max(1, w.rows); float chh = GCellH(w); GridResize(w, w.gw, chh * r + (r - 1) * sp, 1, r, w.spX, sp); }
            else { int c = std::max(1, w.cols); float cw = GCellW(w); GridResize(w, cw * c + (c - 1) * sp, w.gh, w.cols, 1, sp, w.spY); }
        }
        PTip("Gap between tiles (units; drag, or double-click to type). The tiles keep their size and move apart.");
        PLabel("Spacing");
        float us = w.unselScale * 100.f;
        PIndent(); ImGui::SetNextItemWidth(full);
        if (ImGui::DragFloat("##unsel", &us, 0.25f, 10.f, 200.f, "%.0f%%")) { w.unselScale = std::max(0.1f, std::min(2.f, us / 100.f)); g_dirty = true; }
        PTip("The tiles not selected: their pieces at this size (100% = as the selected one), about each tile's\nmiddle - growing / shrinking smoothly as they slide in and out of the selected slot.");
        PLabel("Unselected size");
    } else {
        int cols = w.cols, rows = w.rows, total = tiles ? (w.totalRows > 0 ? w.totalRows : w.rows) : w.totalRows;
        if (w.type == W_GRID) {
            PIndent(); ImGui::SetNextItemWidth(full);
            if (ImGui::DragInt("##cols", &cols, 0.05f, 1, 32)) { cols = std::max(1, std::min(32, cols)); GridResize(w, w.gw, w.gh, cols, rows, w.spX, w.spY); GridFitTiles(w); }
            PTip("Tiles across.");
            PLabel("Columns");
        }
        const int ch = PInts("rows", rows, total, "Rows (shown / in all)", "Rows on screen at once (its height is these); the rest scroll up and down.",
                             tiles ? "Rows of tiles it has. More than shown: it scrolls up and down." : "Rows the live list can fill (0 = as many as it has). More than shown: it scrolls.");
        if (ch & 1) { rows = std::max(1, std::min(64, rows)); GridResize(w, w.gw, w.gh, w.cols, rows, w.spX, w.spY); GridFitTiles(w); }
        if (ch & 2) { w.totalRows = std::max(tiles ? 1 : 0, std::min(1000, total)); GridFitTiles(w); g_dirty = true; }
        float gwv = w.gw, ghv = w.gh;
        const int sz = PFloats("size", "W", gwv, "H", ghv, "Size", "On screen (units): the tiles share it out, less the spacing; their pieces stretch with them.");
        if (sz & 1) GridResize(w, std::max(4.f, gwv), w.gh, w.cols, w.rows, w.spX, w.spY);
        if (sz & 2) GridResize(w, w.gw, std::max(4.f, ghv), w.cols, w.rows, w.spX, w.spY);
        float sp[2] = {w.spX, w.spY};
        if (PFloats("spacing", "X", sp[0], "Y", sp[1], "Spacing", "Gaps between columns (X) and rows (Y), in units. The tiles keep their size and move apart:\nit grows by the gaps (around its origin).", 0.1f)) {
            const int c = std::max(1, w.cols), r = std::max(1, w.rows);
            const float cw = GCellW(w), chh = GCellH(w);
            sp[0] = std::max(0.f, sp[0]); sp[1] = std::max(0.f, sp[1]);
            GridResize(w, cw * c + (c - 1) * sp[0], chh * r + (r - 1) * sp[1], w.cols, w.rows, sp[0], sp[1]);
        }
        PIndent(); if (ImGui::Checkbox("wraps", &w.wrap)) g_dirty = true;
        PTip("Up from the top row goes to the bottom one (and down from the bottom to the top; left / right round\nits row). Holding the button stops at the end, as the game's lists do.");
        if (w.type == W_GRID) { ImGui::SameLine(); if (ImGui::Checkbox("pages", &w.paged)) g_dirty = true;
            PTip("Tiles that don't fit go on pages side by side (left / right past the edge turns the page), not on rows\nbelow. {menu.page} / {menu.pages} in a text: the page shown, how many."); }
    }
    {   // align
        static const char* aligns[] = {"left", "centre", "right"};
        GridOrigin(w);
        int al = std::max(0, std::min(2, w.startAt));
        PIndent(); ImGui::SetNextItemWidth(full);
        if (ImGui::Combo("##align", &al, aligns, 3) && al != w.startAt) { w.startAt = al; GridPlace(w); }
        PTip("Its origin is its centre as placed (move it to move the origin). Left: its left edge on the origin. Centre:\nits middle. Right: its right edge. Always centred on it up and down; resizing keeps it so.");
        PLabel("Align");
    }
    {   // the tiles' box backgrounds (the grid's "Cell" / "Cell selected" pieces): on / off
        bool any = false, on = false;
        for (auto& e : MenuElems()) if (InGroup(e.group, w.group) && e.name.compare(0, 4, "Cell") == 0) { any = true; on |= e.visible; }
        if (any) {
            PIndent();
            if (ImGui::Checkbox("box backgrounds", &on)) { for (auto& e : MenuElems()) if (InGroup(e.group, w.group) && e.name.compare(0, 4, "Cell") == 0) e.visible = on; g_dirty = true; }
            PTip("The tiles' boxes (the grid's \"Cell\" and \"Cell selected\" pieces). Off: only your own pieces are drawn -\na highlight of your own with \"selected tile only\" on shows on the selected tile alone.");
        }
    }
    // the tiles (or where its items come from)
    if (!tiles && !SettingOf(w.bind)) { PIndent(); ImGui::TextDisabled("Its %s come from the live list %s.", w.type == W_CAROUSEL ? "tiles" : "rows", w.bind.c_str() + 5); }
    else if (!tiles) {   // (an older grid: its items are a choice setting's)
        PIndent(); ImGui::TextDisabled("Its items are the choices of \"%s\".", SettingOf(w.bind)->label.c_str());
        ImGui::SameLine(); if (ImGui::SmallButton("use tiles instead")) { w.bind.clear(); GridFitTiles(w); g_dirty = true; }
    } else {
        const int n = GridTileCount(w);
        int& ts = g_tileSel[w.group]; ts = std::max(0, std::min(n - 1, ts));
        Widget& t = w.tiles[ts];
        const std::string key = w.group + "#" + std::to_string(ts);
        PIndent(); ImGui::SetNextItemWidth(100);
        std::string shown = t.label.empty() ? "(no name) " + std::to_string(ts + 1) : t.label;
        if (ImGui::BeginCombo("##tile", shown.c_str())) {
            for (int i = 0; i < n; ++i) {
                std::string lb = (w.tiles[i].label.empty() ? "(no name) " + std::to_string(i + 1) : w.tiles[i].label) + "##t" + std::to_string(i);
                if (ImGui::Selectable(lb.c_str(), i == ts)) ts = i;
                if (i == ts) ImGui::SetItemDefaultFocus();
            }
            ImGui::EndCombo();
        }
        PTip("The tile to set up, top-left to bottom-right (outlined on screen).");
        static char rb[128]; static std::string rbFor = "\x01";
        if (rbFor != key) { snprintf(rb, sizeof rb, "%s", t.label.c_str()); rbFor = key; }
        ImGui::SameLine(0, 4); ImGui::SetNextItemWidth(full - 104);
        if (ImGui::InputTextWithHint("##rename", "rename", rb, sizeof rb)) {
            t.label = rb; g_dirty = true;
            if (ts == 0) {   // (the pieces themselves are the first tile in the editor; pieces after a label's text move with it)
                float grow = 0;
                for (auto& e : MenuElems()) if (InGroup(e.group, w.group) && e.type == E_TEXT && e.role == "label" && e.text.find('{') == std::string::npos) {
                    float before = ElemSize(e).x; e.text = t.label;
                    if (e.w <= 0 && TileShows(e, 8)) grow = (ElemSize(e).x - before) * (1.f - e.align * 0.5f);
                }
                if (grow != 0) for (auto& e : MenuElems()) if (InGroup(e.group, w.group) && e.afterLabel) e.x += grow;
            }
        }
        PTip("Rename the tile.");
        PLabel("Tile");
        if (w.type == W_CAROUSEL) t.type = W_BUTTON;   // (a carousel's tiles are buttons: left / right scroll it)
        else {
            static const char* kinds[] = {"Button", "Slider", "Picker (Left / Right)"};
            int k = t.type == W_SLIDER ? 1 : t.type == W_PICKER ? 2 : 0;
            PIndent(); ImGui::SetNextItemWidth(full);
            if (ImGui::Combo("##kind", &k, kinds, 3)) {
                int nt = k == 1 ? W_SLIDER : k == 2 ? W_PICKER : W_BUTTON;
                if (nt != t.type) { t.type = nt; t.bind.clear(); t.action.clear(); t.value = 0; g_dirty = true; if (!GridHasKind(w, TileBit(&t))) GridAddKind(w, TileBit(&t)); }
            }
            PTip("What the tile is. Sliders and pickers: A takes hold of it, left / right change it, B lets go.\nIts pieces show by role: value text on sliders / pickers, fill bar + tab on sliders, arrows on pickers.");
            PLabel("Kind");
            if (TileBit(&t) != 1 && !GridHasKind(w, TileBit(&t))) {
                ImGui::SameLine(); if (ImGui::SmallButton("add its pieces")) GridAddKind(w, TileBit(&t));
                PTip("It has no pieces of its own for this kind of tile: copy them from the older menu row of that kind.");
            }
        }
        {
            const int was = TileBit(&t);
            PIndent(); ImGui::BeginGroup(); TileChanges(t, full, "##changes"); ImGui::EndGroup();
            PLabel("Changes");
            const int now = TileBit(&t); if (w.type != W_CAROUSEL && now != was && !GridHasKind(w, now)) GridAddKind(w, now);
        }
        if (t.type == W_SLIDER && !SettingOf(t.bind)) {
            PIndent(); ImGui::SetNextItemWidth(full); if (ImGui::DragFloat3("##range", &t.min, 0.01f)) g_dirty = true;
            PTip("Its own value's range and step (the fill bar's full length is the range).");
            PLabel("Min / max / step");
        }
        if (t.type == W_PICKER && !SettingOf(t.bind)) {
            static char cb[512]; static std::string cbFor = "\x01";
            if (cbFor != key) { std::string j; for (size_t i = 0; i < t.choices.size(); ++i) j += (i ? ", " : "") + t.choices[i]; snprintf(cb, sizeof cb, "%s", j.c_str()); cbFor = key; }
            PIndent(); ImGui::SetNextItemWidth(full);
            if (ImGui::InputTextWithHint("##choices", "Off, On, Auto", cb, sizeof cb)) {
                t.choices.clear(); std::string s = cb, cur;
                for (size_t i = 0; i <= s.size(); ++i) {
                    if (i == s.size() || s[i] == ',') { while (!cur.empty() && cur[0] == ' ') cur.erase(0, 1); while (!cur.empty() && cur.back() == ' ') cur.pop_back(); if (!cur.empty()) t.choices.push_back(cur); cur.clear(); }
                    else cur += s[i];
                }
                g_dirty = true;
            }
            PLabel("Choices");
        }
        static char ib[160]; static std::string ibFor = "\x01";
        if (ibFor != key) { snprintf(ib, sizeof ib, "%s", t.icon.c_str()); ibFor = key; }
        PIndent(); ImGui::SetNextItemWidth(full);
        if (ImGui::InputTextWithHint("##icon", "texture, icon:auto:South, vec:...", ib, sizeof ib)) { t.icon = ib; g_dirty = true; }
        PTip("The picture shown by the tile's \"item icon\" piece: a texture name, icon:auto:<button>\n(the controller's icon for it) or vec:<file>. Empty: no picture (a binding tile: what it's bound to).");
        PLabel("Icon");
        static char db[256]; static std::string dbFor = "\x01";
        if (dbFor != key) { snprintf(db, sizeof db, "%s", t.desc.c_str()); dbFor = key; }
        PIndent(); ImGui::SetNextItemWidth(full);
        if (ImGui::InputTextWithHint("##desc", "shown by the page's description text", db, sizeof db)) { t.desc = db; g_dirty = true; }
        PLabel("Description");
    }
    if (!SettingOf(w.bind)) {   // a live list instead of tiles
        static char lb[64]; static std::string lbFor = "\x01";
        if (lbFor != w.group) { snprintf(lb, sizeof lb, "%s", w.bind.compare(0, 5, "list:") == 0 ? w.bind.c_str() + 5 : ""); lbFor = w.group; }
        PIndent(); ImGui::SetNextItemWidth(full);
        if (ImGui::InputTextWithHint("##live", "key (empty: its own tiles)", lb, sizeof lb)) { w.bind = lb[0] ? std::string("list:") + lb : ""; GridFitTiles(w); g_dirty = true; }
        PTip("Tiles from another mod's live list instead: <key>.count items, each <key>.N (its text) and <key>.N.icon (its picture).");
        PLabel("Live list");
    }
    PIndent(); ImGui::SetNextItemWidth(full);
    if (ImGui::DragFloat("##stagger", &w.stagger, 1.f, 0.f, 1000.f, "%.0f ms")) { w.stagger = std::max(0.f, w.stagger); g_dirty = true; }
    PTip("Each tile's In clips start this much after the tile before (the rows coming in one after another).\nPieces with Focus / Unfocus / Selected / Press clips play them as their own tile is picked / accepted.");
    PLabel("Stagger");
    if (menuMove) {
        static char mv[512]; static std::string mvFor = "\x01";
        if (mvFor != w.group || !ImGui::IsAnyItemActive()) { snprintf(mv, sizeof mv, "%s", w.moveCmd.c_str()); mvFor = w.group; }
        PIndent(); ImGui::SetNextItemWidth(full);
        if (ImGui::InputTextWithHint("##onmove", "a game command (fe:...)", mv, sizeof mv)) { w.moveCmd = mv; g_dirty = true; }
        PTip("Run as the cursor moves ({tile}: the tile it moves to): the game's own list following it\n(fe:@mcRowControlArea.mcRowControl.setIndex({tile}) - its own sound plays, so REUI plays none).");
        PLabel("On move");
    }
}
static const char* kWMake[] = { "(not a widget)", "Grid (rows x columns)", "Carousel (scrolls left / right)", "List box (rows scroll up / down)" };
static const int kWMakeType[] = { W_NONE, W_GRID, W_CAROUSEL, W_LISTBOX };
// a group made a grid / carousel: its pieces are the first tile
static void MakeGridLike(Widget& w, int t) {
    w.type = t; w.bind.clear();
    if (t == W_CAROUSEL) { w.cols = std::max(1, w.cols); w.rows = 1; w.totalRows = std::max(w.cols, w.totalRows); }
    if (t == W_LISTBOX) { w.cols = 1; w.rows = std::max(2, w.rows); w.totalRows = 0; }   // (all its items, rows of them on screen)
    GridFromPieces(w); GridFitTiles(w); g_dirty = true;
}
static void WidgetPanel(Widget& w, Page* page) {
    static const char* kTypeShort[] = { "(not a widget)", "Grid", "Carousel", "List box" };
    int t = w.type == W_CAROUSEL ? 2 : w.type == W_LISTBOX ? 3 : 1;
    PIndent(); ImGui::SetNextItemWidth(PFull() - 11);
    if (ImGui::Combo("##wtype", &t, kTypeShort, 4) && kWMakeType[t] != w.type) {
        if (t == 0) { std::string g = w.group; MenuForget(g); g_dirty = true; return; }
        MakeGridLike(w, kWMakeType[t]);
    }
    PTip("Grid: rows x columns. Carousel: a row (or column) that scrolls, as the game's pause menu. List box: one column\nwhose rows scroll up / down, as the game's performance parts list. (not a widget): a plain group again.");
    PLabel("Type");
    GridPanel(w); (void)page;
}
// a new grid on the page: one cell's pieces (backing, text, selected frame, icon) + a scroller beside it
static void AddCarousel(Page& p);
static void AddGrid(Page& p) {
    std::string g; for (int i = 1; ; ++i) { g = p.group + "/Grid" + (i > 1 ? " " + std::to_string(i) : ""); if (!WidgetOf(g)) { bool used = false; for (auto& e : MenuElems()) if (InGroup(e.group, g)) used = true; if (!used) break; } }
    // the default: 1 column, 8 rows of 550 x 30 tiles 7.7 apart, centred (as menu_big's grid)
    Widget w; w.group = g; w.type = W_GRID; w.cols = 1; w.rows = 8; w.totalRows = 8; w.spX = 0; w.spY = 7.7f;
    w.refW = 550; w.refH = 30; w.gw = 550; w.gh = 8 * 30 + 7 * 7.7f; w.gx = -16 - w.gw / 2; w.gy = -w.gh / 2;
    GridFitTiles(w);   // (Button 1, 2, 3...)
    w.startAt = 1; GridOrigin(w);   // (its origin: its centre)
    float cx = w.gx + w.refW / 2, cy = w.gy + w.refH / 2;
    auto img = [&](const char* name, float x, float y, float ww, float hh, const char* tok, float a) {
        Elem e; e.type = E_IMAGE; e.name = name; e.group = g; e.anchor = 4; e.x = x; e.y = y; e.w = ww; e.h = hh; e.tex = "WHITE16X16"; e.texIdx = -2;
        e.colTok = tok; e.colTokA = a; MenuElems().push_back(e); return &MenuElems().back();
    };
    img("Cell", cx, cy, 517, 27.75f, "hud.shade", 0.55f);
    Elem* sel = img("Cell selected", cx, cy, 517, 27.75f, "hud.accent", 0.3f); sel->selOnly = true; sel->layer = 1;
    Elem* ic = img("Icon", cx, cy - 3.75f, 198, 13.5f, "", 1); ic->role = "icon"; ic->layer = 2; ic->tex.clear();
    Elem t; t.type = E_TEXT; t.name = "Item text"; t.group = g; t.anchor = 4; t.x = cx; t.y = cy + 5.25f; t.w = 0; t.align = 1; t.text = "{item}";
    t.role = "label"; t.layer = 3; t.colTok = "hud.text"; t.colTokA = 1;
    int fi = FindFont("conduitmditc_tt14i"); if (fi < 0 && !g_fonts.empty()) fi = 0;
    if (fi >= 0) { t.font = g_fonts[fi].name; t.fontIdx = fi; }
    MenuElems().push_back(t);
    Elem* tr = img("Scroller track", w.gx + w.gw + 10, w.gy + w.gh / 2, 4, w.gh, "hud.line", 0.3f); tr->role = "gtrack";
    Elem* tb = img("Scroller tab", w.gx + w.gw + 10, w.gy + 20, 8, 40, "hud.accent", 1); tb->role = "gtab"; tb->layer = 1;
    g_widgets.push_back(w);
    ResolveTokens(); g_dirty = true;
    g_selGroup = g; g_sel = -1;
    Log("ui editor: grid added as %s", g.c_str());
}
static void ElemKey(Elem& e, const std::string& k, const std::string& v);   // (a layout line: uied.cpp)
// a new carousel: the game's pause menu row (UI_pause.fng) - 126 x 62 slots 159 apart (3 on screen) about the middle at
// y -14.3, the selected one's pulsing glow (select / halo / inner, as the user's pause menu has them), 118 x 59 icons, white arrows (26 x 26, 150 / 255) at
// -250.3 / 259.1, and the scroller (562 x 8 backing at y -52, a 16 x 16 tab)
static void AddCarousel(Page& p) {
    std::string g; for (int i = 1; ; ++i) { g = p.group + "/Carousel" + (i > 1 ? " " + std::to_string(i) : ""); if (!WidgetOf(g)) { bool used = false; for (auto& e : MenuElems()) if (InGroup(e.group, g)) used = true; if (!used) break; } }
    Widget w; w.group = g; w.type = W_CAROUSEL; w.cols = 3; w.rows = 1; w.totalRows = 5; w.spX = 33; w.spY = 0;
    w.refW = 126; w.refH = 62; w.gw = 3 * 126 + 2 * 33; w.gh = 62; w.gx = 0.3f - w.gw / 2; w.gy = -14.3f - w.gh / 2;
    w.centred = true; w.wrap = false;
    GridFitTiles(w);
    w.startAt = 1; GridOrigin(w);
    float cx = w.gx + w.refW / 2, cy = w.gy + w.refH / 2;
    auto img = [&](const char* name, float x, float y, float ww, float hh, const char* tex, float a, int layer) {
        Elem e; e.type = E_IMAGE; e.name = name; e.group = g; e.anchor = 4; e.x = x; e.y = y; e.w = ww; e.h = hh; e.tex = tex; e.texIdx = -2;
        e.col[3] = a; e.layer = layer; MenuElems().push_back(e); return &MenuElems().back();
    };
    // the selected tile (the user's pause menu look, 2026-11-08): its backing and border, a halo outside and a glow inside,
    // all pulsing as the game's icon highlight does (833 ms: bright, down to 40 %, held, back up)
    auto shape = [&](const char* name, std::initializer_list<const char*> kv) {
        Elem e; e.type = E_SHAPE; e.name = name; e.group = g; e.anchor = 4; e.x = cx; e.y = cy; e.w = 125; e.h = 60; e.texIdx = -2;
        e.selOnly = true;
        for (const char* l : kv) { std::string t = l; size_t q = t.find('='); ElemKey(e, t.substr(0, q), t.substr(q + 1)); }
        MenuElems().push_back(e);
    };
    const char* kPulse = "keys=833;0 1 1 1;117 1 1 1;350 1 1 0.4;567 1 1 0.4;833 1 1 1";
    shape("select", {"color=0.8824 0.8824 0.8824 1", "shape=7 7 7 7 3", "fill=0.21547 0.21547 0.21547 0.828729", "filltoken=hud.shade 1",
                     "strokegrad=1 0 0;0 1 1 1 0@hud.accent;0.35 1 1 1 1@hud.accent;0.65 1 1 1 1@hud.accent;1 1 1 1 0@hud.accent",
                     "anim=3", kPulse, "colortoken=hud.line 1"});
    shape("select glow (halo)", {"color=1 1 1 1", "shape=7 7 7 7 3", "fill=0 0 0 0", "strokealign=2",
                                 "strokegrad=1 0 0;0 1 1 1 0@hud.accent;0.993333 1 1 1 0.45@hud.accent", "anim=3", kPulse});
    shape("select glow (inner)", {"color=1 1 1 1", "layer=1", "shape=7 7 7 7 0", "fill=1 1 1 1",
                                  "fillgrad=3 0 18.4;0 1 1 1 0@hud.accent;1 1 1 1 0.2@hud.accent", "anim=3", kPulse});
    Elem* ic = img("Icon", cx, cy, 118, 59, "", 1, 2); ic->role = "icon"; ic->tex.clear();
    float mid = w.gx + w.gw / 2;   // (the stock arrows sit 250.3 / 259.1 out from the middle)
    Elem* al = img("Arrow left", mid - 250.6f, -12.8f, 26, 26, "U2_MENU_ARROW_WHITE", 150 / 255.f, 4); al->role = "arrowL"; al->u0 = al->v0 = 1; al->u1 = al->v1 = 0;
    Elem* ar = img("Arrow right", mid + 258.8f, -12.8f, 26, 26, "U2_MENU_ARROW_WHITE", 150 / 255.f, 4); ar->role = "arrowR";
    Elem* tr = img("Scroller track", 3, -52, 562, 8, "U2_MENU_BOX_WHITE", 100 / 255.f, 1); tr->role = "gtrack";
    Elem* tb = img("Scroller tab", 3 - 281 + 8, -52.3f, 16, 16, "U2_SCROLLER_TAB", 150 / 255.f, 2); tb->role = "gtab";
    g_widgets.push_back(w);
    g_dirty = true;
    g_selGroup = g; g_sel = -1;
    Log("ui editor: carousel added as %s", g.c_str());
}
// A game menu the page stands in for (one page each; UniPad opens it when that screen comes up): the right-click menu's
// "replaces" dropdown
static void ReplacesCombo(Page& p) {
    static const char* kRep[] = { "nothing", "the pause menu", "the pause Options menu", "Yes / No confirm dialogs", "the World Map", "the race start dialog",
                                  "the race start dialog (multiplayer)", "the garage menu", "the garage's car select",
                                  "the garage's Change Parts menu", "Change Parts: Performance Parts", "Change Parts: Specialties",
                                  "Change Parts: Body Parts", "Body Parts: Rim Brands", "Performance Parts: upgrade menu",
                                  "Specialties: Neon", "Specialties: a specialty's parts", "the garage's World Map (race again)", "the front end's main menu", "the main menu's Career menu", "the Load / Save game list", "the memory card screen (loading / saving)", "the memory card screen's Create Profile (name entry)", "the main menu's Customize car select", "the main menu's Quick Race menu", "Quick Race: the track select", "Change Parts: the paint shop", "Change Parts: the Graphics Shop menu", "Graphics Shop: the vinyl layers", "Graphics Shop: the decal shop" };
    int cur = p.pauseMenu ? 1 : p.pauseOptions ? 2 : p.confirm ? 3 : p.worldMap ? 4 : p.raceDialog ? 5 : p.raceDialogMp ? 6 : p.garage ? 7 : p.carSelect ? 8 : p.parts ? 9 : p.perfParts ? 10 : p.specialties ? 11 : p.bodyParts ? 12 : p.rimBrands ? 13 : p.perfUpgrade ? 14 : p.neon ? 15 : p.iceParts ? 16 : p.careerMap ? 17 : p.mainMenu ? 18 : p.careerMenu ? 19 : p.loadList ? 20 : p.memCard ? 21 : p.createProfile ? 22 : p.qrCarSelect ? 23 : p.quickRace ? 24 : p.trackSelect ? 25 : p.paint ? 26 : p.paintMenu ? 27 : p.vinylLayer ? 28 : p.decalShop ? 29 : 0;
    ImGui::SetNextItemWidth(180);
    if (ImGui::BeginCombo("replaces", kRep[cur])) {
        for (int i = 0; i < 30; ++i) {
            std::string taken;   // (another page has it: picking it here moves it)
            for (auto& o : g_pages) if (&o != &p && ((i == 1 && o.pauseMenu) || (i == 2 && o.pauseOptions) || (i == 3 && o.confirm) || (i == 4 && o.worldMap) || (i == 5 && o.raceDialog) || (i == 6 && o.raceDialogMp) || (i == 7 && o.garage) || (i == 8 && o.carSelect) || (i == 9 && o.parts) || (i == 10 && o.perfParts) || (i == 11 && o.specialties) || (i == 12 && o.bodyParts) || (i == 13 && o.rimBrands) || (i == 14 && o.perfUpgrade) || (i == 15 && o.neon) || (i == 16 && o.iceParts) || (i == 17 && o.careerMap) || (i == 18 && o.mainMenu) || (i == 19 && o.careerMenu) || (i == 20 && o.loadList) || (i == 21 && o.memCard) || (i == 22 && o.createProfile) || (i == 23 && o.qrCarSelect) || (i == 24 && o.quickRace) || (i == 25 && o.trackSelect) || (i == 26 && o.paint) || (i == 27 && o.paintMenu) || (i == 28 && o.vinylLayer) || (i == 29 && o.decalShop))) taken = o.group;
            std::string lb = std::string(kRep[i]) + (taken.empty() ? "" : "  (now " + taken + ")");
            if (ImGui::Selectable(lb.c_str(), i == cur) && i != cur) {
                p.pauseMenu = i == 1; p.pauseOptions = i == 2; p.confirm = i == 3; p.worldMap = i == 4; p.raceDialog = i == 5; p.raceDialogMp = i == 6; p.garage = i == 7; p.carSelect = i == 8; p.parts = i == 9; p.perfParts = i == 10; p.specialties = i == 11; p.bodyParts = i == 12; p.rimBrands = i == 13; p.perfUpgrade = i == 14; p.neon = i == 15; p.iceParts = i == 16; p.careerMap = i == 17; p.mainMenu = i == 18; p.careerMenu = i == 19; p.loadList = i == 20; p.memCard = i == 21; p.createProfile = i == 22; p.qrCarSelect = i == 23; p.quickRace = i == 24; p.trackSelect = i == 25; p.paint = i == 26; p.paintMenu = i == 27; p.vinylLayer = i == 28; p.decalShop = i == 29;
                for (auto& o : g_pages) if (&o != &p) { if (i == 12) o.bodyParts = false; if (i == 13) o.rimBrands = false; if (i == 14) o.perfUpgrade = false; if (i == 15) o.neon = false; if (i == 16) o.iceParts = false; if (i == 17) o.careerMap = false; if (i == 18) o.mainMenu = false; if (i == 19) o.careerMenu = false; if (i == 20) o.loadList = false; if (i == 21) o.memCard = false; if (i == 22) o.createProfile = false; if (i == 23) o.qrCarSelect = false; if (i == 24) o.quickRace = false; if (i == 25) o.trackSelect = false; if (i == 26) o.paint = false; if (i == 27) o.paintMenu = false; if (i == 28) o.vinylLayer = false; if (i == 29) o.decalShop = false; if (i == 9) o.parts = false; if (i == 10) o.perfParts = false; if (i == 11) o.specialties = false; if (i == 1) o.pauseMenu = false; if (i == 2) o.pauseOptions = false; if (i == 3) o.confirm = false; if (i == 4) o.worldMap = false; if (i == 5) o.raceDialog = false; if (i == 6) o.raceDialogMp = false; if (i == 7) o.garage = false; if (i == 8) o.carSelect = false; }
                g_dirty = true;
            }
            if (ImGui::IsItemHovered()) ImGui::SetTooltip(i == 1 ? "Opens instead of the game's pause menu (Start / Esc in the world; needs UniPad). Back closes it and\nresumes; give tiles the \"Pause: ...\" actions (Resume, Restart race, Jump to Garage, Options, Quit,\nFree Cam...) under changes."
                                                   : i == 2 ? "Opens instead of the pause menu's Options screen (its Options item; needs UniPad). Back goes back to the\npause menu; give tiles the \"Pause Options: ...\" actions (Audio, Display, Gameplay, Player) - they open the\ngame's settings panels - or open a page (UniPad Options)."
                                                   : i == 3 ? "Opens instead of the game's Yes / No dialogs (Jump to Garage?, Quit?, Restart race?...; needs UniPad).\n{dialog.text} in a text shows its question; give tiles the \"Dialog: ...\" actions (Yes, No). Back answers\nas the dialog's own Back would (No when it has none)."
                                                   : i == 4 ? "Opens instead of the game's World Map (needs UniPad, which drives the game's own map with your buttons:\nup / down its list, left / right that type's places, X show / hide the type, LT / RT the view, A the GPS).\nAn image element with \"world map\" ticked draws the map; a grid with the live list map.legend is the list\n({map.view} names the view)."
                                                   : i == 5 ? "Opens instead of the race start dialog (driving into a race's start: Accept / Decline; needs UniPad).\nGive tiles the \"Race: Accept\" / \"Race: Decline\" actions (Back declines). The game's own texts:\n{race.from} {race.subject} {race.type} {race.distance} {race.purse} {race.message}; an image with the\ntexture {race.map} shows the race's route map."
                                                   : i == 6 ? "The race start dialog's page while you're in a multiplayer session (needs UniPad and NFSU2 Multiplayer;\nout of a session the race start dialog's own page shows). Tiles: \"Race: COOP (everyone)\" starts it for every player with\nyour race settings (you run the AI racers), \"Race: Accept\" is SOLO (just you), \"Race: Decline\". Race settings rows:\nrace.ai / race.traffic / race.aicount / race.difficulty / race.rubberband / race.collision."
                                                   : i == 7 ? "Opens instead of the garage menu (\"The Garage\" in your safehouse; needs UniPad). Give tiles the\n\"Garage: ...\" actions (Return to Explore Mode, World Map, Car Select, Change Parts, Performance Tuning,\nView Rewards, Save, Back to Main Menu); Back asks to return to explore mode, as the game's own Back does.\nThe game's icons: textures #A230CD88 (explore) #22F2CEAB (map) #A964095B (car select) #511F9D75 (parts)\n#7A9B397A (tuning) #49D2E3DE (rewards) #8ADA6FD4 (save) #FC39853F (main menu); {cash} your bank."
                                                   : i == 20 ? "Shown over the Load / Save game list (Career > Load: the saved profiles; needs UniPad). The game keeps the controls\nand scrolls its eight rows: list:mc.rows (the rows with a save, as the game shows them; .data its second text), mc.up /\nmc.down the game's arrows (more saves that way), {mc.title} its title."
                                                   : i == 19 ? "Opens instead of the main menu's Career menu (Resume Career / New Career / Load...; needs UniPad): its items\nas the game lists them - gm.items (a carousel / grid; .locked a padlock). A pick does the game's; Back is the game's Back."
                                                   : i == 18 ? "Opens instead of the front end's main menu (Career, Quick Race, Online, Customize, Options...; needs UniPad):\nits items as the game lists them - gm.items (a carousel / grid; .locked a padlock). A pick does the game's;\nBack is the game's Back."
                                                   : i == 17 ? "Shown over the garage's World Map (the career's won events, by stage, to race again; needs UniPad). The game keeps\nthe controls (left / right the stage, up / down the events, select races one). {cm.stage} the stage; list:cm.events its\nlist (the stage's overview, then the events; .overview); cm.left / cm.right / cm.up / cm.down where it can go; cm.event\n1 on an event; {cm.map} the map's texture; {fe.4D2F5C61}.. / {fe.23EAE8B9}.. the info labels / values (five)."
                                                   : i == 15 ? "Opens instead of Specialties' Neon menu (Underglow, Engine, Trunk neon...; needs UniPad): its items as the\ngame lists them (gm.items: a carousel / grid; .locked a padlock). A pick opens that neon's parts; Back goes\nback to Specialties."
                                                   : i == 28 ? "Shown over the Graphics Shop's Vinyls menu (UI_ChooseVinylLayer: the 4 vinyl layers; needs UniPad). The game\nkeeps the controls - left / right the layer, LT / RT move it (Reorder Layers), select picks it, back - so the page\nonly shows: gm.items the layers as the game has them (a carousel / grid: list:gm.items, the current one the game's;\n.icon the layer's picture). Texts {fe.42ADB44C} the header, {fe.5E7B09C9} the layer's title, {fe.D999B6E7} Reorder\nLayers, {fe.2F5E7DA3} the total cost."
                                                   : i == 29 ? "Shown over the Graphics Shop's Decals menu (UI_DecalMain: the decal locations, then a location's slots - the\nsame screen; needs UniPad). The game keeps the controls (left / right also turn the camera; select, back, Help and\nits dialogs are its own), so the page only shows: gm.items what it lists now (a carousel / grid: list:gm.items, the\ncurrent one the game's). While the decals overlay (the decals of a slot) is up the page steps aside. Texts\n{fe.42ADB44C} the header, {fe.5E7B09C9} the item's title, {fe.2F5E7DA3} the total cost."
                                                   : i == 27 ? "Opens instead of the Graphics Shop menu (UI_ChoosePaintCategory: Paint, Vinyls...; from Change Parts or\nCustomize; needs UniPad): its items as the game lists them (gm.items: a carousel / grid; .locked a padlock). A pick\nopens that one (Paint: the paint shop); Back goes back to Change Parts. Its header {fe.42ADB44C} (in the game's language)."
                                                   : i == 16 ? "Shown over a specialty's parts (Window Tint, Hydraulics, Split Hoods, Doors..., and a neon's; needs UniPad).\nThe game keeps the controls. gm.parts: its parts (count / sel / N, .locked); gm.items: the menu under it\n(Specialties' or Neon's: gm.items.focus 0, no cursor on it)."
                                                   : i == 14 ? "Shown over a performance category's upgrade menu (Engine, Turbo...: Choose Individual Parts / Return To Stock and\nits parts list; needs UniPad). The game keeps the controls. gm.items: its two choices (a carousel follows the\ngame's); gm.upgrade: its parts (a list box: <N> the name, .value Installed / Owned / the price, .on installed),\ngm.upgrade.shown 1 while the list is up (not on Return To Stock), {gm.upgrade.title} the category."
                                                   : i == 26 ? "Shown over the paint shop (Paint, from Change Parts or Customize; needs UniPad). The game keeps the controls -\nat its categories left / right / select / back, at a category's swatches the d-pad, LT / RT the paint type, select\ninstalls - so the page only shows. Live values: gm.items the categories (a carousel / grid: list:gm.items), list:paint.swatch\nthe swatches (20 a row; a piece with the role \"icon\" takes the swatch's colour - a shape's fill too), {paint.on} set at the\nswatches, {paint.types} when LT / RT change the type; texts {fe.EF653AFF} the paint type, {fe.0013C45E} the price,\n{fe.5E7B09C9} the category, {fe.2F5E7DA3} the total cost."
                                                   : i == 13 ? "Opens instead of Body Parts' rim brand menu (Rims, from the garage; needs UniPad): the brands as the\ngame lists them. A carousel / grid with the live list gm.items shows them (their logos, names); its pick\nopens that brand's rims. Back goes back to the Body Parts categories."
                                                   : i == 12 ? "Shown over Change Parts' Body Parts browser while it shows its categories (Front Bumpers, Rear Bumpers... Wide Body\nKits; from the garage; needs UniPad). The game keeps the controls - left / right the category, select opens its\nparts (the game's own screen then), back leaves - so the page only shows: give a carousel the live list gm.items\n(the categories, their pictures and names) and it follows the game's current one."
                                                   : i == 10 || i == 11 ? (i == 10 ? "Opens instead of Change Parts' Performance Parts menu (from the garage; needs UniPad): Engine, ECU, Transmission,\nSuspension, Nitrous Oxide, Tires, Brakes, Weight Reduction, Turbo. Give a grid / carousel the live list gm.items -\nthe menu's items as the game has them (their pictures, names; a locked one \"off\") - and picking one picks it\nin the game, which opens its parts. Back goes back to Change Parts. The car stays on its pedestal behind."
                                                                                     : "Opens instead of Change Parts' Specialties menu (from the garage; needs UniPad): the car's specialties\n(trunk audio, neon, window tint, lights, hydraulics, spinners, doors...). Give a grid / carousel the live list\ngm.items - the menu's items as the game has them - and picking one picks it in the game. Back goes back to\nChange Parts. The car stays on its pedestal behind.")
                                                   : i == 9 ? "Opens instead of the garage's Change Parts menu (needs UniPad; the shops' menus stay the game's own).\nGive tiles the \"Change Parts: ...\" actions (Body Parts, Performance Parts, Interiors / Car Specialties - the garage's\nthree; Paint / Vinyls and Performance Tuning are the shops'); Back goes back to the garage. A pick opens the game's own\nmenu for that category. The game's icons: textures #B802F10E (body) #C56D3032 (performance) #3F40E75F\n(specialties) #DC99AAFE (paint) #7A9B397A (tuning). The car stays on its pedestal behind (the right stick turns it)."
                                                   : i == 8 ? "Shown over the garage's Car Select (needs UniPad). The game keeps the controls - left / right change the car,\nselect picks it, back leaves - so the page only shows. Live values: {car.accel} {car.topspeed} {car.handling}\n(0-100: a shape's \"value drives: fill left to right\" from 0 to 100, its handle \"move across\"), {fe.6D221AA2} the slot\n(\"Slot 001\"), {fe.BA5709C8} open / locked, {fe.2F5E7DA3} the trade-in cost; textures fe:B05DD708 (the car's name\nbadge) and fe:3E01AD1D (its maker's logo)."
                                                   : "Opened only by tiles / the menu key.");
        }
        ImGui::EndCombo();
    }
}
static void AddListBox(Page& p) {   // a grid made a list box: one column whose rows scroll
    AddGrid(p);
    if (Widget* w = WidgetOf(g_selGroup)) MakeGridLike(*w, W_LISTBOX);
}
static void PagePanel(Page& p) {
    PIndent();
    if (ImGui::Checkbox("menu key opens this", &p.start)) { if (p.start) for (auto& o : g_pages) if (&o != &p) o.start = false; g_dirty = true; }
    PTip("The menu key (UniPad's, or F7) opens this menu. One menu at a time.");
    {   // the selected tile's label / value colour: on / off, its colour (a token, or its own)
        ImGui::PushID("selcol");
        PIndent();
        if (ImGui::Checkbox("##usesel", &p.useSel)) g_dirty = true;
        PTip("The selected tile's label and value take this colour (off: they keep their own).");
        ImGui::SameLine(0, 4);
        ColorToken* t = p.selTok.empty() ? nullptr : TokenOf(p.selTok);
        ImGui::BeginDisabled(!p.useSel);
        if (ImGui::ColorEdit4("##c", t ? t->col : p.selCol, ImGuiColorEditFlags_AlphaBar | ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_NoLabel)) { g_dirty = true; ResolveTokens(); }
        const float fh = ImGui::GetFrameHeight(), opW = 52.f, cw = ImGui::GetItemRectSize().x;
        ImGui::SameLine(0, 4); ImGui::SetNextItemWidth(PFull() - 11 - cw - 4 - fh - 4 - opW - 4);
        if (ImGui::BeginCombo("##tok", p.selTok.empty() ? "own colour" : p.selTok.c_str())) {
            if (ImGui::Selectable("own colour", p.selTok.empty()) && !p.selTok.empty()) { if (t) memcpy(p.selCol, t->col, sizeof p.selCol); p.selTok.clear(); g_dirty = true; }
            for (auto& o : g_tokens) {
                TokenSwatch(o, ImGui::GetTextLineHeight()); ImGui::SameLine();
                if (ImGui::Selectable(o.name.c_str(), p.selTok == o.name)) { p.selTok = o.name; p.selTokA = 1; g_dirty = true; }
            }
            ImGui::EndCombo();
        }
        ImGui::SameLine(0, 4); ImGui::SetNextItemWidth(opW);
        if (t) { float pc = p.selTokA * 100; if (ImGui::DragFloat("##op", &pc, 0.5f, 0.f, 400.f, "%.0f%%")) { p.selTokA = std::max(0.f, pc / 100); g_dirty = true; } }
        else { float pc = p.selCol[3] * 100; if (ImGui::DragFloat("##op", &pc, 0.5f, 0.f, 100.f, "%.0f%%")) { p.selCol[3] = Clamp01f(pc / 100); g_dirty = true; } }
        ImGui::EndDisabled();
        PLabel("Selected tile colour");
        ImGui::PopID();
    }
    auto rows = PageRows(p);
    int grids = 0, cars = 0, lists = 0; for (auto& r : rows) { grids += r.w->type == W_GRID; cars += r.w->type == W_CAROUSEL; lists += r.w->type == W_LISTBOX; }
    PIndent(); ImGui::TextDisabled("%d grid%s, %d carousel%s, %d list box%s", grids, grids == 1 ? "" : "s", cars, cars == 1 ? "" : "s", lists, lists == 1 ? "" : "es");
    PIndent();
    if (ImGui::Button("Add grid")) AddGrid(p);
    PTip("A grid of tiles, 1 column x 8 rows (a backing, the tile's text, a selected-tile frame, its own scroller),\nnamed Button 1, 2, 3... Its pieces are the first tile: change them and every tile follows.");
    ImGui::SameLine(0, 4); if (ImGui::Button("Add carousel")) AddCarousel(p);
    PTip("A row of icon tiles scrolling left / right, laid out as the game's pause menu: 3 on screen, the\nselected one in the middle with its frame, arrows at the ends, a scroller above. Its pieces are the first slot.");
    ImGui::SameLine(0, 4); if (ImGui::Button("Add list box")) AddListBox(p);
    PTip("One column of rows scrolling up / down (the game's performance parts list): a grid's pieces, its rows\nshown 8 at a time. Give it a live list for the game's own rows.");
    ImGui::SameLine(0, 4);
    if (ImGui::Button(g_menu.open ? "Close the menu" : "Try it")) { if (g_menu.open) MenuClose(); else MenuOpen(p.group); }
    PTip("Opens this page as the real menu: pad / arrow keys, Enter, Esc.");
    if (ImGui::Checkbox("frame", &p.framed)) g_dirty = true;
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("Laid out in its own box and drawn moved / scaled into another (the phone's mini, large and\ncompact spots). Boxes: centre x, y and width, height in layout units from the screen centre.");
    if (p.framed) {
        ImGui::SameLine(); if (ImGui::Checkbox("clip to it", &p.frameClip)) g_dirty = true;
        ImGui::SetNextItemWidth(260); if (ImGui::DragFloat4("laid out in", p.frame, 0.5f)) g_dirty = true;
        ImGui::SetNextItemWidth(260); if (ImGui::DragFloat4("drawn in", p.frameTo, 0.5f)) g_dirty = true;
        static char tb[96]; static const Page* tbFor = nullptr;
        if (tbFor != &p) { snprintf(tb, sizeof tb, "%s", p.frameTok.c_str()); tbFor = &p; }
        ImGui::SetNextItemWidth(160); if (ImGui::InputTextWithHint("box from a value", "e.g. phone.box", tb, sizeof tb)) { p.frameTok = tb; g_dirty = true; }
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("A value (\"cx cy w h\") that, when a mod gives it, overrides \"drawn in\" - the multiplayer mod moves\nthe phone between its mini, large and compact spots this way.");
    }
}
// A menu's shared pieces (its right-click menu): tick the groups shown over it and its sub menus. The "Shared" menu's
// groups first (where shared pieces live), any other group under "Other groups".
static void SharedMenu(Page& p) {
    auto use = PageShared(p.group);
    int n = 0; for (auto& u : use) ++n;
    std::string label = "Shared pieces" + (n ? " (" + std::to_string(n) + " on)" : std::string()) + "##sharedpieces";
    if (!ImGui::BeginMenu(label.c_str())) {
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("Groups shown over this menu and all of its sub menus (the glyph bar, the performance bar...).\nThey aren't drawn as part of the page they live in - only on the menus that show them.");
        return;
    }
    std::set<std::string> cands;   // any menu group that isn't a menu page or a grid
    for (auto& e : MenuElems())
        for (std::string x = e.group; !x.empty(); x = GroupParent(x)) {
            if (PageOf(x) || cands.count(x)) continue;
            Widget* w = WidgetFor(x); if (w && GridLike(*w)) continue;
            cands.insert(x);
        }
    auto item = [&](const std::string& g, const char* shown) {
        std::string from; for (auto& u : use) if (u.group == g) from = u.from;
        bool mine = std::find(p.shared.begin(), p.shared.end(), g) != p.shared.end();
        if (!from.empty() && !mine) {   // (switched on by a parent menu)
            ImGui::MenuItem((std::string(shown) + "  (from " + GroupLeaf(from) + ")").c_str(), nullptr, true, false);
            return;
        }
        if (ImGui::MenuItem(shown, nullptr, mine)) {
            if (mine) p.shared.erase(std::remove(p.shared.begin(), p.shared.end(), g), p.shared.end()); else p.shared.push_back(g);
            g_dirty = true; Log("ui editor: menu %s %s %s (and its sub menus)", p.group.c_str(), mine ? "no longer shows" : "shows", g.c_str());
        }
    };
    int sharedN = 0;
    for (auto& g : cands) if (GroupParent(g) == "Shared") { item(g, GroupLeaf(g).c_str()); ++sharedN; }   // (the Shared menu's own)
    if (!sharedN) ImGui::TextDisabled("(no groups in a \"Shared\" menu yet)");
    ImGui::Separator();
    if (ImGui::BeginMenu("Other groups")) {
        int k = 0;
        for (auto& g : cands) if (GroupParent(g) != "Shared") { item(g, g.c_str()); ++k; }
        if (!k) ImGui::TextDisabled("(none)");
        ImGui::EndMenu();
    }
    ImGui::EndMenu();
}
// A menu's colour swaps out of the world (its right-click menu): in the garage / front end, elements using the "from"
// token take the "to" one's colour - on this menu and its sub menus (and the shared pieces drawn over them)
// the menu's header text, in its right-click menu
static void TitleBox(Page& p) {
    static char tb[96]; static std::string tbFor;
    if (tbFor != p.group || ImGui::IsWindowAppearing()) { snprintf(tb, sizeof tb, "%s", p.title.c_str()); tbFor = p.group; }
    ImGui::SetNextItemWidth(180);
    if (ImGui::InputTextWithHint("header text##menutitle", "(none: headers keep their own)", tb, sizeof tb)) { p.title = tb; g_dirty = true; }
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("The menu's title: texts with the role \"page: header text\" show it (on this menu, and in the shared pieces over it),\nand {page.title} in any text. Empty: header pieces show their own text.");
}
// the menu's button prompts, in its right-click menu (the glyph bar's)
static void PromptsMenu(Page& p) {
    const Page* from = PromptPage(p.group);
    std::string label = "Button prompts" + (p.prompts.empty() ? (from && from != &p ? " (" + from->group + "'s)" : std::string(" (none)"))
                                                              : " (" + std::to_string(p.prompts.size()) + ")") + "##prompts";
    if (!ImGui::BeginMenu(label.c_str())) {
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("The buttons this menu offers, for the glyph bar: {page.prompt.N} (its label), {page.prompt.N.icon} (the button's icon,\nas an image's texture), {page.prompt.count}; or a grid with the live list page.prompt. Shown only while page.prompt.N:\nthe pieces of a prompt this menu hasn't. None here: its parent menu's. Shared pieces show the menu on screen's.");
        return;
    }
    if (p.prompts.empty() && from && from != &p) ImGui::TextDisabled("now: %s's (add one to give this menu its own)", from->group.c_str());
    int del = -1, up = -1;
    for (int i = 0; i < (int)p.prompts.size(); ++i) {
        auto& pr = p.prompts[i];
        ImGui::PushID(i);
        ImGui::Text("%d", i + 1); ImGui::SameLine();
        ImGui::SetNextItemWidth(110);
        if (ImGui::BeginCombo("##btn", pr.first.c_str())) {
            for (auto& k : iconKeys) if (ImGui::Selectable(k.c_str(), k == pr.first)) { pr.first = k; g_dirty = true; }
            ImGui::EndCombo();
        }
        ImGui::SameLine();
        char lb[64]; snprintf(lb, sizeof lb, "%s", pr.second.c_str());
        ImGui::SetNextItemWidth(130);
        if (ImGui::InputText("##lbl", lb, sizeof lb)) { pr.second = lb; g_dirty = true; }
        ImGui::SameLine(); if (ImGui::SmallButton("^") && i > 0) up = i;
        ImGui::SameLine(); if (ImGui::SmallButton("x")) del = i;
        ImGui::PopID();
    }
    if (up > 0) { std::swap(p.prompts[up], p.prompts[up - 1]); g_dirty = true; }
    if (del >= 0) { p.prompts.erase(p.prompts.begin() + del); g_dirty = true; }
    if (ImGui::MenuItem("Add a prompt", nullptr, false, true)) {
        if (p.prompts.empty() && from && from != &p) p.prompts = from->prompts;   // (starting from what it showed)
        else p.prompts.push_back({iconKeys.empty() ? std::string("South") : iconKeys[0], "Select"});
        g_dirty = true;
    }
    if (!p.prompts.empty() && ImGui::MenuItem("Clear (use its parent menu's)")) { p.prompts.clear(); g_dirty = true; }
    ImGui::EndMenu();
}
static void SwapsMenu(Page& p) {
    auto all = PageSwaps(p.group);
    std::string label = "Out of the world (garage)" + (all.empty() ? std::string() : " (" + std::to_string(all.size()) + " swap" + (all.size() > 1 ? "s" : "") + ")") + "##feswaps";
    if (!ImGui::BeginMenu(label.c_str())) {
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("Colour tokens swapped while you're out of the world (the garage, car select, the main menu):\nelements using the first take the second's colour - on this menu and all of its sub menus, and the\nshared pieces over them. In the world (driving, paused, races) they keep their own.");
        return;
    }
    for (auto& s : all) {
        bool mine = false; for (auto& o : p.feSwaps) mine |= o.first == s.first && o.second == s.second;
        std::string t = s.first + "  ->  " + s.second;
        if (!mine) { ImGui::MenuItem((t + "  (from its parent menu)").c_str(), nullptr, false, false); continue; }
        if (ImGui::MenuItem((t + "##sw" + s.first).c_str(), "remove")) {
            p.feSwaps.erase(std::remove_if(p.feSwaps.begin(), p.feSwaps.end(), [&](const std::pair<std::string, std::string>& o) { return o.first == s.first; }), p.feSwaps.end());
            g_dirty = true; break;
        }
    }
    if (!all.empty()) ImGui::Separator();
    static int from = 0, to = 0;
    if (g_tokens.empty()) TokenBuiltIns();
    std::vector<const char*> names; for (auto& t : g_tokens) names.push_back(t.name.c_str());
    for (auto& t : g_gradTokens) names.push_back(t.name.c_str());
    if (!names.empty()) {
        from = std::max(0, std::min((int)names.size() - 1, from)); to = std::max(0, std::min((int)names.size() - 1, to));
        ImGui::SetNextItemWidth(140); ImGui::Combo("##swfrom", &from, names.data(), (int)names.size());
        ImGui::SameLine(); ImGui::TextUnformatted("->"); ImGui::SameLine();
        ImGui::SetNextItemWidth(140); ImGui::Combo("##swto", &to, names.data(), (int)names.size());
        ImGui::SameLine();
        if (ImGui::Button("Add") && from != to) {
            std::string f = names[from], t = names[to];
            p.feSwaps.erase(std::remove_if(p.feSwaps.begin(), p.feSwaps.end(), [&](const std::pair<std::string, std::string>& o) { return o.first == f; }), p.feSwaps.end());
            p.feSwaps.push_back({f, t}); g_dirty = true;
            Log("ui editor: menu %s, out of the world: %s -> %s", p.group.c_str(), f.c_str(), t.c_str());
        }
    }
    ImGui::EndMenu();
}
// The menu bar (Menus workspace, under Add image ... Undo): a button per custom menu and "+" to make another ("Add Menu +"
// when there are none). Picking one edits it alone (picking it again shows everything); under the buttons: its name,
// its page settings and Delete. Older pages - groups ticked "menu page" - aren't in it (deprecated, left as they are).
// Sub menus: custom menus inside another ("Pause 1/Unipad Options"), any depth, two rows shown at a time - the first
// row is the menus at one level (the top, or inside g_menuRoot), the second the picked one's sub menus (+ makes one
// there). Picking a sub menu moves down a level (its row becomes the first); "<" at the end of the first row goes back
// up. Right-click a menu: move it into another menu, or back to the top level.
static std::string g_menuRoot;   // the menu whose sub menus are the first row ("" = the top level)
static std::vector<std::string> SubMenus(const std::string& leader) {
    std::vector<std::string> v;
    for (auto& p : g_pages) if (p.dedicated && ParentMenu(p.group) == leader) v.push_back(p.group);
    return v;
}
static void MenuBar() {
    if (!MenuWs()) return;
    // all of them: on / off, and their fades
    if (ImGui::Checkbox("custom menus replace the game's", &customMenus)) g_dirty = true;
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("Off: no menu stands in for the game's own (the pause menu, its Options, the Yes / No dialogs, the World\nMap) - the game's show again. The menu key's page still opens. Saved with the layout.");
    ImGui::SameLine(); ImGui::SetNextItemWidth(120);
    if (ImGui::SliderFloat("fade", &menuFade, 0.f, 1.f, menuFade > 0 ? "%.2f s" : "off")) { menuFade = std::max(0.f, std::min(1.f, menuFade)); g_dirty = true; }
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("Menus fade in as they open, out as they close, and cross-fade between pages (seconds; 0 = off).");
    auto pick = [](const std::string& g) { g_menuEd = g; g_sel = -1; g_selGroup.clear(); ClearMulti(); };
    auto newMenu = [&](const std::string& in) {   // in: the menu it goes in ("" = the top level)
        std::string g;
        for (int i = 1; ; ++i) {
            g = (in.empty() ? "" : in + "/") + "Menu " + std::to_string(i);
            bool used = PageOf(g) != nullptr; for (auto& e : MenuElems()) if (InGroup(e.group, g)) used = true;
            if (!used) break;
        }
        Page np; np.group = g; np.dedicated = true; np.start = g_pages.empty(); g_pages.push_back(np);
        pick(g); g_dirty = true;
        if (!in.empty()) g_menuRoot = in;   // (a sub menu: its leader's row on top, it in the second)
        Log("ui editor: custom menu %s made", g.c_str());
    };
    // move menu g into menu `into` ("" = the top level): its pieces, rows, links and sub menus go with it
    auto moveMenu = [&](const std::string& g, const std::string& into) {
        std::string to = (into.empty() ? "" : into + "/") + GroupLeaf(g);
        bool used = PageOf(to) != nullptr; for (auto& e : MenuElems()) if (InGroup(e.group, to)) used = true;
        if (used || InGroup(into, g)) { Log("ui editor: can't move %s there (%s)", g.c_str(), used ? "something there is already called that" : "it's inside it"); return; }
        RebaseGroup(g, to);
        g_menuEd = to; g_menuRoot = ParentMenu(ParentMenu(to)); g_sel = -1; g_selGroup.clear(); ClearMulti();
        Log("ui editor: menu %s moved to %s", g.c_str(), to.c_str());
    };
    // rename menu g (it stays where it is); false: the name's taken / empty
    auto renameMenu = [&](const std::string& g, const char* name) {
        std::string par = GroupParent(g), leaf = CleanGroup(RowName(name));
        std::string to = leaf.empty() ? std::string() : (par.empty() ? "" : par + "/") + leaf;
        if (to == g) return true;
        bool used = to.empty() || PageOf(to) != nullptr; for (auto& e : MenuElems()) if (InGroup(e.group, to)) used = true;
        if (used) { Log("ui editor: a menu or group is already called that"); return false; }
        RebaseGroup(g, to); g_dirty = true;
        if (InGroup(g_menuEd, g)) g_menuEd = CleanGroup(to + g_menuEd.substr(g.size()));
        if (InGroup(g_menuRoot, g)) g_menuRoot = CleanGroup(to + g_menuRoot.substr(g.size()));
        return true;
    };
    auto deleteMenu = [&](const std::string& g) {   // with everything in it (its sub menus too)
        MenuElems().erase(std::remove_if(MenuElems().begin(), MenuElems().end(), [&](const Elem& e) { return InGroup(e.group, g); }), MenuElems().end());
        std::string up = ParentMenu(g);
        MenuForget(g); g_dirty = true;
        if (InGroup(g_menuEd, g)) { g_menuEd.clear(); g_sel = -1; g_selGroup.clear(); ClearMulti(); }
        if (InGroup(g_menuRoot, g)) g_menuRoot = up;
        Log("ui editor: menu %s deleted", g.c_str());
    };
    MenuEdOff("");   // (forgets a menu that went away)
    if (!g_menuRoot.empty() && (!PageOf(g_menuRoot) || (!g_menuEd.empty() && !InGroup(g_menuEd, g_menuRoot)))) g_menuRoot.clear();
    bool any = false; for (auto& p : g_pages) any |= p.dedicated;
    if (!any) {
        if (ImGui::Button("Add Menu +")) newMenu("");
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("A new custom menu: its own page, edited on its own. Add images / text / shapes / grids to it.");
        return;
    }
    // a menu's button: picked = lit; right-click = move it
    bool moved = false;
    auto button = [&](const std::string& g, bool on, int row, const std::function<void()>& click) {
        if (on) ImGui::PushStyleColor(ImGuiCol_Button, ImGui::GetStyleColorVec4(ImGuiCol_ButtonActive));
        std::string subs = SubMenus(g).empty() ? "" : " >";
        bool hit = ImGui::Button((GroupLeaf(g) + subs + "##menu" + std::to_string(row) + g).c_str());
        if (on) ImGui::PopStyleColor();
        // drag it onto another menu of the same row: it goes there (the order the buttons - and the menus' list - keep)
        if (ImGui::BeginDragDropSource()) {
            ImGui::SetDragDropPayload("UIED_MENU", g.c_str(), g.size() + 1);
            ImGui::Text("%s", GroupLeaf(g).c_str());
            ImGui::EndDragDropSource();
        }
        if (ImGui::BeginDragDropTarget()) {
            if (const ImGuiPayload* pl = ImGui::AcceptDragDropPayload("UIED_MENU")) {
                std::string from = (const char*)pl->Data;
                auto at = [&](const std::string& name) { for (size_t k = 0; k < g_pages.size(); ++k) if (g_pages[k].group == name) return (int)k; return -1; };
                int ia = at(from), ib = at(g);
                if (from != g && ia >= 0 && ib >= 0 && ParentMenu(from) == ParentMenu(g)) {
                    Page moving = g_pages[ia];
                    g_pages.erase(g_pages.begin() + ia);
                    ib = at(g);
                    g_pages.insert(g_pages.begin() + (ia <= ib ? ib + 1 : ib), moving);   // (dragged right: after it; left: before it)
                    g_dirty = true; moved = true;
                    Log("ui editor: menu %s moved next to %s", from.c_str(), g.c_str());
                }
            }
            ImGui::EndDragDropTarget();
        }
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s\n%s\nDrag it onto another menu in its row to reorder.\nRight-click: rename, what it replaces (the pause menu / its Options), move into another menu / to the top level, delete.", g.c_str(),
            on ? "Editing this menu alone. Click again to stop." : "Edit this menu (alone on screen and in the list).");
        if (ImGui::BeginPopupContextItem(("##menuctx" + std::to_string(row) + g).c_str())) {
            // name (Enter or leaving the box renames it)
            static char nb[64]; static std::string nbFor;
            if (nbFor != g || ImGui::IsWindowAppearing()) { snprintf(nb, sizeof nb, "%s", GroupLeaf(g).c_str()); nbFor = g; }
            if (ImGui::IsWindowAppearing()) ImGui::SetKeyboardFocusHere();
            ImGui::SetNextItemWidth(180);
            bool enter = ImGui::InputText("name##menuname", nb, sizeof nb, ImGuiInputTextFlags_EnterReturnsTrue | ImGuiInputTextFlags_AutoSelectAll);
            if (enter || ImGui::IsItemDeactivatedAfterEdit()) {
                if (renameMenu(g, nb)) { moved = true; if (enter) ImGui::CloseCurrentPopup(); }
                else snprintf(nb, sizeof nb, "%s", GroupLeaf(g).c_str());
            }
            if (!ParentMenu(g).empty()) ImGui::TextDisabled("in %s", ParentMenu(g).c_str());
            if (!moved) if (Page* pg = PageOf(g)) ReplacesCombo(*pg);
            if (!moved && !standInKeys.empty()) if (Page* pg = PageOf(g)) {   // a game screen it opens in place of (the host's)
                ImGui::SetNextItemWidth(180);
                if (ImGui::BeginCombo("stands in for", pg->standIn.empty() ? "nothing" : pg->standIn.c_str(), ImGuiComboFlags_HeightLarge)) {
                    if (ImGui::Selectable("nothing", pg->standIn.empty())) { pg->standIn.clear(); g_dirty = true; }
                    for (auto& k : standInKeys) {
                        std::string taken; for (auto& o : g_pages) if (&o != pg && o.standIn == k) taken = o.group;
                        if (ImGui::Selectable((k + (taken.empty() ? "" : "  (now " + taken + ")")).c_str(), pg->standIn == k)) {
                            for (auto& o : g_pages) if (o.standIn == k) o.standIn.clear();
                            pg->standIn = k; g_dirty = true;
                        }
                    }
                    ImGui::EndCombo();
                }
                if (ImGui::IsItemHovered()) ImGui::SetTooltip("Opens instead of that game screen while it's up, and takes its controller (up / down /\nleft / right / select; back stays the game's). Give its tiles game commands.");
                static char st[256]; static const Page* stFor = nullptr;
                if (stFor != pg || !ImGui::IsAnyItemActive()) { snprintf(st, sizeof st, "%s", pg->startTile.c_str()); stFor = pg; }
                ImGui::SetNextItemWidth(180);
                if (ImGui::InputTextWithHint("opens on", "a value (flash:...)", st, sizeof st)) { pg->startTile = st; g_dirty = true; }
                if (ImGui::IsItemHovered()) ImGui::SetTooltip("The tile it opens on: a value's number (the game's own list's start, flash:_level0.feScreen.mStartingIndex).");
                if (ImGui::Checkbox("the game keeps the controls", &pg->gameKeeps)) g_dirty = true;
                if (ImGui::IsItemHovered()) ImGui::SetTooltip("The screen's controller stays the game's: its own list moves, scrolls, plays its sounds and picks;\nthe page only shows it (a live list with <key>.sel: Joy Ride's list:ferows).");
                static char bk[1024]; static const Page* bkFor = nullptr;
                if (bkFor != pg || !ImGui::IsAnyItemActive()) { snprintf(bk, sizeof bk, "%s", pg->backCmd.c_str()); bkFor = pg; }
                ImGui::SetNextItemWidth(260);
                if (ImGui::InputTextWithHint("on back", "a game command (fe:...)", bk, sizeof bk)) { pg->backCmd = bk; g_dirty = true; }
                if (ImGui::IsItemHovered()) ImGui::SetTooltip("Back runs this instead of the game's own back (the calls the screen's back makes, as fe: commands).\nEmpty: back stays the game's.");
                if (ImGui::Checkbox("hide the game's screen", &pg->hideGame)) g_dirty = true;
                if (ImGui::IsItemHovered()) ImGui::SetTooltip("The game's own screen isn't drawn while the page is up (it still runs: its values can be read).\nIts popups still show, with the page stepping aside.");
            }
            if (!moved) if (Page* pg = PageOf(g)) SharedMenu(*pg);
            if (!moved) if (Page* pg = PageOf(g)) SwapsMenu(*pg);
            if (!moved) if (Page* pg = PageOf(g)) TitleBox(*pg);
            if (!moved) if (Page* pg = PageOf(g)) PromptsMenu(*pg);
            ImGui::Separator();
            if (!moved && ImGui::BeginMenu("Move into")) {
                std::string cur = ParentMenu(g);
                int n = 0;
                for (auto& p : g_pages) {
                    if (!p.dedicated || p.group == cur || InGroup(p.group, g) || PhonePage(p.group) != g_phoneWs) continue;   // (not where it is, not itself / its own sub menus)
                    ++n; if (ImGui::MenuItem(p.group.c_str())) { moveMenu(g, p.group); moved = true; }
                }
                if (!n) ImGui::TextDisabled("(no other menu)");
                ImGui::EndMenu();
            }
            if (!moved && !ParentMenu(g).empty() && ImGui::MenuItem("Move to the top level")) { moveMenu(g, ""); moved = true; }
            ImGui::Separator();
            if (!moved && ImGui::BeginMenu("Delete menu")) {
                ImGui::TextUnformatted(("Delete \"" + GroupLeaf(g) + "\" and everything in it" + (SubMenus(g).empty() ? "?" : " (its sub menus too)?")).c_str());
                if (ImGui::MenuItem("Delete")) { deleteMenu(g); moved = true; }
                ImGui::MenuItem("Cancel");
                ImGui::EndMenu();
            }
            ImGui::EndPopup();
        }
        if (hit && !moved) click();
    };
    // The Bayview Phone tab: row 1 the phone's sizes, row 2 that size's pages (Phone/<size>/<page>)
    if (g_phoneWs) {
        static const char* kSizes[] = { "Mini", "Compact", "Large" };
        static std::string size = "Mini";
        if (!g_menuEd.empty() && PhonePage(g_menuEd)) { std::string r = g_menuEd.substr(6); size_t k = r.find('/'); if (k != std::string::npos) size = r.substr(0, k); }
        for (int i = 0; i < 3; ++i) {
            if (i) ImGui::SameLine();
            bool on = size == kSizes[i];
            if (on) ImGui::PushStyleColor(ImGuiCol_Button, ImGui::GetStyleColorVec4(ImGuiCol_ButtonActive));
            if (ImGui::Button((std::string(kSizes[i]) + " >##phonesize").c_str())) { size = kSizes[i]; if (!g_menuEd.empty() && !InGroup(g_menuEd, "Phone/" + size)) pick(""); }
            if (on) ImGui::PopStyleColor();
            if (ImGui::IsItemHovered()) ImGui::SetTooltip(i == 0 ? "The mini phone's pages (480 x 360, you keep driving)." : i == 1 ? "The compact pages (the small panels over the minimap)." : "The large pages (centre of the screen, the car stops).");
        }
        std::string in = "Phone/" + size;
        ImGui::TextDisabled("%s >", size.c_str()); ImGui::SameLine();
        for (auto& pg : std::vector<Page>(g_pages)) {
            if (!pg.dedicated || !ParentMenu(pg.group).empty() || !InGroup(pg.group, in)) continue;
            std::string g = pg.group;
            button(g, !g_menuEd.empty() && InGroup(g_menuEd, g), 2, [&] { pick(g == g_menuEd ? std::string() : g); });
            if (moved) return;
            ImGui::SameLine();
        }
        if (ImGui::Button("+##phoneadd")) { newMenu(in); return; }
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("Add a page to the %s phone.", size.c_str());
        Page* p = g_menuEd.empty() ? nullptr : PageOf(g_menuEd);
        if (p) PagePanel(*p);
        return;
    }
    // row 1: the menus at this level; the one holding the menu being edited is lit
    std::string lead;   // (the row-1 menu picked, or holding the one picked)
    {
        auto row = SubMenus(g_menuRoot);
        if (g_menuRoot.empty()) row.erase(std::remove_if(row.begin(), row.end(), [](const std::string& g) { return PhonePage(g); }), row.end());   // (the phone's: its own tab)
        for (auto& g : row) if (!g_menuEd.empty() && InGroup(g_menuEd, g)) lead = g;
        for (size_t i = 0; i < row.size() && !moved; ++i) {
            if (i) ImGui::SameLine();
            std::string g = row[i];
            button(g, g == lead, 1, [&] { pick(g == g_menuEd ? std::string() : g); });
        }
        if (moved) return;
        if (!row.empty()) ImGui::SameLine();
        if (ImGui::Button("+##menuadd1")) { newMenu(g_menuRoot); return; }
        if (ImGui::IsItemHovered()) ImGui::SetTooltip(g_menuRoot.empty() ? "Add another custom menu." : "Add another sub menu to %s.", g_menuRoot.c_str());
        if (!g_menuRoot.empty()) {
            ImGui::SameLine();
            if (ImGui::Button("<##menuup")) { std::string up = g_menuRoot; g_menuRoot = ParentMenu(up); pick(up); return; }
            if (ImGui::IsItemHovered()) ImGui::SetTooltip("Back one menu (to %s's row).", ParentMenu(g_menuRoot).empty() ? "the top level" : ParentMenu(g_menuRoot).c_str());
        }
    }
    // row 2 (always shown): the lit menu's sub menus (picking one moves down: its row becomes the first)
    if (!lead.empty()) {
        auto row = SubMenus(lead);
        ImGui::TextDisabled("%s >", GroupLeaf(lead).c_str()); ImGui::SameLine();
        for (size_t i = 0; i < row.size() && !moved; ++i) {
            std::string g = row[i];
            bool on = !g_menuEd.empty() && InGroup(g_menuEd, g);
            button(g, on, 2, [&] { if (g == g_menuEd) pick(lead); else { pick(g); g_menuRoot = lead; } });
            ImGui::SameLine();
        }
        if (moved) return;
        if (ImGui::Button("+##menuadd2")) { newMenu(lead); return; }
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("Add a sub menu to %s.", lead.c_str());
    } else {   // (always there: nothing picked yet)
        ImGui::TextDisabled("sub menus >"); ImGui::SameLine();
        ImGui::BeginDisabled(); ImGui::Button("+##menuadd2"); ImGui::EndDisabled();
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("Pick a menu above: its sub menus show in this row (+ adds one).");
    }
    Page* p = g_menuEd.empty() ? nullptr : PageOf(g_menuEd);
    if (!p) return;
    // (its name and Delete: right-click its button)
    PagePanel(*p);
}
static void GroupMenuProps(const std::string& g) {
    if (!MenuWs()) return;
    if (Page* sp = PageOf(g)) {
        if (PSection("Menu page")) {
            PIndent();
            if (GroupParent(g).empty()) ImGui::TextDisabled("A custom menu (the menu bar under Add image / Undo).");
            else ImGui::TextDisabled("A sub menu of %s (the menu bar).", ParentMenu(g).c_str());
            PagePanel(*sp);
        }
        return;
    }
    Page* page = PageOf(GroupParent(g));
    Widget* w = WidgetOf(g);
    if (!w && !page) return;   // (grids / carousels / list boxes are groups directly in a menu)
    if (!PSection("Widget")) return;
    if (!w) {
        static const char* kTypeShort[] = { "(not a widget)", "Grid", "Carousel", "List box" };
        int t = 0;
        PIndent(); ImGui::SetNextItemWidth(PFull() - 11);
        if (ImGui::Combo("##wtype", &t, kTypeShort, 4) && t != 0) {
            Widget nw; nw.group = g; if (kWMakeType[t] == W_CAROUSEL) { nw.cols = 3; nw.totalRows = 3; }
            g_widgets.push_back(nw); MakeGridLike(g_widgets.back(), kWMakeType[t]);
        }
        PTip("Make this group a grid, carousel or list box: its pieces become the first tile.");
        PLabel("Type");
        return;
    }
    WidgetPanel(*w, page);
}
// ---------------------------------------------------------------- save / load
static void SaveWidgetProps(FILE* f, const Widget& w) {
    fprintf(f, "type=%s\n", kWKey[w.type]);
    if (!w.bind.empty()) fprintf(f, "bind=%s\n", w.bind.c_str());
    if (!w.desc.empty()) fprintf(f, "desc=%s\n", Esc(w.desc).c_str());
    if (!w.action.empty()) fprintf(f, "action=%s\n", Esc(w.action).c_str());
    if (!w.choices.empty()) { std::string j; for (size_t i = 0; i < w.choices.size(); ++i) j += (i ? "|" : "") + w.choices[i]; fprintf(f, "choices=%s\n", Esc(j).c_str()); }
    if (GridLike(w)) {
        Widget c = w; GridOrigin(c);
        if (w.type == W_CAROUSEL) fprintf(f, "carousel=%d %d %d %d %g\n", w.centred ? 1 : 0, w.wrap ? 1 : 0, w.selStill ? 1 : 0, w.vertical ? 1 : 0, w.unselScale);
        fprintf(f, "grid=%d %d %g %g %g %g %g %g %d %d %g %g %g %g %d %d\n", w.cols, w.rows, w.gw, w.gh, w.gx, w.gy, w.refW, w.refH, w.scalePieces ? 1 : 0, w.startAt, c.ox, c.oy, w.spX, w.spY, w.totalRows, w.rowSpace ? 1 : 0);
        if (w.stagger > 0) fprintf(f, "stagger=%g\n", w.stagger);
        if (w.wrap && w.type != W_CAROUSEL) fprintf(f, "gwrap=1\n");
        if (w.paged) fprintf(f, "gpages=1\n");
        if (!w.moveCmd.empty()) fprintf(f, "gmove=%s\n", Esc(w.moveCmd).c_str());
        // its tiles: "tile=<label>" starts one, the lines after it are its own
        for (int i = 0, n = std::min((int)w.tiles.size(), GridTileCount(w)); i < n; ++i) {
            const Widget& t = w.tiles[i];
            fprintf(f, "tile=%s\n", Esc(t.label).c_str());
            if (t.type != W_BUTTON) fprintf(f, "ttype=%s\n", kWKey[t.type]);
            if (!t.bind.empty()) fprintf(f, "tbind=%s\n", t.bind.c_str());
            if (!t.action.empty()) fprintf(f, "taction=%s\n", Esc(t.action).c_str());
            if (!t.icon.empty()) fprintf(f, "ticon=%s\n", Esc(t.icon).c_str());
            if (!t.desc.empty()) fprintf(f, "tdesc=%s\n", Esc(t.desc).c_str());
            if (!t.choices.empty()) { std::string j; for (size_t k = 0; k < t.choices.size(); ++k) j += (k ? "|" : "") + t.choices[k]; fprintf(f, "tchoices=%s\n", Esc(j).c_str()); }
            if (t.type != W_BUTTON) fprintf(f, "tnum=%g %g %g %g\n", t.min, t.max, t.step, t.value);
        }
    }
    fprintf(f, "num=%g %g %g %g\n", w.min, w.max, w.step, w.value);
}
static void SaveMenus(FILE* f) {
    std::set<std::string> done;
    for (auto& p : g_pages) {
        if (!done.insert(p.group).second) continue;   // (a page listed twice: once)
        fprintf(f, "\n[page]\ngroup=%s\nstart=%d\nselcolor=%d %g %g %g %g\ndedicated=1\n", Esc(p.group).c_str(), p.start ? 1 : 0,
                p.useSel ? 1 : 0, p.selCol[0], p.selCol[1], p.selCol[2], p.selCol[3]);
        if (!p.selTok.empty()) fprintf(f, "seltoken=%s %g\n", p.selTok.c_str(), p.selTokA);
        if (p.pauseMenu) fprintf(f, "pausemenu=1\n");
        if (p.pauseOptions) fprintf(f, "pauseopts=1\n");
        if (p.confirm) fprintf(f, "confirmdlg=1\n");
        if (p.worldMap) fprintf(f, "worldmap=1\n");
        if (p.raceDialog) fprintf(f, "racedlg=1\n");
        if (p.raceDialogMp) fprintf(f, "racedlgmp=1\n");
        if (p.garage) fprintf(f, "garagemenu=1\n");
        if (p.carSelect) fprintf(f, "carselect=1\n");
        if (p.gameKeeps) fprintf(f, "gamekeeps=1\n");
        if (!p.backCmd.empty()) fprintf(f, "back=%s\n", Esc(p.backCmd).c_str());
        if (p.hideGame) fprintf(f, "hidegame=1\n");
        if (p.parts) fprintf(f, "partsmenu=1\n");
        if (p.perfParts) fprintf(f, "perfpartsmenu=1\n");
        if (p.specialties) fprintf(f, "specialtiesmenu=1\n");
        if (p.bodyParts) fprintf(f, "bodypartsmenu=1\n");
        if (p.rimBrands) fprintf(f, "rimbrandmenu=1\n");
        if (p.perfUpgrade) fprintf(f, "perfupgrademenu=1\n");
        if (p.neon) fprintf(f, "neonmenu=1\n");
        if (p.paintMenu) fprintf(f, "paintmenu=1\n");
        if (p.vinylLayer) fprintf(f, "vinyllayer=1\n");
        if (p.decalShop) fprintf(f, "decalshop=1\n");
        if (p.iceParts) fprintf(f, "icepartsmenu=1\n");
        if (p.careerMap) fprintf(f, "careermap=1\n");
        if (p.mainMenu) fprintf(f, "mainmenu=1\n");
        if (p.careerMenu) fprintf(f, "careermenu=1\n");
        if (p.loadList) fprintf(f, "loadlist=1\n");
        if (p.memCard) fprintf(f, "memcard=1\n");
        if (p.createProfile) fprintf(f, "createprofile=1\n");
        if (p.qrCarSelect) fprintf(f, "qrcarselect=1\n");
        if (p.quickRace) fprintf(f, "quickrace=1\n");
        if (p.trackSelect) fprintf(f, "trackselect=1\n");
        if (p.paint) fprintf(f, "paint=1\n");
        if (!p.title.empty()) fprintf(f, "title=%s\n", Esc(p.title).c_str());
        if (!p.standIn.empty()) fprintf(f, "standin=%s\n", Esc(p.standIn).c_str());
        if (!p.startTile.empty()) fprintf(f, "starttile=%s\n", Esc(p.startTile).c_str());
        for (auto& pr : p.prompts) fprintf(f, "prompt=%s;%s\n", pr.first.c_str(), Esc(pr.second).c_str());
        for (auto& x : p.shared) fprintf(f, "shared=%s\n", Esc(x).c_str());
        for (auto& x : p.feSwaps) fprintf(f, "feswap=%s %s\n", x.first.c_str(), x.second.c_str());
        if (p.framed) {
            fprintf(f, "frame=%g %g %g %g\nframeto=%g %g %g %g\nframeclip=%d\n", p.frame[0], p.frame[1], p.frame[2], p.frame[3],
                    p.frameTo[0], p.frameTo[1], p.frameTo[2], p.frameTo[3], p.frameClip ? 1 : 0);
            if (!p.frameTok.empty()) fprintf(f, "frametoken=%s\n", p.frameTok.c_str());
        }
    }
    for (auto& w : g_widgets) { fprintf(f, "\n[widget]\ngroup=%s\n", Esc(w.group).c_str()); SaveWidgetProps(f, w); }
}
// a widget / page line; returns false if k isn't one of theirs
static bool LoadWidgetKey(Widget& w, const std::string& k, const std::string& v) {
    if (k == "type") { for (int i = 0; i < W_NTYPES; ++i) if (v == kWKey[i]) w.type = i; }
    else if (k == "bind") w.bind = v;
    else if (k == "desc") w.desc = Unesc(v);
    else if (k == "action") w.action = Unesc(v);
    else if (k == "choices") { w.choices.clear(); std::string s = Unesc(v), cur; for (size_t i = 0; i <= s.size(); ++i) { if (i == s.size() || s[i] == '|') { if (!cur.empty()) w.choices.push_back(cur); cur.clear(); } else cur += s[i]; } }
    else if (k == "grid") { int sp = 1, rs = 0; int got = sscanf(v.c_str(), "%d %d %f %f %f %f %f %f %d %d %f %f %f %f %d %d", &w.cols, &w.rows, &w.gw, &w.gh, &w.gx, &w.gy, &w.refW, &w.refH, &sp, &w.startAt, &w.ox, &w.oy, &w.spX, &w.spY, &w.totalRows, &rs); w.scalePieces = sp != 0; w.rowSpace = got >= 16 && rs != 0; w.hasOrigin = got >= 12; w.spX = std::max(0.f, w.spX); w.spY = std::max(0.f, w.spY); w.totalRows = std::max(0, w.totalRows); w.startAt = std::max(0, std::min(2, w.startAt)); w.cols = std::max(1, w.cols); w.rows = std::max(1, w.rows); }
    else if (k == "num") sscanf(v.c_str(), "%f %f %f %f", &w.min, &w.max, &w.step, &w.value);
    else if (k == "stagger") w.stagger = std::max(0.f, (float)atof(v.c_str()));
    else if (k == "gwrap") w.wrap = atoi(v.c_str()) != 0;
    else if (k == "gpages") w.paged = atoi(v.c_str()) != 0;
    else if (k == "gmove") w.moveCmd = Unesc(v);
    else if (k == "carousel") { int c = 1, r = 0, h = 1, vt = 0; float us = 0.85f; sscanf(v.c_str(), "%d %d %d %d %f", &c, &r, &h, &vt, &us); w.unselScale = std::max(0.1f, std::min(2.f, us)); w.centred = c != 0; w.wrap = r != 0; w.selStill = h != 0; w.vertical = vt != 0; }
    else if (k == "tile") { Widget t; t.type = W_BUTTON; t.label = Unesc(v); w.tiles.push_back(t); }
    else if (k.size() > 1 && k[0] == 't' && !w.tiles.empty()) {   // the last tile's
        Widget& t = w.tiles.back(); std::string tk = k.substr(1);
        if (tk == "type") { for (int i = 0; i < W_NTYPES; ++i) if (v == kWKey[i]) t.type = i; if (t.type != W_SLIDER && t.type != W_PICKER) t.type = W_BUTTON; }
        else if (tk == "bind" || tk == "action" || tk == "desc" || tk == "choices" || tk == "num") LoadWidgetKey(t, tk, v);
        else if (tk == "icon") t.icon = Unesc(v);
        else return false;
    }
    else return false;
    return true;
}

static int g_loadSect = 0;   // 2 page, 3 widget
static int g_loadOld = 0;    // older menu things left out while loading (widget-kit templates / pieces, one-row widgets)
static void LoadMenusReset() { g_pages.clear(); g_widgets.clear(); g_loadOld = 0; }
static int LoadMenuSection(const std::string& s) {
    if (s == "[page]") { g_pages.push_back(Page()); return 2; }
    if (s == "[widget]") { g_widgets.push_back(Widget()); return 3; }
    if (s == "[template]") ++g_loadOld;   // (the widget kit: gone)
    return 9;   // unknown: skipped
}
static bool LoadMenuKey(int sect, const std::string& k, const std::string& v) {
    if (sect == 2 && !g_pages.empty()) {   // (older page lines - spacing, firsty, coldist, colx, addcol, rows - are ignored)
        Page& p = g_pages.back();
        if (k == "group") p.group = Unesc(v);
        else if (k == "start") p.start = atoi(v.c_str()) != 0;
        else if (k == "pausemenu") p.pauseMenu = atoi(v.c_str()) != 0;
        else if (k == "pauseopts") p.pauseOptions = atoi(v.c_str()) != 0;
        else if (k == "confirmdlg") p.confirm = atoi(v.c_str()) != 0;
        else if (k == "worldmap") p.worldMap = atoi(v.c_str()) != 0;
        else if (k == "racedlg") p.raceDialog = atoi(v.c_str()) != 0;
        else if (k == "racedlgmp") p.raceDialogMp = atoi(v.c_str()) != 0;
        else if (k == "garagemenu") p.garage = atoi(v.c_str()) != 0;
        else if (k == "carselect") p.carSelect = atoi(v.c_str()) != 0;
        else if (k == "gamekeeps") p.gameKeeps = atoi(v.c_str()) != 0;
        else if (k == "back") p.backCmd = Unesc(v);
        else if (k == "hidegame") p.hideGame = atoi(v.c_str()) != 0;
        else if (k == "partsmenu") p.parts = atoi(v.c_str()) != 0;
        else if (k == "perfpartsmenu") p.perfParts = atoi(v.c_str()) != 0;
        else if (k == "specialtiesmenu") p.specialties = atoi(v.c_str()) != 0;
        else if (k == "bodypartsmenu") p.bodyParts = atoi(v.c_str()) != 0;
        else if (k == "rimbrandmenu") p.rimBrands = atoi(v.c_str()) != 0;
        else if (k == "perfupgrademenu") p.perfUpgrade = atoi(v.c_str()) != 0;
        else if (k == "neonmenu") p.neon = atoi(v.c_str()) != 0;
        else if (k == "paintmenu") p.paintMenu = atoi(v.c_str()) != 0;
        else if (k == "vinyllayer") p.vinylLayer = atoi(v.c_str()) != 0;
        else if (k == "decalshop") p.decalShop = atoi(v.c_str()) != 0;
        else if (k == "icepartsmenu") p.iceParts = atoi(v.c_str()) != 0;
        else if (k == "careermap") p.careerMap = atoi(v.c_str()) != 0;
        else if (k == "mainmenu") p.mainMenu = atoi(v.c_str()) != 0;
        else if (k == "careermenu") p.careerMenu = atoi(v.c_str()) != 0;
        else if (k == "loadlist") p.loadList = atoi(v.c_str()) != 0;
        else if (k == "memcard") p.memCard = atoi(v.c_str()) != 0;
        else if (k == "createprofile") p.createProfile = atoi(v.c_str()) != 0;
        else if (k == "qrcarselect") p.qrCarSelect = atoi(v.c_str()) != 0;
        else if (k == "quickrace") p.quickRace = atoi(v.c_str()) != 0;
        else if (k == "trackselect") p.trackSelect = atoi(v.c_str()) != 0;
        else if (k == "paint") p.paint = atoi(v.c_str()) != 0;
        else if (k == "title") p.title = Unesc(v);
        else if (k == "standin") p.standIn = Unesc(v);
        else if (k == "starttile") p.startTile = Unesc(v);
        else if (k == "prompt") { size_t c = v.find(';'); if (c != std::string::npos) p.prompts.push_back({v.substr(0, c), Unesc(v.substr(c + 1))}); }
        else if (k == "frame") { p.framed = sscanf(v.c_str(), "%f %f %f %f", &p.frame[0], &p.frame[1], &p.frame[2], &p.frame[3]) == 4; }
        else if (k == "frameto") sscanf(v.c_str(), "%f %f %f %f", &p.frameTo[0], &p.frameTo[1], &p.frameTo[2], &p.frameTo[3]);
        else if (k == "frametoken") p.frameTok = v;
        else if (k == "frameclip") p.frameClip = atoi(v.c_str()) != 0;
        else if (k == "shared" || k == "glyphbar") p.shared.push_back(Unesc(v));   // (glyphbar: the first builds)
        else if (k == "feswap") { char a[96] = {}, b[96] = {}; if (sscanf(v.c_str(), "%95s %95s", a, b) == 2) p.feSwaps.push_back({a, b}); }
        else if (k == "selcolor") { int u = 1; sscanf(v.c_str(), "%d %f %f %f %f", &u, &p.selCol[0], &p.selCol[1], &p.selCol[2], &p.selCol[3]); p.useSel = u != 0; }
        else if (k == "seltoken") { char n[64] = {}; float a = 1; if (sscanf(v.c_str(), "%63s %f", n, &a) >= 1) { p.selTok = n; p.selTokA = a; } }
        return true;
    }
    if (sect == 3 && !g_widgets.empty()) { if (k == "group") g_widgets.back().group = Unesc(v); else LoadWidgetKey(g_widgets.back(), k, v); return true; }
    return sect == 9;
}
static void LoadMenuEnd() {
    // older one-row widgets (button / slider / picker / highlight rows) are left out; every page is a custom menu
    size_t before = g_widgets.size();
    g_widgets.erase(std::remove_if(g_widgets.begin(), g_widgets.end(), [](const Widget& w) { return w.group.empty() || !GridLike(w); }), g_widgets.end());
    g_loadOld += (int)(before - g_widgets.size());
    for (auto& w : g_widgets) GridMigrate(w);
    g_pages.erase(std::remove_if(g_pages.begin(), g_pages.end(), [](const Page& p) { return p.group.empty(); }), g_pages.end());
    for (auto& p : g_pages) p.dedicated = true;
    if (g_loadOld) Log("ui editor: %d older menu thing(s) (widget-kit templates, one-row widgets) left out - grids / carousels replaced them", g_loadOld);
}

// ---- prefabs: their grids / carousels and menu pages ([widget] / [page] sections after the elements)
static std::vector<Widget> g_pfWidgets;
static std::vector<Page> g_pfPages;
static int g_pfSect = 0;
static void PrefabMenusSave(FILE* f, const std::string& group) {
    for (auto& p : g_pages) if (p.group == group || InGroup(p.group, group)) {
        fprintf(f, "\n[page]\ngroup=%s\nstart=0\nselcolor=%d %g %g %g %g\n", Esc(p.group).c_str(), p.useSel ? 1 : 0, p.selCol[0], p.selCol[1], p.selCol[2], p.selCol[3]);
        if (!p.selTok.empty()) fprintf(f, "seltoken=%s %g\n", p.selTok.c_str(), p.selTokA);
        if (!p.title.empty()) fprintf(f, "title=%s\n", Esc(p.title).c_str());
        if (!p.standIn.empty()) fprintf(f, "standin=%s\n", Esc(p.standIn).c_str());
        if (!p.startTile.empty()) fprintf(f, "starttile=%s\n", Esc(p.startTile).c_str());
        if (p.gameKeeps) fprintf(f, "gamekeeps=1\n");
        if (!p.backCmd.empty()) fprintf(f, "back=%s\n", Esc(p.backCmd).c_str());
        if (p.hideGame) fprintf(f, "hidegame=1\n");
        for (auto& pr : p.prompts) fprintf(f, "prompt=%s;%s\n", pr.first.c_str(), Esc(pr.second).c_str());
        for (auto& x : p.shared) fprintf(f, "shared=%s\n", Esc(x).c_str());
    }
    for (auto& w : g_widgets) if (w.group == group || InGroup(w.group, group)) { fprintf(f, "\n[widget]\ngroup=%s\n", Esc(w.group).c_str()); SaveWidgetProps(f, w); }
}
static void PrefabMenusClear() { g_pfWidgets.clear(); g_pfPages.clear(); g_pfSect = 0; }
static bool PrefabMenusLine(const std::string& line, bool& inMenus) {
    if (line == "[page]") { g_pfPages.push_back(Page()); g_pfSect = 2; inMenus = true; return true; }
    if (line == "[widget]") { g_pfWidgets.push_back(Widget()); g_pfSect = 3; inMenus = true; return true; }
    if (!inMenus) return false;
    size_t eq = line.find('='); if (eq == std::string::npos) return true;
    const std::string k = line.substr(0, eq), v = line.substr(eq + 1);
    std::swap(g_pages, g_pfPages); std::swap(g_widgets, g_pfWidgets);   // (the loader's own: into these)
    LoadMenuKey(g_pfSect, k, v);
    std::swap(g_pages, g_pfPages); std::swap(g_widgets, g_pfWidgets);
    return true;
}
static int PrefabMenusAdd(const std::string& root, const std::string& top) {
    auto moved = [&](const std::string& g) { return g == root ? top : InGroup(g, root) ? top + g.substr(root.size()) : g; };
    int n = 0;
    for (auto w : g_pfWidgets) {
        if (w.group.empty() || !GridLike(w)) continue;
        w.group = moved(w.group);
        for (auto& t : w.tiles) if (t.action.compare(0, 5, "page:") == 0) t.action = "page:" + moved(t.action.substr(5));
        GridMigrate(w);
        g_widgets.erase(std::remove_if(g_widgets.begin(), g_widgets.end(), [&](const Widget& o) { return o.group == w.group; }), g_widgets.end());
        g_widgets.push_back(w); ++n;
    }
    for (auto p : g_pfPages) {
        if (p.group.empty()) continue;
        p.group = moved(p.group); p.dedicated = true; p.start = false;
        for (auto& o : g_pages) if (!p.standIn.empty() && o.standIn == p.standIn) p.standIn.clear();   // (another page has that screen)
        g_pages.erase(std::remove_if(g_pages.begin(), g_pages.end(), [&](const Page& o) { return o.group == p.group; }), g_pages.end());
        g_pages.push_back(p); ++n;
    }
    return n;
}
static bool MenuOpenNow() { return g_menu.open; }
