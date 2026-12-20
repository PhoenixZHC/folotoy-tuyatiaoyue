#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p .work/sim dist
if [ ! -f .work/sim/pemu_wasm.wasm ]; then
  tar xzf "${SIM_ARCHIVE:-$HOME/.local/share/passportsim/downloads/passportsim-1.0.3-web.tar.gz}" --strip-components=1 -C .work/sim
fi
bash tools/test.sh | tee .work/host.log
bash tools/audio.sh
bash tools/storage_host.sh | tee .work/storage.log
bash tools/cc.sh main/game.c main/control.c tests/modes.c -o .work/modes_long
LONG_SPRINT=1 .work/modes_long | tee .work/modes_long.log
bash tools/build.sh
RECORD=1 node tests/sim.mjs
RESPONSE=1 RESULT=.work/response node tests/sim.mjs
MIXER=1 RECORD=1 RESULT=.work/mixer node tests/sim.mjs
PHASE_SWEEP=1 RESPONSE=1 RESULT=.work/sweep212 node tests/sim.mjs
FEEDBACK=1 RESULT=.work/feedback node tests/sim.mjs
WARDROBE=1 RESULT=.work/wardrobe node tests/sim.mjs
POWER=1 LEVELS=1 RESULT=.work/power node tests/sim.mjs
BILINGUAL=1 LEVELS=1 RESULT=.work/bilingual node tests/sim.mjs
ENDLESS=1 RESULT=.work/endless node tests/sim.mjs
IDLE=1 RESULT=.work/idle node tests/sim.mjs
if [[ ${RUN_SECTORS:-0} == 1 ]]; then
  bash tools/sectors.sh
  bash tools/revisit.sh
  bash tools/guardian.sh
  bash tools/beetles.sh
  CAMPAIGN=1 START_ROUTE=30 LEVELS=31 BRANCH=1 RESULT=.work/branch node tests/sim.mjs
else
  CAMPAIGN=1 RESULT=.work/campaign node tests/sim.mjs
fi
if [[ ${RUN_PERFECT:-0} == 1 ]]; then
  CAMPAIGN=1 PERFECT=1 RESULT=.work/perfect node tests/sim.mjs
fi
bash tools/replay.sh
bash tools/stamps.sh
bash tools/showcase.sh
bash tools/motion.sh
bash tools/challenges.sh
bash tools/duels.sh
if [[ ${RUN_DISPLAY_LAB:-0} == 1 ]]; then python3 tools/display_lab.py; fi
python3 tools/player.py
if [[ ${RUN_BROWSER:-0} == 1 ]]; then
  node tests/stamps.cjs | tee .work/stamps.log
  node tests/listen.cjs | tee .work/listen.log
  node tests/browser.cjs | tee .work/browser.log
fi
python3 tools/release.py
