#pragma once
// The harness's graphics backend: textures are RGBA8 buffers in memory, drawn by raster.cpp.
#include "gfx.h"
#include <cstdint>
#include <vector>

namespace gfx {
struct Texture { int w = 0, h = 0; std::vector<uint32_t> px; };   // RGBA (R in the low byte, as ImGui's colours)
namespace soft {
Tex FromRGBA(int w, int h, const unsigned char* rgba);   // (the font atlas)
struct State { bool additive = false, noAlpha = false, mapBorder = false; };
State& Now();
}
}
