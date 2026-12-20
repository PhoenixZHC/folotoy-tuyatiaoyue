"""Assemble only the image used by the normal-board simulation, and validate its parts."""
import csv,base64,hashlib,json,re,shutil,struct,subprocess,wave,zipfile
from pathlib import Path as P
from screens import sheet
from guard_reel import build as guard_reel
from stamps import render as stamp_viewer
D=P('dist')
D.mkdir(exist_ok=True)
E=D/'evidence'
E.mkdir(exist_ok=True)
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def write(p,data):p.write_text(json.dumps(data,ensure_ascii=False,indent=2)+'\n')
def check(src,expected):
    result=json.loads((src/'report.json').read_text())
    assert result['complete'] and result['sha256']==sha(expected/'cloudpost-full.bin')
    assert result['elf']==sha(expected/'cloudpost.elf')
    assert result['sim']==sha(P('.work/sim/pemu_wasm.wasm'))
    assert result['peak']>0
    for frame,digest in result['frames'].items():
        assert sha(src/(frame+'.rgb'))==digest
    files=['serial.log','report.json']
    if (src/'flights.json').exists():files.append('flights.json')
    for name in files:shutil.copy(src/name,E/(src.name+'-'+name))
    return result
def archive(target,files):
    with zipfile.ZipFile(target,'w',zipfile.ZIP_DEFLATED,compresslevel=7) as z:
        for path,name in files:z.write(path,name)
    with zipfile.ZipFile(target) as z:assert z.testzip() is None
build=P('build')
image=build/'cloudpost-full.bin'
data=image.read_bytes()
files=['cloudpost-full.bin','cloudpost.bin','cloudpost.elf','cloudpost-web.elf','cloudpost.map','bootloader/bootloader.bin',
       'partition_table/partition-table.bin','flash_args','flasher_args.json','project_description.json']
manifest={n:sha(build/n) for n in files}
assert 'motion_bus.c' not in (build/'compile_commands.json').read_text()
assert '/board/src/bsp_motion.c' in (build/'compile_commands.json').read_text()
for offset,file in [(0,'bootloader/bootloader.bin'),(0x8000,'partition_table/partition-table.bin'),(0x10000,'cloudpost.bin')]:
    raw=(build/file).read_bytes()
    assert raw==data[offset:offset+len(raw)],file
app=(build/'cloudpost.bin').read_bytes()
assert app[0]==data[0]==0xe9 and len(data)==0x10000+len(app)
assert struct.unpack_from('<I',app,32)[0]==0xabcd5432
assert app[32+144:32+176].hex()==manifest['cloudpost.elf']
html=(D/'CloudPost.html').read_bytes()
for path in [image,build/'cloudpost-web.elf',P('.work/sim/pemu_wasm.wasm')]:
    assert base64.b64encode(path.read_bytes()) in html
for part in files[:2]:shutil.copy(build/part,D)
write(E/'manifest.json',manifest)
archive(D/'CloudPost-debug.zip',[(build/f,f) for f in files]+[(E/'manifest.json','manifest.json'),(P('sdkconfig'),'sdkconfig')])
for job in ['accept','wardrobe','campaign','idle','mixer','power','motion','manual','feedback','bilingual','showcase','endless','response']:
    report=check(P('.work')/job,P('build-motion') if job=='motion' else build)
    if job!='campaign' or 'blocks' not in report:assert report['flash']==report['sha256']
    if job=='feedback':assert 'one rebound before pink ledge fractures' in report['passed']
    if job=='mixer':
        assert {'longName','disabled','zero','max','fx90','bootMix','englishMix'}<=set(report['passed'])
        assert any('power restore 60/40/90' in event for event in report['passed'])
    if job=='motion':
        assert 'automatic tilt restored on retry' in report['passed']
        assert 'two tilt losses, sensitivity shortcut, retry and saved level' in report['passed']
    if job=='idle':assert '5 minute idle' in report['passed']
    print(job,report['ms'],len(report['passed']))
