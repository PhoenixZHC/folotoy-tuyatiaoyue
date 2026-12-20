#include "game.h"
#include <stdio.h>
#include <assert.h>
static void snap(Game *g,const char *name){
    uint16_t buf[W*ROWS];
    char path[128];snprintf(path,sizeof path,".work/shots/%s.rgb",name);
    FILE *f=fopen(path,"wb");assert(f);
    for(int y=0;y<H;y+=ROWS){
        render(g,y,buf);
        for(int i=0;i<W*ROWS;i++)buf[i]=__builtin_bswap16(buf[i]);
        assert(fwrite(buf,2,W*ROWS,f)==W*ROWS);
    }
    fclose(f);
}
int main(void){
    Game g;game_init(&g,NULL,34);snap(&g,"title");
    g.page=SELECT;snap(&g,"route");
    g.page=OPTIONS;snap(&g,"settings");
    g.page=GUIDE;for(int i=0;i<4;i++){g.choice=i;snap(&g,((const char*[]){"help1","help2","help3","help4"})[i]);}
    g.save.english=1;
    g.page=HOME;g.choice=5;snap(&g,"enhome");
    g.page=SELECT;g.choice=0;snap(&g,"enroute");
    g.page=OPTIONS;snap(&g,"ensettings");
    g.choice=OPT_PREVIEW;g.editing=1;
    for(int n=1;n<TRACKS;n++){
        char id[32];snprintf(id,sizeof id,"track%d",n);g.preview=n;snap(&g,id);
    }
    g.choice=0;g.editing=0;g.preview=0;
    g.page=GUIDE;for(int i=0;i<4;i++){g.choice=i;snap(&g,((const char*[]){"enhelp1","enhelp2","enhelp3","enhelp4"})[i]);}
    start_game(&g,0);g.chain=6;g.magnet=240;g.shield=1;g.save.chain_best=g.longest=6;
    snap(&g,"chain");g.page=PAUSE;snap(&g,"enpause");
    g.page=WON;g.age=50;g.stamps=14;snap(&g,"enwin");
    g.page=LOST;snap(&g,"enlost");
    g.save.english=0;
    start_game(&g,0);snap(&g,"start");
    for(int i=0;i<65;i++)game_tick(&g,i<12?DOWN:0,NULL);
    snap(&g,"jump");
    g.page=PAUSE;snap(&g,"pause");
    g.page=WON;g.award=3;snap(&g,"clear");
    g.page=LOST;snap(&g,"lost");
    for(int en=0;en<=1;en++){
        Game show=g;show.save.english=en;show.tilt_losses=2;show.ready=true;
        snap(&show,en?"enTiltHint":"tiltHint");
        show.mode=SPRINT;show.choice=3;
        snap(&show,en?"enTiltTrial":"tiltTrial");
        show.page=OPTIONS;show.choice=1;show.tilt_settings=true;
        snap(&show,en?"enTiltOptions":"tiltOptions");
    }
    for(int i=0;i<12;i++){
        start_game(&g,i*5);
        char name[20];snprintf(name,sizeof name,"zone%02d",i);
        snap(&g,name);
    }
    for(int en=0;en<2;en++){
        g.save.english=en;
        char name[40];
        for(int i=0;i<GUIDE_PAGES;i++){
            g.page=GUIDE;g.choice=i;snprintf(name,sizeof name,"%shelp%d",en?"en":"",i+1);snap(&g,name);
        }
        g.book.total=135;g.book.album=0x04be;g.book.top[0]=(Result){23990,7300,16,56,9};
        for(int i=CLUB;i<=AWARDS;i++){
            g.page=i;g.choice=0;snprintf(name,sizeof name,"club%d%d",en,i);snap(&g,name);
        }
        for(int i=1;i<=6;i++){
            g.page=WARDROBE;g.choice=i;snprintf(name,sizeof name,"wear%d%d",en,i);snap(&g,name);
        }
        Game fresh;game_init(&fresh,NULL,34);
        fresh.page=WARDROBE;
        fresh.save.english=en;
        Game model=g;
        model.book.style[0]=1;
        model.book.style[1]=1;
        model.book.kills=4;
        model.book.gold=9;
        model.save.best=1799;
        model.save.chain_best=8;
        for(int slot=0;slot<PARTS;slot++){
            model.slot=slot;
            for(int style=0;style<=STYLES;style++){
                fresh.choice=style;fresh.slot=slot;
                snprintf(name,sizeof name,"fresh%d%d%d",en,slot,style);
                snap(&fresh,name);
                model.choice=style;
                snprintf(name,sizeof name,"fit%d%d%d",en,slot,style);
                snap(&model,name);
            }
        }
    }
    for(int i=0;i<6;i++){
        start_game(&g,10*i+2);
        g.book.style[0]=i+1;g.book.style[3]=i+1;
        g.camera=350;g.y=481*Q;g.high=481;
        g.rocket=i==0?211:0;g.rotor=i==1?84:0;g.boots=i==2?2:0;
        g.slow=i==3?153:0;g.star=i==4?126:0;g.chute=i==5?84:0;
        for(int j=0;j<26;j++)g.pads[j]=(Platform){0};
        for(int j=0;j<5;j++){
            int x=(i*33+j*63)%190+25;
            g.pads[j]=(Platform){.x=x,.base=x,.y=320+j*52,.type=FADE+(j+i*5)%8,.w=47,.id=j+2,
                .item=ROCKET+(i+j)%8,.active=true,.foe=j==1?1+i%5:0,.foe_x=wrap(x+90),.foe_y=393};
        }
        char name[20];snprintf(name,sizeof name,"power%d",i);snap(&g,name);
    }
    for(int i=0;i<12;i++){
        start_game(&g,5*i+4);
        g.high=g.goal-100;g.camera=g.goal-180;g.y=(g.goal-124)*Q;g.vy=30;
        g.lasty=g.goal;g.boss.age=i%2?80:49;
        g.pads[0]=(Platform){.x=165,.y=g.goal,.w=78,.type=DOCK,.active=true};
        game_tick(&g,0,NULL);
        g.boss.aim=44;
        char name[20];snprintf(name,sizeof name,"boss%02d",i);snap(&g,name);
    }
    for(int en=0;en<2;en++){
        char name[48];
        g.save.english=en;g.save.unlocked=0;g.page=CHALLENGES;g.choice=1;
        snprintf(name,sizeof name,"trials%d",en);snap(&g,name);
        g.page=PRACTICE;g.choice=8;
        snprintf(name,sizeof name,"duel%d",en);snap(&g,name);
        g.save.unlocked=59;g.page=SELECT;g.choice=59;
        for(int i=0;i<60;i++)g.save.stars[i]=3;
        snprintf(name,sizeof name,"map%d",en);snap(&g,name);
        for(int j=RUSH;j<MODES;j++){
            challenge(&g,j,0);
            for(int k=0;k<70;k++)game_tick(&g,0,NULL);
            snprintf(name,sizeof name,"mode%d%d",en,j);snap(&g,name);
        }
    }
    for(int z=0;z<12;z++){
        char name[48];
        challenge(&g,DUEL,z);
        g.boss.age=89;g.boss.aim=6;g.boss.second=g.boss.locked=1;
        game_tick(&g,0,NULL);
        snprintf(name,sizeof name,"attack%d",z);snap(&g,name);
    }
    return 0;
}
