"""Build isolated, instrumented display variants. No board access or changes to shipping code."""
import hashlib,json,math,os,re,shutil,subprocess
from pathlib import Path
lab=Path('.work/lab')
lab.mkdir(parents=True,exist_ok=True)
for d in ['main','tools','components']:
    shutil.copytree(d,lab/d,dirs_exist_ok=True,ignore=shutil.ignore_patterns('__pycache__'))
for f in ['CMakeLists.txt','partitions.csv','sdkconfig.defaults']:
    shutil.copy(f,lab/f)
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
subprocess.run(['bash','tools/cc.sh','main/game.c','tests/steer.c','-o','.work/lab/steer'],check=True)
(lab/'main/steer.inc').write_bytes(subprocess.check_output([lab/'steer']))
main=Path('main/main.c').read_text()
header=Path('main/game.h').read_text()
out=[]
frames=set()
for rows in [20,16,32]:
    (lab/'main/game.h').write_text(header.replace('ROWS=32',f'ROWS={rows}'))
    for mode in ['dirty','double','single']:
        name=f'{mode}{rows}'
        src=main[:main.index('    int key=0,changes=0')]+Path('tests/display_lab.c').read_text()+'\n}\n'
        src='#include <stdio.h>\n'+src.replace('static void persist(void)','static void __attribute__((unused)) persist(void)')
        if mode!='dirty':
            src=src[:src.index('    static Pair *history')]+src[src.index('    if(!drain())return -1;'):]
            src=src[:src.index('        Pair *prev=')]+ '        Pair *prev=NULL;\n'+src[src.index('        int width=right-left;'):]
            src=src.replace('first=false;','').replace('first=true;','')
        if mode=='single':
            src=src.replace('pixels[2][ROWS*W]','pixels[1][ROWS*W]').replace('slot^=1;','drain();')
        (lab/'main/main.c').write_text(src)
        dest=lab/name
        dest.mkdir(exist_ok=True)
        with (dest/'build.log').open('w') as log:
            subprocess.run(['bash','tools/build.sh'],cwd=lab,stdout=log,stderr=subprocess.STDOUT,check=True)
        with (dest/'sim.log').open('w') as log:
            subprocess.run(['node','tests/sim.mjs'],env=dict(os.environ,RESULT=str(dest),FW=str(lab/'build'),DISPLAY_LAB='1'),stdout=log,stderr=subprocess.STDOUT,check=True)
        log=(dest/'serial.log').read_text()
        meta=re.search(r'BENCH bytes=(\d+) high=(\d+) minheap=(\d+) dma=(\d+)',log)
        nums=sorted(int(n) for batch in re.findall(r'POST: samples([ 0-9]+)',log) for n in batch.split())
        assert len(nums)==360 and meta
        size,high,heap,dma=map(int,meta.groups())
        assert high>900
        if mode!='dirty':assert size==153600*360
        digest=sha(dest/'final.rgb')
        frames.add(digest)
        row=dict(mode=mode,rows=rows,frames=len(nums),bytes=size,high=high,minheap=heap,dma=dma,
                 p50=nums[179],p95=nums[341],p99=nums[356],peak=nums[-1],over=sum(x>33333 for x in nums),
                 frame=digest,binary=sha(lab/'build/cloudpost-full.bin'))
        print(name,row,flush=True)
        out.append(row)
assert len(frames)==1
(lab/'results.json').write_text(json.dumps(dict(sources={p:sha(p) for p in ['main/sound.c','main/score.inc','main/game.c','main/game.h','main/main.c','main/render.c','main/art.inc','tests/display_lab.c','tests/steer.c','tools/display_lab.py']},results=out),indent=2)+'\n')
