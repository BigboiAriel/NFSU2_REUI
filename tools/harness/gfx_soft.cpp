// The harness's gfx backend (core/gfx.h): RGBA8 textures in memory; the draw-state callbacks set flags raster.cpp reads.
#include "gfx_soft.h"
#include <cstring>

namespace gfx {
static std::vector<Tex> g_later;
static soft::State g_state;
soft::State& soft::Now() { return g_state; }
bool Ready() { return true; }

static void DecodeDxtColor(const uint8_t* b, uint32_t out[16], bool dxt1) {
    uint16_t c0 = b[0] | b[1] << 8, c1 = b[2] | b[3] << 8;
    auto rgb = [](uint16_t c, int& r, int& g, int& bl) { r = (c >> 11 & 31) * 255 / 31; g = (c >> 5 & 63) * 255 / 63; bl = (c & 31) * 255 / 31; };
    int r[4], g[4], bl[4], a[4] = {255, 255, 255, 255};
    rgb(c0, r[0], g[0], bl[0]); rgb(c1, r[1], g[1], bl[1]);
    if (!dxt1 || c0 > c1) { for (int k = 0; k < 3; ++k) { int* v = k == 0 ? r : k == 1 ? g : bl; v[2] = (2 * v[0] + v[1]) / 3; v[3] = (v[0] + 2 * v[1]) / 3; } }
    else { for (int k = 0; k < 3; ++k) { int* v = k == 0 ? r : k == 1 ? g : bl; v[2] = (v[0] + v[1]) / 2; v[3] = 0; } a[3] = 0; }
    uint32_t bits = b[4] | b[5] << 8 | b[6] << 16 | (uint32_t)b[7] << 24;
    for (int i = 0; i < 16; ++i) { int k = bits >> (2 * i) & 3; out[i] = r[k] | g[k] << 8 | bl[k] << 16 | (uint32_t)a[k] << 24; }
}
Tex Create(int w, int h, Format fmt, const void* data, int pitch) {
    if (w <= 0 || h <= 0 || !data) return nullptr;
    Tex t = new Texture; t->w = w; t->h = h; t->px.assign((size_t)w * h, 0);
    const uint8_t* src = (const uint8_t*)data;
    if (fmt == BGRA8) {
        for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) {
            const uint8_t* p = src + (size_t)y * pitch + x * 4;
            t->px[(size_t)y * w + x] = p[2] | p[1] << 8 | p[0] << 16 | (uint32_t)p[3] << 24;
        }
        return t;
    }
    int bw = (w + 3) / 4, bh = (h + 3) / 4, bs = fmt == DXT1 ? 8 : 16;
    for (int by = 0; by < bh; ++by) for (int bx = 0; bx < bw; ++bx) {
        const uint8_t* b = src + (size_t)by * pitch + bx * bs;
        uint32_t c[16]; DecodeDxtColor(fmt == DXT1 ? b : b + 8, c, fmt == DXT1);
        if (fmt == DXT3) for (int i = 0; i < 16; ++i) { int a4 = b[i / 2] >> (i % 2 * 4) & 15; c[i] = (c[i] & 0xFFFFFF) | (uint32_t)(a4 * 17) << 24; }
        if (fmt == DXT5) {
            int a0 = b[0], a1 = b[1], av[8]; av[0] = a0; av[1] = a1;
            if (a0 > a1) for (int i = 1; i < 7; ++i) av[i + 1] = ((7 - i) * a0 + i * a1) / 7;
            else { for (int i = 1; i < 5; ++i) av[i + 1] = ((5 - i) * a0 + i * a1) / 5; av[6] = 0; av[7] = 255; }
            uint64_t bits = 0; for (int i = 0; i < 6; ++i) bits |= (uint64_t)b[2 + i] << (8 * i);
            for (int i = 0; i < 16; ++i) c[i] = (c[i] & 0xFFFFFF) | (uint32_t)av[bits >> (3 * i) & 7] << 24;
        }
        for (int i = 0; i < 16; ++i) { int x = bx * 4 + i % 4, y = by * 4 + i / 4; if (x < w && y < h) t->px[(size_t)y * w + x] = c[i]; }
    }
    return t;
}
Tex soft::FromRGBA(int w, int h, const unsigned char* rgba) {
    Tex t = new Texture; t->w = w; t->h = h; t->px.resize((size_t)w * h); memcpy(t->px.data(), rgba, t->px.size() * 4); return t;
}
void Release(Tex t) { delete t; }
void ReleaseLater(Tex t) { if (t) g_later.push_back(t); }
void FrameStart() { for (Tex t : g_later) delete t; g_later.clear(); }
void ReleaseAll() { FrameStart(); }
ImTextureID Id(Tex t) { return (ImTextureID)t; }
void CbAdditive(const ImDrawList*, const ImDrawCmd*) { g_state.additive = true; }
void CbNoAlpha(const ImDrawList*, const ImDrawCmd*) { g_state.noAlpha = true; }
void CbMapSamplingOn(const ImDrawList*, const ImDrawCmd* c) { g_state.mapBorder = true; if (c && c->UserCallbackData) g_state.noAlpha = true; }
void CbMapSamplingOff(const ImDrawList*, const ImDrawCmd*) { g_state.mapBorder = false; }
} // namespace gfx
