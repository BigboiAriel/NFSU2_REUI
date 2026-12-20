#!/bin/sh
# Draws every phone page with the screenshot harness into build/phone_shots/*.png (sample values from samples/values.txt).
# Fonts: put SpaceGrotesk-Bold.ttf, SpaceGrotesk-Medium.ttf, IBMPlexMono-SemiBold.ttf in $FONTS (default /tmp/reui_fonts):
#   https://github.com/floriankarsten/space-grotesk (fonts/ttf/static), https://github.com/google/fonts (ofl/ibmplexmono)
set -e
cd "$(dirname "$0")"
R=../../..
FONTS=${FONTS:-/tmp/reui_fonts}
DATA=/tmp/reui_phone_data/
[ -x $R/tools/harness/build/reui_shot ] || $R/tools/harness/build.sh
python3 -I make_phone_layout.py phone_layout.txt >/dev/null
mkdir -p "$DATA/vector" $R/build/phone_shots && rm -rf "$DATA/vector/phone" && cp -r vector/phone "$DATA/vector/phone"
$R/tools/harness/build/reui_shot --layout phone_layout.txt --data "$DATA" --list 2>/dev/null | while read -r pg; do
  out=$R/build/phone_shots/$(echo "$pg" | tr '/ ' '__').png
  $R/tools/harness/build/reui_shot --layout phone_layout.txt --data "$DATA" --page "$pg" --size 2560x1440 --fonts "$FONTS" \
    --tokens samples/values.txt --out "$out" 2>/dev/null
done
ls $R/build/phone_shots
