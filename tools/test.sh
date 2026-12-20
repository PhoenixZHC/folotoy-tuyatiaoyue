#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
mkdir -p .work/shots
san=(-fsanitize=address,undefined -fno-sanitize-recover=all -static-libasan -static-libubsan -no-pie)
bash tools/cc.sh "${san[@]}" main/{game,render,control,sound}.c tests/unit.c -o .work/unit
.work/unit
bash tools/cc.sh "${san[@]}" main/game.c tests/gameplay.c -o .work/gameplay
.work/gameplay
bash tools/cc.sh main/game.c tests/collection.c -o .work/collection
.work/collection >.work/collection.csv
head -2 .work/collection.csv
bash tools/cc.sh tests/density.c -o .work/density
.work/density >.work/density.csv
head -2 .work/density.csv
bash tools/cc.sh "${san[@]}" main/game.c main/control.c tests/modes.c -o .work/modes
.work/modes
bash tools/cc.sh "${san[@]}" main/game.c main/control.c tests/controls_long.c -o .work/controls_long
.work/controls_long
bash tools/display_host.sh
bash tools/cc.sh "${san[@]}" main/game.c tests/flight.c -o .work/flight
.work/flight
REPLAY_STARS=1 .work/flight
bash tools/cc.sh "${san[@]}" main/game.c main/render.c tests/effects.c -o .work/effects
.work/effects
python3 tools/effects.py
bash tools/cc.sh tests/layout.c -o .work/layout
.work/layout >.work/layout.json
bash tools/cc.sh main/game.c main/render.c tests/shots.c -o .work/shots/run
.work/shots/run
python3 tools/screens.py .work/shots
