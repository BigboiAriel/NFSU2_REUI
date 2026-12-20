// reui_shot: draws REUI layouts / menu pages with no game and no GPU, into PNG files - for checking pages (the phone,
// HUD layouts) in a loop without starting NFSU2. Linux build: tools/harness/build.sh.
//
//   reui_shot --layout <file> --out <png> [--size 2560x1440] [--page <menu page> | --mode <0..5>] [--tokens <file>]
//             [--input "down,down,accept,..."] [--frames 90] [--data <dir>] [--import <layout file>] [--prefabs <dir>] [--bg rrggbbaa]
//             [--fonts <dir>]   (TrueType / OpenType files there are the layout's fonts, by file name without .ttf)
//             [--list]          (prints the layout's menu pages and exits)
//
// --tokens: a text file of key=value lines answering {key} in texts (lists: <key>.count, <key>.N, <key>.N.icon ...).
// --input: menu buttons pressed one after another before the shot (up down left right accept back), 12 frames apart.
#include "imgui.h"
#include "uied.h"
#include "gfx_soft.h"
#include "raster.h"
#include "assets.h"
#include <dirent.h>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

static std::map<std::string, std::string> g_tokens;
static void LogLine(const char* s) { fprintf(stderr, "[reui] %s\n", s); }

int main(int argc, char** argv) {
    std::string fonts, layout, out = "shot.png", page, tokens, input, data = "/tmp/reui_shot/", prefabs = "/tmp/reui_shot/prefabs/";
    std::vector<std::string> imports;
    int W = 2560, H = 1440, mode = -1, frames = 90; uint32_t bg = 0xFF101010; bool list = false;
    for (int i = 1; i < argc; ++i) {
        std::string a = argv[i]; auto next = [&]() { return i + 1 < argc ? std::string(argv[++i]) : std::string(); };
        if (a == "--layout") layout = next(); else if (a == "--out") out = next(); else if (a == "--page") page = next();
        else if (a == "--mode") mode = atoi(next().c_str()); else if (a == "--tokens") tokens = next(); else if (a == "--input") input = next();
        else if (a == "--frames") frames = atoi(next().c_str()); else if (a == "--data") data = next(); else if (a == "--import") imports.push_back(next()); else if (a == "--prefabs") prefabs = next();
        else if (a == "--size") { std::string s = next(); sscanf(s.c_str(), "%dx%d", &W, &H); }
        else if (a == "--bg") { unsigned v = (unsigned)strtoul(next().c_str(), nullptr, 16); bg = (v >> 24) | ((v >> 8) & 0xFF00) | ((v << 8) & 0xFF0000) | (v << 24); }
        else if (a == "--list") list = true;
        else if (a == "--fonts") fonts = next();
        else { fprintf(stderr, "unknown argument %s\n", a.c_str()); return 2; }
    }
    if (layout.empty()) { fprintf(stderr, "--layout <file> is needed\n"); return 2; }
    if (!tokens.empty()) {
        std::ifstream f(tokens); std::string line;
        while (std::getline(f, line)) { size_t k = line.find('='); if (k != std::string::npos && line[0] != '#') g_tokens[line.substr(0, k)] = line.substr(k + 1); }
    }
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO(); io.DisplaySize = ImVec2((float)W, (float)H); io.DeltaTime = 1.f / 60; io.IniFilename = nullptr;
    unsigned char* fp; int fw, fh; io.Fonts->GetTexDataAsRGBA32(&fp, &fw, &fh);
    io.Fonts->SetTexID(gfx::Id(gfx::soft::FromRGBA(fw, fh, fp)));

    // vector fonts: listed as the NFSU2 build lists REUI\fonts (loaded by the core when first drawn, at the next FrameStart)
    static std::vector<assets::Font> vfonts;
    if (!fonts.empty()) if (DIR* d = opendir(fonts.c_str())) {
        while (dirent* e = readdir(d)) {
            std::string n = e->d_name; if (n.size() < 5) continue;
            std::string ext = n.substr(n.size() - 4); for (auto& c : ext) c = (char)tolower((unsigned char)c);
            if (ext != ".ttf" && ext != ".otf") continue;
            assets::Font f; f.name = n.substr(0, n.size() - 4); f.source = fonts + "/" + n; f.file = f.source; f.line = 32;
            vfonts.push_back(f);
        }
        closedir(d);
    }
    assets::source.scan = [](assets::Index& idx) { idx.fonts = vfonts; };
    uied::fontsChanged = [] {};   // (the loop below makes the atlas texture again when it isn't built)
    uied::dataDir = data; uied::prefabDir = prefabs;
    CreateDirectoryA(data.c_str(), nullptr); CreateDirectoryA(prefabs.c_str(), nullptr);
    uied::tokens = [](const std::string& k, std::string& o) { auto it = g_tokens.find(k); if (it == g_tokens.end()) return false; o = it->second; return true; };
    uied::Init("/tmp/reui_shot", layout, LogLine);
    for (auto& p : imports) printf("import %s: %d pages\n", p.c_str(), uied::ImportPagesFile(p));
    if (list) { for (auto& p : uied::MenuPages()) printf("%s\n", p.c_str()); return 0; }
    std::this_thread::sleep_for(std::chrono::milliseconds(150));   // the (empty) asset scan runs on a thread

    std::vector<std::string> presses; { std::stringstream ss(input); std::string t; while (std::getline(ss, t, ',')) if (!t.empty()) presses.push_back(t); }
    bool menu = !page.empty();
    if (!menu) uied::testMode = true;
    int pressAt = 30;
    for (int f = 0; f < frames + (int)presses.size() * 12 + (menu ? 30 : 0); ++f) {
        uied::FrameStart();
        if (!io.Fonts->IsBuilt() || !io.Fonts->TexID) {   // a vector font was added: the atlas is built again
            io.Fonts->GetTexDataAsRGBA32(&fp, &fw, &fh);
            io.Fonts->SetTexID(gfx::Id(gfx::soft::FromRGBA(fw, fh, fp)));
        }
        ImGui::NewFrame();
        if (menu && f == 1 && !uied::MenuOpen(page)) { fprintf(stderr, "no menu page \"%s\" (--list shows them)\n", page.c_str()); return 1; }
        if (menu && uied::MenuIsOpen()) {
            uied::MenuInput in; int k = (f - pressAt) / 12, r = (f - pressAt) % 12;
            if (f >= pressAt && k < (int)presses.size() && r < 2) {
                const std::string& p = presses[k];
                in.up = p == "up"; in.down = p == "down"; in.left = p == "left"; in.right = p == "right"; in.accept = p == "accept"; in.back = p == "back";
            }
            uied::MenuFrame(in, io.DeltaTime);
        }
        uied::DrawOverlay(menu ? -1 : mode);
        ImGui::Render();
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    raster::Image img(W, H, bg);
    raster::Draw(img, ImGui::GetDrawData());
    if (!raster::WritePng(img, out.c_str())) { fprintf(stderr, "couldn't write %s\n", out.c_str()); return 1; }
    printf("%s\n", out.c_str());
    return 0;
}
