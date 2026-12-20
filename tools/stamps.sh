#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p .work/edge dist
RECORD=1 STAMP_EDGE=1 CAMPAIGN=1 LEVELS=1 RESULT=.work/edge node tests/sim.mjs >.work/edge.log 2>&1
ffmpeg -y -v error -f rawvideo -pixel_format rgb565le -video_size 240x320 -framerate 30 -i .work/edge/flight.raw \
  -itsoffset 0.324 -f s16le -ar 16000 -ac 1 -i .work/edge/mono.pcm \
  -shortest -c:v libx264 -threads 4 -preset slow -crf 12 -pix_fmt yuv420p -g 30 \
  -c:a aac -b:a 96k -movflags +faststart .work/edge/edge.mp4
python3 tools/stamps.py
