"""Small, outlined pixel art for the postal route. All drawing uses native LCD pixels."""
from PIL import Image,ImageDraw

ink='#20203e'
ivory='#fff8da'
gold='#ffcc42'
def canvas(w,h):
    im=Image.new('RGBA',(w,h))
    return im,ImageDraw.Draw(im)

def badge():
    im,d=canvas(19,21)
    d.rounded_rectangle((0,0,18,20),3,ink)
    d.rectangle((2,2,16,18),ivory)
    for k in range(4,19,4):
        for x in [1,16]:d.rectangle((x,k,x+1,k+1),ink)
    for x in (4,9,14):
        for y in [1,18]:d.rectangle((x,y,x+1,y+1),ink)
    d.rectangle((4,4,14,16),'#b9224e')
    d.rectangle((4,4,14,13),'#f74846')
    d.polygon([(9,5),(11,9),(14,9),(12,11),(12,14),(9,12),(6,14),(6,11),(4,9),(8,9)],gold)
    d.line((8,8,6,10),ivory)
    return im

def shield():
    im,d=canvas(25,25)
    d.ellipse((0,0,24,24),ink)
    d.ellipse((2,2,22,22),'#64faff')
    d.ellipse((3,4,21,21),'#2a68cf')
    d.ellipse((4,3,20,16),'#38bdfe')
    d.polygon([(12,2),(21,6),(20,15),(12,22),(4,15),(3,6)],ink)
    d.polygon([(12,4),(19,7),(18,14),(12,20),(6,14),(5,7)],'white')
    d.polygon([(12,6),(18,8),(17,13),(12,18),(7,13),(6,8)],'#6ee8ff')
    d.polygon([(8,9),(10,8),(12,10),(14,8),(16,9),(16,12),(12,16),(8,12)],'#ef3d56')
    d.line((9,10,10,10),'white')
    d.line((3,8,8,3),'white',2)
    d.point((20,17),'white')
    return im

def feather(frame):
    im,d=canvas(19,23)
    for n in range(3):
        y=2+4*n+[0,4,8,4][frame]
        x=17-3*n
        d.polygon([(1,12+n*2),(x,y),(x-1,y+5),(x-4,y+8),(2,20)],'#c9abed',ink)
        d.polygon([(2,13+n*2),(x-1,y+2),(x-3,y+5),(4,18)],ivory)
    d.line((3,14,11,11+frame),'white',2)
    return im

def storm():
    im,d=canvas(33,29)
    for x in (6,26):
        s=1 if x==6 else -1
        d.polygon([(x,0),(x+7*s,7),(x+2*s,11)],'#eb4277',ink)
    for off,tone in [(0,ink),(2,'#494376')]:
        for x,y,r in [(8,14,8),(16,11,9),(24,14,8)]:
            d.ellipse((x-r+off,y-r+off,x+r-off,y+r-off),tone)
        d.rounded_rectangle((5+off,12+off,27-off,23-off),4,tone)
    d.ellipse((9,5,20,11),'#7560a6')
    d.arc((3,9,11,16),169,257,'#9285d3',2)
    d.rounded_rectangle((5,11,27,20),4,ink)
    for s in (1,-1):
        d.polygon([(16+s*9,11),(16+s,15),(16+s*5,19),(16+s*9,17)],'#fe3750')
        d.rectangle((16+s*6-1,14,16+s*6+1,16),'#ffb937')
        d.point((16+s*6,15),ivory)
    d.polygon([(15,20),(20,20),(17,23),(20,23),(12,28),(14,25),(11,25)],gold,ink)
    return im

def bubble():
    im,d=canvas(47,47)
    d.ellipse((0,0,46,46),outline='#2871bd',width=2)
    d.ellipse((1,1,45,45),outline='#80faff',width=2)
    for a,b in [(187,226),(236,249),(3,29),(56,109)]:
        d.arc((3,3,43,43),a,b,'white',2)
    d.arc((4,4,42,42),103,143,'#3bd9ff',2)
    return im

