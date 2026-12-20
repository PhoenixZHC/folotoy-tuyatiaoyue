"""Original Cloud Post score. Eight eighths to a bar, 16 bars per loop.
Degrees 1..7 are C..B, 8..e climb into the next octave. Dots leave air.
Generate once on the host. No floating point or sample decompression on device.
"""
import math,random
from pathlib import Path
sin=math.sin
tau=math.tau
sr=16000
# tempo, transposition in semitones, instrument, groove, harmony, four-bar call and reply
songs=[
 (100,0,0,0,'16452541','3.5.8.97 6..5.3.1 4.68.a.8 7.5..23.','2.46.89. a.97.5.. 6.4.3.2. 1...2.5.'),
 (122,2,1,1,'15644151','5.83.5.3 2.57.9.. a.86.5.3 46.8..6.','8.a.986. 5.31.3.5 79.5.23. 1...3.4.'),
 (108,5,2,0,'14652541','8.a.5.32 4.6.8... 6.85.3.5 2..5.7.9','9.86.4.. a.9.5.3. 4.6.83.2 1...5...'),
 (112,-2,3,2,'42516145','6..8.6.4 2.4.6.9. 7..5.27. 8.5..3..','3..5.86. 5.8.a.9. 8..6.48. 7.2..5..'),
 (118,0,1,2,'63451425','3.6.8.a8 7..5.3.. 4.68..a. 9..7.5.2','8.5.3..5 6..8.a.. 9.6.4.2. 5..7.97.'),
 (116,3,4,1,'16452351','1.35.8.. 6.38.6.3 4.68.6.4 5.72.5..','6.4.296. 7.5.3..2 5.79.7.5 3..2.1..'),
 (86,0,3,3,'63452636','6..8..a. 7.5..3.. 4..6..8. 9.7..5..','9..6.4.. 3..6..8. 7..5.3.. 6...3...'),
 (96,5,0,3,'14516325','a.8..5.. 6..8.a.. 9.7..5.2 3..5.8..','6..8..a. 7.5..3.. 2..4.69. 7...5...'),
 (128,-2,4,2,'62536156','6.36.8.6 4.62.4.. 5.75.9.7 3..5.7..','a.68.a.8 5.83.5.. 7.59.7.5 6..3.6..'),
 (104,2,0,2,'36142531','7..a.5.. 6.8..3.6 8..a.5.3 4..6.8..','9.64..2. 7..9.b.. a..7.5.3 8..5.3..'),
 (120,0,2,1,'41652541','4.68.4.. 3.58.a.5 6..8.6.3 5.72.5..','2.46.9.6 7.52.7.. 8.64.3.2 1..3.5..'),
 (110,3,3,0,'15634125','3...5.8. 7.5..2.5 6.8.a..8 7.5.3...','4..6.8.a 8..5.3.. 2..4.6.9 7..5.2..'),
 (102,-2,0,3,'64152651','a..8.6.. 8..6.4.. 5..8.a.8 9..7.5..','6.9..b.. a..8.6.. 7..9.5.. 8...3.5.'),
 (142,0,5,4,'64563256','6.368.6. 4.648.6. 5.759.7. 6.38.6..','7.35a.7. 6.249.6. 5.729.7. 6.36.86.'),
 (162,0,5,5,'62564356','68.6a.36 49.46.24 57.59.25 68.a.863','48.6a.86 37.5a.75 59.7b.97 6.38a.86')]
