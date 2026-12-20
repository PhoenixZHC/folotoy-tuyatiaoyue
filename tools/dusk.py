"""Small offline backdrop for the desktop player, using the same pixel scale as the game."""
from PIL import Image,ImageDraw
import random,io,math

def scene():
    r=random.Random(252)
    w,h=512,320
    im=Image.new('RGB',(w,h))
    d=ImageDraw.Draw(im)
    stops=[(0,(17,24,65)),(95,(47,57,117)),(180,(99,89,159)),(228,(218,124,146)),(263,(255,179,118)),(319,(97,73,127))]
    def mix(a,b,t):return tuple(round(x+(y-x)*t) for x,y in zip(a,b))
    for (top,a),(end,b) in zip(stops,stops[1:]):
        for y in range(top,end+1):d.line((0,y,w,y),mix(a,b,(y-top)/(end-top)))
    for k in range(300):
        x,y=r.randrange(w),r.randrange(197)
        tone=mix(im.getpixel((x,y)),(255,241,213),r.uniform(.18,.79))
        d.point((x,y),tone)
        if k%12==0:
            d.line((x-1,y,x+1,y),tone);d.line((x,y-2,x,y+2),tone)
    for x,y in [(138,38),(389,85),(481,29),(67,143)]:
        start=im.getpixel((x,y))
        for j in range(26):d.point((x+j,y-j//2),mix((252,214,184),start,j/26))
        d.line((x,y-1,x,y+1),'#ffdeac')
    x,y=107,86
    for radius,t in [(29,.04),(24,.08),(19,.15),(15,1)]:
        d.ellipse((x-radius,y-radius,x+radius,y+radius),mix(im.getpixel((x,y)),(255,224,178),t))
    d.ellipse((x-7,y-19,x+17,y+5),'#434b8b')
    for i in range(40):
        x=r.randrange(-10,512);y=r.randrange(124,248)
        bg=im.getpixel((max(x,0),y))
        shade=mix(bg,(250,164,155),.36)
        for k in range(4):
            radius=r.randrange(3,15)
            cx=x+10*k
            d.pieslice((cx-radius,y-radius,cx+radius,y+radius),180,360,shade)
            d.pieslice((cx-radius,y-radius+2,cx+radius,y+radius-2),180,360,mix(bg,shade,.27))
        d.line((x-20,y,x+49,y),shade)
    for i in range(4):
        col=['#a46189','#744d86','#493f76','#2c315d'][i]
        for x in range(-20,550,16):
            y=245+i*16+int(math.cos(x/33)*6)+r.randrange(-18,6)
            d.ellipse((x-35,y,x+35,y+92),col)
            d.rectangle((x-20,y+25,x+20,360),col)
    for x in range(-15,540,11):
        base=r.randrange(281,311)
        d.rectangle((x-6,base,x+6,320),'#192443')
        d.polygon([(x-8,base),(x+2,base-r.randrange(4,14)),(x+8,base)],'#1c2447')
        if r.randrange(5)==0:d.rectangle((x-4,base-13,x-2,base),'#1b2647')
        for j in range(base+2,319,6):
            for a in (x-3,x+1):
                if r.random()<.48:d.rectangle((a,j,a+1,j+2),r.choice(['#f8a567','#ffa59c','#a96569']))
    result=io.BytesIO()
    im.save(result,format='PNG',optimize=True)
    return result.getvalue()
