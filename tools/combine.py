"""Validate and aggregate the independent five-route firmware runs."""
from hashlib import sha256
from pathlib import Path as P
import json,shutil
root=P('.work/campaign')
def digest(data):return sha256(data).hexdigest()
def save(path,data):path.write_text(json.dumps(data,ensure_ascii=False,indent=2)+'\n')
image=P('build/cloudpost-full.bin').read_bytes()
elf=digest(P('build/cloudpost.elf').read_bytes())
sim=digest(P('.work/sim/pemu_wasm.wasm').read_bytes())
report=dict(complete=True,mode='12 blocks with NVS progress from the host campaign',passed=[],frames={},
            ms=0,samples=0,peak=0,sha256=digest(image),elf=elf,sim=sim,blocks=[])
flights=[]
logs=[]
assert image[0x9000:0xf000]==b'\xff'*0x6000
for n in range(0,60,5):
    src=root/f'block{n}'
    r=json.loads((src/'report.json').read_text())
    flight=json.loads((src/'flights.json').read_text())
    assert [f['route'] for f in flight if f['page']==7]==list(range(n+1,n+6))
    for key in ('complete','sha256','elf','sim'):assert r[key]==report[key]
    flash=image
    if n:
        nvs=P(f'.work/sector{n}.bin').read_bytes()
        savefile=P(f'.work/save{n}.dat').read_bytes()
        assert len(nvs)==0x6000 and len(savefile)==76 and savefile[68]==n
        assert savefile in nvs
        flash=image[:0x9000]+nvs+image[0xf000:]
    assert r['flash']==digest(flash)
    for name,sha in r['frames'].items():
        file=src/(name+'.rgb')
        assert digest(file.read_bytes())==sha
        if name not in report['frames']:
            shutil.copy(file,root/file.name)
            report['frames'][name]=sha
    report['blocks'].append(dict(start=n+1,flash=r['flash'],ms=r['ms'],attempts=len(flight)))
    report['passed']+=r['passed']
    report['ms']+=r['ms']
    report['peak']=max(report['peak'],r['peak'])
    report['samples']+=r['samples']
    logs.append(f'\n--- sector {1+n//5} ---\n'+(src/'serial.log').read_text())
    flights.extend(flight)
(root/'serial.log').write_text(''.join(logs))
save(root/'report.json',report)
save(root/'flights.json',flights)
print('Verified 12 independent campaigns, 60 deliveries,',len(flights),'attempts')