def balloon():
    im,d=canvas(92,109)
    for x in [13,78]:
        for j in (0,1):
            d.line((x,94,46+(x-46)//2+j*5,40),ink,3)
            d.line((x,94,46+(x-46)//2+j*5,40),'#cc8a61')
    # Sewn silk panels, a bright rim and a central post horn medallion.
    d.ellipse((13,1,78,59),ink)
    for k in range(3,57):
        f=max(0,1-((k-30)/28)**2)**.5
        for w,base,shade in [(31,'#ff6038','#c6314b'),(24,ivory,'#ffc764'),(15,'#ff5844','#da3657'),(6,'#ff8c36','#fc5825')]:
            r=int(w*f)
            d.line((46-r,k,46+r,k),base if k<40 else shade)
    d.arc((18,6,73,50),195,252,ivory,2)
    d.arc((17,3,74,51),28,153,ink,2)
    for x in range(22,72,8):
        y=49-(x-46)**2//70
        d.polygon([(x-3,y),(x+3,y),(x,y+6)],gold,ink)
    d.ellipse((29,10,63,44),ink)
    d.ellipse((31,12,61,42),gold)
    d.ellipse((33,14,59,40),'#f53f4d')
    d.rounded_rectangle((33,18,59,36),2,ink)
    d.rectangle((35,20,57,34),ivory)
    d.line([(35,33),(46,25),(57,33)],'#edac66',2)
    d.line([(35,20),(46,28),(57,20)],'#ae3250',2)
    d.ellipse((44,26,48,30),'#fd523c')
    d.rectangle((35,55,57,61),ink)
    d.rectangle((37,56,55,58),gold)
    d.rectangle((13,93,78,107),ink)
    for i in range(8):
        x=15+i*8
        d.rectangle((x,96,x+5,105),'#b45139')
        d.rectangle((x,98,x+4,102),'#f39835')
        d.line((x,100,x+4,100),gold)
    d.rounded_rectangle((30,97,61,108),3,ink)
    d.rectangle((32,99,59,106),'#ed4545')
    d.rectangle((36,101,55,103),ink)
    return im

def build(export):
    for i in range(13):export('token'+str(i),emblem(i))
    for i in range(1,7):export('cap'+str(i),hat(i))
    for name,fn in [('postage',badge),('guard',shield),('danger',storm),('aura',bubble),('airship',balloon)]:
        export(name,fn())
    for i in range(12):export('warden'+str(i),warden(i))
    for i in range(4):export('wing'+str(i),feather(i))


def emblem(n):
    im,d=canvas(26,26)
    red,blue,mint,purple='#fc4e49','#3191ed','#50fcda','#9251ec'
    def oval(b,c,w=2):d.ellipse(b,c,ink,w)
    def rect(b,c):d.rounded_rectangle(b,3,c,ink,2)
    def poly(p,c):d.polygon(p,c,ink)
    if n==0:
        poly([(7,14),(2,18),(1,24),(10,21),(16,25),(18,17)],red)
        poly([(4,17),(8,10),(16,2),(24,1),(23,10),(15,18),(9,21)],ivory)
        poly([(15,3),(24,1),(22,10)],red)
        oval((10,7,18,15),blue);d.point((14,9),'white')
        d.line((4,21,1,24),gold,2)
    if n==1:
        rect((11,2,14,11),gold)
        rect((1,2,24,6),mint)
        oval((3,8,22,24),gold)
        rect((6,10,19,19),blue);d.line((8,15,12,12),ivory,2)
        d.line((3,21,22,21),ink,2)
    if n==2:
        for x in [1,13]:
            for y in [14,18,22]:d.line((x,y,x+10,y-2),ink,3);d.line((x,y,x+10,y-2),gold)
            poly([(x,3),(x+7,3),(x+7,8),(x+11,9),(x+11,13),(x,13)],red)
            d.line((x,4,x+6,4),ivory);d.line((x,24,x+11,24),ink,2)
    if n==3:
        oval((1,1,24,24),mint);oval((5,5,20,20),ivory)
        d.line([(13,7),(13,13),(18,15)],ink,2);d.line((5,6,9,3),'white',2)
    if n==4:
        poly([(13,0),(17,8),(25,9),(19,16),(21,25),(13,21),(5,25),(7,16),(0,9),(9,8)],gold)
        d.line((7,10,12,9),ivory,2)
        for x in (10,16):d.line((x,12,x,16),ink,2)
    if n==5:
        for x in (1,9,16,24):d.line((x,13,12,23),ink)
        d.pieslice((0,1,25,26),180,360,red,ink,2);d.pieslice((7,2,18,25),180,360,ivory,ink)
        rect((9,20,16,25),gold)
    if n==6:
        im.paste(badge(),(4,3));d.rectangle((8,7,18,19),gold)
        poly([(13,7),(17,13),(13,19),(9,13)],ivory)
        d.line((0,6,6,6),ink,2);d.line((3,3,3,9),ink,2);d.point((3,6),ivory)
    if n==7:
        oval((3,2,22,23),gold);d.ellipse((7,5,18,19),'#ef8538',ivory,2)
        d.line((12,9,12,16),gold,3)
    if n==8:
        for x in (4,12,19):
            d.line([(x,12),(x+2,19),(x,24)],ink,4)
            d.line([(x,12),(x+2,19),(x,23)],mint,2)
        d.pieslice((1,1,24,29),180,360,'#e965cf',ink,2)
        d.line((6,8,10,5),ivory,2)
    if n==9:
        poly([(1,1),(11,8),(24,1),(22,17),(13,25),(2,16)],purple)
        for x in [4,19]:d.line((x,7,x,12),red,2)
        d.polygon([(10,17),(16,17),(13,21)],ivory)
    if n==10:
        for j in range(4):
            x=j*3;rect((x,2+j*5,25-x,8+j*5),[mint,blue,purple,ivory][j])
    if n==11:
        oval((1,2,24,24),purple);d.ellipse((5,4,21,21),ink)
        d.arc((0,6,25,19),10,183,gold,2);d.arc((3,1,23,20),198,298,ivory,2)
    if n==12:
        poly([(1,0),(9,6),(13,5),(17,6),(24,0),(23,13),(16,18),(13,24),(9,18),(2,13)],red)
        poly([(9,14),(17,14),(13,24)],gold)
    if n in (8,9,12):
        for x,s in [(6,1),(19,-1)]:
            d.line((x,10,x+4*s,12),ink,5);d.line((x,10,x+3*s,12),ivory,2)
    return im

def hat(n):
    im,d=canvas(36,32)
    red,blue='#ef404e','#4ecfff'
    if n==1:
        d.rounded_rectangle((10,1,32,9),4,'#9c5035',ink,2)
        for x in (12,23):
            d.rounded_rectangle((x,2,x+9,9),3,blue,ink,2);d.line((x+2,6,x+5,3),ivory)
    if n==2:
        d.ellipse((7,0,35,23),None,ink,4);d.ellipse((8,1,34,22),None,ivory,2)
        d.rectangle((6,9,11,15),blue,ink);d.arc((12,3,31,17),210,291,ivory,2)
    if n==3:
        d.polygon([(14,7),(2,2),(5,7),(0,10),(13,9)],'#7545c6',ink)
        d.rounded_rectangle((10,1,33,10),4,ink)
        d.rectangle((13,5,31,8),'#8d60dd');d.rectangle((20,4,25,8),ivory,ink)
        d.rounded_rectangle((12,14,31,18),3,ink)
    if n==4:
        d.line([(8,1),(8,14),(14,14)],ink,5);d.line((8,1,8,14),gold,2)
        d.rounded_rectangle((12,7,33,15),4,None,ink,3)
        d.rounded_rectangle((13,8,32,14),3,None,blue,1)
    if n==5:
        d.polygon([(5,9),(9,1),(24,0),(31,7),(11,7)],red,ink)
        d.rounded_rectangle((11,5,33,9),2,ivory,ink);d.ellipse((1,6,8,13),ivory,ink)
    if n==6:
        d.polygon([(11,0),(17,5),(22,0),(26,5),(32,0),(30,9),(13,9)],gold,ink)
        d.rectangle((20,5,23,8),red,ink);d.line((14,7,18,7),ivory)
    return im

def warden(n):
    """Sky wardens wear a matching brass seal but have different silhouettes."""
    im,d=canvas(40,30)
    hue=['#655abc','#ed4881','#299dc6','#ec592f','#227f69','#9969f0',
         '#63cafd','#cc7430','#ac428b','#46ad52','#ed7f79','#4633a8'][n]
    def ball(x,y,r,color):
        d.ellipse((x-r,y-r,x+r,y+r),color,ink,2)
    def poly(points,color):
        d.polygon(points,color,ink,width=2)
    for flip in (False,True):
        def side(pts,c):poly([(39-x if flip else x,y) for x,y in pts],c)
        def orb(x,y,r,c):ball(39-x if flip else x,y,r,c)
        if n==0:
            orb(8,15,8,hue)
            side([(9,17),(2,25),(7,24),(5,29),(15,22)],gold)
        if n==1:
            for x,y in [(6,13),(9,23),(12,6),(19,6)]:orb(x,y,6,hue)
        if n==2:
            for x in [2,9,15]:
                side([(x,16),(x+6,15),(x+8,28),(x+2,25)],hue)
                orb(x+4,24,2,ivory)
        if n==3:
            side([(1,3),(12,10),(11,20),(1,22),(4,14)],gold)
            orb(9,20,6,hue)
        if n==4:
            side([(1,1),(16,12),(11,24),(4,20),(8,18),(2,15)],hue)
        if n==5:
            side([(4,8),(15,14),(19,29),(10,24),(4,27),(0,23),(6,20)],hue)
        if n==6:
            side([(0,12),(10,14),(4,1),(17,9),(13,25)],ivory)
        if n==7:
            for x,y in [(7,18),(9,10),(15,6)]:orb(x,y,6,gold)
        if n==8:
            side([(0,6),(14,13),(10,27),(6,20),(1,21)],hue)
            side([(6,0),(18,8),(9,17)],hue)
        if n==9:
            side([(0,11),(10,14),(16,26),(6,23)],'#8ee24a')
            orb(11,9,8,hue)
        if n==10:
            orb(7,14,7,gold)
            side([(0,5),(15,8),(9,16)],ivory)
        if n==11:
            orb(8,14,7,hue)
            side([(1,1),(19,12),(3,28),(8,15)],gold)
    ball(20,14,13,hue)
    if n in [1,10,11]:ball(20,14,11,gold if n!=11 else '#8261ec')
    d.rounded_rectangle((9,9,31,20),5,ink)
    for x,s in [(12,1),(28,-1)]:
        d.line((x,12,x+5*s,15),ivory,3)
        d.point((x+3*s,16),'#ff6343')
    poly([(16,21),(24,21),(20,27)],gold if n!=9 else ivory)
    d.line((17,5,23,5),ivory,2)
    if n==10:d.line([(20,2),(20,6),(24,7)],ink,2)
    return im
