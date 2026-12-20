#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p dist
for n in 5 10 15; do
    record=()
    if ((n==5)); then record=(RECORD=1 BEETLE_VIDEO=1); fi
    env "${record[@]}" CAMPAIGN=1 BEETLES=1 START_ROUTE="$n" LEVELS=$((n+1)) RESULT=".work/beetles$n" node tests/sim.mjs >".work/beetles$n.log" 2>&1
done
ffmpeg -y -v error -f rawvideo -pixel_format rgb565le -video_size 240x320 -framerate 30 -i .work/beetles5/flight.raw \
  -itsoffset 0.324 -f s16le -ar 16000 -ac 1 -i .work/beetles5/mono.pcm \
  -ss 1.3 -shortest -vf scale=720:960:flags=neighbor -c:v libx264 -preset fast -crf 15 -pix_fmt yuv420p \
  -c:a aac -b:a 96k -movflags +faststart dist/beetles.mp4
