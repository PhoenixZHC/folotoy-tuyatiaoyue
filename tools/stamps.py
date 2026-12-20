"""Build the bilingual offline flight viewer from the input trace and matching capture."""
from pathlib import Path
import base64, json, re
from dusk import scene

def render():
    root=Path('.work/edge')
    keys=json.loads((root/'keys.json').read_text())
    run=json.loads((root/'report.json').read_text())
    assert run['complete'] and keys[3][1]==0 and keys[4][1]==2
    assert keys==sorted(keys,key=lambda k:k[0]) and {v for _,v in keys}=={0,1,2,3}
    step=int(next(s.split()[-1] for s in run['passed'] if s.startswith('stamp star at step ')))
    win=int(re.search(r'\((\d+)\) POST: ui=7 ',(root/'serial.log').read_text())[1])
    start=keys[3][0]+44
    cues=[start-100,start+step*49-1700,win-3100]
    assert 0<cues[0]<cues[1]<cues[2]<run['ms']
    html=Path('tools/stamps.html').read_text()
    for token,value in [('SKY',scene()),('VIDEO',(root/'edge.mp4').read_bytes())]:
        html=html.replace('__'+token+'__',base64.b64encode(value).decode())
    return html.replace('__KEYS__',json.dumps(keys)).replace('__CUES__',json.dumps(cues))

if __name__=='__main__':
    Path('dist/StampFlight.html').write_text(render())
