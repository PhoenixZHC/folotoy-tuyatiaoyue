"""Eight controlled interaction scenes rendered by the actual game, two logic steps per frame."""
from pathlib import Path
from PIL import Image
from hashlib import sha256
import json

dest=Path("dist")
dest.mkdir(exist_ok=True)
def reel(name,output):
    path=Path(".work/"+name+".raw")
    frames=[]
    with path.open("rb") as f:
        for i in range(33):
            sheet=Image.new("RGB",(1008,672),"#11162d")
            for lane in range(8):
                buf=f.read(240*320*2)
                im=Image.frombytes("RGB",(240,320),buf,"raw","BGR;16")
                sheet.paste(im,(12+248*(lane%4),12+328*(lane//4)))
            frames.append(sheet)
            if i in [0,12,16,21,29,32]:sheet.save(".work/"+name+"%02d.png"%i)
        assert not f.read(1)

    # Quantize all frames against one palette to keep the sky steady on a loop.
    atlas=Image.new("RGB",(1008,672*5))
    for r,i in enumerate((1,9,15,20,30)):atlas.paste(frames[i],(0,r*672))
    palette=atlas.quantize(colors=256,method=Image.Quantize.MEDIANCUT)
    indexed=[im.quantize(palette=palette,dither=Image.Dither.NONE) for im in frames]
    gif=dest/output
    indexed[0].save(gif,save_all=True,append_images=indexed[1:],duration=[240]+[70]*31+[400],loop=0,disposal=1)
    return gif
gif=reel("effects","interactions.gif")
def shield_pair():
    # Pixel-accurate crops of the two identical storm encounters.
    frames=[]
    with Path('.work/effects.raw').open('rb') as f:
        for i in range(33):
            f.seek((8*i+4)*153600)
            canvas=Image.new('RGB',(492,328),'#151b34')
            for j in range(2):
                im=Image.frombytes('RGB',(240,320),f.read(153600),'raw','BGR;16')
                canvas.paste(im,(4+244*j,4))
            frames.append(canvas.resize((984,656),Image.Resampling.NEAREST))
    atlas=Image.new('RGB',(492,328*len(frames)))
    for i,im in enumerate(frames):atlas.paste(im.resize((492,328),Image.Resampling.NEAREST),(0,328*i))
    pal=atlas.quantize(colors=256)
    frames=[im.quantize(palette=pal,dither=Image.Dither.NONE) for im in frames]
    path=dest/'shield.gif'
    frames[0].save(path,save_all=True,append_images=frames[1:],duration=[520]+[105]*31+[850],loop=0,disposal=1)
    return path
shield=shield_pair()
def clock_pair():
    frames=[]
    with Path('.work/clock.raw').open('rb') as f:
        for i in range(102):
            canvas=Image.new('RGB',(492,328),'#151b34')
            for lane in range(2):
                im=Image.frombytes('RGB',(240,320),f.read(153600),'raw','BGR;16')
                canvas.paste(im,(4+244*lane,4))
            frames.append(canvas)
        assert not f.read(1)
    atlas=Image.new('RGB',(492,328*12))
    for i,frame in enumerate(frames[::9]):atlas.paste(frame,(0,328*i))
    palette=atlas.quantize(colors=256)
    indexed=[im.quantize(palette=palette,dither=Image.Dither.NONE) for im in frames]
    gif=dest/'clock.gif'
    indexed[0].save(gif,save_all=True,append_images=indexed[1:],duration=[70,60,70]*34,loop=0,disposal=1)
    return gif
clock=clock_pair()
more=reel("expansion","powers.gif")
branches=reel('challenge','challenge.gif')
rewards=reel('rewards','rewards.gif')
def sha(p):return sha256(p.read_bytes()).hexdigest()
paths=[Path(n) for n in ("main/render.c","main/game.c","main/game.h","main/art.inc","tests/effects.c","tools/effects.py")]
Path(".work/effects.json").write_text(json.dumps({str(p):sha(p) for p in paths+[gif,more,branches,shield,clock,rewards]},indent=2)+"\n")
