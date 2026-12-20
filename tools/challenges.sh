#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p .work/rush .work/trials dist
bash tools/cc.sh main/game.c tests/flight.c -o .work/progress24
EXPORT_PROGRESS=1 .work/progress24 >.work/unlock.log
source tools/env.sh
printf 'key,type,encoding,value\ncloudpost,namespace,,\nsave,file,binary,.work/save60.dat\n' >.work/sector60.csv
python "$IDF_PATH/components/nvs_flash/nvs_partition_generator/nvs_partition_gen.py" generate .work/sector60.csv .work/sector60.bin 0x6000
CAMPAIGN=1 TRIALS=1 RESULT=.work/trials node tests/sim.mjs >.work/trials.log 2>&1 &
pid=$!
CAMPAIGN=1 RUSH=1 RECORD=1 RUSH_VIDEO=1 START_ROUTE=60 RESULT=.work/rush node tests/sim.mjs >.work/rush.log 2>&1
ffmpeg -y -v error -f rawvideo -pixel_format rgb565le -video_size 240x320 -framerate 30 -i .work/rush/flight.raw \
  -itsoffset 0.324 -f s16le -ar 16000 -ac 1 -i .work/rush/mono.pcm \
  -ss 1.3 -shortest -vf scale=720:960:flags=neighbor -c:v libx264 -threads 4 -preset fast -crf 15 -pix_fmt yuv420p \
  -c:a aac -b:a 96k -movflags +faststart dist/rush.mp4
wait "$pid"
