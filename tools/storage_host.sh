#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p .work/storage
sed -n '/^static void load_game(void){/,/^}/p; /^static void persist(void){/,/^}/p; /^static void fuel(void \*arg){/,/^}/p' main/main.c >.work/storage/functions.inc
bash tools/cc.sh -I.work/storage -Wno-unused-parameter -fsanitize=address,undefined -fno-sanitize-recover=all -static-libasan -static-libubsan -no-pie main/game.c tests/storage_host.c -o .work/storage/test
.work/storage/test