latency=P('.work/response/response.json')
measurements=json.loads(latency.read_text())
assert all(sum(x['kind']==kind for x in measurements)==15 for kind in ['press','release','reverse'])
assert all(x['recognition']<=80 and x['ready']<=200 for x in measurements)
shutil.copy(latency,E/'response.json')
for tag,fw in [('sweep212',build),('sweep29',P('.work/r29/fw'))]:
    run=P('.work')/tag
    if tag=='sweep29':
        run=P('.work/r29/results/sweep29')
        if not (run/'report.json').exists():continue
    r=check(run,fw)
    assert r['flash']==r['sha256']
    samples=json.loads((run/'response.json').read_text())
    assert all(sum(t['kind']==kind for t in samples)==60 for kind in ['press','reverse','release'])
    write(E/(tag+'.json'),samples)
lab=P('.work/lab')
if (lab/'results.json').exists():
    experiment=json.loads((lab/'results.json').read_text())
    for file,digest in experiment['sources'].items():assert sha(P(file))==digest
    assert len(experiment['results'])==9
    samples=[]
    for row in experiment['results']:
        directory=lab/(row['mode']+str(row['rows']))
        rec=json.loads((directory/'report.json').read_text())
        assert rec['complete'] and rec['sha256']==row['binary'] and rec['sim']==sha(P('.work/sim/pemu_wasm.wasm'))
        assert row['frame']==sha(directory/'final.rgb')==rec['frames']['final']
        samples.extend((directory/file,directory.name+'/'+file) for file in ['report.json','serial.log'])
    archive(E/'display-runs.zip',samples)
    shutil.copy(lab/'results.json',E/'display.json')
a=P('.work/accept');c=P('.work/campaign');m=P('.work/motion')
for sim,ref in [('select','route'),('settings','settings'),('guide','help1'),('items','help2'),('clouds','help3'),('combo','help4')]:
    assert (a/(sim+'.rgb')).read_bytes()==P('.work/shots',ref+'.rgb').read_bytes()
for i in range(5,14):
    assert (a/f'guide{i}.rgb').read_bytes()==P('.work/shots',f'help{i}.rgb').read_bytes()
bi=P('.work/bilingual')
for sim,ref in [('enSelect','enroute'),('enSettings','ensettings')]+[('enGuide'+str(i),'enhelp'+str(i)) for i in range(1,14)]:
    assert (bi/(sim+'.rgb')).read_bytes()==P('.work/shots',ref+'.rgb').read_bytes(),sim
sheet([bi/(name+'.rgb') for name in ['focus','enHome','enSelect','enGuide4','enSettings','enPause','enWon','enLost']],D/'languages.png')
power=P('.work/power');end=P('.work/endless')
rush=P('.work/rush');trials=P('.work/trials')
for src in [rush,trials]:
    rec=check(src,build)
    if src==rush:
        progress=P('.work/save60.dat').read_bytes()
        nvs=P('.work/sector60.bin')
        assert len(progress)==76 and progress[67] and progress[68]==59 and progress in nvs.read_bytes()
        assert rec['flash']==hashlib.sha256(data[:0x9000]+nvs.read_bytes()+data[0xf000:]).hexdigest()
        assert '12 consecutive guardians' in rec['passed']
        shutil.copy(nvs,E/'rush.nvs')
        waves=json.loads((rush/'flights.json').read_text())
        assert [w['zone'] for w in waves]==list(range(1,13))
        assert all(w['hp']>0 and w['shots']>0 for w in waves)
    else:
        assert rec['flash']==rec['sha256'] and 'sprintWin' in rec['passed'] and 'lavaLoss' in rec['passed']
        assert {'idleSprint','reboot','sprintRestored'}<=set(rec['passed'])
        assert rec['frames']['sprintRestored']==rec['frames']['sprintBest']
        assert all(f'retry{m}' in rec['passed'] for m in range(2,8))
for src,sim,ref in [(trials,'trials','trials0'),(power,'enTrials','trials1')]:
    # Both runs enter the locked list with Duel selected.
    assert (src/(sim+'.rgb')).read_bytes()==P('.work/shots',ref+'.rgb').read_bytes(),sim
