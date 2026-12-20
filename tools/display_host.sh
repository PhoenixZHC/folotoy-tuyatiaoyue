#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p .work/check-display
sed -n '/^static int draw(void){/,/^}/p' main/main.c >.work/check-display/draw.inc
bash tools/cc.sh main/game.c tests/steer.c -o .work/check-display/steer
.work/check-display/steer >.work/check-display/steer.inc
bash tools/cc.sh -I.work/check-display -fsanitize=address,undefined -fno-sanitize-recover=all -static-libasan -static-libubsan -no-pie main/game.c main/render.c tests/display_host.c -o .work/check-display/run
.work/check-display/run
NO_HISTORY=1 .work/check-display/run
