// A small software renderer for ImGui draw data (what the D3D9 backend would draw), into an RGBA buffer, plus a PNG
// writer. Straight alpha blending as ImGui's backends; the gfx_soft callbacks switch additive / vertex-only alpha.
#include "raster.h"
#include "gfx_soft.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <zlib.h>

namespace raster {
static inline float Cl(float v) { return v < 0 ? 0 : v > 1 ? 1 : v; }
static void Sample(const gfx::Texture* t, float u, float v, bool border, float out[4]) {
    if (!t) { out[0] = out[1] = out[2] = out[3] = 1; return; }
    if (border && (u < 0 || v < 0 || u > 1 || v > 1)) { out[0] = out[1] = out[2] = out[3] = 0; return; }
    float x = u * t->w - 0.5f, y = v * t->h - 0.5f;
    int x0 = (int)std::floor(x), y0 = (int)std::floor(y); float fx = x - x0, fy = y - y0;
    auto px = [&](int xx, int yy) { xx = std::clamp(xx, 0, t->w - 1); yy = std::clamp(yy, 0, t->h - 1); return t->px[(size_t)yy * t->w + xx]; };
    uint32_t c[4] = {px(x0, y0), px(x0 + 1, y0), px(x0, y0 + 1), px(x0 + 1, y0 + 1)};
    float w[4] = {(1 - fx) * (1 - fy), fx * (1 - fy), (1 - fx) * fy, fx * fy};
    for (int k = 0; k < 4; ++k) { float s = 0; for (int i = 0; i < 4; ++i) s += w[i] * (c[i] >> (8 * k) & 255); out[k] = s / 255.f; }
}
static void Tri(Image& img, const ImDrawVert& a, const ImDrawVert& b, const ImDrawVert& c, const ImVec4& clip, const gfx::Texture* tex, const gfx::soft::State& st) {
    float minx = std::max({clip.x, 0.f, std::min({a.pos.x, b.pos.x, c.pos.x})}), maxx = std::min({clip.z, (float)img.w, std::max({a.pos.x, b.pos.x, c.pos.x})});
    float miny = std::max({clip.y, 0.f, std::min({a.pos.y, b.pos.y, c.pos.y})}), maxy = std::min({clip.w, (float)img.h, std::max({a.pos.y, b.pos.y, c.pos.y})});
    if (minx >= maxx || miny >= maxy) return;
    float area = (b.pos.x - a.pos.x) * (c.pos.y - a.pos.y) - (b.pos.y - a.pos.y) * (c.pos.x - a.pos.x);
    if (std::fabs(area) < 1e-8f) return;
    auto col = [](ImU32 c, int k) { return (c >> (8 * k) & 255) / 255.f; };
    for (int y = (int)std::floor(miny); y < (int)std::ceil(maxy); ++y) for (int x = (int)std::floor(minx); x < (int)std::ceil(maxx); ++x) {
        float px = x + 0.5f, py = y + 0.5f;
        float w0 = ((b.pos.x - px) * (c.pos.y - py) - (b.pos.y - py) * (c.pos.x - px)) / area;
        float w1 = ((c.pos.x - px) * (a.pos.y - py) - (c.pos.y - py) * (a.pos.x - px)) / area;
        float w2 = 1 - w0 - w1;
        const float e = -1e-5f; if (w0 < e || w1 < e || w2 < e) continue;
        if (px < clip.x || px >= clip.z || py < clip.y || py >= clip.w) continue;
        float u = w0 * a.uv.x + w1 * b.uv.x + w2 * c.uv.x, v = w0 * a.uv.y + w1 * b.uv.y + w2 * c.uv.y;
        float t[4]; Sample(tex, u, v, st.mapBorder, t);
        float s[4]; for (int k = 0; k < 4; ++k) s[k] = (w0 * col(a.col, k) + w1 * col(b.col, k) + w2 * col(c.col, k)) * (k == 3 && st.noAlpha ? 1.f : t[k]);
        uint32_t& d = img.px[(size_t)y * img.w + x];
        float dc[4]; for (int k = 0; k < 4; ++k) dc[k] = (d >> (8 * k) & 255) / 255.f;
        float o[4];
        if (st.additive) { for (int k = 0; k < 3; ++k) o[k] = Cl(dc[k] + s[k] * s[3]); o[3] = dc[3]; }
        else { for (int k = 0; k < 3; ++k) o[k] = s[k] * s[3] + dc[k] * (1 - s[3]); o[3] = s[3] + dc[3] * (1 - s[3]); }
        d = 0; for (int k = 0; k < 4; ++k) d |= (uint32_t)std::lround(Cl(o[k]) * 255) << (8 * k);
    }
}
void Draw(Image& img, ImDrawData* dd) {
    if (!dd) return;
    for (int n = 0; n < dd->CmdListsCount; ++n) {
        const ImDrawList* dl = dd->CmdLists[n];
        gfx::soft::Now() = gfx::soft::State();
        for (const ImDrawCmd& cmd : dl->CmdBuffer) {
            if (cmd.UserCallback) {
                if (cmd.UserCallback == ImDrawCallback_ResetRenderState) gfx::soft::Now() = gfx::soft::State();
                else cmd.UserCallback(dl, &cmd);
                continue;
            }
            ImVec4 clip(cmd.ClipRect.x - dd->DisplayPos.x, cmd.ClipRect.y - dd->DisplayPos.y, cmd.ClipRect.z - dd->DisplayPos.x, cmd.ClipRect.w - dd->DisplayPos.y);
            const gfx::Texture* tex = (const gfx::Texture*)cmd.GetTexID();
            for (unsigned i = 0; i + 2 < cmd.ElemCount; i += 3) {
                const ImDrawIdx* ix = dl->IdxBuffer.Data + cmd.IdxOffset + i;
                const ImDrawVert* vb = dl->VtxBuffer.Data + cmd.VtxOffset;
                Tri(img, vb[ix[0]], vb[ix[1]], vb[ix[2]], clip, tex, gfx::soft::Now());
            }
        }
    }
}
bool WritePng(const Image& img, const char* path) {
    std::vector<unsigned char> raw; raw.reserve((size_t)img.h * (img.w * 4 + 1));
    for (int y = 0; y < img.h; ++y) { raw.push_back(0); const unsigned char* r = (const unsigned char*)&img.px[(size_t)y * img.w]; raw.insert(raw.end(), r, r + img.w * 4); }
    uLongf zl = compressBound(raw.size()); std::vector<unsigned char> z(zl);
    if (compress2(z.data(), &zl, raw.data(), raw.size(), 6) != Z_OK) return false; z.resize(zl);
    FILE* f = std::fopen(path, "wb"); if (!f) return false;
    auto be = [](unsigned char* p, uint32_t v) { p[0] = v >> 24; p[1] = v >> 16; p[2] = v >> 8; p[3] = v; };
    auto chunk = [&](const char* type, const unsigned char* d, uint32_t n) {
        unsigned char h[8]; be(h, n); memcpy(h + 4, type, 4); fwrite(h, 1, 8, f); if (n) fwrite(d, 1, n, f);
        uLong c = crc32(0, (const Bytef*)type, 4); if (n) c = crc32(c, d, n); unsigned char cc[4]; be(cc, (uint32_t)c); fwrite(cc, 1, 4, f);
    };
    static const unsigned char sig[8] = {137, 80, 78, 71, 13, 10, 26, 10}; fwrite(sig, 1, 8, f);
    unsigned char ih[13]; be(ih, img.w); be(ih + 4, img.h); ih[8] = 8; ih[9] = 6; ih[10] = ih[11] = ih[12] = 0;
    chunk("IHDR", ih, 13); chunk("IDAT", z.data(), (uint32_t)z.size()); chunk("IEND", nullptr, 0);
    fclose(f); return true;
}
} // namespace raster
