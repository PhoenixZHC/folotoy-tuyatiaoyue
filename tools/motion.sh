#!/usr/bin/env bash
set -e
cd "$(dirname "$0")/.."
source tools/env.sh
idf.py -B build-motion -DPOST_SIMULATE_QMI=ON build
idf.py -B build-motion merge-bin -o "$PWD/build-motion/cloudpost-full.bin"
FW=build-motion RESULT=.work/motion MOTION=1 node tests/sim.mjs
