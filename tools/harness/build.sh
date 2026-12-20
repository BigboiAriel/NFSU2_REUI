#!/bin/sh
# Builds tools/harness/build/reui_shot (Linux): REUI's core with a software renderer, to draw layouts / menu pages
# into PNGs with no game and no GPU. Needs g++, zlib; ImGui / nanosvg come from the main build's third_party/.
set -e
cd "$(dirname "$0")"
R=../..
TP=$R/third_party
[ -d "$TP/imgui" ] || git clone -q --depth 1 --branch v1.90.4 https://github.com/ocornut/imgui.git "$TP/imgui"
[ -d "$TP/nanosvg" ] || { git clone -q https://github.com/memononen/nanosvg.git "$TP/nanosvg" && git -C "$TP/nanosvg" checkout -q 239e102ec2c691f2902e20ace2ed36ee4a35cfe6; }
mkdir -p build/obj build/gen
python3 -I $R/tools/bake_prefabs.py $R/games/nfsu2/prefabs build/gen/baked_prefabs.inc >/dev/null
CXX=${CXX:-g++}
FLAGS="-std=c++17 -O2 -w -Icompat -I. -Ibuild/gen -I$R/core -I$TP/imgui -I$TP/nanosvg/src"
for f in $R/core/uied.cpp $R/core/vecart.cpp $R/core/shapes.cpp $R/render/rex/shapes_gpu_rex.cpp gfx_soft.cpp raster.cpp main.cpp \
         $TP/imgui/imgui.cpp $TP/imgui/imgui_draw.cpp $TP/imgui/imgui_tables.cpp $TP/imgui/imgui_widgets.cpp; do
  o=build/obj/$(basename "$f" .cpp).o
  if [ ! -f "$o" ] || [ "$f" -nt "$o" ] || [ "$f" = "$R/core/uied.cpp" ]; then $CXX $FLAGS -c "$f" -o "$o" & fi
done
wait
$CXX -o build/reui_shot build/obj/*.o -lz -lpthread
echo "built tools/harness/build/reui_shot"
