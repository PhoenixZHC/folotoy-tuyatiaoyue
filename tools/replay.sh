#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p .work/manual dist
RECORD=1 REPLAY=1 LEVELS=1 RESULT=.work/manual node tests/sim.mjs >.work/replay.log 2>&1
ffmpeg -y -v error -f rawvideo -pixel_format rgb565le -video_size 240x320 -framerate 30 -i .work/manual/flight.raw \
  -itsoffset 0.324 -f s16le -ar 16000 -ac 1 -i .work/manual/mono.pcm \
  -ss 0.5 -shortest -vf scale=720:960:flags=neighbor -c:v libx264 -preset fast -crf 15 -pix_fmt yuv420p \
  -c:a aac -b:a 96k -movflags +faststart dist/first-flight.mp4
ffprobe -v error -show_entries stream=codec_name,width,height,duration -of compact dist/first-flight.mp4
