"""Generate the Cloud Post pixel atlas from drawing primitives and original sprite masks."""
from PIL import Image, ImageDraw, ImageFont, ImageColor
from pathlib import Path
import random, re, math

fontpath='/usr/share/fonts/opentype/noto/NotoSansCJK-Black.ttc'
def font(s):return ImageFont.truetype(fontpath,s,index=2)
def col(s):return ImageColor.getrgb('#'+s)
def lerp(a,b,t):return tuple(round(x*(1-t)+y*t) for x,y in zip(a,b))
# upper sky, horizon, haze, hills, foreground, roofs
schemes=[
'409fda b8f0ed fff3bf 7ecfbd 388c8c ef6640',
'8e8bdc f9bfd4 ffe7c8 c696cb 845287 de5458',
'347baf 8cdfed fffacb 4fbab7 206488 e49235',
'ea7971 ffc489 ffe6ac d68871 965672 b64250',
'5ea7ae b3ead0 fcf2bb 80c49c 406f64 e37f41',
'545ca7 b89fe3 fbd6db 827ace 4e508e ec787e',
'546fd0 9ee1f6 f5fcff 84b0d1 4575ac 415784',
'b96a95 f2a074 ffe4a2 d57776 884972 ce4256',
'193462 5664ab f8a9c0 545296 292456 f69655',
'206682 66b7bf e4e5be 41918d 205868 efb05d',
'703989 d881b8 ffc28b 9159a1 523373 e04b56',
'142454 5164a1 e9bbae 444383 211e51 e2a754']
ink='#25243e'
cream=col('fff6d9')
def landscape(index):
    rng=random.Random(9337+index)
    im=Image.new('RGB',(120,160)); d=ImageDraw.Draw(im)
    a,b,c,m,f,roof=map(col,schemes[index].split())
    for y in range(160):
        t=min(1,y/116)
        d.line((0,y,119,y),lerp(a,b,t) if t<.68 else lerp(lerp(a,b,.68),c,(t-.68)/.32))
    sx=93 if index%2==0 else 26
    sy=43+index%4*9
    d.ellipse((sx-15,sy-15,sx+15,sy+15),lerp(a,c,.63))
    d.ellipse((sx-12,sy-12,sx+12,sy+12),cream)
    if index in (5,8,11):d.ellipse((sx-7,sy-15,sx+14,sy+7),lerp(a,b,.39))
    for j in range(55 if index in (5,8,11) else 14):
        x,y=rng.randrange(120),rng.randrange(3,90)
        d.point((x,y),cream)
        if j%6==0:
            d.line((x-1,y,x+1,y),cream);d.line((x,y-1,x,y+1),cream)
    for j in range(10):
        x,y=rng.randrange(-15,108),rng.randrange(23,109)
        shade=lerp(b, col('ffffff'),.24)
        d.rectangle((x-6,y,x+22,y+1),shade)
        for k in range(5):
            w=rng.randrange(3,10);cx=x+5*k
            d.ellipse((cx-w,y-w,cx+w,y+1),lerp(b,cream,.7))
            d.ellipse((cx-w,y-w+2,cx+w,y+1),lerp(b,cream,.41))
        d.rectangle((x-10,y,x+29,y+1),lerp(b,cream,.63))
    for layer in range(3):
        tone=lerp(m,f,layer*.34)
        for x in range(-15,142,13):
            w=rng.randrange(12,31)
            y=rng.randrange(90,111)+layer*13
            if index in (2,6,8,11):
                d.polygon([(x-w,145),(x,y),(x+w,145)],tone)
                d.polygon([(x,y),(x+w,145),(x+3,y+16)],lerp(tone,f,.23))
                d.polygon([(x,y),(x-6,y+10),(x,y+7),(x+5,y+12)],lerp(c,cream,.5))
            else:d.ellipse((x-w,y,x+w,177),tone)
    d.rectangle((0,134,120,160),lerp(m,c,.4))
    for j in range(60):
        x,y=rng.randrange(120),rng.randrange(135,160)
        d.line((x,y,x+rng.randrange(1,10),y),rng.choice([m,lerp(c,cream,.2)]))
    for x in range(-5,130,9):
        if 44<x<74:continue
        y=rng.randrange(120,139)
        if index in (1,4,6,9):
            d.rectangle((x,y,x+2,155),f)
            for k in range(3):
                d.polygon([(x-8,y+10-6*k),(x+1,y-8-6*k),(x+9,y+10-6*k)],lerp(f,m,k*.18))
        else:
            d.rectangle((x-5,y,x+5,149),lerp(c,f,.24))
            d.rectangle((x+2,y,x+5,149),lerp(c,f,.56))
            d.polygon([(x-7,y),(x-2,y-6),(x+4,y-6),(x+7,y)],roof)
            d.polygon([(x-7,y),(x-2,y-6),(x+1,y)],lerp(roof,f,.5))
            for z in range(y+2,145,5):
                d.rectangle((x-3,z,x-2,z+2),f);d.rectangle((x+2,z,x+3,z+2),cream)
    for x in [0,11,22,96,108,117]:
        for j in range(4):
            y=rng.randrange(141,158)
            d.ellipse((x-10,y-6,x+8,y+12),lerp(f,m,rng.random()*.45))
    for j in range(34):
        x=rng.choice([rng.randrange(31),rng.randrange(91,120)])
        y=rng.randrange(149,160);d.rectangle((x,y,x+1,y+1),rng.choice([cream,roof,c]))
    # Distant landmarks vary by delivery region.
    if index in (1,4,9):
        for j in range(22):
            x,y=rng.randrange(119),rng.randrange(58,142)
            d.line((x,y,x+2,y-1),cream if j%3==0 else lerp(c,roof,.47))
    if index in (5,8,11):
        for x,y in [(18,37),(81,23),(72,54)]:
            for j in range(15):
                d.point((x+j,y-j//2),lerp(cream,a,j/15))
            d.line((x-1,y,x+1,y),cream);d.line((x,y-1,x,y+1),cream)
    if index in (2,6,10):
        for x,y in [(22,55),(34,49),(44,58)]:
            d.line([(x-3,y),(x,y+2),(x+3,y)],f)
    return im

def ascent(index):
    # A continuous vertical panorama. The launch town falls away as the courier climbs.
    image=Image.new('RGB',(120,672))
    image.paste(landscape(index),(0,512))
    d=ImageDraw.Draw(image)
    rng=random.Random(4126+index)
    a,b,c,m,f,roof=map(col,schemes[index].split())
    stops=[a,lerp(a,col('368dd2'),.45),lerp(a,col('564299'),.7),col('212450'),col('0d173c')]
    for j in range(512):
        k=j//128
        d.line((0,511-j,119,511-j),lerp(stops[k],stops[k+1],(j%128)/128))
    # Ribbons of polar light behind the night section, with a soft dithered taper.
    for x in range(120):
        for band in range(2):
            top=115+band*98+int(19*math.sin(x*.048+index)+8*math.sin(x*.12))
            size=int(28+10*math.sin(x*.07+band))
            for i in range(size):
                y=top+i
                t=(i/size)**1.6*(.23+.09*math.sin(x*1.4))
                d.point((x,y),lerp(image.getpixel((x,y)),col('54e5d0' if not band else 'ff9dd7'),t))
    for i in range(215):
        x,y=rng.randrange(120),rng.randrange(510)
        if y>320 and i%4:continue
        hue=lerp(image.getpixel((x,y)),cream,rng.uniform(.25,.9))
        d.point((x,y),hue)
        if i%10==0:
            d.line((x-1,y,x+1,y),hue);d.line((x,y-2,x,y+2),hue)
    for j in range(13):
        x,y=rng.randrange(-5,118),rng.randrange(275,503)
        sky=image.getpixel((max(0,x),y))
        for n in range(4):
            w=rng.randrange(3,12)
            cx=x+6*n
            d.ellipse((cx-w,y-w,cx+w,y+1),lerp(sky,cream,.26))
            d.ellipse((cx-w,y-w+2,cx+w,y+2),lerp(sky,b,.36))
        d.line((x-10,y+2,x+31,y+2),lerp(sky,cream,.42))
    for j,y in enumerate((459,354,255)):
        x=[22,92,30][j] if index%2==0 else [94,26,93][j]
        sky=image.getpixel((x,y))
        d.polygon([(x-19,y),(x+16,y),(x+8,y+10),(x-5,y+17)],lerp(sky,f,.54))
        d.polygon([(x-19,y),(x+3,y),(x-5,y+17)],lerp(sky,f,.3))
        d.ellipse((x-20,y-4,x+17,y+2),lerp(sky,m,.85))
        for k in (-12,9):
            d.rectangle((x+k,y-7,x+k+1,y-1),lerp(sky,f,.64))
            d.ellipse((x+k-3,y-11,x+k+4,y-5),lerp(sky,m,.8))
        d.rectangle((x-6,y-10,x+4,y-2),lerp(sky,c,.85))
        d.polygon([(x-9,y-10),(x-2,y-17),(x+7,y-10)],lerp(sky,roof,.76))
        d.rectangle((x,y-8,x+2,y-3),lerp(sky,f,.88))
        # Cascades and moss along the cliff lip.
        for k in range(-11,-5):
            d.line((x+k,y,x+k,y+21+(k%3)*3),lerp(sky,b,.4+(k%3)*.17))
        for k in (4,9,12):
            d.line((x+k,y,x+k,y+4+(k%4)),lerp(sky,m,.7))
        d.rectangle((x-4,y-8,x-3,y-6),cream)
        d.line((x-5,y-18,x-5,y-12),lerp(sky,f,.65))
        d.polygon([(x-4,y-18),(x+1,y-17),(x-4,y-16)],lerp(sky,roof,.92))
    for x,y,r in [(88,175,19),(31,69,12)]:
        sky=image.getpixel((x,y))
        d.ellipse((x-r,y-r,x+r,y+r),lerp(sky,m,.73))
        d.ellipse((x-r+4,y-r,x+r,y+r-5),lerp(sky,c,.65))
        d.ellipse((x-r-10,y-5,x+r+10,y+6),outline=lerp(sky,c,.69),width=2)
    return image

def hero(mode=0):
    # Ear tufts, curling tail, letter satchel and a windblown red scarf
    im=Image.new('RGBA',(36,32));d=ImageDraw.Draw(im)
    brown='#ac5235'; fur='#f59941';face='#fff1c2';dark='#32213a'
    def oval(box,color):d.ellipse(box,color,dark,1)
    oval((0,11,15,27),brown);d.ellipse((1,12,13,23),fur)
    d.ellipse((3,14,11,21),face);d.ellipse((6,16,12,22),brown)
    oval((8,19,23,29),fur);oval((11,26,17,30),brown);oval((22,26,28,29),brown)
    oval((13,15,27,28),fur);d.ellipse((17,18,26,27),face)
    oval((25,17,32,21),brown)
    oval((11,2,19,12),fur);d.ellipse((13,4,17,8),'#ec7453')
    oval((24,1,31,11),fur);d.ellipse((26,3,29,7),'#ec7453')
    oval((10,4,32,20),fur);d.ellipse((12,10,24,19),face);d.ellipse((22,9,31,18),face)
    d.ellipse((13,14,30,19),face)
    for x in [18,27]:
        d.rectangle((x,10,x+1,13),dark);d.point((x,10),'white')
    d.rectangle((22,13,24,14),dark);d.point((23,15),dark)
    d.line((14,14,16,14),'#f79074',2);d.line((29,14,30,14),'#f79074')
    d.polygon([(13,5),(16,2),(23,1),(28,3),(30,6),(13,8)],'#297b94',dark)
    d.line((15,5,27,4),'#70d4c5')
    d.rectangle((20,5,33,7),dark);d.line((21,6,32,6),'#398aa5')
    d.rectangle((20,2,23,4),'#ffd05d');d.point((21,3),cream)
    d.polygon([(14,19),(6,17),(0,18),(3,20),(1,22),(9,21),(16,23)],'#ed3d44',dark)
    d.line((4,19,9,19),'#ffac53')
    oval((12,18,27,22),'#db3146');d.line((16,19,25,19),'#ff8562')
    d.rectangle((10,22,19,28),cream,dark)
    d.line([(11,23),(15,26),(18,23)],'#df4744')
    if mode==4:
        # Bent legs, a lowered head and the satchel swinging forward at impact.
        pose=Image.new('RGBA',im.size)
        pose.alpha_composite(im.crop((0,0,36,23)),(0,5))
        d=ImageDraw.Draw(pose)
        oval((9,26,19,30),brown);oval((22,26,32,30),brown)
        d.rectangle((12,22,21,28),cream,dark)
        d.line([(13,23),(16,26),(20,23)],'#df4744')
        return pose
    if mode in (5,6):
        # Splayed paws at a ledge and a worried face in free fall.
        for x in (18,27):
            d.ellipse((x-2,9,x+2,14),'#fffdf6',dark)
            d.line((x,11,x,13),dark,2)
        d.ellipse((22,15,25,18),dark)
        oval((28,9,35,15),brown);d.line((31,10,33,11),face)
        oval((5,9,11,14),brown)
        if mode==6:
            d.polygon([(13,18),(7,13),(0,5),(4,6),(5,2),(10,11)],'#ee3845',dark)
        else:
            d.rectangle((22,26,30,31),(0,0,0,0))
            oval((25,22,32,27),brown)
    if mode==7:
        # Push off with a long stride, ears up and a trailing envelope.
        d.rectangle((8,26,29,31),(0,0,0,0))
        oval((12,24,17,31),brown);oval((21,23,27,31),brown)
        d.rectangle((9,21,19,28),cream,dark)
        d.line([(10,22),(14,26),(18,22)],'#df4744')
        d.line((10,18,2,26),dark,5);d.line((10,18,2,26),'#fc4539',3)
    if mode==1:
        for x in (18,27):
            d.rectangle((x,10,x+1,13),face)
            d.line((x-1,12,x+2,12),dark)
    elif mode==2:
        # Feet lifted on the way up, scarf down in the slipstream.
        d.rectangle((20,29,30,31),(0,0,0,0))
        oval((23,23,30,27),brown)
        d.polygon([(12,20),(3,23),(1,29),(5,27),(6,30),(8,24)],'#e43845',dark)
    elif mode==3:
        # Front paw and scarf lift as the courier drops.
        oval((29,12,35,18),brown);d.point((33,14),face)
        d.polygon([(13,19),(7,15),(4,11),(3,14),(0,12),(2,17),(10,20)],'#f84142',dark)
    return im
def heading():
    im=Image.new('RGBA',(218,61));d=ImageDraw.Draw(im)
    for i,letter in enumerate('云端邮差'):
        tile=Image.new('RGBA',(58,58));td=ImageDraw.Draw(tile)
        for off,stroke,c in [(5,3,'#243253'),(1,3,'#243253'),(2,0,'#e67538'),(0,0,'#fff6cc')]:
            td.text((29,25+off),letter,font=ImageFont.truetype(fontpath.replace('Black','Bold'),44,index=2),anchor='mm',fill=c,stroke_width=stroke,stroke_fill=c)
        tile=tile.rotate([6,2,-3,-7][i],resample=Image.Resampling.BICUBIC)
        im.alpha_composite(tile,(i*51+3,3 if i in (0,3) else 0))
    return im
def english_heading():
    im=Image.new('RGBA',(218,61));d=ImageDraw.Draw(im)
    f=font(31)
    for off,stroke,c in [(5,3,'#243253'),(1,3,'#243253'),(2,0,'#e67538'),(0,0,'#fff6cc')]:
        d.text((109,26+off),'CLOUD POST',font=f,anchor='mm',fill=c,stroke_width=stroke,stroke_fill=c)
    return im
def rgb565(p):
    if len(p)==4 and p[3]<128:return 0
    return ((p[0]>>3)<<11)|((p[1]>>2)<<5)|(p[2]>>3)
def export(name,im):
    out.write(f'static const uint16_t {name}[]={{\n')
    for y in range(im.height):
        out.write(','.join(str(rgb565(im.getpixel((x,y)))) for x in range(im.width))+',\n')
    out.write('};\n')
with open('main/art.inc','w') as out:
    for i in range(12):export('sky'+str(i),ascent(i))
    from sprites import build
    build(export)
    out.write('static const uint16_t *const skies[]={'+','.join('sky'+str(i) for i in range(12))+'};\n')
    export('pilot',hero());export('title',heading());export('title_en',english_heading())
    for i in range(1,8):export('pilot'+str(i),hero(i))
    chars=sorted(set(re.findall('[^ -~\\s]',Path('main/render.c').read_text())+list(map(chr,range(32,127)))))
    out.write('static const uint32_t letters[]={'+','.join(str(ord(c)) for c in chars)+'};\n')
    for size,weight in [(16,'normal'),(21,'big')]:
        # Retain the original advances so every bilingual label stays within its panel.
        metrics=font(size-1)
        latin=ImageFont.truetype(fontpath.replace('Black','Bold'),size-1,index=2)
        han=ImageFont.truetype(fontpath.replace('Black','Medium' if size==16 else 'Bold'),size,index=2)
        steps=[size if i<32 else (size+1)//2+1 if chr(i).isdigit() else min(size,math.ceil(metrics.getlength(chr(i)))+1) for i in range(128)]
        out.write('static const uint8_t '+weight+'_step[]={'+','.join(map(str,steps))+'};\n')
        # 2-bit coverage with a steep transfer curve preserves narrow counters.
        stride=(size+3)//4
        out.write('static const uint8_t '+weight+f'[][{size*stride}]={{\n')
        for c in chars:
            im=Image.new('L',(size,size))
            chinese=ord(c)>=128
            face=han if chinese else latin
            advance=size if chinese else steps[ord(c)]
            ImageDraw.Draw(im).text((advance/2,size/2-1),c,font=face,anchor='mm',fill=255)
            rows=[]
            for y in range(size):
                for column in range(stride):
                    data=0
                    for i in range(4):
                        x=column*4+i
                        if x>=advance:break
                        v=im.getpixel((x,y))
                        data|=sum(v>=threshold for threshold in (54,122,190))<<(i*2)
                    rows.append(data)
            out.write('{'+','.join(map(str,rows))+'},\n')
        out.write('};\n')
