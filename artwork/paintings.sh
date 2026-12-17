#!/usr/bin/env bash
# Rebuild Liftoff from the repository root.
set -euo pipefail
mkdir -p build/scale backgrounds editions/{16x9,16x10}
painting=artwork/liftoff-wide.png
scaled=build/scale/liftoff-wide.png
if [[ ! $scaled -nt $painting ]]; then
  "${REALESRGAN:-realesrgan-ncnn-vulkan}" -i "$painting" -o "$scaled" -n realesrgan-x4plus -t 512
fi

# Blend back a little original brushwork at the same framing as the 4x pass.
# Use the blue channel to lighten the sky without lifting the cliff shadows.
# The rocket sits at x=4616. Both full-height crops put it about 72% across.
magick "$scaled" -crop 8688x2444+0+320 +repage -filter Lanczos -resize '7680x2160!' \
  \( "$painting" -crop 2172x611+0+80 +repage -filter Mitchell -resize '7680x2160!' \) \
  -compose Blend -define compose:args=20 -composite +define compose:args \
  \( +clone -channel R -gamma 1.37 +channel -channel G -gamma 1.31 +channel \) \
  \( -clone 0 -channel B -separate +channel -level 60%,84% \) -compose Over -composite \
  -depth 8 PNG24:build/scale/daylight.png

g++ -std=c++20 -Wall -Wextra -O3 -fPIC artwork/liftoff.cpp -o build/liftoff-print \
  $(pkg-config --cflags --libs Qt6Gui Qt6Core)

# Register both detail paintings before adding a single layer of print grain.
# Derive all crops from the full-size print to avoid recompressing the WebP.
build/liftoff-print build/scale/daylight.png "${GRAIN:-0.65}" build/scale/print.png
magick build/scale/print.png -quality 97 -define webp:use-sharp-yuv=true \
  -write backgrounds/3-liftoff.webp \
  \( +clone -crop 3840x2160+1852+0 +repage -write editions/16x9/3-liftoff.webp +delete \) \
  -crop 3456x2160+2112+0 +repage editions/16x10/3-liftoff.webp
