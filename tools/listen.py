"""Build an offline listening room and a short sampler from the C mixer."""
from pathlib import Path
import base64, io, json, wave, subprocess, hashlib, zipfile, array, math
import sprites,dusk
src=Path('.work/soundtrack')
dest=Path('dist')
dest.mkdir(exist_ok=True)
titles=['首页 · 起飞前','晨风港','樱花町','碧海湾','落日城','青松谷','紫月岛','初雪岭','金砂镇','星灯巷','翡翠林','晚霞原','银河站','守卫 · 迎战','守卫 · 决战']
english=['Before Takeoff','Dawn Harbor','Cherry Hill','Azure Bay','Sunset City','Pine Valley','Moon Isle','Snow Peak','Gold Sands','Starlight Lane','Jade Forest','Dusk Prairie','Galaxy Depot','Air Patrol','Final Approach']
fx=['选择','跳跃','弹簧','邮票','强化','受伤','送达','坠落','碎台','火箭','踩怪','传送','里程碑','滑翔','纸飞机','警报','击破']+['连击 '+str(i) for i in range(1,9)]+['破盾','命中','获得护盾','调节']
efx=['Select','Jump','Spring','Stamp','Power','Damage','Delivered','Fall','Crumble','Rocket','Stomp','Warp','Milestone','Glide','Plane','Warning','Victory']+['Combo '+str(i) for i in range(1,9)]+['Shield pop','Impact','Shield','Adjust']
def pcm(prefix,i):return (src/f'{prefix}{i:02d}.pcm').read_bytes()
def wav(data):
    f=io.BytesIO()
    with wave.open(f,'wb') as w:
        w.setparams((1,2,16000,0,'NONE',''))
        w.writeframes(data)
    return f.getvalue()
def b64(data):return base64.b64encode(data).decode()
def stamp(img):
    f=io.BytesIO()
    img.save(f,format='PNG')
    return b64(f.getvalue())
def sha(path):return hashlib.sha256(Path(path).read_bytes()).hexdigest()
def measure(data):
    s=array.array('h',data)
    return dict(seconds=len(s)/16000,peak=max(map(abs,s)),rms=round(math.sqrt(sum(v*v for v in s)/len(s)),2),sha256=hashlib.sha256(data).hexdigest())
def mp3(data):
    return subprocess.check_output(['ffmpeg','-v','error','-f','s16le','-ar','16000','-ac','1','-i','-','-codec:a','libmp3lame','-b:a','64k','-f','mp3','-'],input=data)
def fade(data):
    a=array.array('h',data)
    for i in range(4800):a[-i-1]=int(a[-i-1]*i/4800)
    return a.tobytes()
pieces=[];pads=[];report={}
with zipfile.ZipFile(dest/'CloudPost-audio.zip','w',zipfile.ZIP_DEFLATED,compresslevel=5) as archive:
    for prefix,zh,en,result in [('track',titles,english,pieces),('fx',fx,efx,pads)]:
        for i,(name,title) in enumerate(zip(zh,en),1):
            raw=pcm(prefix,i)
            rec=measure(raw)
            report[f'{prefix}{i:02d}']=rec
            archive.writestr(f'{prefix}/{i:02d} {name}.wav',wav(raw))
            result.append([name,title,rec['seconds'],b64(mp3(fade(raw)) if prefix=='track' else wav(raw))])
assert len(set(x['sha256'] for x in report.values()))==44
preview=b''.join(fade(pcm('track',n)[:8*32000]) for n in (1,2,4,7,14,15))
preview+=b''.join(pcm('fx',n)+bytes(4800) for n in [2,3,4,28,26,6,16,17,*range(18,26),7])
(dest/'CloudPost-sampler.mp3').write_bytes(mp3(preview))
html=Path('tools/listen.html').read_text().replace('__TRACKS__',json.dumps(pieces,ensure_ascii=False)).replace('__PADS__',json.dumps(pads,ensure_ascii=False))
html=html.replace('__STAMP__',stamp(sprites.badge())).replace('__SKY__',b64(dusk.scene())).replace('__SHIP__',stamp(sprites.balloon()))
(dest/'Music.html').write_text(html)
paths=['tools/score.py','main/score.inc','main/game.c','main/game.h','main/sound.c','tools/listen.py','tools/listen.html','tests/audio.c','dist/CloudPost-sampler.mp3','dist/CloudPost-audio.zip','dist/Music.html']
Path('.work/soundtrack.json').write_text(json.dumps(dict(assets=report,hashes={p:sha(p) for p in paths}),indent=2)+'\n')
print('Verified 44 distinct sounds. Music duration',sum(t[2] for t in pieces))
