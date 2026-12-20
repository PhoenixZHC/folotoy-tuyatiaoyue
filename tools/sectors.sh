#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p .work/campaign
bash tools/cc.sh main/game.c tests/flight.c -o .work/progress
EXPORT_PROGRESS=1 .work/progress >.work/sector-host.log
source tools/env.sh
pids=()
for n in $(seq 55 -5 0); do
    if ((n)); then
        printf 'key,type,encoding,value\ncloudpost,namespace,,\nsave,file,binary,.work/save%d.dat\n' "$n" >".work/sector$n.csv"
        python "$IDF_PATH/components/nvs_flash/nvs_partition_generator/nvs_partition_gen.py" generate ".work/sector$n.csv" ".work/sector$n.bin" 0x6000
    fi
    CAMPAIGN=1 START_ROUTE="$n" LEVELS=$((n+5)) RESULT=".work/campaign/block$n" node tests/sim.mjs >".work/campaign/block$n.log" 2>&1 &
    pids+=($!)
done
failed=0
for pid in "${pids[@]}"; do wait "$pid" || failed=1; done
if ((failed)); then exit 1; fi
python3 tools/combine.py
