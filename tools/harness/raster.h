#pragma once
#include "imgui.h"
#include <cstdint>
#include <cstring>
#include <vector>
namespace raster {
struct Image { int w = 0, h = 0; std::vector<uint32_t> px; Image(int w_, int h_, uint32_t bg) : w(w_), h(h_), px((size_t)w_ * h_, bg) {} };
void Draw(Image& img, ImDrawData* dd);
bool WritePng(const Image& img, const char* path);
}
