from PIL import Image
from pathlib import Path
import sys
def read(p):
    pixels=bytearray()
    data=p.read_bytes()
    assert len(data)==153600
    for a,b in zip(data[::2],data[1::2]):
        pixels.extend(((a>>3)*255//31,(((a&7)<<3)|(b>>5))*255//63,(b&31)*255//31))
    im=Image.frombytes('RGB',(240,320),bytes(pixels))
    im.save(p.with_suffix('.png'))
    return im
def sheet(names,path,cols=4):
    images=[read(p) for p in names]
    rows=(len(names)+cols-1)//cols
    im=Image.new('RGB',(252*cols+12,332*rows+12),'#12172b')
    for i,img in enumerate(images):im.paste(img,(12+i%cols*252,12+i//cols*332))
    im.save(path)
if __name__=='__main__':
    root=Path(sys.argv[1])
    if len(sys.argv)>2:
        sheet([root/(n+'.rgb') for n in sys.argv[2:]],root/'preview.png')
    else:
        sheet([root/(n+'.rgb') for n in 'title route start jump help1 help2 help3 settings pause lost clear zone08'.split()],root/'preview.png')
        sheet(sorted(root.glob('zone*.rgb')),root/'zones.png')