duels=[]
for start in (1,5,9):
    src=P('.work')/f'duels{start}'
    rec=check(src,build)
    assert rec['flash']==rec['sha256']
    rows=json.loads((src/'flights.json').read_text())
    assert rec['frames']['back']==rec['frames']['reloaded']
    assert rec['frames']['reloaded']!=rec['frames']['pick'+str(start-1)]
    assert len(rows)==4
    for i,row in enumerate(rows):
        z=start+i-1
        assert row['zone']==z+1 and row['active']>0 and row['idle']>0 and row['held']>0 and f'held{z}' in rec['passed']
        assert f'neutral{z}' in rec['passed'] and f'active{z}' in rec['passed']
        assert row['hits']<=1 and row['shots']>0
        duels.append(row)
write(E/'duels.json',duels)
sheet([P('.work')/f'duels{z//4*4+1}'/f'{style}{z}.rgb' for z in [0,4,8,11] for style in ('neutral','held','active')],E/'duels.png',3)
guard_reel(rush,D/'guard-reel.gif')
sheet([rush/f'duel{i:02d}.rgb' for i in range(12)],D/'attacks.png')
sheet([trials/(k+'.rgb') for k in ['trials','last','trial3','trial4','trial5','trial6','trial7','sprintWin']],D/'trials.png')
# A quick win may end a battle before its next powered-up attack.
def battle_frame(prefix,preferred):
    frames=json.loads((rush/'report.json').read_text())['frames']
    return next(f'{prefix}{n:02d}' for n in [preferred,*range(12)] if f'{prefix}{n:02d}' in frames)
hard=battle_frame('hard',1)
weak=battle_frame('weak',7)
sheet([rush/(k+'.rgb') for k in ['select','open',hard,'duel02','duel05',weak,'duel11','rushWin']],D/'rush.png')
sheet([power/(name+'.rgb') for name in ['club','wear','scarf','album','board','awards','restoredAlbum','unlocked']],E/'club.png')
sheet([end/(name+'.rgb') for name in ['mile1','mile2','mile3','highScore']],E/'endless.png')
assert (end/'restored.rgb').read_bytes()==(end/'highScore.rgb').read_bytes()
sheet([P('.work/shots',f'wear0{i}.rgb') for i in range(1,7)],E/'outfits.png',3)
# Compare the stable controls independently of the animated fitting room.
for lang in range(2):
    for part in range(5):
        for item in range(8):
            key=f'{lang}{part}{item}.rgb'
            ref=P('.work/shots','fresh'+key).read_bytes()
            actual=P('.work/wardrobe','fit'+key).read_bytes()
            for top,end_row in [(13,49),(179,310)]:
                assert ref[top*480:end_row*480]==actual[top*480:end_row*480],key
