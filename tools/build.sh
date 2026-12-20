#!/usr/bin/env bash
set -e
cd "$(dirname "$0")/.."
source tools/env.sh
idf.py -B build -DPOST_SIMULATE_QMI=OFF build
idf.py -B build merge-bin -o "$PWD/build/cloudpost-full.bin"
