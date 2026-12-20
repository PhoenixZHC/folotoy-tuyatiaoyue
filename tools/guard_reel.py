"""Cut the first attack of each duel from a single continuous PassportSim recording."""
from pathlib import Path
from PIL import Image
import json, re

def build(root, dest):
    log=(root/'serial.log').read_text()
    start=int(re.search(r'\((\d+)\) POST: ui=4 sel=0 route=-1',log)[1])
    rounds=json.loads((root/'flights.json').read_text())
    assert [r['zone'] for r in rounds]==list(range(1,13))
    # The simulator records the framebuffer in little-endian RGB565 at 30 Hz.
    # The next guard arrives 55 logic steps after a knockout.
    starts=[round(start*0.03+t/2) for t in [0]+[r['elapsed']+55 for r in rounds[:-1]]]
    frames=[]
    with (root/'flight.raw').open('rb') as video:
        for first in [0,4,8]:
            for step in range(0,78,2):
                sheet=Image.new('RGB',(504,664),'#12172b')
                for lane in range(4):
                    video.seek((starts[first+lane]+step)*153600)
                    view=Image.frombytes('RGB',(240,320),video.read(153600),'raw','BGR;16')
                    sheet.paste(view,(8+248*(lane%2),8+328*(lane//2)))
                frames.append(sheet)
    atlas=Image.new('RGB',(504,664*9))
    for i,frame in enumerate([frames[k+j] for k in [0,39,78] for j in [8,23,30]]):
        atlas.paste(frame,(0,664*i))
    palette=atlas.quantize(colors=256,method=Image.Quantize.MEDIANCUT)
    reel=[im.quantize(palette=palette,dither=Image.Dither.NONE) for im in frames]
    reel[0].save(dest,save_all=True,append_images=reel[1:],duration=[70,60,70]*39,loop=0,disposal=1)
    with Image.open(dest) as check:
        assert check.n_frames==117 and check.size==(504,664)

if __name__=='__main__':
    build(Path('.work/rush'),Path('dist/guard-reel.gif'))