sheet([P('.work/shots',f'fit{key}.rgb') for key in ('001','014','023','036','144','117')],E/'wardrobe.png',3)
campaign=json.loads((c/'report.json').read_text())
if 'blocks' in campaign:
    for n in (5,10,15):
        hop=check(P('.work')/f'beetles{n}',build)
        assert hop['flash']==campaign['blocks'][n//5]['flash']
        assert 'two spring beetles by steering' in hop['passed']
    hops=P('.work/beetles5')
    sheet([hops/(name+'.rgb') for name in ['approachBeetle','one','two','springExit']]+
          [c/('effect-'+name+'.rgb') for name in ['charge','bonus_time','rainbow','frenzy']],D/'rhythm.png')
    side=P('.work/branch')
    r=check(side,build)
    assert r['flash']==campaign['blocks'][6]['flash'] and 'portal and rocket by steering' in r['passed']
    replay=P('.work/guardian')
    rec=check(replay,build)
    assert rec['flash']==campaign['blocks'][1]['flash']
    win=json.loads((replay/'flights.json').read_text())[-1]
    assert win['route']==5 and win['guard'] and not win['guardLeft'] and win['page']==7 and win['stars']==3
    sheet([P('.work/duels1/restoredStars.rgb'),trials/'sprintRestored.rgb',trials/'countdown.rgb',trials/'sprintWin.rgb',
           rush/'duel00.rgb',rush/'duel06.rgb',rush/(weak+'.rgb'),rush/'rushWin.rgb'],D/'whats-new.png')
    for n in range(0,60,5):
        src=c/f'block{n}'
        assert sha(src/'select.rgb')==json.loads((src/'report.json').read_text())['frames']['select']
    sheet([c/f'block{n}/select.rgb' for n in range(0,60,5)],E/'maps.png')
    archive(E/'sectors.zip',[(p,str(p.relative_to(c))) for p in c.glob('block*/*') if p.suffix in ['.json','.log']]+
            [(P(f'.work/sector{i}.bin'),f'block{i}/save.nvs') for i in range(5,60,5)])
else:
    sheet([power/'club.rgb',power/'wear.rgb',end/'mile2.rgb',end/'highScore.rgb'],D/'whats-new.png')
sheet([a/(f'guide{i}.rgb') for i in range(5,14)]+[bi/(f'enGuide{i}.rgb') for i in range(5,14)],E/'new-guide.png')
sheet([c/'streak1.rgb',c/'streak2.rgb',P('.work/feedback/compressed.rgb'),c/'streak6.rgb'],E/'streaks.png')
sheet([c/(name+'.rgb') for name in ['select','intro','tutorial','rising','island','sky','dock']]+[P('.work/manual/starsShown.rgb')],D/'preview.png')
sheet(sorted(c.glob('zone*.rgb')),E/'zones.png')
sheet([m/(name+'.rgb') for name in ['right','left','disconnect','resume']],E/'motion.png')
sheet([m/(name+'.rgb') for name in ['tiltLoss1','tiltLoss2','tiltUp2','tiltOptions']]+
      [P('.work/shots')/(name+'.rgb') for name in ['tiltHint','enTiltHint','enTiltTrial','enTiltOptions']],E/'sensitivity.png')
sheet([c/(name+'.rgb') for name in ['intro','rising','island','dock']],D/'overview.png')
manual=P('.work/manual')
sheet([P('.work/feedback',name+'.rgb') for name in ['contact','fragile','break','fall','rescue','pre','compressed','flare']],E/'feedback.png')
sheet([P('.work/feedback',name+'.rgb') for name in ['fragile','break','fall','rescue']],D/'pink-ledge.png')
sheet([P('.work/shots',name+'.rgb') for name in ['title','settings','help3','jump','enhome','ensettings','enhelp3','enroute']],D/'type.png')
prior=P('.work/r27/dist/evidence/device.json')
if prior.exists() and json.loads(prior.read_text())['application']==sha(P('.work/r27/fw/cloudpost.bin')):
    shutil.copy(prior,E/'device-2.7.json')
for device in ['device210','motion210','motion211']:
    record=P('.work')/device/'summary.json'
    if not record.exists():continue
    prior=device.endswith('210')
    fw=P('.work/r210/fw') if prior else build
    meta=json.loads(record.read_text())
    if meta['application']!=sha(fw/'cloudpost.bin') or meta['elf']!=sha(fw/'cloudpost.elf'):continue
    if device.startswith('motion'):assert meta['image']==sha(fw/'cloudpost-full.bin')
    shutil.copy(record,E/(device+'.json'))
fx=P('.work/effects.json')
assert {'dist/shield.gif','dist/clock.gif','dist/rewards.gif'}<=json.loads(fx.read_text()).keys()
for path,digest in json.loads(fx.read_text()).items():
    assert sha(P(path))==digest,'stale interaction preview: '+path
shutil.copy(fx,E/'effects.json')
assert 'PASS 100 stamps' in P('.work/host.log').read_text()
assert 'PASS item priority' in P('.work/host.log').read_text()
assert 'PASS high tilt default' in P('.work/host.log').read_text()
# Pick frames after the pickup animation has started, including automatic
# deployment. The campaign pilot rarely drops low enough to open the canopy.
from PIL import Image
items=Image.new('RGB',(1008,1004),'#12172b')
for index,(clip,lane,frame) in enumerate([
    ('expansion',0,23),('expansion',1,23),('rewards',4,17),('expansion',2,19),
    ('expansion',6,2),('expansion',6,20),('effects',4,15),('rewards',6,24),
    ('rewards',0,20),('rewards',1,16),('rewards',2,15),('rewards',7,18)]):
    with P('.work',clip+'.raw').open('rb') as raw:
        raw.seek((frame*8+lane)*153600)
        im=Image.frombytes('RGB',(240,320),raw.read(153600),'raw','BGR;16')
    items.paste(im,(12+252*(index%4),12+332*(index//4)))
items.save(E/'items.png')
for name in ['home','mobile','english','master60','masterRestored','masterImported','finale','midair','ranking-restored','ranking-imported','backup-error','duel-restored','trials-restored']:
    frame=P('.work/browser',name+'.png')
    if frame.exists() and frame.stat().st_mtime >= (D/'CloudPost.html').stat().st_mtime:
        shutil.copy(frame,E/('browser-'+name+'.png'))
sheet([manual/(name+'.rgb') for name in ['hi','lo','floor','next']],E/'height.png')
# The DMA snapshot may straddle two frames. Check both zeroed launches in
# serial output and bound differences in the first animated frame.
first,again=[(manual/f'{key}.rgb').read_bytes() for key in ('next','restarted')]
assert (manual/'serial.log').read_text().count('ui=4 sel=0 route=1 height=0 stamps=0')==2
assert sum(first[k:k+2]!=again[k:k+2] for k in range(0,len(first),2))<768
videos=[('rush.mp4',rush,40),('first-flight.mp4',manual,33),('first-flight-en.mp4',P('.work/showcase'),26)]
if 'blocks' in campaign:
    videos.append(('guardian.mp4',P('.work/guardian'),15))
    videos.append(('beetles.mp4',P('.work/beetles5'),5))
for file,source,duration in videos:
    video=D/file
    assert video.stat().st_mtime_ns >= (source/'report.json').stat().st_mtime_ns
    streams=json.loads(subprocess.check_output(['ffprobe','-v','error','-show_streams','-of','json',video]))['streams']
    assert {s['codec_name'] for s in streams}=={'aac','h264'}
    assert all(float(s['duration'])>duration for s in streams)
sheet([a/(name+'.rgb') for name in ['guide','items','clouds','combo']]+[bi/('enGuide'+str(i)+'.rgb') for i in range(1,5)],E/'controls.png')
if (a/'mono.pcm').exists():
    with wave.open(str(E/'simulator.wav'),'wb') as wav:
        wav.setparams((1,2,16000,0,'NONE','not compressed'))
        wav.writeframes((a/'mono.pcm').read_bytes())
flights=json.loads((c/'flights.json').read_text())
wins=[r for r in flights if r['page']==7]
assert [r['route'] for r in wins]==list(range(1,61))
assert max(r['streak'] for r in wins)>=6
edge=P('.work/edge')
assert 'route 1 stamp star without magnet' in check(edge,build)['passed']
trial,=json.loads((edge/'flights.json').read_text())
assert trial['route']==1 and trial['page']==7 and trial['mark']==10 and trial['streak']<3
assert trial['stamps']>=10 and trial['stars']==2+(trial['hits']==0)
sheet([edge/(f+'.rgb') for f in ('select','nine','ten','stampResult')],E/'stamp-star.png')
assert (D/'StampFlight.html').read_text()==stamp_viewer()
assert (edge/'edge.mp4').stat().st_mtime_ns>=(edge/'report.json').stat().st_mtime_ns
shutil.copy(edge/'keys.json',E/'stamp-keys.json')
for name in ['desktop','mobile']:
    shot=edge/(name+'.png')
    if shot.exists() and shot.stat().st_mtime_ns>=(D/'StampFlight.html').stat().st_mtime_ns:
        shutil.copy(shot,E/('stamp-'+name+'.png'))
with P('.work/collection.csv').open() as f:
    samples=list(csv.DictReader(f))
assert [int(t['route']) for t in samples]==list(range(1,61))
assert [int(t['mark']) for t in samples[:5]]==[10,12,14,15,16]
for t,r in zip(samples,wins):
    assert int(t['mark'])==r['mark']>0
    assert r['stars']==1+(r['stamps']>=r['mark'])+(r['hits']==0)
shutil.copy('.work/collection.csv',E/'collection.csv')
assert int(samples[0]['jumpsWithStamp'])*100>=85*int(samples[0]['platformJumps'])
with P('.work/density.csv').open() as f:
    density=list(csv.DictReader(f))
assert len(density)==60 and all(d['empty']=='0' for d in density)
assert density[0]['letters']=='47' and density[0]['powers']=='8'
shutil.copy('.work/density.csv',E/'density.csv')
if P('.work/density28.csv').exists():
    with P('.work/density28.csv').open() as f:
        baseline=list(csv.DictReader(f))
    assert len(baseline)==60 and baseline[0]['letters']=='31'
    for old,new in zip(baseline,density):
        assert all(old[k]==new[k] for k in ['route','powers','pads'])
        assert int(old['letters'])+int(old['empty'])==int(new['letters'])
    shutil.copy('.work/density28.csv',E/'density-2.8.csv')
if P('.work/frequency28.csv').exists():shutil.copy('.work/frequency28.csv',E/'collection-2.8.csv')
slow=c/'block5/effect-slow.rgb' if 'blocks' in campaign else c/'effect-slow.rgb'
if 'blocks' in campaign:
    assert sha(slow)==json.loads((slow.parent/'report.json').read_text())['frames'][slow.stem]
sheet([a/'guide7.rgb',slow,bi/'enGuide7.rgb',c/'attack10.rgb'],E/'clock.png')
guards=[f for f in wins if f['route']%5==0]
assert len(guards)==12 and all(f['guard']==7+(f['route']-1)//10 and not f['guardLeft'] and f['planeKills'] and f['shots'] for f in guards)
attacks=[c/f'attack{i:02d}.rgb' for i in range(12)]
if 'blocks' in campaign and 'attack01' not in campaign['frames']:
    replay=P('.work/revisit/r10')
    rec=check(replay,build)
    assert rec['flash']==campaign['blocks'][2]['flash'] and 'attack01' in rec['frames']
    win=json.loads((replay/'flights.json').read_text())[-1]
    assert win['route']==10 and win['page']==7 and win['guard'] and not win['guardLeft']
    attacks[1]=replay/'attack01.rgb'
sheet(attacks,E/'route-attacks.png')
sheet([c/f'guard{i:02d}.rgb' for i in range(12)],E/'guards.png')
write(E/'guard-fights.json',guards)
for r in wins:
    i=r['route']-1
    assert r['heightAtExit']==r['goal']==2850+300*(i//5)+12*(i//5)**2+190*(i%5)+(780 if i//5==5 else 0)
    assert r['height']>=r['goal'] and r['jumps']>=18
log=(c/'serial.log').read_text()
tracks=list(map(int,re.findall(r'POST: mix track=(\d+)',log)))
assert set(tracks)==set(range(1,16))
assert tracks.count(14)>=12 and tracks.count(15)>=12
windows=list(map(int,re.findall(r'p99_ms_bucket=(\d+)',log)))
assert windows and max(windows)<=33
assert len(list(c.glob('zone*.rgb')))==12
stats=dict(mode=campaign.get("mode","continuous"),simulation_ms=campaign["ms"],longest_streak=max(r['streak'] for r in wins),wins=len(wins),attempts=len(flights),stars=sum(r['stars'] for r in wins),
    windows=len(windows),largest_p99_ms=max(windows),over_budget=sum(map(int,re.findall(r' over=(\d+)',log))),
    peak_us=max(map(int,re.findall(r'peak_us=(\d+)',log))),lag=sum(map(int,re.findall(r'lag=(\d+)',log))))
if 'blocks' in campaign and P('.work/revisit').exists():
    best={r['route']:r for r in wins}
    proof=[]
    for number in [f['route'] for f in wins if f['stars']<3]:
        run=P('.work/revisit')/f'r{number}'
        rep=check(run,build)
        block=(number+3)//5*5
        if block<=55:
            assert rep['flash']==campaign['blocks'][block//5]['flash']
        else:
            end_save=P('.work/save59.dat').read_bytes()
            nvs=P('.work/sector59.bin')
            assert len(end_save)==76 and end_save[68]==59 and end_save in nvs.read_bytes()
            assert rep['flash']==hashlib.sha256(data[:0x9000]+nvs.read_bytes()+data[0xf000:]).hexdigest()
            shutil.copy(nvs,E/'replay-60.nvs')
        attempts=json.loads((run/'flights.json').read_text())
        assert all(a['route']==number for a in attempts)
        clear=attempts[-1]
        assert clear['page']==7 and clear['stars']==3 and clear['hits']==0
        assert clear['goal']==best[number]['goal']==clear['heightAtExit']
        assert clear['stamps']>=clear['mark']==best[number]['mark']
        best[number]=clear
        proof.append(run/'stars.rgb')
    stats['best_per_route']=sum(r['stars'] for r in best.values())
    assert stats['best_per_route']==180
    if proof:sheet(proof,E/'revisit.png',min(4,len(proof)))
    write(E/'best-by-route.json',list(best.values()))
print(stats)
write(E/'timings.json',stats)
if P('.work/perfect/report.json').exists():
    perfect=P('.work/perfect')
    if json.loads((perfect/'report.json').read_text())['sha256']==sha(image):
        check(perfect,build)
        runs=json.loads((perfect/'flights.json').read_text())
        assert {f['route'] for f in runs if f['stars']==3 and f['page']==7}==set(range(1,61))
        assert 'stars=180 ' in (perfect/'serial.log').read_text()
        sheet([perfect/'home.rgb',perfect/'zone06.rgb',perfect/'zone11.rgb',perfect/'delivered60.rgb'],E/'replay.png')
for name in ['audio.log','host.log','storage.log','modes_long.log','listen.log','browser.log','smoke.log','stamps.log']:
    logfile=P('.work',name)
    if logfile.exists() and (name in ('audio.log','host.log','storage.log','modes_long.log') or logfile.stat().st_mtime>=image.stat().st_mtime):
        shutil.copy(logfile,E)
for path in [P('components/board/LICENSE'),P('components/esp_codec_dev/LICENSE'),P('docs/Noto-CJK-copyright.txt'),
             P('.work/sim/LICENSE'),P('.work/sim/THIRD_PARTY.md'),P('.work/sim/licenses/esp-rom-elfs.LICENSE'),P('.work/sim/licenses/esp-rom-elfs.NOTICE')]:
    shutil.copy(path,E/(path.parent.name+'-'+path.name))
library=json.loads(P('.work/soundtrack.json').read_text())
assert len(library['assets'])==44
for name,digest in library['hashes'].items():assert sha(P(name))==digest,name
write(E/'soundtrack.json',library)
with zipfile.ZipFile(D/'CloudPost-audio.zip') as audio:assert len(audio.namelist())==44 and audio.testzip() is None
sheet([P('.work/mixer',name+'.rgb') for name in ['options','zero','music40','fx90','preview','track15','englishMix','longName']],D/'audio-settings.png')
sheet([P('.work/shots',f'track{i}.rgb') for i in range(1,16)],E/'track-list.png',5)
for name in ['music.png','music-mobile.png']:
    shot=P('.work',name)
    if shot.exists() and shot.stat().st_mtime >= (D/'Music.html').stat().st_mtime:shutil.copy(shot,E)
source=[P(p) for p in ['.gitattributes','.gitignore','README.md','CMakeLists.txt','partitions.csv','sdkconfig.defaults']]
for base in ('main','components','docs','tools','tests'):
    source.extend(p for p in sorted(P(base).rglob('*')) if p.is_file() and '__pycache__' not in p.parts)
archive(D/'CloudPost-source.zip',[(p,'cloudpost/'+str(p)) for p in source])
checks=[p for p in sorted(D.rglob('*')) if p.is_file() and p.name!='SHA256SUMS' and not re.fullmatch(r'CloudPost-[0-9.]+\.zip',p.name)]
def sums(paths):return ''.join(sha(p)+'  '+str(p.relative_to(D))+'\n' for p in paths)
local={D/'CloudPost-debug.zip',D/'CloudPost-source.zip'}
(D/'SHA256SUMS').write_text(sums(p for p in checks if p not in local))
all_sums=P('.work/package-SHA256SUMS')
all_sums.write_text(sums(checks))
archive(D/'CloudPost-2.12.0.zip',[(p,'dist/'+str(p.relative_to(D))) for p in checks]+[(all_sums,'dist/SHA256SUMS')]+
        [(p,str(p)) for p in [P('README.md'),P('partitions.csv'),P('components/board/LICENSE'),P('components/esp_codec_dev/LICENSE'),*sorted(P('docs').glob('*.*'))]])
print('Verified',sha(image))
