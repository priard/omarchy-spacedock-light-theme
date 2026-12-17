#!/usr/bin/env bash
# Run from the repository root.
set -euo pipefail
target=${1:-all}
case "$target" in
  all|paintings|stills|intro|loop|unlock) ;;
  *) echo "Usage: $0 [all|paintings|stills|intro|loop|unlock]" >&2; exit 1 ;;
esac
mkdir -p build backgrounds/intros editions/{16x9,16x10}

if [[ $target == paintings || $target == all ]]; then
  artwork/paintings.sh
fi

[[ $target == paintings ]] && exit 0
export OMP_NUM_THREADS=${OMP_NUM_THREADS:-16}
g++ -std=c++20 -Wall -Wextra -O3 -march=native -ffast-math -fopenmp -fPIC \
  artwork/horizon.cpp -o build/horizon $(pkg-config --cflags --libs Qt6Gui Qt6Core)

if [[ $target == stills || $target == all ]]; then
  build/horizon intro 2160 0 4.5 > build/horizon.png
  magick build/horizon.png -quality 98 backgrounds/1-horizon.webp
  magick build/horizon.png -gravity center -crop 3840x2160+0+0 +repage -quality 98 editions/16x9/1-horizon.webp
  magick build/horizon.png -gravity center -crop 3456x2160+0+0 +repage -quality 98 editions/16x10/1-horizon.webp
fi

encode() {
  local scene=$1 size=$2 rate=$3 count=$4 out=$5
  shift 5
  build/horizon "$scene" "${size#*x}" "$rate" "$count" |
    ffmpeg -y -v error -f rawvideo -video_size "$size" -framerate "$rate" -pixel_format bgra -i - \
      -vf 'scale=out_color_matrix=bt709:out_range=tv:flags=accurate_rnd+full_chroma_int,setsar=1' \
      -an -colorspace bt709 -color_trc bt709 -color_primaries bt709 -color_range tv \
      "$@" -movflags +faststart "build/$scene.mp4"
  mv "build/$scene.mp4" "$out.mp4"
}

if [[ $target == intro || $target == all ]]; then
  encode intro 5120x1440 60 270 backgrounds/intros/1-horizon \
    -c:v hevc_nvenc -pix_fmt p010le -tag:v hvc1 -profile:v main10 -preset p6 \
    -rc vbr -cq 16 -b:v 0 -g 90 -bf 3 -spatial-aq 1
fi

if [[ $target == unlock || $target == all ]]; then
  mkdir -p extras/lock
  encode unlock 3840x1080 60 120 extras/lock/spacedock-light-horizon \
    -c:v libx264 -pix_fmt yuv420p -preset slow -crf 15 -g 60 -threads 14
fi

if [[ $target == loop || $target == all ]]; then
  encode loop 3840x1080 30 480 backgrounds/4-drift \
    -c:v libx265 -pix_fmt yuv420p10le -tag:v hvc1 -preset fast -crf 16 -g 120 \
    -x265-params 'pools=14:log-level=error'
fi
