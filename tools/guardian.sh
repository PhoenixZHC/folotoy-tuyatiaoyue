#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p .work/guardian dist
RECORD=1 GUARD_VIDEO=1 CAMPAIGN=1 PERFECT=1 START_ROUTE=5 LEVELS=5 REVISIT=5 RESULT=.work/guardian node tests/sim.mjs >.work/guardian.log 2>&1
# Keep the approach, fight and delivery from the final successful flight.
skip=$(python3 -c "import os; print(max(0,os.stat('.work/guardian/flight.raw').st_size/153600/30-16))")
ffmpeg -y -v error -f rawvideo -pixel_format rgb565le -video_size 240x320 -framerate 30 -i .work/guardian/flight.raw \
  -itsoffset 0.324 -f s16le -ar 16000 -ac 1 -i .work/guardian/mono.pcm \
  -ss "$skip" -shortest -vf scale=720:960:flags=neighbor -c:v libx264 -preset fast -crf 15 -pix_fmt yuv420p \
  -c:a aac -b:a 96k -movflags +faststart dist/guardian.mp4
