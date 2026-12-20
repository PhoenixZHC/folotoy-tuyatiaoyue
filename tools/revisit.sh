#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p .work/revisit
if (( $# )); then routes="$*"; else
    routes=$(python3 - <<'PY'
import json
with open('.work/campaign/report.json') as f:
    frames=json.load(f)['frames']
with open('.work/campaign/flights.json') as f:
    # A fast win can leave the second guardian without an attack screenshot.
    print(*(r['route'] for r in json.load(f) if r['page']==7 and
            (r['stars']<3 or (r['route']==10 and 'attack01' not in frames))))
PY
    )
fi
if [[ -z "$routes" ]]; then exit 0; fi
# A host save just before route 60 also permits replaying routes 57 to 59.
if [[ "$routes" =~ (57|58|59|60) ]]; then
    bash tools/cc.sh main/game.c tests/flight.c -o .work/progress
    EXPORT_PROGRESS=1 .work/progress >.work/sector-host.log
    source tools/env.sh
    printf 'key,type,encoding,value\ncloudpost,namespace,,\nsave,file,binary,.work/save59.dat\n' >.work/sector59.csv
    python "$IDF_PATH/components/nvs_flash/nvs_partition_generator/nvs_partition_gen.py" generate .work/sector59.csv .work/sector59.bin 0x6000
fi
pids=()
for route in $routes; do
    start=$(( (route+3)/5*5 ))
    if (( start>55 )); then start=59; fi
    opening=0
    if ((route==10 || route==53)); then opening=55; fi
    dodge=0
    if ((route==40)); then dodge=50; fi
    if ((route==50)); then dodge=58; fi
    DODGE=$dodge OPENING=$opening CAMPAIGN=1 PERFECT=1 START_ROUTE="$start" REVISIT="$route" LEVELS="$route" RESULT=".work/revisit/r$route" node tests/sim.mjs >".work/revisit/$route.log" 2>&1 &
    pids+=($!)
done
failed=0
for pid in "${pids[@]}"; do wait "$pid" || failed=1; done
exit "$failed"
