#include "game.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "art.inc"

#define RGB(c) (uint16_t)((((c)>>19)<<11)|((((c)>>10)&63)<<5)|(((c)>>3)&31))
#define INK RGB(0x242746)
#define NAVY RGB(0x354569)
#define PAPER RGB(0xfff4d5)
#define WHITE RGB(0xfffdf0)
#define GOLD RGB(0xffca48)
#define ORANGE RGB(0xeb7837)
#define CORAL RGB(0xe94a47)
#define TEAL RGB(0x199083)
#define MINT RGB(0x7dedb4)
#define BLUE RGB(0x459de8)
#define LILAC RGB(0xb49cf9)
#define PINK RGB(0xffb6a1)
#define SAND RGB(0xeacf98)
#define FROST RGB(0x84f7ff)

static const char *const zones[]={"晨风港","樱花町","碧海湾","落日城","青松谷","紫月岛",
 "初雪岭","金砂镇","星灯巷","翡翠林","晚霞原","银河站"};
typedef struct {uint16_t *buf;int top;} Canvas;
static inline bool visible(Canvas c,int y,int h){return y<c.top+ROWS&&y+h>c.top;}
static inline void dot(Canvas c,int x,int y,uint16_t color){
    if((unsigned)x<W&&(unsigned)(y-c.top)<ROWS)c.buf[(y-c.top)*W+x]=color;
}
static void box(Canvas c,int x,int y,int w,int h,uint16_t color){
    int a=x<0?0:x,b=x+w>W?W:x+w;
    int end=y+h>c.top+ROWS?c.top+ROWS:y+h;
    if(y<c.top)y=c.top;
    if(a>=b)return;
    for(int j=y;j<end;j++){
        uint16_t *p=c.buf+(j-c.top)*W;
        for(int i=a;i<b;i++)p[i]=color;
    }
}
static void soft(Canvas c,int x,int y,int w,int h,uint16_t color){
    box(c,x+3,y,w-6,h,color);box(c,x+1,y+1,w-2,h-2,color);box(c,x,y+3,w,h-6,color);
}
static void panel(Canvas c,int x,int y,int w,int h,uint16_t color){
    if(!visible(c,y,h+3))return;
    soft(c,x,y+3,w,h,INK);soft(c,x,y,w,h,INK);
    soft(c,x+2,y+2,w-4,h-4,color);
}
static void sprite(Canvas c,int x,int y,const uint16_t *img,int w,int h,int scale,bool flip){
    if(!visible(c,y,h*scale))return;
    for(int j=0;j<ROWS;j++){
        int v=c.top+j-y;
        if(v<0||v>=h*scale)continue;
        const uint16_t *row=img+v/scale*w;
        for(int i=0;i<w;i++){
            uint16_t color=row[flip?w-i-1:i];
            if(color)for(int k=0;k<scale;k++)dot(c,x+i*scale+k,c.top+j,color);
        }
    }
}
static unsigned code(const char **p){
    const unsigned char *s=(const unsigned char*)*p;
    if(*s<128){(*p)++;return *s;}
    *p+=3;
    return ((*s&15)<<12)|((s[1]&63)<<6)|(s[2]&63);
}
static int advance(unsigned ch,int size){
    return ch>127?size:size==16?normal_step[ch]:big_step[ch];
}
static int width(const char *p,int size){
    int n=0;
    while(*p)n+=advance(code(&p),size);
    return n;
}
static void label(Canvas c,int x,int y,const char *p,int size,uint16_t color){
    if(!visible(c,y,size))return;
    while(*p){
        unsigned ch=code(&p);
        int l=0,r=sizeof(letters)/sizeof(*letters);
        while(l<r){
            int m=(l+r)/2;
            if(letters[m]<ch)l=m+1;else r=m;
        }
        if(l<(int)(sizeof(letters)/sizeof(*letters))&&letters[l]==ch){
            const uint8_t *rows=size==16?normal[l]:big[l];
            int stride=(size+3)/4;
            int from=y<c.top?c.top-y:0,end=y+size>c.top+ROWS?c.top+ROWS-y:size;
            for(int j=from;j<end;j++){
                uint16_t *line=c.buf+(y+j-c.top)*W;
                for(int k=0;k<stride;k++){
                    unsigned bits=rows[j*stride+k];
                    for(int u=x+k*4;bits;bits>>=2,u++){
                        unsigned a=bits&3;
                        if(!a||(unsigned)u>=W)continue;
                        if(a==3){line[u]=color;continue;}
                        // 25% or 75% ink. Separate green from red/blue in RGB565.
                        uint32_t fg=color,bg=line[u];
                        if(a==1){uint32_t t=fg;fg=bg;bg=t;}
                        unsigned rb=((fg&0xf81f)*3+(bg&0xf81f))>>2;
                        unsigned gr=((fg&0x07e0)*3+(bg&0x07e0))>>2;
                        line[u]=(rb&0xf81f)|(gr&0x07e0);
                    }
                }
            }
        }
        x+=advance(ch,size);
    }
}
static void center(Canvas c,int y,const char *s,int size,uint16_t color){
    if(visible(c,y,size))label(c,(W-width(s,size))/2,y,s,size,color);
}
static void shine(Canvas c,int x,int y,uint16_t color){
    box(c,x-3,y,7,1,color);box(c,x,y-4,1,9,color);box(c,x-1,y-1,3,3,color);
}
static void star(Canvas c,int x,int y,bool on){
    static const int half[]={0,1,2,2,8,7,6,5,4,4,5,5,5,4};
    for(int j=0;j<14;j++){
        int w=half[j];
        box(c,x-w-1,y+j-1,2*w+3,3,INK);
    }
    for(int j=0;j<14;j++){
        int w=half[j];box(c,x-w,y+j,2*w+1,1,on?(j<9?GOLD:ORANGE):SAND);
        if(j>=11)box(c,x-j+11,y+j,2*(j-11)+1,1,INK);
    }
}
static int wave(int tick){int n=tick%64;return (n<32?n:64-n)/4-4;}
static void stamp(Canvas c,int x,int y){sprite(c,x-9,y-10,postage,19,21,1,false);}
static void wings_at(Canvas c,int x,int y,int spread,int t){
    const uint16_t *frames[]={wing0,wing1,wing2,wing3};
    const uint16_t *frame=frames[(t/4)%4];
    sprite(c,x-spread-18,y-14,frame,19,23,1,true);
    sprite(c,x+spread,y-14,frame,19,23,1,false);
}
static void token(Canvas c,int x,int y,int n){
    static const uint16_t *const atlas[]={token0,token1,token2,token3,token4,token5,token6,token7,token8,token9,token10,token11,token12};
    sprite(c,x-13,y-13,atlas[n],26,26,1,false);
}
static void chevron(Canvas c,int x,int y,int direction,uint16_t tone){
    for(int k=-4;k<=4;k++)box(c,x+k-1,y+direction*abs(k),3,2,tone);
}
static void beetle(Canvas c,int x,int y,int tick){
    if(!visible(c,y-15,37))return;
    for(int side=-1;side<=1;side+=2){
        int u=x+side*14,v=y+4+wave(tick*4);
        soft(c,u-6,v,12,8,INK);box(c,u-4,v+2,8,4,PAPER);
        box(c,x+side*7-2,y+14,5,5,INK);
    }
    soft(c,x-12,y,25,17,INK);soft(c,x-10,y+2,21,8,ORANGE);
    box(c,x-9,y+1,19,3,GOLD);box(c,x-5,y+1,9,1,WHITE);
    for(int side=-1;side<=1;side+=2)box(c,x+side*5-1,y+10,3,4,MINT);
    chevron(c,x,y-5+wave(tick*2)/2,-1,INK);
    chevron(c,x,y-7+wave(tick*2)/2,-1,GOLD);
}
static void enemy(Canvas c,int x,int y,int kind,int t){
    if(!visible(c,y-33,66))return;
    if(kind==JELLY&&t>=68){
        int r=t<92?16+(t-68)/3:29;
        for(int i=-r;i<=r;i+=4)for(int s=-1;s<=1;s+=2){
            int u=s*(r-abs(i)*abs(i)/(r+2));
            box(c,x+i,y+u,3,3,t<92?LILAC:WHITE);
            box(c,x+u,y+i,2,3,t<92?LILAC:CORAL);
        }
    }
    if(kind==HOLE||kind==VORTEX)for(int i=0;i<4;i++){
        int a=t*2+i*16,r=kind==HOLE?8+(59-(t+i*15)%60)/3:15;
        box(c,x+wave(a)*r/4,y+wave(a+16)*r/4,3,3,i%2?WHITE:GOLD);
    }
    if(kind==BIRD||kind==IMP)for(int j=-1;j<=1;j+=2){
        for(int i=0;i<7;i++)box(c,x+j*(11+i),y-3+i*wave(t*3)/4,2,4,INK);
    }
    token(c,x,y,kind+7);
}
// Twelve clock positions, shared by the pickup, the pulse and the HUD.
static const int8_t dial[]={0,5,9,10,9,5,0,-5,-9,-10,-9,-5,0,5,9};
static void watch(Canvas c,int x,int y,int hand){
    if(!visible(c,y-15,29))return;
    box(c,x-4,y-15,9,5,INK);box(c,x-2,y-14,5,3,FROST);
    for(int i=-12;i<=12;i++){
        int a=abs(i),w=a==12?3:a==11?6:a==10?7:a==9?8:a>=7?10:a>=4?11:12;
        box(c,x-w,y+i,2*w+1,1,INK);
        if(a<=10)box(c,x-w+2,y+i,2*w-3,1,FROST);
        if(a<=8)box(c,x-w+4,y+i,2*w-7,1,NAVY);
    }
    for(int i=0;i<12;i+=3)box(c,x+dial[i]*7/10-1,y-dial[i+3]*7/10-1,2,2,WHITE);
    for(int n=0;n<7;n++)box(c,x+dial[hand]*n/10-1,y-dial[hand+3]*n/10-1,2,2,WHITE);
    box(c,x,y-1,5,2,GOLD);box(c,x-1,y-1,3,3,GOLD);
}
static void chill(Canvas c,int x,int y,int t){
    if(!visible(c,y-6,13))return;
    int n=t%24;
    for(int s=-1;s<=1;s+=2){
        int w=3+(n<12?n:24-n)/3;
        box(c,x+(s<0?-w:0),y-1,w,3,NAVY);
        box(c,x+(s<0?1-w:0),y,w-1,1,FROST);
    }
    shine(c,x,y,FROST);
}
static void icon(Canvas c,int x,int y,int item,int t){
    if(!visible(c,y-18,36))return;
    if(item==SLOW){
        watch(c,x,y,t/10%12);
    }else if(item>=ROCKET){
        token(c,x,y,item-ROCKET);
        if(item==ROTOR){
            box(c,x-10+t%12,y-10,8,2,WHITE);
            for(int s=-1;s<=1;s+=2)box(c,x+s*12-1,y-6+t%12,2,5,FROST);
        }
        if(item==ROCKET){
            int n=t%6;
            box(c,x-13,y+8,5,6,CORAL);box(c,x-11,y+7,4,5,GOLD);
            box(c,x-10,y+7,2,3,WHITE);dot(c,x-12-n/2,y+12+n,GOLD);
        }
        if(item==BOOTS)chevron(c,x,y-11-t%6,1,GOLD);
        if(item==RARE){
            soft(c,x+3,y-1,13,16,INK);
            label(c,x+5,y-1,"3",16,GOLD);
        }
        if(item>=RARE||item==STAR)shine(c,x+8,y-7+wave(t*2),WHITE);
    }else if(item==LETTER){
        stamp(c,x,y);
        if((t%80)<14)shine(c,x-9+t%80,y-6,WHITE);
    }else if(item==BUBBLE){
        sprite(c,x-12,y-12,guard,25,25,1,false);
        if(t%56<15)shine(c,x+7,y-9,WHITE);
    }else if(item==WINGS){
        wings_at(c,x,y,2,t);
        chevron(c,x,y+2,1,INK);chevron(c,x,y,1,WHITE);
        chevron(c,x,y-5,1,INK);chevron(c,x,y-7,1,GOLD);
    }else if(item==STORM){
        sprite(c,x-16,y-14,danger,33,29,1,false);
        int n=t%40;
        if(n<17)for(int s=-1;s<=1;s+=2){
            int a=x+s*18;
            for(int i=0;i<9;i++){
                int u=a+s*(i<5?i/2:i/2-4);
                box(c,u-1,y-6+i+n/3,4,2,INK);
                box(c,u,y-6+i+n/3,2,1,GOLD);
            }
        }
    }
}
// All pad faces start exactly on the collision plane. Only the rebound moves it.
static void cloud(Canvas c,int x,int y,int w,int type,int t,int recoil){
    if(!visible(c,y-30,54))return;
    int a=x-w/2,b=a+w;
    int drop=recoil>10?3:recoil>6?-2:recoil>3?1:0;
    if(type==CRACK){
        for(int s=-1;s<=1;s+=2){
            int split=recoil>0?(14-recoil):0;
            int l=(s<0?a:x+2)+s*split;
            int dy=y+(s>0?2:0)+drop+split*split/5;
            soft(c,l,dy,w/2-1,12,INK);
            box(c,l+2,dy+2,w/2-5,8,RGB(0xbb4f52));
            box(c,l+2,dy+2,w/2-5,5,PINK);
            box(c,l+3,dy+2,w/2-8,1,PAPER);
            for(int k=0;k<6;k++)box(c,l+6+s*(k<3?k:5-k),dy+k,2,1,INK);
            int n=(t+s*13+64)%42;
            if(n<24)box(c,x+s*(3+n/6),y+10+n*n/40,3,3,s==1?PINK:CORAL);
        }
        return;
    }
    if(type==SPRING){
        int length=9+wave(t*2)/2-drop;
        soft(c,a+2,y+14,w-4,7,INK);
        box(c,a+5,y+16,w-10,2,ORANGE);
        for(int s=-1;s<=1;s+=2)for(int pass=0;pass<2;pass++){
            int u=x+s*(w/4);
            for(int k=0;k<=length;k++){
                int dx=(k*16/length)%8;
                dx=dx>4?8-dx:dx;
                int px=u+dx*2-4;
                if(!pass)box(c,px-4,y+13-k,9,3,INK);
                else box(c,px-2,y+14-k,5,1,k%3?GOLD:WHITE);
            }
        }
        int top=y+5-length;
        soft(c,a,top,w,8,INK);
        box(c,a+2,top+2,w-4,4,ORANGE);
        box(c,a+3,top+2,w-6,2,GOLD);
        for(int i=a+5;i<b-5;i+=8)box(c,i,top+2,3,3,PAPER);
        return;
    }
    y+=drop;
    if(type>=BELT){
        const uint16_t colors[]={BLUE,CORAL,GOLD,TEAL,LILAC,PAPER,PINK};
        int dir=t%2?1:-1;
        soft(c,a,y,w,14,INK);
        soft(c,a+2,y+2,w-4,10,type==POLAR&&dir>0?MINT:colors[type-BELT]);
        box(c,a+4,y+2,w-8,2,WHITE);
        if(type==BELT||type==POLAR){
            for(int i=-1;i<=1;i++){
                int d=type==BELT?dir:-dir*i;
                if(!d){box(c,x-1,y+6,3,5,INK);continue;}
                for(int k=-3;k<=3;k++)box(c,x+10*i+d*(2-abs(k)+(t/5)%3),y+8+k,3,1,INK);
            }
        }else if(type==FLIP){
            int phase=(t+76)%140;
            for(int i=-1;i<=1;i++)box(c,x+8*i-2,y+6,5,4,phase>85&&t%10<5?WHITE:INK);
            box(c,a+2,y+11,(w-4)*(100-phase)/100,2,GOLD);
        }else if(type==LEVER){
            for(int i=0;i<7;i++)box(c,x-i,y+12+i,1+2*i,1,INK);
            for(int i=-1;i<=1;i+=2)chevron(c,x+i*10,y+6,1,INK);
        }else if(type==CHARGE){
            for(int i=-1;i<=1;i++)box(c,x+8*i-3,y+6,6,5,INK);
        }else if(type==LINK){
            for(int i=-1;i<=1;i+=2){
                soft(c,x+i*7-6,y+5,13,7,INK);box(c,x+i*7-3,y+7,7,3,PAPER);
            }
            box(c,x-7,y+8,15,2,INK);
        }else for(int i=-1;i<=1;i++)shine(c,x+9*i,y+8,BLUE);
        return;
    }
    if(type>=FADE){
        const uint16_t face[]={PINK,CORAL,BLUE,LILAC,WHITE,GOLD,MINT,RGB(0xffac65)};
        uint16_t tone=face[type-FADE];
        soft(c,a,y,w,13,INK);
        soft(c,a+2,y+2,w-4,9,tone);
        box(c,a+4,y+2,w-8,2,WHITE);
        if(type==FADE){
            for(int i=0;i<5;i++)box(c,a+3+(t/4+6*i)%(w-6),y+7+i%3*4,3,3,INK);
        }else if(type==FUSE){
            for(int i=0;i<3;i++)box(c,x-9+i*7,y+6,5,4,GOLD);
        }else if(type==LIFT){
            for(int i=-1;i<=1;i+=2)chevron(c,x+i*(w/2-7),y+(i<0?5:9),-i,INK);
            box(c,x-5,y+11,10,5,INK);box(c,x-3,y+13,6,4+wave(t*3)/2,MINT);
        }else if(type==PORTAL){
            for(int j=0;j<4;j++){
                int u=wave(t*2+j*16);
                box(c,x+u*3,y-10+wave(t*2+j*16+16)*3,4,4,WHITE);
            }
            for(int s=-1;s<=1;s+=2){
                soft(c,x+s*14-3,y-23,6,26,INK);
                box(c,x+s*14-1,y-21,2,21,LILAC);
            }
            chevron(c,x,y-9+wave(t*3),1,INK);
        }else if(type==ICE){
            for(int i=a+5;i<b-4;i+=8)for(int j=0;j<7;j++)box(c,i+3-j/2,y+4+j,3,1,BLUE);
            shine(c,x+wave(t)*3,y+9,WHITE);
        }else if(type==TRAMP){
            for(int j=a+3;j<b-4;j+=7)box(c,j,y+5,4,6,ORANGE);
            for(int s=-1;s<=1;s+=2)box(c,x+s*(w/2-5)-2,y+12,5,6,INK);
            for(int j=0;j<2;j++)chevron(c,x,y+6+j*5,1,INK);
        }else if(type==PLANT){
            for(int j=-1;j<=1;j++)soft(c,x+j*8-6,y+5,12,10,TEAL);
            box(c,x-2,y+10,4,10,INK);
            for(int j=-1;j<=1;j+=2)soft(c,x+j*6-5,y+14,10,6,MINT);
        }else{
            for(int j=-1;j<=1;j++)for(int k=-3;k<=3;k++)
                box(c,x+j*8+(t%2?1:-1)*(2-abs(k)),y+7+k,2,1,INK);
        }
        return;
    }
    if(type==MOSS){
        soft(c,a+3,y+4,w-6,10,INK);
        soft(c,x-w/4,y+9,w/2,8,INK);
        soft(c,a+5,y+5,w-10,7,RGB(0x35608a));
        soft(c,x-w/4+2,y+9,w/2-4,6,RGB(0x5481a9));
        for(int i=7;i<w-7;i+=8)box(c,a+i,y+9,4,3,RGB(0x8ad9d7));
        soft(c,a,y,w,10,INK);
        soft(c,a+2,y+2,w-4,6,TEAL);
        box(c,a+3,y+2,w-6,4,MINT);
        box(c,a+5,y+2,w-12,1,PAPER);
        for(int i=7;i<w-6;i+=11)box(c,a+i,y+5,5,2,MINT);
        int side=(x/5)%2?a+7:b-8;
        box(c,side-1,y-4,2,5,INK);
        box(c,side-4,y-4,4,3,TEAL);box(c,side,y-6,4,4,TEAL);
        box(c,side+1,y-6,3,2,MINT);
        return;
    }
    bool wind=type==BREEZE;
    soft(c,a,y,w,13,INK);
    soft(c,a+2,y+2,w-4,9,wind?RGB(0x8348ce):BLUE);
    box(c,a+3,y+2,w-6,3,wind?LILAC:RGB(0x87edff));
    box(c,a+6,y+2,w-12,1,WHITE);
    if(wind){
        for(int j=-1;j<=1;j++){
            int ny=(t+9*(j+1))%27;
            if(t==0)ny=3;
            int u=x+j*11;
            box(c,u-2,y+6,5,4,INK);box(c,u-1,y+6,3,2,WHITE);
            if(!j)continue;
            box(c,u,y-ny-4,2,5,WHITE);
            chevron(c,u,y-ny-7,1,RGB(0x7f4ec6));
            chevron(c,u,y-ny-9,1,WHITE);
        }
    }else{
        for(int s=-1;s<=1;s+=2){
            for(int j=-3;j<=3;j++)box(c,x+s*(w/2-6-abs(j)),y+6+j,2,1,WHITE);
            int u=x+s*(w/2-7);
            soft(c,u-4,y+10,9,5,INK);
            box(c,u-2,y+12,5,2,RGB(0x80ffff));
            box(c,u-1,y+14,3,2+t/3%4,WHITE);
        }
        box(c,x-4,y+6,9,2,INK);
    }
}
static void button(Canvas c,int y,const char *s,bool active){
    panel(c,34,y,172,31,active?GOLD:PAPER);
    box(c,40,y+2,160,2,active?PAPER:WHITE);
    box(c,40,y+27,160,2,active?ORANGE:SAND);
    center(c,y+8,s,16,INK);
    if(active)for(int i=0;i<5;i++)box(c,49+i,y+10+i,2,11-2*i,INK);
}
static const char *const english_zones[]={"Dawn Harbor","Cherry Hill","Azure Bay","Sunset City",
    "Pine Valley","Moon Isle","Snow Peak","Gold Sands","Starlight Lane","Jade Forest","Dusk Prairie","Galaxy Depot"};