assert len(songs)==15
def degree(n):
    return ((n-1)//7)*12+[0,2,4,5,7,9,11][(n-1)%7]
def table(name,data,ctype='int16_t'):
    out.write(f'static const {ctype} {name}[]={{\n')
    for start in range(0,len(data),24):out.write(','.join(map(str,data[start:start+24]))+',\n')
    out.write('};\n')
# A pitched body and a shorter, brighter attack. Wavetables use integer harmonics.
def wave(h):
    x=[sum(a*sin((k+1)*tau*i/256) for k,a in enumerate(h)) for i in range(256)]
    return [round(v/max(map(abs,x))*125) for v in x]
def compose():
    waves=[[1,.08,0,.21,0,.04],[1,.4,.14,.07],[1,.12,.28,0,.06],
           [1,.03,.07],[1,.52,.05,.19,.07],[1,.05,.44,0,.21,0,.1],
           [1,.57,.16,.04],[1,.11,.1],[1,.18,.025]]
    for i,h in enumerate(waves):table('tone'+str(i),wave(h),'int8_t')
    out.write('static const int8_t *const tones[]={'+','.join('tone'+str(i) for i in range(len(waves)))+'};\n')
    # 0 means no new trigger, allowing a natural release.
    table('pitch',[0]+[round(440*2**((i-69)/12)*2**32/sr) for i in range(32,100)],'uint32_t')
    for index,(tempo,shift,timbre,groove,chords,call,reply) in enumerate(songs):
        notes=[]
        phrases=(call+' '+reply).split()
        assert all(len(a)==8 for a in phrases) and len(phrases)==8
        for bar in range(16):
            i=bar%8
            root=int(chords[i])
            triad=[root,root+2,root+4,root+7]
            for step,ch in enumerate(phrases[i]):
                m=int(ch,16) if ch!='.' else 0
                # Second pass: answer the held notes and bring in a harmony.
                if bar>=8 and step==7 and not m and i!=7:m=triad[2]
                if bar>=8 and i in (2,6) and step==0:m=triad[3]
                if bar==15 and step>=4:m=0
                def note(n,octave=0):
                    midi=60+shift+degree(n)+12*octave
                    assert 32<=midi<100
                    return midi-31
                lead=note(m) if m else 0
                bass={0:root,4:root+4}
                if groove in [1,2,4,5]:bass[3 if groove==2 else 6]=root+7
                if groove==5:bass[2]=root
                low=note(bass[step],-2) if step in bass else 0
                pattern=['.1.2.1.2','..12..21','..1.2..1','0.12.3..','02120212','02031213'][groove][step]
                arp=note(triad[int(pattern)],-1) if pattern!='.' else 0
                pad=note(triad[1],-1) if step==0 else 0
                answer=note(triad[2],-1) if step==0 else 0
                if bar>=8 and m and step in [0,4]:answer=note(m-2)
                kick=step in ([0,4],[0,3,4],[0,3,5],[0],[0,3,4,6],[0,1,3,4,6])[groove]
                snare=step in (2,6) and groove!=3
                hat=step%2 and (groove not in [0,3] or step in [1,5])
                if bar==15 and step>=5:kick=snare=hat=False
                if bar%4==3 and step==7 and groove>=4:snare=True
                notes.extend([lead,low,arp,pad,answer,(1 if kick else 0)|(2 if snare else 4 if hat else 0)])
        table('song'+str(index),notes,'uint8_t')
    out.write('static const Score score[]={ {0},\n')
    for i,(tempo,shift,timbre,groove,*_) in enumerate(songs):
        out.write('{song%d,%d,%d,%d},\n'%(i,round(sr*30/tempo),timbre,groove))
    out.write('};\n')
# Small one-shot instruments. Generate every transient here, including noise.
def soundbank():
    rng=random.Random(616)
    sounds={}
    def voice(dur,volume,hz,end=None,decay=3,harm=.12,noise=0,attack=.003):
        phase=lp=0
        samples=[]
        for i in range(round(dur*sr)):
            t=i/sr;u=t/dur
            f=hz+(end-hz)*u if end is not None else hz
            phase+=tau*f/sr
            lp=.75*lp+.25*rng.uniform(-1,1)
            s=sin(phase)+harm*sin(phase*2)+lp*noise
            env=min(1,t/attack,(dur-t)/.016)*math.exp(-decay*u)
            samples.append(volume*s*env)
        return samples
    def layer(name,*parts):
        data=[]
        for delay,part in parts:
            pos=round(sr*delay)
            if pos+len(part)>len(data):data.extend([0]*(pos+len(part)-len(data)))
            for i,x in enumerate(part):data[pos+i]+=x
        sounds[name]=[round(v) for v in data]
    def chord(name,notes,spacing,length,amp,decay=4):
        layer(name,*[(spacing*i,voice(length,amp,f,decay=decay,harm=.2)) for i,f in enumerate(notes)])
    layer('kick',(0,voice(.14,1550,176,62,4,.38,.15)))
    layer('snare',(0,voice(.11,470,265,131,4,.1,4)))
    layer('hat',(0,voice(.055,66,4900,4050,5,.0,15,.001)))
    layer('NAV',(0,voice(.07,2100,740,838,3)))
    layer('HOP',(0,voice(.11,2330,293,596,3,.26)))
    layer('BOING',(0,voice(.21,3200,205,890,2,.28)),(.08,voice(.16,1450,660,440,4)))
    chord('COIN',[1046.5,1318.5],.052,.155,2450)
    chord('POWER',[523,659,784,1047],.062,.29,2340)
    layer('HIT',(0,voice(.235,3550,330,85,3,.38,1.1)),(.026,voice(.135,1400,243,108,4)))
    chord('SUCCESS',[523,659,784,1047,1319,1568,1047],.117,.4,2550,3)
    layer('FALL',(0,voice(.58,2900,622,119,1.4,.25)),(.39,voice(.28,1710,174,87,4)))
    layer('CRUMBLE',*[(k*.035,voice(.08,1130,420-65*k,104,3,.31,2.2)) for k in range(4)])
    layer('LAUNCH',(0,voice(.43,2350,166,1060,1.6,.37,.8,.03)),(.065,voice(.36,920,330,1240,2)))
    layer('STOMP',(0,voice(.12,3120,752,240,2,.23)),(.04,voice(.14,1750,192,380,3)))
    layer('WARP',(0,voice(.23,2220,260,1300,1)),(.1,voice(.26,1900,1400,526,2)))
    chord('CHIME',[784,988,1175,1568],.09,.32,2180)
    layer('GLIDE',(0,voice(.3,1690,523,784,2,.05,.32,.015)))
    layer('THROW',(0,voice(.073,1100,1150,470,3,.1,1.3)))
    layer('WARNING',*[(i*.115,voice(.105,3320,784+204*i,830+204*i,1.45,.3)) for i in range(2)])
    chord('BREAKER',[392,523,659,784,1047],.073,.33,2490)
    for i,hz in enumerate([523,587,659,784,880,1047,1175,1319]):
        layer('NOTE'+str(i+1),(0,voice(.204,2570,hz,decay=4,harm=.33)),(.014,voice(.14,420,hz*3,decay=5)))
    layer('POP',(0,voice(.07,3180,1500,322,1.75,.06,.6)),(.042,voice(.2,2410,658,236,3)))
    layer('IMPACT',(0,voice(.121,1870,642,189,3,.33,.85)))
    chord('ARMOR',[659,988,1319],.046,.26,2380)
    chord('TICK',[880,1175],.042,.11,2230)
    for name,data in sounds.items():
        assert max(map(abs,data))<10000
        table('pcm_'+name,data)
    out.write('static const Clip clips[]={\n')
    for name in sounds:
        key={'kick':'KICK','snare':'SNARE','hat':'HAT'}.get(name,name)
        out.write('['+key+']={pcm_'+name+',sizeof pcm_'+name+'/2},\n')
    out.write('};\n')
with open('main/score.inc','w') as out:
    compose()
    soundbank()
