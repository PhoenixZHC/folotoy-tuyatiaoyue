#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p .work/soundtrack dist
bash tools/cc.sh -fsanitize=address,undefined -fno-sanitize-recover=all -static-libasan -static-libubsan -no-pie main/game.c main/sound.c tests/audio.c -o .work/audio
.work/audio | tee .work/audio.log
python3 tools/listen.py