#define L(zh,en) (g->save.english?(en):(zh))
static uint16_t dye(int i){
    const uint16_t hues[]={CORAL,BLUE,WHITE,LILAC,MINT,PINK,GOLD};
    return hues[i];
}
// Lean the torso and cap together, keeping the collision plane at the feet.
static void leaning(Canvas c,int x,int y,const uint16_t *img,bool flip,int lean){
    int start=c.top>y?c.top-y:0;
    for(int j=start;j<32&&j+y<c.top+ROWS;j++){
        int u=x+lean*(31-j)/30;
        for(int i=0;i<36;i++){
            uint16_t color=img[j*36+(flip?35-i:i)];
            if(color)dot(c,u+i,y+j,color);
        }
    }
}
static void dressed(Canvas c,int x,int y,const uint16_t *pose,const uint8_t *style,int scale,bool flip,int lean){
    const uint16_t *caps[]={NULL,cap1,cap2,cap3,cap4,cap5,cap6};
    if(!visible(c,y,32*scale))return;
    if(lean)leaning(c,x,y,pose,flip,lean);
    else sprite(c,x,y,pose,36,32,scale,flip);
    int d=pose==pilot4?5:0;
    if(style[0]){
        if(lean)leaning(c,x,y+d,caps[style[0]],flip,lean);
        else sprite(c,x,y+d*scale,caps[style[0]],36,32,scale,flip);
    }
    x+=lean/3;
    if(style[1]){
        uint16_t col=dye(style[1]);
        box(c,x+(flip?10:14)*scale,y+(19+d)*scale,12*scale,3*scale,col);
        box(c,x+(flip?23:3)*scale,y+(19+d)*scale,10*scale,2*scale,col);
    }
    if(style[2]){
        int u=x+(flip?23:5)*scale,v=y+(22+d/2)*scale;
        box(c,u,v,9*scale,8*scale,INK);
        box(c,u+scale,v+scale,7*scale,6*scale,dye(style[2]));
        box(c,u+2*scale,v+2*scale,5*scale,scale,INK);
        box(c,u+4*scale,v+3*scale,2*scale,2*scale,GOLD);
    }
}
static void home(Canvas c,const Game *g){
    sprite(c,11,5,L(title,title_en),218,61,1,false);
    bool focus=g->choice==5;
    soft(c,45,65,150,26,INK);
    soft(c,g->save.english?112:48,68,g->save.english?80:62,20,focus?GOLD:MINT);
    label(c,63,70,"中文",16,L(INK,WHITE));
    label(c,121,70,"English",16,L(WHITE,INK));
    if(focus)for(int i=0;i<6;i++){
        box(c,33+i,72+i,3,12-i*2,INK);box(c,205-i,72+i,3,12-i*2,INK);
    }
    int y=96+wave(g->ticks)/2;
    wings_at(c,120,y+16,17,g->ticks);
    dressed(c,102,y,g->ticks%192<8?pilot1:pilot,g->book.style,1,false,0);
    shine(c,65,110+wave(g->ticks),WHITE);
    stamp(c,183,y+15+wave(g->ticks+12));
    const char *names[]={L("投递航线","Routes"),L("无尽飞行","Endless"),L("飞行手册","Field guide"),L("游戏设置","Settings"),L("俱乐部与挑战","Club & trials")};
    for(int i=0;i<5;i++){
        int v=132+i*32;
        panel(c,34,v,172,28,g->choice==i?GOLD:PAPER);
        center(c,v+6,names[i],16,INK);
        if(g->choice==i)for(int j=0;j<5;j++)box(c,48+j,v+9+j,2,10-j*2,INK);
    }
    char s[64];
    const char *mode=g->ready&&g->save.tilt?L("体感","Tilt"):L("按键","Keys");
    if(g->store_error||g->audio_error)snprintf(s,sizeof s,"%s",g->store_error?L("存档异常","Save error"):L("声音异常","Audio error"));
    else if(g->choice==1)snprintf(s,sizeof s,L("纪录 %u  %s","Best %u  %s"),(unsigned)g->save.best,mode);
    else if(g->choice==2)snprintf(s,sizeof s,L("最佳连击 %u","Best streak %u"),(unsigned)g->save.chain_best);
    else snprintf(s,sizeof s,L("%u/180星  %s","%u/180 stars  %s"),(unsigned)stars_total(&g->save),mode);
    if(g->battery>=0){
        int y=96,level=g->battery;
        soft(c,14,y,24,15,INK);box(c,38,y+5,2,5,INK);
        box(c,17,y+3,18,9,NAVY);box(c,17,y+3,(level*18+99)/100,9,level<=15?CORAL:MINT);
    }
    soft(c,24,294,192,20,INK);center(c,296,s,16,WHITE);
}
static void header(Canvas c,int y,const char *name){
    soft(c,25,y,190,34,INK);center(c,y+6,name,21,GOLD);
}
static void warden(Canvas c,int x,int y,int z){
    static const uint16_t *const faces[]={warden0,warden1,warden2,warden3,warden4,warden5,
        warden6,warden7,warden8,warden9,warden10,warden11};
    sprite(c,x-20,y-15,faces[z],40,30,1,false);
}
static void heart(Canvas,int,int,bool);
static void lock_icon(Canvas c,int x,int y){
    soft(c,x-6,y-8,12,12,INK);box(c,x-3,y-5,6,6,SAND);
    soft(c,x-9,y-2,18,11,INK);box(c,x-6,y,12,6,GOLD);box(c,x-1,y+1,2,4,INK);
}
static void select_route(Canvas c,const Game *g){
    bool back=g->choice>g->save.unlocked;
    int i=back?g->save.unlocked:g->choice,z=i/5;
    char s[56];
    soft(c,15,7,210,38,INK);
    snprintf(s,sizeof s,"%02d   %s",z+1,L(zones,english_zones)[z]);
    center(c,10,s,21,WHITE);
    for(int k=0;k<12;k++)box(c,25+16*k,35,13,4,k==z?GOLD:k*5<=g->save.unlocked?MINT:NAVY);
    const int xs[]={43,117,193,145,63},ys[]={168,151,167,91,92};
    for(int j=0;j<4;j++){
        for(int k=1;k<12;k++){
            int x=xs[j]+(xs[j+1]-xs[j])*k/12;
            int y=ys[j]+(ys[j+1]-ys[j])*k/12+(j==2?0:abs(k-6)-6);
            if(j==2)x+=12-abs(k-6)*2;
            box(c,x-3,y-3,6,6,INK);
            box(c,x-2,y-2,4,4,z*5+j<g->save.unlocked?GOLD:WHITE);
        }
    }
    for(int j=0;j<5;j++){
        int route=z*5+j,x=xs[j],y=ys[j];
        bool active=!back&&route==i,locked=route>g->save.unlocked;
        if(j==4)warden(c,x,y-27,z);
        cloud(c,x,y+8,54,MOSS,0,0);
        if(active)soft(c,x-23,y-18,46,36,WHITE);
        panel(c,x-20,y-15,40,27,active?GOLD:locked?SAND:MINT);
        if(locked)lock_icon(c,x,y-2);
        else{
            snprintf(s,sizeof s,"%02d",route+1);label(c,x-width(s,16)/2,y-9,s,16,INK);
            if(g->save.stars[route])for(int k=0;k<3;k++)star(c,x-17+17*k,y+12,g->save.stars[route]>k);
        }
        if(active){
            if(j==4)dressed(c,x-54,y-32,pilot,g->book.style,1,false,0);
            else dressed(c,x-18,y-46,pilot,g->book.style,1,false,0);
            shine(c,x+24,y-14,GOLD);
        }
    }
    panel(c,14,202,212,60,PAPER);
    for(int k=0;k<13;k++)box(c,20+k*16,206,9,3,k%2?BLUE:CORAL);
    snprintf(s,sizeof s,L("航线 %02d / 60","Route %02d / 60"),i+1);label(c,27,214,s,16,INK);
    for(int k=0;k<3;k++)star(c,156+k*22,215,k<g->save.stars[i]);
    chevron(c,39,238,1,TEAL);chevron(c,39,243,1,TEAL);
    snprintf(s,sizeof s,"%d",target(i));label(c,51,236,s,16,NAVY);
    stamp(c,121,244);snprintf(s,sizeof s,"%d",quota(i));label(c,136,236,s,16,NAVY);
    heart(c,178,243,true);heart(c,195,243,true);
    button(c,273,back?L("返回首页","Home"):L("确认起飞","Take off"),true);
}
static const char *trial_name(const Game *g,int mode){
    const char *titles[]={L("返回俱乐部","Back"),L("守卫连战","Boss rush"),L("单挑守卫","Duel"),
        L("限时飞行","60s sprint"),L("熔岩追逐","Lava chase"),L("一心挑战","One heart"),
        L("精准落点","Bullseye"),L("道具派对","Power party")};
    return titles[mode];
}
static void best_text(char *s,size_t n,uint32_t value,bool timed){
    if(!value)snprintf(s,n,"---");
    else if(timed)snprintf(s,n,"%u.%02us",(unsigned)value/60,(unsigned)value%60*100/60);
    else snprintf(s,n,"%u",(unsigned)value);
}
static void trials(Canvas c,const Game *g){
    int i=g->choice;
    if(g->page==PRACTICE){
        header(c,10,trial_name(g,DUEL));
        panel(c,13,54,214,172,PAPER);
        for(int j=0;j<ZONES;j++){
            int x=45+(j%4)*50,y=88+(j/4)*52;
            if(i==j)panel(c,x-24,y-23,48,44,GOLD);
            warden(c,x,y,j);
            if(g->records.duel[j])star(c,x+13,y+6,true);
        }
        if(i<ZONES){
            soft(c,12,233,216,25,INK);
            char s[32];best_text(s,sizeof s,g->records.duel[i],true);
            label(c,18,237,L(zones,english_zones)[i],16,WHITE);
            label(c,220-width(s,16),237,s,16,GOLD);
        }
        button(c,270,i==ZONES?L("返回","Back"):L("迎战","Fight"),true);return;
    }
    header(c,5,L("挑战赛","Trials"));
    for(int j=0;j<MODES;j++){
        int v=43+j*30,m=(j+1)%MODES;
        bool locked=m==RUSH&&!rush_open(g);
        panel(c,20,v,200,26,i==j?GOLD:PAPER);
        const char *title=locked?L("通过第60关","Clear route 60"):trial_name(g,m);
        label(c,73,v+6,title,16,INK);
        int x=46,y=v+14;
        if(locked)lock_icon(c,x,y);
        else if(m==DUEL||m==RUSH)warden(c,x,y,m==DUEL?0:11);
        else if(m==SPRINT)token(c,x,y,SLOW-ROCKET);
        else if(m==HARD)heart(c,x-7,y,true);
        else if(m==CENTER){cloud(c,x,y-3,34,MOSS,0,0);box(c,x-8,y,17,3,GOLD);}
        else if(m==PARTY)star(c,x,y-6,true);
        else if(m==LAVA){
            for(int k=-2;k<=2;k++){
                int h=9+abs(k)%2*4;
                box(c,x+k*5-2,y+8-h,5,h,CORAL);box(c,x+k*5-2,y+8-h,5,4,ORANGE);
            }
            chevron(c,x,y-8,1,CORAL);
        }else chevron(c,x,y-2,1,INK);
        if(i==j)for(int k=0;k<5;k++)box(c,208-k,y-5+k,2,11-2*k,INK);
    }
    soft(c,18,287,204,25,INK);
    char line[48],value[24];
    int mode=(i+1)%MODES;
    if(mode==DUEL){
        int n=0;
        for(int j=0;j<ZONES;j++)n+=g->records.duel[j]!=0;
        snprintf(line,sizeof line,L("已击破  %d / 12","Cleared  %d / 12"),n);
    }else if(mode==NORMAL)snprintf(line,sizeof line,L("邮差俱乐部","Post Club"));
    else{
        best_text(value,sizeof value,trial_best(g,mode,0),mode==RUSH);
        if(mode==SPRINT)snprintf(line,sizeof line,L("目标 %d   最佳 %s","%d   Best %s"),SPRINT_GOAL,value);
        else snprintf(line,sizeof line,L("最佳  %s","Best  %s"),value);
    }
    center(c,291,line,16,GOLD);
}
static void options(Canvas c,const Game *g){
    header(c,9,L("游戏设置","Settings"));
    const char *names[]={L("优先体感","Tilt"),L("灵敏度","Sensitivity"),L("背景音乐","Music"),
        L("游戏音效","Effects"),L("总音量","Master"),L("音乐音量","BGM vol"),L("音效音量","FX vol"),
        L("音乐试听","Tracks"),g->tilt_settings?L("返回结算","Results"):L("返回首页","Home")};
    const char *on=L("开","On"),*off=L("关","Off");
    const char *level[]={L("低","Low"),L("中","Mid"),L("高","High")};
    const char *vals[]={g->save.tilt?on:off,level[g->save.sensitivity],g->save.music?on:off,g->save.sound?on:off};
    for(int i=0;i<=OPT_BACK;i++){
        int y=49+26*i;
        if(!visible(c,y-2,30))continue;
        bool selected=g->choice==i,edit=selected&&g->editing;
        panel(c,17,y,206,24,edit?MINT:selected?GOLD:PAPER);
        if(selected)for(int k=0;k<5;k++)box(c,25+k,y+7+k,2,11-2*k,INK);
        if(i==OPT_BACK){center(c,y+4,names[i],16,INK);continue;}
        if(i!=OPT_PREVIEW||!edit)label(c,35,y+4,names[i],16,INK);
        if(i<OPT_MASTER){
            const char *val=vals[i];
            if(i!=1){
                bool active=i==0?g->save.tilt:i==2?g->save.music:g->save.sound;
                soft(c,141,y+5,29,14,active?TEAL:NAVY);
                box(c,active?157:144,y+7,10,10,WHITE);
            }
            label(c,211-width(val,16),y+4,val,16,INK);
        }else if(i==OPT_PREVIEW){
            int n=g->preview?g->preview:TITLE;
            const char *v=n==TITLE?L("首页","Title"):n==GUARD?L("守卫","Guard"):
                n==FINALE?L("决战","Finale"):L(zones,english_zones)[n-DAWN];
            if(edit){
                // Show the entire title with track number while browsing.
                char number[8];snprintf(number,sizeof number,"%02d",n%100);
                label(c,36,y+4,number,16,NAVY);
                label(c,209-width(v,16),y+4,v,16,INK);
            }else{
                for(int k=0;k<2;k++){
                    int x=189+9*k;
                    soft(c,x-5,y+13,8,6,TEAL);
                    box(c,x,y+6,3,10,TEAL);
                }
                box(c,189,y+5,12,3,TEAL);
            }
        }else{
            int n=volume(&g->book,i-OPT_MASTER);
            bool muted=(i==OPT_MUSIC&&!g->save.music)||(i==OPT_FX&&!g->save.sound);
            for(int j=0;j<10;j++){
                int h=5+j;
                box(c,116+6*j,y+18-h,5,h,j>=n?SAND:muted?NAVY:TEAL);
            }
            char amount[8];snprintf(amount,sizeof amount,"%d",10*n);
            label(c,210-width(amount,16),y+4,amount,16,INK);
        }
    }
    bool mute=!volume(&g->book,MAIN_VOL)||!g->save.music||!volume(&g->book,MUSIC_VOL);
    const char *hint=g->ready?L("已连接体感传感器","Tilt sensor ready"):L("未检测体感，使用按键","No sensor. Use keys");
    if(g->choice==1&&g->ready)hint=L("确定切换灵敏度","OK to change level");
    if(g->choice>=OPT_MASTER&&g->choice<OPT_BACK){
        hint=g->editing?L("上加 下减  确定保存","Up +  Down -  OK save"):L("确定调节","OK to adjust");
        if(g->choice==OPT_PREVIEW)
            hint=mute?L("音乐已静音","Music muted"):g->editing?L("上下切歌  确定返回","Up / Down   OK back"):L("确定试听","OK to play");
    }
    soft(c,16,286,208,24,INK);
    center(c,290,hint,16,WHITE);
}
static void magnet_icon(Canvas c,int x,int y){
    soft(c,x-8,y-7,17,15,INK);
    soft(c,x-6,y-6,13,12,CORAL);
    box(c,x-3,y-7,7,10,INK);
    for(int k=-1;k<=1;k+=2)box(c,x+k*5-1,y-6,3,4,WHITE);
}
static void guide(Canvas c,const Game *g){
    int i=g->choice;
    static const char *const lines[2][GUIDE_PAGES][5]={
      {
        {"踩云弹起，落篮送信","上键向左  下键向右","可从屏幕两边穿过","体感版拿稳再倾斜","确定键暂停或继续"},
        {"邮票达标多一星","泡泡挡住一次伤害","羽翼带你飞高","避开巡游的雷云","落篮和无伤各一星"},
        {"绿云稳稳接住你","蓝云左右移动","金云强力弹跳","粉云弹一次再碎","紫云带来上升气流"},
        {"连续踩中金色中心","每次落点都要更高","三连吸邮票五秒","六连获得护盾","踩偏或受伤会断连"},
        {"跳过就消失","三盏灯灭就消失","上下升降","传送到配对光圈","冰面滑行难刹车"},
        {"超级弹床连续冲高","藤叶弹跳","顺着风向调整","金票抵三张并散射","金币加一票和分数"},
        {"火箭冲刺四秒","旋翼慢升可转向","弹簧鞋强化三跳","敌人与移动台半速6秒","星光无敌五秒"},
        {"失足自动开伞","水母放电时别踩","短距离追踪","旋风改变方向","黑洞会把你吸近"},
        {"飞鸟俯冲","踩雷云也能反弹","连踩甲虫多拿票","避开黑洞和电圈","无敌时碰撞消灭"},
        {"每千高度有奖励段","每三连增加一倍","得分倍率最高五倍","无尽按得分排名","收集邮票解锁装扮"},
        {"传送带推你一把","翻面时无法落脚","踩边缘弹得更高","踩三次蓄满起飞","一踩两块都消失"},
        {"靠近时显形","箭头指向磁力方向","对准上方自动发射","金邮票开启扇形发射","连续精准落点加速发射"},
        {"每五关遇到守卫","左右移动对准守卫","红线锁定后离开","击破后获得护盾","再落篮完成投递"}
      },{
        {"Land in the basket","Up = left   Down = right","Wrap at either edge","Hold still, then tilt","OK to pause / play"},
        {"Stamp goal","Blocks one hit","Fly higher","Dodge storms","Land / no hits"},
        {"Safe landing","Moves sideways","High bounce","Bounces once","Updraft"},
        {"Hit gold centers","Land higher each time","3   Magnet for 5s","6   Shield","Miss ends streak"},
        {"One bounce","Lights count down","Moves vertically","Paired gate","Slippery ice"},
        {"Super bounce","Leaf spring","Follow the gust","3 stamps + fan","Stamp + points"},
        {"Rocket for 4s","Steer the rotor","3 spring jumps","Half speed 6s","Invincible 5s"},
        {"Auto rescue","Avoid the pulse","Chases briefly","Side gusts","Pulls you in"},
        {"Dives at you","Bounce on top","Chain for stamps","Avoid holes and sparks","Stars defeat foes"},
        {"Bonus every 1000","3 hits raise the boost","Up to 5x points","Rank by endless score","Stamps unlock gear"},
        {"Belt pushes you","Flips away","Edge jumps higher","3 hits launch you","Both links vanish"},
        {"Appears up close","Pull or push","Auto aim overhead","Gold fires a fan","Streak fires faster"},
        {"Every 5th route","Line up to attack","Dodge red lanes","Win a shield","Then land to deliver"}
      }};
    header(c,20,L("飞行手册","Field guide"));
    panel(c,10,69,220,195,PAPER);
    for(int k=0;k<5;k++){
        int y=87+k*35;
        const char *line=lines[g->save.english][i][k];
        if(!i||i==9||(i==12&&k>0)||(i==11&&k>=2)||(i==8&&k>=3)||(i==3&&(k<2||k==4)))center(c,y,line,16,INK);
        else{
            if(i==1&&k<4)icon(c,36,y+8,k+1,22);
            if(i==1&&k==4)star(c,36,y,true);
            if(i==12)warden(c,34,y+7,0);
            if(i==10)cloud(c,35,y,34,BELT+k,79,0);
            if(i==11)cloud(c,35,y,34,VEIL+k,79,0);
            if(i==2)cloud(c,36,y,34,k,k==BREEZE?0:27,0);
            if(i==3&&k==2)magnet_icon(c,34,y+8);
            if(i==3&&k==3)icon(c,34,y+8,BUBBLE,22);
            if(i==4)cloud(c,35,y,34,FADE+k,16,0);
            if(i==5&&k<3)cloud(c,35,y,34,TRAMP+k,19,0);
            if(i==5&&k>=3)icon(c,35,y+7,k==3?RARE:COIN_DROP,21);
            if(i==6)icon(c,35,y+7,k+ROCKET,20);
            if(i==7&&!k)icon(c,35,y+7,CHUTE,0);
            if(i==7&&k)enemy(c,35,y+7,k,40);
            if(i==8&&k==2)beetle(c,35,y,16);
            if(i==8&&!k)enemy(c,35,y+7,BIRD,16);
            if(i==8&&k==1)icon(c,35,y+7,STORM,30);
            label(c,58,y,line,16,INK);
        }
    }
    char s[60];snprintf(s,sizeof s,L("上下翻页 %d/13  确定返回","Up/Down %d/13 OK"),i+1);
    soft(c,10,279,220,24,INK);center(c,283,s,16,WHITE);
}
// The active category expands to show its name. The other four keep their icons.
static void garment(Canvas c,int x,int y,int part,bool active){
    uint16_t col=active?INK:WHITE,cut=active?GOLD:INK;
    switch(part){
    case 0: // T-shirt
        box(c,x-6,y-7,13,15,col);
        box(c,x-10,y-5,21,6,col);
        box(c,x-8,y-6,17,2,col);
        box(c,x-3,y-7,7,2,cut);box(c,x-2,y-5,5,1,cut);
        box(c,x+1,y,4,2,cut);
        break;
    case 1:
        box(c,x-7,y-6,15,5,col);box(c,x-5,y-1,5,9,col);
        box(c,x+1,y-1,5,6,col);box(c,x-5,y+5,5,1,cut);
        box(c,x+1,y+2,5,1,cut);break;
    case 2:
        soft(c,x-4,y-9,9,9,col);box(c,x-2,y-7,5,2,cut);
        soft(c,x-8,y-5,17,13,col);box(c,x-6,y,13,2,cut);
        box(c,x-1,y,3,4,cut);break;
    case 3:
        shine(c,x+4,y-4,col);shine(c,x-2,y+2,col);
        box(c,x-8,y+6,3,3,col);box(c,x-7,y-5,3,3,col);break;
    case 4:
        chevron(c,x,y-1,-1,col);chevron(c,x,y+4,-1,col);
        box(c,x-9,y+7,19,2,col);break;
    }
}
static void fitting(Canvas c,const Game *g,const uint8_t *style){
    int t=g->ticks%384,part=g->slot;
    bool back=g->choice==STYLES;
    if(visible(c,12,40)){
        const char *parts[]={L("服装","Outfit"),L("围巾","Scarf"),L("背包","Pack"),L("尾焰","Trail"),L("落地","Landing")};
        soft(c,10,13,220,36,INK);
        for(int j=0,x=14;j<PARTS;j++){
            bool active=j==part;
            if(active){
                soft(c,x,17,104,28,GOLD);
                label(c,x+26+(77-width(parts[j],16))/2,23,parts[j],16,INK);
            }
            garment(c,x+13,30,j,active);
            x+=active?104:27;
        }
    }
    if(!visible(c,52,127))return;
    int lift=5+wave(t);
    // Airmail pedestal. Only preview particles that exist on the selected kit.
    panel(c,53,157,134,15,PAPER);
    for(int x=60;x<178;x+=16)for(int k=0;k<7;k++)
        box(c,x+3-k/2,162+k,7,1,x%32==28?CORAL:BLUE);
    soft(c,85,156,70,5,SAND);
    if(style[3])for(int j=0;j<7;j++){
        int a=(t+j*8)%56;
        int x=86-a,y=128+lift+wave(a*2)*2+a/4;
        shine(c,x,y,INK);shine(c,x,y-1,dye(style[3]));
    }
    if(style[4]||part==4)for(int side=-1;side<=1;side+=2)for(int j=0;j<4;j++){
        int a=(t+j*12)%48;
        int x=120+side*(19+a*3/2),y=156-a*(48-a)/28;
        shine(c,x,y,INK);shine(c,x,y-1,style[4]?dye(style[4]):GOLD);
    }
    dressed(c,66,54+lift,pilot,style,3,false,0);
    // Mark the small accessories without covering them.
    if(!back&&(part==1||part==2)){
        int x=part==1?158:74,y=(part==1?115:131)+lift;
        int sign=part==1?1:-1;
        for(int j=0;j<7;j++){
            int u=x+sign*(j+wave(t*2)/2);
            box(c,u-1,y-j-2,3,j*2+5,INK);
        }
        for(int j=1;j<7;j++)box(c,x+sign*(j+wave(t*2)/2),y-j+1,1,j*2-1,GOLD);
    }
}
static void swatch(Canvas c,int x,int y,int n,bool focus,bool worn,bool open){
    if(focus){
        soft(c,x-13,y-15,26,30,INK);soft(c,x-11,y-13,22,26,GOLD);
    }
    soft(c,x-9,y-10,18,20,INK);
    if(n==STYLES){
        box(c,x-6,y-1,12,3,WHITE);box(c,x+4,y-5,2,5,WHITE);
        for(int k=-4;k<=4;k++)box(c,x-6+abs(k),y+k,3,2,WHITE);
        return;
    }
    soft(c,x-7,y-8,14,16,dye(n));
    if(worn){
        for(int j=0;j<4;j++)box(c,x-5+j,y+j-1,3,3,INK);
        for(int j=0;j<7;j++)box(c,x-2+j,y+2-j,3,3,INK);
    }else if(!open){
        soft(c,x-4,y-6,8,10,INK);box(c,x-2,y-4,4,5,dye(n));
        box(c,x-5,y-1,10,7,INK);box(c,x-1,y+1,2,3,WHITE);
    }else box(c,x-4,y-6,8,2,WHITE);
}
static void wardrobe(Canvas c,const Game *g,const char *name,const char *goal,unsigned value,int need){
    int n=g->choice,part=g->slot,worn=g->book.style[part];
    bool back=n==STYLES,open=!back&&unlocked(g,n);
    uint8_t style[PARTS];memcpy(style,g->book.style,PARTS);
    if(!back)style[part]=n;
    fitting(c,g,style);
    if(!visible(c,178,132))return;
    panel(c,9,179,222,99,PAPER);
    const char *title=back?L("返回","Back"):name;
    int size=width(title,21)>111?16:21;
    label(c,21,size==16?191:188,title,size,INK);
    if(!back){
        const char *status=n==worn?L("已穿戴","Worn"):open?L("试穿","Preview"):L("未解锁","Locked");
        int w=width(status,16)+14;
        soft(c,218-w,187,w,24,n==worn?MINT:open?GOLD:INK);
        label(c,225-w,191,status,16,open?INK:WHITE);
    }
    if(visible(c,214,31))for(int j=0;j<=STYLES;j++)
        swatch(c,29+j*26,230,j,n==j,j==worn,unlocked(g,j));
    if(back)center(c,252,L("返回俱乐部","Back to club"),16,NAVY);
    else if(!open){
        char s[40];snprintf(s,sizeof s,"%s %u/%d",goal,value,need);
        int w=width(s,16);
        label(c,20,252,s,16,NAVY);
        soft(c,30+w,255,189-w,10,INK);
        box(c,32+w,257,185-w,6,SAND);
        box(c,32+w,257,(185-w)*value/need,6,TEAL);
    }else{
        const char *next[]={L("围巾","Scarf"),L("背包","Pack"),L("尾焰","Trail"),L("落地","Landing")};
        char s[48];
        if(part==PARTS-1)snprintf(s,sizeof s,"%s",L("最后一项","Final step"));
        else snprintf(s,sizeof s,L("下一项  >  %s","Next  >  %s"),next[part]);
        center(c,252,s,16,NAVY);
    }
    soft(c,13,286,214,24,INK);
    chevron(c,31,290,1,GOLD);chevron(c,31,304,-1,GOLD);
    label(c,43,290,L("切换","Browse"),16,WHITE);
    if(open||back){
        const char *action=back?L("返回","Back"):n!=worn?L("穿戴","Wear"):part==PARTS-1?L("完成","Done"):L("继续","Next");
        label(c,125,290,L("确定","OK"),16,GOLD);
        label(c,168,290,action,16,WHITE);
    }else label(c,121,290,L("末项返回","Last exits"),16,GOLD);
}
static void club(Canvas c,const Game *g){
    int i=g->choice;
    const Book *b=&g->book;
    char s[64];
    if(g->page==CLUB){
        header(c,9,L("邮差俱乐部","Post Club"));
        const char *names[]={L("更衣室","Wardrobe"),L("邮票册","Stamp album"),L("无尽排行","High scores"),L("成就","Awards"),L("挑战赛","Trials"),L("返回首页","Home")};
        for(int j=0;j<6;j++)button(c,50+j*37,names[j],i==j);
        snprintf(s,sizeof s,L("已投递 %u","Delivered %u"),(unsigned)b->deliveries);
        soft(c,21,274,198,24,INK);center(c,278,s,16,GOLD);return;
    }
    const char *hint=L("上下切换   确定返回","Up/Down  OK back");
    if(g->page==RANK){
        header(c,13,L("无尽排行","High scores"));
        for(int j=0;j<TOP;j++){
            int y=55+32*j;
            panel(c,19,y,202,28,j==i?GOLD:PAPER);
            snprintf(s,sizeof s,"#%d",j+1);label(c,34,y+6,s,16,INK);
            snprintf(s,sizeof s,"%u",(unsigned)b->top[j].points);
            const char *score=b->top[j].points?s:"---";
            label(c,202-width(score,16),y+6,score,16,INK);
        }
        const Result *r=b->top+i;
        soft(c,12,221,216,52,INK);
        snprintf(s,sizeof s,L("最高 %u  连击 %u","Peak %u  x%u"),(unsigned)r->height,(unsigned)r->chain);
        center(c,227,s,16,GOLD);
        snprintf(s,sizeof s,L("邮票 %u  击败 %u","Mail %u  KO %u"),(unsigned)r->stamps,(unsigned)r->kills);
        center(c,249,s,16,WHITE);
    }else if(g->page==ALBUM){
        header(c,13,L("邮票册","Stamp album"));
        panel(c,16,56,208,216,PAPER);
        for(int j=0;j<12;j++){
            int x=48+(j%4)*48,y=91+j/4*52;
            if(i==j)soft(c,x-22,y-24,44,49,GOLD);
            if(b->album&(1u<<j)){
                sprite(c,x-19,y-21,postage,19,21,2,false);
                for(int row=0;row<25;row++)if(visible(c,y-13+row,1))
                    for(int k=0;k<22;k++)dot(c,x-11+k,y-13+row,skies[j][(525+row*5)*120+k*5]);
                shine(c,x+3,y-6,GOLD);
            }else{
                soft(c,x-16,y-19,32,38,SAND);label(c,x-5,y-9,"?",16,INK);
            }
        }
        snprintf(s,sizeof s,"%02d  %s",i+1,L(zones,english_zones)[i]);center(c,224,s,16,INK);
        snprintf(s,sizeof s,L("累计邮票 %u","Total %u"),(unsigned)b->total);center(c,247,s,16,TEAL);
    }else{
        const char *styles[]={L("邮差","Courier"),L("飞行员","Aviator"),L("宇航员","Astronaut"),L("忍者","Ninja"),L("潜水员","Diver"),L("圣诞老人","Santa"),L("黄金邮差","Golden")};
        const char *req[]={L("初始","Default"),L("邮票","Stamps"),L("无尽","Peak"),L("击败","KOs"),L("连击","Streak"),L("金邮票","Gold mail"),L("星星","Stars")};
        unsigned value[]={0,b->total,g->save.best,b->kills,g->save.chain_best,b->gold,stars_total(&g->save)};
        const int need[]={0,15,1800,5,8,10,60};
        if(g->page==WARDROBE){
            const char *colors[]={L("初始","Default"),L("天空蓝","Sky"),L("雪白","Snow"),L("紫罗兰","Violet"),L("薄荷绿","Mint"),L("樱花粉","Blush"),L("黄金","Gold")};
            int k=i==STYLES?0:i;
            wardrobe(c,g,g->slot?colors[k]:styles[k],req[k],value[k],need[k]);return;
        }
        int n=i+1;
        snprintf(s,sizeof s,L("成就 %d/6","Awards %d/6"),n);
        header(c,16,s);
        uint8_t style[PARTS];memcpy(style,b->style,PARTS);style[0]=n;
        for(int j=0;j<5;j++){
            shine(c,49+6*j,139+wave(j*8),dye(style[3]));
            shine(c,78+j*21,170+wave(j*8),style[4]?dye(style[4]):WHITE);
        }
        dressed(c,66,65+wave(0),pilot,style,3,false,0);
        panel(c,15,182,210,88,PAPER);
        center(c,190,styles[n],21,INK);
        snprintf(s,sizeof s,"%s %u/%d",req[n],value[n]>(unsigned)need[n]?(unsigned)need[n]:value[n],need[n]);
        center(c,216,s,16,NAVY);
        bool ok=unlocked(g,n);
        center(c,240,ok?L("已解锁","Unlocked"):L("未解锁","Locked"),16,ok?TEAL:CORAL);
    }
    soft(c,12,282,216,24,INK);center(c,286,hint,16,WHITE);
}
static int screen_y(const Game *g,int y){return 263+g->camera-y+(g->impact>2?(g->impact/2%2?1:-1)*(g->impact>=7?2:1):0);}
static void weather(Canvas c,const Game *g){
    int t=g->clock;
    // Near wisps cross the edges faster than the distant sky.
    for(int j=0;j<3;j++){
        int y=(g->camera*3/4+143*j+77)%432-36;
        if(!visible(c,y-8,20))continue;
        int x=(j==1?W-20:-20)+wave(t/2+17*j)*3;
        soft(c,x-10,y,51,8,RGB(0xc3dbff));
        soft(c,x+4,y-6,22,12,PAPER);
        box(c,x-8,y,44,4,PAPER);box(c,x-15,y+10,37,1,WHITE);
    }
    if(g->zone==1||g->zone==6||g->zone==7||g->zone==9){
        uint16_t hue=g->zone==1?PINK:g->zone==6?WHITE:g->zone==7?SAND:MINT;
        for(int i=0;i<16;i++){
            int y=(g->camera/2+i*57+t/(1+i%3))%336-8;
            if(!visible(c,y,7))continue;
            int x=wrap(i*63+t/(g->zone==7?1:4)+wave(t+i*8));
            if(g->zone==6&&i%3==1)shine(c,x,y,hue);
            else{box(c,x,y,4,3,hue);box(c,x+2,y-1,g->zone==7?10:3,2,hue);}
        }
    }
    if((g->zone==6||g->zone==7)&&g->high>300&&g->high%810<236&&(!g->goal||g->goal-g->high>=250)){
        int direction=(g->world/2)%128;
        int side=direction>32&&direction<96?1:-1;
        for(int i=0;i<6;i++){
            int x=wrap(side*(g->world*4+i*73)),y=76+38*i;
            if(!visible(c,y-3,7))continue;
            box(c,x-10,y,20,1,WHITE);
            for(int k=-3;k<=3;k++)dot(c,x+side*(10-abs(k)),y+k,WHITE);
        }
    }
    if(g->rocket||g->rotor||g->vy>=105)for(int i=0;i<11;i++){
        int y=(i*61+t*(g->rocket?11:5))%370-50;
        box(c,(i*67+18)%W,y,2,11+i%5*5,i%2?WHITE:GOLD);
    }
    if(g->route<0&&g->high>=1000&&g->high%1000<330){
        for(int i=0;i<SLOTS;i++)if(g->pads[i].active&&g->pads[i].item==COIN_DROP){
            for(int j=0;j<9;j++){
                int v=(t*3+j*71)%360-18,u=(j*83+25)%W;
                box(c,u,v,2,9,GOLD);box(c,u-1,v+7,4,3,WHITE);
            }
            break;
        }
    }
    if(g->route<0&&g->old_best){
        int y=screen_y(g,g->old_best);
        if(visible(c,y-15,30)){
            for(int x=0;x<W;x+=10)box(c,x,y,6,2,GOLD);
            soft(c,12,y-13,25,24,INK);star(c,24,y-9,true);
            box(c,22,y+4,5,5,GOLD);box(c,18,y+8,13,2,GOLD);
        }
    }
    for(int k=0;k<6;k++){
        int x=(k*71+53+t/7)%310-35;
        int y=(k*101+g->camera*2/5+29)%388-34;
        if(!visible(c,y-9,19))continue;
        if(g->camera>(g->goal?g->goal/2:1600)){
            int a=(t+k*19)%100;
            if(a<24)shine(c,x,y,a<12?PAPER:LILAC);
            else box(c,x,y,2,2,LILAC);
        }else{
            box(c,x-12,y,33,2,WHITE);box(c,x+24,y,6,2,WHITE);
            box(c,x-4,y-3,16,3,WHITE);box(c,x+2,y-5,6,2,WHITE);
            box(c,x-19,y+4,16,1,WHITE);
        }
    }
    if(g->camera>(g->goal?g->goal*2/3:2200)){
        int a=t%177;
        if(a<54)for(int i=0;i<13;i++){
            int u=235-a*5+i*3,v=36+a*2-i;
            box(c,u,v,3,2,i<3?WHITE:LILAC);
        }
    }
}
static void station(Canvas c,int x,int y,int t,bool locked){
    if(!visible(c,y-96,118))return;
    sprite(c,x-46,y-94,airship,92,109,1,false);
    soft(c,x-40,y,80,7,INK);
    for(int k=0;k<12;k++)box(c,x-36+k*6,y+1,6,4,k%2?CORAL:WHITE);
    if(locked){
        box(c,x-35,y,70,5,NAVY);
        for(int i=-32;i<33;i+=8)box(c,x+i,y+1,4,3,GOLD);
        soft(c,x-7,y-27,15,16,INK);box(c,x-4,y-24,9,8,PAPER);
        soft(c,x-11,y-19,23,18,INK);box(c,x-8,y-16,17,12,GOLD);
        box(c,x-2,y-14,5,5,INK);box(c,x-1,y-10,3,4,INK);
        return;
    }
    int dy=(t/3)%9;
    for(int s=-1;s<=1;s+=2){
        int u=x+s*35;
        box(c,u-3,y-7,7,8,INK);
        box(c,u-2,y-5,5,5,dy<5?GOLD:WHITE);
        if(dy<4)shine(c,u,y-5,GOLD);
    }
    for(int i=0;i<2;i++){
        int cy=y-29+dy+i*8;
        for(int j=-2;j<=2;j++)chevron(c,x+j,cy,-1,INK);
        chevron(c,x,cy-2,-1,INK);
        chevron(c,x,cy,-1,i?GOLD:WHITE);
    }
}
// Repeat the same shield and heart on the pickup, the courier, and the life meter.
static void crest(Canvas c,int x,int y){
    for(int j=0;j<16;j++){
        int w=j<3?2+j*3:j<10?8:15-j;
        box(c,x-w-1,y+j-1,2*w+3,3,INK);
    }
    for(int j=1;j<15;j++){
        int w=j<3?1+j*3:j<10?7:15-j;
        box(c,x-w,y+j,2*w+1,1,j<5?WHITE:RGB(0x68efff));
        box(c,x+w-1,y+j,2,1,BLUE);
    }
    for(int j=0;j<5;j++)box(c,x-4+j,y+6+j,9-2*j,1,CORAL);
    box(c,x-4,y+4,4,2,CORAL);box(c,x+1,y+4,4,2,CORAL);dot(c,x-3,y+5,WHITE);
}
static void particles(Canvas c,const Game *g,const Burst *e){
    int n=LIFE-e->life,x=e->x,y=screen_y(g,e->y);
    if(e->kind==COIN){
        if(e->item==COIN_DROP&&visible(c,y-37,48)){
            char s[12];snprintf(s,sizeof s,"+%u",(unsigned)e->reward);
            int w=width(s,16)+6,u=x+13;
            if(u+w>W)u=x-13-w;
            soft(c,u,y-8-n,w,17,INK);label(c,u+3,y-8-n,s,16,GOLD);
        }
        if(e->item==RARE&&n<22){
            // Three stamp silhouettes separate, then merge into the counter.
            int a=22-n,v=22+(e->screen-22)*a/22-n*a/9;
            if(visible(c,v-15,44)){
                for(int k=-1;k<=1;k++){
                    int u=101+(x-101)*a*a/484+k*n*a/5;
                    if(n<15)stamp(c,wrap(u),v+abs(k)*7);
                    else shine(c,wrap(u),v+abs(k)*4,GOLD);
                }
            }
            return;
        }
        // A magnet first pulls the stamp to the courier along the short seam.
        int start=e->screen;
        if(e->attracted){
            int px=g->x/Q,py=screen_y(g,g->y/Q)-14;
            if(n<8){
                int dx=distance_x(x,px),dy=start-py;
                int u=wrap(px+dx*(8-n)/8),v=py+dy*(8-n)/8;
                if(visible(c,v-14,29)){
                    stamp(c,u,v);
                    for(int i=1;i<=3;i++)
                        box(c,wrap(u+i*dx/12)-1,v+i*dy/12,3,2,i==1?GOLD:WHITE);
                }
                return;
            }
            x=px;start=py;n=(n-8)*5/3;
        }
        // Curve into the fixed stamp counter.
        if(n<20){
            int a=20-n;
            int u=101+(x-101)*a*a/400,v=22+(start-22)*a/20-n*a/7;
            if(visible(c,v-16,32)){
                if(e->item==COIN_DROP&&n<6)token(c,u,v,COIN_DROP-ROCKET);
                else if(n<10)stamp(c,u,v);
                else shine(c,u,v,GOLD);
                shine(c,u+7,v+8,WHITE);
            }
        }
        if(n<12&&visible(c,y-25,45))for(int i=-1;i<=1;i+=2)
            shine(c,wrap(x+i*(n+5)),y-n,WHITE);
        return;
    }
    if(!visible(c,y-55,162))return;
    if(e->kind==DEFLECT){
        for(int k=0;k<12;k++){
            int r=19+n*5/4;
            int dx=wave(5*k+2),dy=wave(5*k+18);
            int u=wrap(x+dx*r/4),v=y+dy*r/4+n*n/55;
            int size=n<8?4:n<16?3:2;
            for(int j=-size;j<=size;j++){
                box(c,wrap(u-j*dy/3),v+j*dx/3,3,4,BLUE);
                box(c,wrap(u-j*dy/3),v+j*dx/3,2,2,j%2?WHITE:RGB(0x68efff));
            }
        }
        return;
    }
    if(e->kind==HOP||e->kind==BOING){
        if(n>=16||!visible(c,y-26,53))return;
        if(g->perfect&&g->lastpad&&n<14){
            for(int j=-6;j<=6;j++)for(int side=-1;side<=1;side+=2){
                int u=wrap(x+j*(n+5)/3),v=y+side*(36-j*j)*(n+3)/90;
                box(c,u-2,v,5,2,n<7?WHITE:GOLD);
            }
        }
        for(int s=-1;s<=1;s+=2)for(int i=0;i<3;i++){
            int a=wrap(x+s*(6+i*3+n*(i+2)/3)),b=y-4-n*(3-i)/2+n*n/18;
            int w=(16-n)/3+1;
            soft(c,a-w,b-w/2,2*w+1,w+2,g->book.style[4]?dye(g->book.style[4]):e->kind==BOING?GOLD:WHITE);
        }
    }else if(e->kind==CRUMBLE){
        for(int i=-3;i<=3;i++){
            int u=wrap(x+i*(5+n/2)),v=y+n*n/8-n*(i&1);
            int w=e->life/6+1;
            box(c,u-w,v,2*w,w+3,INK);box(c,u-w+1,v+1,2*w-2,w,i&1?PINK:CORAL);
        }
    }else{
        static const int rays[8][2]={{0,-4},{3,-3},{4,0},{3,3},{0,4},{-3,3},{-4,0},{-3,-3}};
        for(int k=0;k<8;k++){
            int r=8+n*3/2;
            int u=wrap(x+rays[k][0]*r/4),v=y+rays[k][1]*r/4;
            uint16_t tint=e->kind==BREAKER||e->item==STAR||e->item==BOOTS?GOLD:
                e->kind==HIT||e->item==ROCKET||e->item==CHUTE?CORAL:e->kind==DEFLECT?BLUE:FROST;
            if(n<15)shine(c,u,v,k%2?tint:WHITE);
            else box(c,u,v,2,2,tint);
        }
    }
}
static uint16_t prism(int n){
    const uint16_t band[]={CORAL,GOLD,MINT,BLUE,LILAC};
    return band[n%5];
}
static void wake_trail(Canvas c,const Game *g,int x,int y){
    if(g->rainbow||g->frenzy||g->chain>=10){
        for(int j=0;j<9;j++){
            int u=x-(g->vx*j)/14-g->face*8,v=y-9+(g->vy*j)/24+wave(g->clock+j*4);
            if(g->rainbow||g->frenzy){
                for(int k=-2;k<=2;k++)box(c,u-2+k*2,v,4,6,prism(k+2));
            }else if(j%2==0)shine(c,u,v,j%4?GOLD:WHITE);
        }
    }
    if(abs(g->vx)>28||abs(g->vy)>96){
        int dir=g->face;
        for(int j=0;j<11;j++){
            int u=x-dir*(8+2*j),v=y-11+g->vy*j/100+wave(g->clock*3+3*j)/2;
            box(c,u-2,v-1,4,6,INK);
            box(c,u-1,v,3,4,dye(g->book.style[1]));
            if(j%6==2)box(c,u-1,v,2,3,GOLD);
        }
    }
}
static void courier(Canvas c,const Game *g,int x,int y){
    int t=g->clock;
    if(!visible(c,y-66,112))return;
    wake_trail(c,g,x,y);
    if(g->chute>1){
        for(int j=-1;j<=1;j+=2)for(int i=0;i<25;i++)
            box(c,x+j*(8+i/2),y-18-i,2,1,INK);
        for(int i=-21;i<=21;i++){
            int h=17-i*i/28;
            box(c,x+i,y-43-h,1,h+2,INK);
            if(h>2)box(c,x+i,y-42-h,1,h-2,abs(i)/7%2?WHITE:CORAL);
        }
        for(int s=-1;s<=1;s+=2){
            int v=y-7-t%23;
            box(c,x+20*s,v,2,8,WHITE);box(c,x+24*s,v-5,1,6,WHITE);
        }
    }
    if(g->rotor){
        int w=8+abs(wave(t*5))*4;
        box(c,x-2,y-40,4,13,INK);box(c,x-w,y-40,2*w,5,INK);
        box(c,x-w+2,y-39,2*w-4,2,MINT);
        for(int s=-1;s<=1;s+=2){
            box(c,x+s*17,y-34+t%11,3,5,FROST);
            box(c,x+s*22,y-33+(t+5)%13,2,6,WHITE);
        }
    }
    if(g->star||g->portal){
        for(int i=0;i<6;i++){
            int a=t*2+i*11;
            shine(c,x+wave(a)*6,y-16+wave(a+16)*6,g->star?GOLD:g->portal?LILAC:MINT);
        }
    }
    if(g->rocket){
        int u=x-g->face*13;
        for(int i=0;i<24;i++){
            int w=(25-i)/5+((i+t)%4==0);
            box(c,u-w,y+i,2*w+1,2,CORAL);
            if(w>1)box(c,u-w+1,y+i,2*w-1,1,GOLD);
            if(i<11)box(c,u-1,y+i,3,1,WHITE);
        }
        for(int k=-1;k<=1;k+=2){
            int v=y-27+(t*3+(k+1)*9)%44;
            box(c,x+k*23,v,2,11,WHITE);box(c,x+k*27,v+7,1,8,GOLD);
        }
    }
    if(g->book.style[3]){
        for(int i=0;i<7;i++){
            int h=(t*2+i*7)%34;
            if(g->vy>0)shine(c,x-g->vx*h/48+wave(t+i*15),y+h,dye(g->book.style[3]));
        }
    }
    if(g->flying){
        for(int k=-2;k<=2;k++){
            int v=y+(t*3+19*(k+2))%24;
            box(c,x+7*k,v,2,8+(t+3*k+18)%10,k%2?GOLD:WHITE);
        }
        if(g->wings)wings_at(c,x,y-12,18,t);
    }
    if(g->shield){
        sprite(c,x-23,y-39,aura,47,47,1,false);
        shine(c,x+14,y-32+wave(t)/2,WHITE);
    }
    bool blink=g->invuln&&g->clock%10<4;
    bool wobble=g->edge&&g->recoil>4;
    const uint16_t *pose=g->landing_slow?pilot6:wobble?pilot5:g->recoil>10?pilot4:
        blink?pilot1:g->recoil>6?pilot7:g->vy>32?pilot2:g->vy< -30?pilot3:pilot;
    if(wobble||g->landing_slow){
        int side=wobble?g->edge:g->face;
        for(int i=0;i<3;i++)box(c,x+side*(17+i*3),y-37+4*i,3,5,i==1?WHITE:BLUE);
    }
    if(g->frenzy)for(int i=0;i<4;i++){
        int a=t*3+i*16;
        shine(c,x+wave(a)*6,y-15+wave(a+16)*6,prism(t/5+i));
    }
    dressed(c,x-18,y-31,pose,g->book.style,1,g->face<0,wobble?g->edge*6:g->vx/12);
    if(g->shield){
        int u=x+g->face*16,v=y-15;
        crest(c,u,v);
        if(g->shield_fx){
            int r=26+g->shield_fx/2;
            for(int k=0;k<8;k++){
                int a=8*k+g->shield_fx;
                shine(c,x+wave(a)*r/4,y-16+wave(a+16)*r/4,k%2?MINT:WHITE);
            }
        }
    }
    if(g->star){
        int u=x-g->face*16,v=y-30+wave(t*2)/2;
        star(c,u,v-6,true);
        for(int s=-1;s<=1;s+=2){
            int h=t%18;
            box(c,x+s*21,y-20-h,2,6,GOLD);
        }
    }
    if(g->chute==1&&!g->rocket){
        int u=x-g->face*14;
        soft(c,u-6,y-19,13,15,INK);box(c,u-4,y-17,9,10,CORAL);
        box(c,u-1,y-17,3,10,WHITE);box(c,u-4,y-12,9,2,INK);
    }
    if(g->boots||g->boot_fx)for(int i=-1;i<=1;i+=2){
        int u=x+i*7;
        box(c,u-5,y-5,11,6,INK);box(c,u-4,y-4,9,3,CORAL);
        int h=g->boot_fx?3+g->boot_fx/3:3;
        for(int j=0;j<h;j++){
            int offset=abs(j%6-3)*2-3;
            box(c,u+offset-2,y+j,5,2,INK);box(c,u+offset-1,y+j,3,1,GOLD);
        }
        box(c,u-5,y+h,11,2,INK);
        if(g->boot_fx)chevron(c,u,y+h+23-g->boot_fx,1,GOLD);
    }
    if(g->rocket){
        int u=x-g->face*13;
        soft(c,u-6,y-24,13,24,INK);box(c,u-4,y-21,9,15,WHITE);
        box(c,u-4,y-22,9,5,CORAL);soft(c,u-4,y-16,9,9,BLUE);box(c,u-2,y-14,3,2,FROST);
        box(c,u-4,y-4,9,3,ORANGE);
    }
}
static void heart(Canvas c,int x,int y,bool full){
    uint16_t color=full?CORAL:NAVY;
    for(int j=0;j<7;j++)box(c,x+j,y+j,14-j*2,2,color);
    box(c,x+1,y-3,5,4,color);box(c,x+8,y-3,5,4,color);
    if(full){
        box(c,x+2,y-2,3,2,PINK);box(c,x+2,y-1,2,1,WHITE);
        box(c,x+6,y+5,2,2,RGB(0xcc3552));
    }
}
static void health(Canvas c,const Game *g){
    int count=g->mode==HARD?1:2;
    if(g->shield||g->shield_fx){
        uint16_t col=g->shield?RGB(0x6ffaff):WHITE;
        int w=count*20+3;
        int off=g->shield?0:(28-g->shield_fx)/4;
        for(int j=0;j<w;j+=2){
            if(!g->shield&&(j/2+g->shield_fx/3)%3)continue;
            box(c,177+j,11-off,2,2,col);box(c,177+j,29+off,2,2,col);
        }
        if(g->shield){
            box(c,176,13,2,16,col);box(c,176+w,13,2,16,col);
            crest(c,171,13);
        }else{
            for(int d=-1;d<=1;d+=2)shine(c,171+d*(2+off),20+d*off,col);
        }
    }
    for(int i=0;i<count;i++){
        int x=181+i*20;
        heart(c,x,19,i<g->lives);
        if(g->star&&i<g->lives){
            box(c,x,13,14,2,GOLD);box(c,x,26,14,2,GOLD);
            shine(c,x+(g->clock/2+i*8)%14,14,WHITE);
        }
        if(g->heart_fx&&i==g->lives){
            int t=24-g->heart_fx;
            heart(c,x+wave(t*3),19+t*3/2,true);
        }
    }
}
static void meters(Canvas c,const Game *g){
    if(c.top>=60)return;
    int height=g->y>0?g->y/Q:0;
    char s[40];
    soft(c,9,6,222,32,INK);
    box(c,15,7,210,1,NAVY);
    if(arena(g)){
        snprintf(s,sizeof s,g->mode==RUSH?"%02d/12":"#%02d",g->zone+1);
        label(c,23,13,s,16,GOLD);
        snprintf(s,sizeof s,"%ds",g->elapsed/60);center(c,13,s,16,WHITE);
        health(c,g);
        if(g->boss.hp){
            int u=80;
            for(int j=0;j<12;j++){
                int r=j/2;
                box(c,u-r,13+j,2*r+1,1,g->loaded?MINT:NAVY);
            }
            box(c,u,19,1,7,INK);
            if(!g->loaded){
                int v=5+wave(g->clock*3)/2;
                for(int k=-3;k<=3;k++)for(int d=-1;d<=1;d+=2)
                    box(c,u+d*(v+4-abs(k)),19+k,2,1,GOLD);
            }
            if(g->reload)box(c,71,27,18*(43-g->reload)/43,2,WHITE);
        }
        for(int i=0;i<12;i++)box(c,25+16*i,31,13,3,g->mode==RUSH?
            (i<g->cleared?MINT:i==g->zone?GOLD:NAVY):i==g->zone?GOLD:NAVY);
        return;
    }
    // Altimeter, postage, lives. Keep the symbols consistent with the playfield.
    int x=16;
    if(height<1000000){
        chevron(c,25,13,1,MINT);chevron(c,25,18,1,MINT);
        box(c,19,26,13,2,TEAL);
        x=36;
    }
    snprintf(s,sizeof s,"%d",height);
    label(c,x,13,s,16,WHITE);
    stamp(c,101,21);
    bool enough=g->goal&&g->stamps>=g->mark;
    if(!g->goal&&g->stamps>=10000)snprintf(s,sizeof s,"%dk",g->stamps/1000);
    else if(g->goal&&!enough)snprintf(s,sizeof s,"%d/%d",g->stamps,g->mark);
    else snprintf(s,sizeof s,"%d",g->stamps);
    label(c,113,13,s,16,enough?GOLD:WHITE);
    if(enough)star(c,g->stamps<100?148:151,14,true);
    for(int i=0;i<EFFECTS;i++){
        const Burst *b=&g->burst[i];
        if(b->kind==COIN&&b->life&&b->life<=9)shine(c,112-b->life,15,GOLD);
    }
    health(c,g);
    if(g->mode==HARD)box(c,199,14,18,16,INK);
    if(g->mode==SPRINT){
        int left=SPRINT_TICKS-g->elapsed;
        int fill=g->high>=SPRINT_GOAL?198:198*g->high/SPRINT_GOAL;
        box(c,21,32,198,3,NAVY);box(c,21,32,fill,3,fill==198?GOLD:MINT);
        if(fill==198)star(c,146,13,true);
        soft(c,164,36,66,22,INK);
        snprintf(s,sizeof s,"%ds",(left+59)/60);
        label(c,182,39,s,16,left<=600?CORAL:GOLD);
        box(c,169,55,56*left/SPRINT_TICKS,2,left<=600?CORAL:GOLD);
    }
    if(g->mode==PARTY)box(c,21,32,198*(360-g->elapsed%360)/360,3,prism(g->clock/8));
    if(g->goal){
        int progress=height<g->goal?198*height/g->goal:198;
        box(c,21,32,198,3,NAVY);
        box(c,21,32,progress,3,MINT);
        box(c,19+progress,31,4,5,WHITE);
    }
}
static void streak(Canvas c,const Game *g){
    if(c.top>=60||(!g->chain&&!g->magnet&&!g->rainbow))return;
    int cx=120;
    soft(c,83,36,74,23,INK);
    if(g->magnet||g->rainbow){
        magnet_icon(c,cx-23,46);
        box(c,92,55,56,2,NAVY);
        int remaining=g->rainbow?g->rainbow:g->magnet;
        int duration=g->rainbow?240:MAGNET_TICKS;
        box(c,92,55,(56*remaining+duration-1)/duration,2,
            g->rainbow?prism(g->clock/6):remaining<=60?CORAL:GOLD);
    }else{
        for(int j=0;j<3;j++)box(c,89+j*7,44,5,6,j<g->chain?GOLD:NAVY);
    }
    char s[16];snprintf(s,sizeof s,"x%d",g->chain>999?999:g->chain);
    if(g->chain)label(c,113,39,s,16,g->perfect?GOLD:WHITE);
    else stamp(c,133,46);
    if(g->perfect>12)shine(c,154,43,GOLD);
}
static void indicators(Canvas c,const Game *g){
    if(c.top>120||arena(g))return;
    char s[32];
    if(!g->goal){
        soft(c,10,36,73,22,INK);if(g->mode!=SPRINT)soft(c,164,36,66,22,INK);
        if(g->points<1000000)snprintf(s,sizeof s,"%u",(unsigned)g->points);
        else snprintf(s,sizeof s,"%uk",(unsigned)g->points/1000);
        label(c,15,39,s,16,GOLD);
        if(g->mode!=SPRINT){snprintf(s,sizeof s,"x%d",multiplier(g));label(c,186,39,s,16,MINT);}
        if(g->record_flash){star(c,44,68,true);shine(c,55,66+wave(g->clock),WHITE);}
        if(g->milestone||g->record_flash){
            int x=g->milestone?120:44;
            if(g->milestone){
                soft(c,65,62,110,25,INK);star(c,78,67,true);
                snprintf(s,sizeof s,"%d",g->high/1000*1000);label(c,91,66,s,16,GOLD);
            }
            for(int k=-1;k<=1;k+=2)shine(c,wrap(x+k*(45+wave(g->clock))),72,GOLD);
        }
    }
    const int items[]={ROCKET,ROTOR,BOOTS,WINGS,STAR,CHUTE};
    const int left[]={g->rocket,g->rotor,g->boots,g->wings,g->star,g->chute};
    const int max[]={240,112,3,28,300,92};
    int visible_count=0;
    if(g->spread||g->frenzy||g->charge||g->bonus_time||g->rainbow||g->stomp_time){
        int y=g->goal?51:73;
        int x=24;
        if(g->spread||g->frenzy||g->charge){
            int n=g->frenzy?g->frenzy:g->spread;
            soft(c,x-14,y-13,28,25,INK);
            for(int i=n?-1:0;i<=(n?1:0);i++){
                int u=x+8*i,v=y-10+4*abs(i);
                for(int j=0;j<10;j++)box(c,u-j/3,v+j,1+j/3*2,1,g->frenzy?prism(g->clock/5+i+1):g->charge?MINT:GOLD);
                box(c,u,v+6,1,4,BLUE);
            }
            if(n){
                int duration=g->frenzy?300:360;
                box(c,x-11,y+8,(22*n+duration-1)/duration,2,n<=60?CORAL:GOLD);
            }
            else for(int i=0;i<g->charge;i++)box(c,x-7+8*i,y+5,6,3,MINT);
            visible_count++;
        }
        if(g->bonus_time||g->rainbow||g->stomp_time){
            x+=visible_count*27;
            soft(c,x-12,y-12,25,24,INK);
            if(g->stomp_time){
                chevron(c,x-5,y-3,1,GOLD);chevron(c,x-5,y+2,1,GOLD);
                snprintf(s,sizeof s,"%d",g->stomp_chain);label(c,x+1,y-9,s,16,WHITE);
            }else if(g->bonus_time)label(c,x-9,y-10,"2x",16,GOLD);
            else for(int i=0;i<5;i++)box(c,x-7+3*i,y-6,3,9,prism(i));
            int amount=g->stomp_time?20*g->stomp_time/135:g->bonus_time?20*g->bonus_time/300:20*g->rainbow/240;
            box(c,x-10,y+8,amount,2,MINT);visible_count++;
        }
    }
    if(g->slow){
        int y=g->goal?53:74;
        int x=169;
        soft(c,x,y-16,63,33,INK);
        watch(c,x+13,y-1,(SLOW_TICKS-g->slow)/5%12);
        label(c,x+27,y-9,"0.5x",16,FROST);
        for(int k=0;k<6;k++)box(c,x+5+k*9,y+12,8,3,
            g->slow>k*60?(g->slow<=60?GOLD:FROST):NAVY);
    }
    for(int j=0;j<6;j++)if(left[j]||(items[j]==BOOTS&&g->boot_fx)){
        int i=visible_count++;
        if(g->slow&&i>=2)i+=2;
        int x=i%4<2?24+i%4*27:216-(i%4-2)*27;
        int y=(g->goal?53:74)+32*(i/4);
        if(!visible(c,y-14,32))continue;
        bool packed=items[j]==CHUTE&&g->chute==1;
        soft(c,x-13,y-14,27,32,INK);
        if(items[j]==WINGS){
            chevron(c,x,y-8,1,GOLD);chevron(c,x,y-3,1,WHITE);
            for(int s=-1;s<=1;s+=2)for(int k=0;k<3;k++)
                box(c,x+s*(8-k)-2,y-5+k*4,5,2,FROST);
        }else token(c,x,y,items[j]-ROCKET);
        if(packed){
            // A closed buckle becomes a countdown only when the canopy opens.
            box(c,x-10,y+13,21,2,WHITE);box(c,x-4,y+11,9,6,CORAL);
            box(c,x-2,y+13,5,2,WHITE);
        }else if(items[j]==BOOTS){
            for(int k=0;k<3;k++)box(c,x-11+k*8,y+13,7,4,k<g->boots?GOLD:NAVY);
        }else{
            int a=(23*left[j]+max[j]-1)/max[j];
            box(c,x-11,y+13,23,3,NAVY);
            box(c,x-11,y+13,a,3,left[j]*4<=max[j]?CORAL:items[j]==STAR?GOLD:MINT);
        }
    }
}
static void warning_lanes(Canvas c,const Game *g){
    const Boss *b=&g->boss;
    int z=g->zone,p=b->phase;
    if(!b->hp||p<32||p>=(z==0||z==5?92:104))return;
    const uint16_t hues[]={GOLD,PINK,LILAC,ORANGE,MINT,LILAC,BLUE,SAND,LILAC,MINT,GOLD,PINK};
    uint16_t hue=hues[z];
    for(int i=0;i<boss_count(g);i++){
        Strike s=p<80?forecast(g,i):strike(g,i);
        int x=s.x,w=s.radius;
        if(p<80){
            // Telegraph the path, then draw only the live hit area.
            int start=s.top;
            int dy=z==2||z==9?1:-1;
            for(int y=start+((p*dy+100)%16);y<=s.bottom&&y<H;y+=16){
                if(!visible(c,y-7,18))continue;
                for(int side=-1;side<=1;side+=2){
                    int edge=wrap(x+side*w);
                    box(c,edge-2,y,4,10,INK);box(c,edge-1,y+1,2,8,p>=68?GOLD:CORAL);
                }
                if((y-start)/16%4==1){
                    if(z==11&&!i){
                        for(int d=-1;d<=1;d+=2)for(int k=-4;k<=4;k++)
                            box(c,wrap(x+d*(4+abs(k))),y+k,3,2,CORAL);
                    }else if(z==7){
                        int d=b->round%2?-1:1;
                        for(int k=-5;k<=5;k++)box(c,wrap(x-d*abs(k)),y+k,4,2,CORAL);
                    }else{
                        chevron(c,x,y,dy,INK);chevron(c,x,y-2,dy,CORAL);
                    }
                }
            }
            continue;
        }
        if(!visible(c,s.top,s.bottom-s.top+1))continue;
        int a=c.top>s.top?c.top:s.top;
        for(int y=a;y<c.top+ROWS&&y<=s.bottom;y++){
            int h=y-s.top,k=(h+b->age*3)%24,u=x,r=w-2;
            switch(z){
                case 0:u+=abs(k-12)-6;r=6;break;
                case 1:u+=wave(h*3)*2;r=3+h%11/2;break;
                case 2:u+=wave(h);r=9+h/30;break;
                case 3:r=w-abs(k-12)/2;break;
                case 4:r=(36-h)/2;break;
                case 5:r=5+abs(k-12)*3/4;break;
                case 6:r=(h/2%18)+2;if(r>w)r=w;break;
                case 7:u+=wave(h+p*3)*3;r=7;break;
                case 8:r=h%13<7?10:5;break;
                case 9:u+=wave(h*2)*2;r=6;break;
                case 10:r=abs(k-12)+3;break;
                case 11:r=w-(abs(k-12)/2);break;
            }
            u=wrap(u);
            for(int j=u+r>=W?u-W:u;j<W+r;j+=W){
                box(c,j-r-1,y,2*r+3,1,INK);
                box(c,j-r+1,y,2*r-1,1,hue);
                box(c,j-r/2,y,r,1,z==11?INK:WHITE);
            }
            if((z==2||z==9)&&h%14==5)soft(c,wrap(u+8)-4,y,9,7,z==2?PINK:TEAL);
            if(h%8<4)for(int d=-1;d<=1;d+=2)box(c,wrap(x+d*w)-1,y,3,1,CORAL);
        }
        if(z==1)for(int d=-1;d<=1;d+=2){
            int u=wrap(x+d*6);
            soft(c,u-5,s.top+17,11,13,CORAL);soft(c,u-4,s.top+18,9,11,PINK);
        }
        if(z==8)enemy(c,x,s.top+18,IMP,g->clock);
        if(z==3||z==6)shine(c,x,s.top+5,WHITE);
        if(z==1)for(int j=0;j<3;j++)shine(c,wrap(x+wave(p*2+j*15)*2),s.top+8+j*13,WHITE);
        if(z==10){
            int v=118+(p-80)*6;
            soft(c,x-11,v-11,23,23,INK);soft(c,x-9,v-9,19,19,CORAL);
            for(int i=-6;i<=6;i++){
                box(c,x+i-1,v+i-1,3,3,WHITE);box(c,x-i-1,v+i-1,3,3,WHITE);
            }
        }
        if(z==5)warden(c,x,145+(p-80)*8,z);
    }
}
static void air_battle(Canvas c,const Game *g){
    const Boss *b=&g->boss;
    if(b->defeated){
        int t=32-b->defeated;
        for(int k=-1;k<=1;k++)
            stamp(c,wrap(b->x+k*t*2),screen_y(g,b->y)+t*t/6-t*(3+!k));
    }
    if(b->hp){
        int y=screen_y(g,b->y);
        if(visible(c,y-30,66))for(int x=b->x-W;x<W+32;x+=W){
            if(x< -32)continue;
            if(b->age<28||b->weak||b->second)for(int j=0;j<6;j++){
                int t=b->age*3+j*11;
                int u=x+wave(t)*7,v=y+wave(t+16)*6;
                if(b->weak||b->age<28)shine(c,u,v,b->weak?GOLD:WHITE);
                else box(c,u,v,4,4,CORAL);
            }
            warden(c,x+(b->flash?b->flash%3-1:0),y,g->zone);
            if(g->slow)chill(c,x-23,y-10,g->world);
            box(c,x-20,y+15,40,6,INK);
            box(c,x-18,y+17,36*b->hp/b->max,2,b->flash?WHITE:b->weak?GOLD:b->second?CORAL:MINT);
            if(arena(g)&&aimed(g)){
                int u=y+26;
                chevron(c,x,u,1,INK);chevron(c,x,u-2,1,MINT);
                if(!g->reload||g->reload<12)chevron(c,x,u-7,1,WHITE);
            }
            if(b->weak)star(c,x,y-24,true);
            if(b->flash)for(int d=-1;d<=1;d+=2)shine(c,x+d*(26-b->flash),y,GOLD);
        }
    }
    for(int i=0;i<PLANES;i++){
        const Plane *p=g->planes+i;
        if(!p->life)continue;
        int y=screen_y(g,p->y);
        if(p->power==2)shine(c,p->x,y+9,MINT);
        if(!visible(c,y-7,23))continue;
        for(int k=0;k<13;k++){
            int x=wrap(p->x+(5-k)*p->vx/10);
            int r=k/2;
            box(c,x-r,y-7+k,r*2+1,1,INK);
            if(r)box(c,x-r+1,y-7+k,2*r-1,1,p->power?GOLD:WHITE);
            if(k>5)box(c,x,y-7+k,1,1,BLUE);
        }
        box(c,wrap(p->x-p->vx),y+7,2,5,WHITE);
    }
}
static void field(Canvas c,const Game *g){
    weather(c,g);
    for(int i=0;i<SLOTS;i++){
        const Platform *p=&g->pads[i];
        if(!p->active||p->timer<0)continue;
        int y=screen_y(g,p->y);
        if(p->type==SHELL){
            for(int u=p->x-W;u<W+22;u+=W)if(u>=-22)beetle(c,u,y,g->world+p->phase);
            continue;
        }
        if(p->type==DOCK){station(c,p->x,y,g->clock,g->boss.hp>0);continue;}
        if(p->foe){
            int v=screen_y(g,p->foe_y);
            if(visible(c,v-33,66))for(int j=-W;j<=W;j+=W){
                int u=p->foe_x+j;
                if(u>=-32&&u<W+32){
                    enemy(c,u,v,p->foe,hazard_phase(g,p));
                    if(g->slow&&(p->foe==BIRD||p->foe==IMP||p->foe==JELLY))
                        chill(c,u-14,v-10,g->world);
                }
            }
        }
        if(p->type==PORTAL&&visible(c,y-185,146))for(int k=0;k<SLOTS;k++){
            const Platform *out=g->pads+k;
            if(out->active&&out->id==2-p->id&&out->type!=DOCK){
                int v=screen_y(g,out->y);
                for(int q=0;q<8;q++)box(c,wrap(out->x+wave(g->world*2+8*q)*4),v+15+wave(g->world*2+8*q+16)*2,5,4,q%2?WHITE:LILAC);
                chevron(c,out->x,v+15,1,WHITE);break;
            }
        }
        if(!visible(c,y-72,106))continue;
        int t=g->world+p->phase+64;
        int land=p->id==g->lastpad?g->recoil:0;
        int ix=item_x(p,g->world);
        for(int j=-W;j<=W;j+=W){
            int a=p->x+j;
            if(a>-42&&a<W+42){
                if(flipped(g,p)||(p->type==VEIL&&abs(g->y/Q-p->y)>85)){
                    for(int l=-2;l<=2;l++)box(c,a+l*7-2,y+5,4,3,p->type==FLIP?CORAL:WHITE);
                    continue;
                }
                if(g->zone==8)soft(c,a-p->w/2-2,y-2,p->w+4,18,RGB(0x76eaf8));
                cloud(c,a,y,p->w,p->type,p->type==WIND?p->phase:t,
                      p->type==CRACK?(p->timer?14-CRACK_DELAY+p->timer:0):land);
                if(g->slow&&(p->type==DRIFT||p->type==LIFT)){
                    box(c,a-p->w/2+4,y+9,p->w-8,2,FROST);
                    chill(c,a-p->w/2+3,y+8,t);
                }
                if(p->type==CHARGE)for(int l=0;l<p->charge;l++)box(c,a-11+l*8,y+6,6,5,GOLD);
                if(p->type==FUSE&&p->timer){
                    for(int l=0;l<3;l++)box(c,a-9+7*l,y+6,5,4,p->timer>54*l?(p->timer<55&&t%14<7?WHITE:CORAL):INK);
                }
                if(p->type==WIND){
                    int side=p->phase%2?1:-1;
                    for(int l=0;l<3;l++)box(c,a+side*(t%20+l*7),y-6-l*5,10,2,WHITE);
                }
            }
            if(!(p->type==CRACK&&p->timer)&&((g->mode==CENTER&&p->id)||(abs(p->id)>g->highest_id&&p->y>g->highest_pad))&&visible(c,y-8,18)){
                int u=p->x+j-CENTER_RADIUS,v=y+2;
                if(p->type==SPRING)v=y-2-wave(t*2)/2;
                box(c,u-1,v-1,2*CENTER_RADIUS+3,5,INK);
                box(c,u,v,2*CENTER_RADIUS+1,3,GOLD);
                box(c,u+7,v,5,2,WHITE);
            }
            if(p->item&&ix+j>-24&&ix+j<W+24)icon(c,ix+j,screen_y(g,item_y(p,g->world))-18+wave(t)/2,p->item,t);
            if(g->slow&&p->item==STORM)chill(c,ix+j-14,y-28,t);
        }
        int above=g->y/Q-p->y;
        if(!flipped(g,p)&&g->vy<0&&above>=0&&above<66&&!(p->type==CRACK&&p->timer)&&p->type!=SPRING){
            int dx=distance_x(g->x/Q,p->x);
            if(abs(dx)<p->w/2+6&&p->y<=g->highest_pad){
                int r=p->w/2-8;
                int x=wrap(p->x+(dx< -r?-r:dx>r?r:dx));
                int w=14-above/7;
                box(c,x-w/2,y+2,w,2,NAVY);
            }
        }
    }
    warning_lanes(c,g);
    air_battle(c,g);
    for(int i=0;i<EFFECTS;i++)if(g->burst[i].life)particles(c,g,&g->burst[i]);
    if(g->slow>SLOW_TICKS-42){
        int x=g->x/Q,y=screen_y(g,g->y/Q);
        int age=SLOW_TICKS-g->slow,r=23+age*2;
        for(int i=0;i<12;i++){
            int u=wrap(x+dial[i]*r/10),v=y-16-dial[i+3]*r/10;
            if(age<28||i%3==0)box(c,u-2,v-2,5,5,TEAL);
            if(i%3==0)shine(c,u,v,WHITE);
            else if(age<28)box(c,u-1,v-1,3,3,FROST);
        }
    }
    for(int x=g->x/Q-W;x<W+38;x+=W)if(x>=-38)courier(c,g,x,screen_y(g,g->y/Q));
    if(g->perfect&&g->chain>0&&g->chain%50==0){
        for(int j=0;j<22;j++){
            int age=24-g->perfect;
            box(c,wrap(j*79+age*(j%5-2)),60+(j*53+age*4)%260,3,6,prism(j));
        }
    }
    if(g->perfect){
        int y=screen_y(g,g->y/Q)-16;
        for(int s=-1;s<=1;s+=2)shine(c,wrap(g->x/Q+s*(21+(24-g->perfect)/2)),y+g->perfect-9,GOLD);
    }
    if(g->mode==SPRINT&&g->high<SPRINT_GOAL){
        int y=screen_y(g,SPRINT_GOAL);
        if(visible(c,y-20,26)){
            for(int k=0;k<W;k+=12)box(c,k,y,7,2,GOLD);
            star(c,20,y-16,true);star(c,220,y-16,true);
        }
    }
    if(g->mode==LAVA){
        int y=screen_y(g,g->lava/Q);
        box(c,0,y+4,W,H,RGB(0xb93246));
        if(c.top+ROWS>y-32){
            for(int j=0;j<W;j+=4){
                int v=y+wave(g->clock*2+j*2)/2;
                box(c,j,v,4,13,ORANGE);box(c,j,v,4,4,GOLD);
                box(c,j,v+9+wave(j+g->clock),4,9,CORAL);
            }
            for(int j=0;j<12;j++){
                int t=(g->clock+j*19)%40;
                int x=j*20+wave(g->clock+j*4);
                box(c,x,y+10-t,3,4,t>20?GOLD:WHITE);
            }
        }
    }
    meters(c,g);
    streak(c,g);indicators(c,g);
}
static void celebrate(Canvas c,const Game *g){
    int t=g->age;
    if(t>=92)return;
    for(int i=0;i<36;i++){
        int a=t-i%13;
        if(a<0)continue;
        int v=170-a*(8+i%5)/2+a*a/10;
        int u=wrap(120+(i%2?1:-1)*(64+a*(i%8+1)/3));
        if(!visible(c,v,6))continue;
        uint16_t hue=((uint16_t[]){MINT,GOLD,CORAL,LILAC,WHITE})[i%5];
        box(c,u,v,(a+i)%7<4?5:2,4,hue);
    }
}
static void tilt_shortcut(Canvas c,const Game *g){
    bool active=g->choice==(g->mode?3:2);
    panel(c,17,286,206,26,active?GOLD:MINT);
    for(int i=0;i<3;i++){
        int y=293+5*i;
        box(c,36,y,16,2,INK);
        box(c,37+(i==1?9:i*2),y-1,5,4,INK);
    }
    center(c,291,L("设置 > 灵敏度","Tilt sensitivity"),16,INK);
    for(int k=0;k<5;k++)box(c,193+k,294+k,2,11-2*k,INK);
}
static void ending(Canvas c,const Game *g){
    bool won=g->page==WON;
    bool hint=tilt_hint(g);
    if(hint)tilt_shortcut(c,g);
    if(g->mode){
        if(won)celebrate(c,g);
        header(c,16,trial_name(g,g->mode));
        panel(c,17,65,206,111,PAPER);
        char result[56],value[24];
        const char *heading=g->record?L("新纪录","New record"):won?L("挑战成功","Cleared"):
            g->mode==SPRINT&&g->elapsed>=SPRINT_TICKS?L("未达目标","Goal missed"):L("挑战结束","Flight over");
        center(c,72,heading,21,g->record||won?TEAL:CORAL);
        if(arena(g)){
            best_text(value,sizeof value,g->elapsed,true);
            snprintf(result,sizeof result,"%d / %d    %s",g->cleared,g->mode==RUSH?12:1,value);
        }else if(g->mode==SPRINT)snprintf(result,sizeof result,"%d / %d    %ds",g->high,SPRINT_GOAL,g->elapsed/60);
        else snprintf(result,sizeof result,L("最高 %d   %ds","Peak %d   %ds"),g->high,g->elapsed/60);
        center(c,99,result,16,INK);
        snprintf(result,sizeof result,L("得分 %u","Score %u"),(unsigned)g->points);
        center(c,121,result,16,NAVY);
        best_text(value,sizeof value,trial_best(g,g->mode,g->zone),arena(g));
        snprintf(result,sizeof result,L("最佳 %s","Best %s"),value);
        center(c,146,result,16,TEAL);
        if(g->record||won)for(int d=-1;d<=1;d+=2)star(c,120+d*84,76,true);
        button(c,hint?180:190,L("再来一次","Retry"),g->choice==0);
        button(c,hint?215:226,L("挑战赛","Trials"),g->choice==1);
        button(c,hint?250:262,L("返回首页","Home"),g->choice==2);return;
    }
    if(won&&g->age<17){
        field(c,g);
        int t=g->age,x=g->dock_x+(g->x/Q-g->dock_x)*(16-t)/16;
        int y=screen_y(g,g->goal)-19-4*t;
        soft(c,x-12,y-7,25,15,INK);box(c,x-10,y-5,21,11,WHITE);
        for(int j=-9;j<=9;j++)box(c,x+j,y-abs(j)/2,1,2,CORAL);
        for(int j=-1;j<=1;j+=2)shine(c,x+j*(15+t),y+t,GOLD);
        return;
    }
    if(won)celebrate(c,g);
    header(c,15,won?(g->route==59?L("全线送达","All delivered"):L("投递成功","Delivered")):g->record?L("刷新纪录","New record"):L("航行结束","Flight over"));
    panel(c,16,59,208,116,PAPER);
    char s[64];
    snprintf(s,sizeof s,won?L("送达 %d","Goal %d"):L("最高 %d","Peak %d"),won?g->goal:g->high);
    center(c,68,s,21,INK);
    stamp(c,50,105);
    if(g->goal)snprintf(s,sizeof s,"%d/%d",g->stamps,g->mark);
    else snprintf(s,sizeof s,"%d",g->stamps);
    label(c,65,97,s,16,NAVY);
    snprintf(s,sizeof s,L("击败 %d","KO %d"),g->kills);label(c,147,97,s,16,NAVY);
    snprintf(s,sizeof s,L("连击 %d   最佳 %u","Run %d  Best %u"),g->longest,(unsigned)g->save.chain_best);
    center(c,120,s,16,TEAL);
    if(won&&g->age>=36){
        int t=g->age<43?43-g->age:0;
        int x=194+t*3,y=78-t*6;
        for(int i=-13;i<=13;i++){
            int r=abs(i)>10?7:abs(i)>6?11:13;
            box(c,x-r,y+i,2,1,TEAL);box(c,x+r,y+i,2,1,TEAL);
        }
        box(c,x-7,y-13,15,2,TEAL);box(c,x-7,y+13,15,2,TEAL);
        for(int i=-7;i<9;i++)box(c,x+i,y+4-abs(i+2),3,3,TEAL);
    }
    if(won)for(int j=0;j<3;j++){
        int cx=55+j*65;
        bool earned=!j||(j==1?g->stamps>=g->mark:!g->hits);
        int phase=g->age-18-j*7;
        star(c,cx,148-(phase>=0&&phase<6&&earned?3:0),earned&&phase>=0);
        if(earned&&phase>=0&&phase<12)shine(c,cx-10,144+phase,GOLD);
    }
    else center(c,146,g->lives?L("没接住下一朵云","Missed a cloud"):L("小心飞怪","Hit by a foe"),16,CORAL);
    if(!won){
        panel(c,16,181,208,37,PAPER);
        if(g->rank)snprintf(s,sizeof s,L("第%d名   %u分","#%d   %u pts"),g->rank,(unsigned)g->points);
        else snprintf(s,sizeof s,L("得分 %u","Score %u"),(unsigned)g->points);
        center(c,191,s,16,INK);
    }
    if(won)button(c,190,g->route==59?L("无尽飞行","Endless"):L("下一封信","Next route"),g->choice==0);
    button(c,hint?220:226,L("再来一次","Retry"),g->choice==won);
    button(c,hint?253:262,L("返回首页","Home"),g->choice==won+1);
}
void render(const Game *g,int top,uint16_t *buf){
    Canvas c={buf,top};
    int z=g->page==SELECT?(g->choice>g->save.unlocked?g->save.unlocked:g->choice)/5:
       g->page==PRACTICE&&g->choice<ZONES?g->choice:g->page==ALBUM?g->choice:g->page<PLAY||g->page>=CLUB?0:g->zone;
    // Campaign flights reach the stars by the last jump. Beyond the endless
    // skyline, feed more star rows from the top, never reverse the scenery.
    int offset=0;
    if(g->page>=PLAY&&g->page<=WON)offset=g->goal?g->camera*500/g->goal:g->camera/7;
    for(int j=0;j<ROWS;j+=2){
        int row=512-offset+(top+j)/2;
        if(row<0)row=(row%128+128)%128;
        const uint16_t *src=skies[z]+row*(W/2);
        // Each sky texel fills a 2x2 block. Write both rows together.
        uint16_t *p=buf+j*W;
        bool night=z==8&&g->page>=PLAY&&g->page<=WON;
        for(int i=0;i<W/2;i++){
            uint32_t v=src[i];
            if(night)v=((v&0xf7de)>>1)+RGB(0x080823);
            v|=v<<16;
            memcpy(p+i*2,&v,4);
            memcpy(p+W+i*2,&v,4);
        }
    }
    switch(g->page){
    case HOME:home(c,g);break;
    case SELECT:select_route(c,g);break;
    case GUIDE:guide(c,g);break;
    case CHALLENGES:case PRACTICE:trials(c,g);break;
    case CLUB:case WARDROBE:case ALBUM:case RANK:case AWARDS:club(c,g);break;
    case OPTIONS:options(c,g);break;
    case PLAY:field(c,g);break;
    case PAUSE:
        field(c,g);
        header(c,65,g->dropped?L("体感断开","Tilt lost"):L("暂停投递","Paused"));
        button(c,116,g->dropped?L("按键继续","Use keys"):L("继续飞行","Resume"),g->choice==0);
        button(c,155,L("重新开始","Restart"),g->choice==1);
        button(c,194,L("返回首页","Home"),g->choice==2);
        break;
    default:ending(c,g);break;
    }
    for(int j=0;j<ROWS;j++){
        int y=top+j,dy=29-(y<H/2?y:H-1-y);
        if(dy<=0)continue;
        for(int i=0;(30-i)*(30-i)+dy*dy>900;i++)buf[j*W+i]=buf[j*W+W-1-i]=0;
    }
}
