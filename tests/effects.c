// Isolate one interaction in each lane. Only the initial layout is synthetic.
// Subsequent motion, contacts, sprites and particles run through the shipping code.
#include "game.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

enum { LANES=8, FRAMES=33 };
static Game games[LANES];

static void fixture(int lane){
    const int types[]={SPRING,CRACK,DRIFT,BREEZE,MOSS,MOSS,MOSS,DOCK};
    const int items[]={EMPTY,EMPTY,LETTER,EMPTY,BUBBLE,STORM,WINGS,EMPTY};
    // Keep the shield example below automatic fire altitude so the storm reaches it.
    const int heights[]={390,665,850,1200,540,1100,520,2000};
    const int zones[]={0,1,8,4,6,11,10,0};
    Game *g=&games[lane];
    game_init(g,NULL,4);
    start_game(g,0);
    memset(g->pads,0,sizeof g->pads);
    g->lasty=g->goal;
    int h=lane==7?g->goal:heights[lane];
    g->zone=zones[lane];
    g->y=(h+84)*Q;
    g->high=h+84;
    g->camera=g->high-131;
    g->vy=0;
    g->pads[0]=(Platform){.x=120,.base=120,.y=h,.w=48,.type=types[lane],
        .item=items[lane],.phase=40,.id=1,.active=true};
    if(lane==1)g->pads[1]=(Platform){.x=120,.y=h-62,.w=60,.type=MOSS,.active=true,.id=2};
    if(lane==2)g->stamps=g->mark-1;
    if(lane==4)g->pads[1]=(Platform){.x=148,.y=h+71,.w=33,.type=CRACK,.item=STORM,
        .phase=42,.active=true,.id=2};
    if(lane==5){g->y=(h+12)*Q;g->pads[0].phase=32;}
    if(lane==7){
        g->y=(h-55)*Q;g->high=h-55;g->camera=g->high-131;g->vy=96;
        g->pads[0].w=78;g->dock_x=120;g->stamps=g->mark;
    }
}
static void screen(Game *g,FILE *file){
    uint16_t buf[W*ROWS],copy[W*ROWS];
    Game before=*g;
    for(int y=0;y<H;y+=ROWS){
        render(g,y,buf);
        render(g,y,copy);
        assert(!memcmp(buf,copy,sizeof buf));
        assert(fwrite(buf,sizeof *buf,W*ROWS,file)==W*ROWS);
    }
    assert(!memcmp(&before,g,sizeof before));
}
static void expansion(void){
    FILE *out=fopen(".work/expansion.raw","wb");assert(out);
    const int items[]={ROCKET,ROTOR,BOOTS,STAR,EMPTY,EMPTY,CHUTE,SLOW};
    const int types[]={FUSE,LIFT,ICE,PLANT,PORTAL,DRIFT,FADE,WIND};
    for(int i=0;i<LANES;i++){
        Game *a=games+i;
        game_init(a,NULL,65);
        start_game(a,(i+2)*5);
        memset(a->pads,0,sizeof a->pads);
        a->lasty=a->goal;
        a->y=864*Q;a->high=864;a->camera=733;a->vy=0;
        a->book.style[0]=i%7;a->book.style[3]=i%7;a->book.style[4]=i%7;
        a->pads[0]=(Platform){.active=true,.id=-2,.x=120,.base=120,.w=46,.type=types[i],
            .item=items[i],.y=790,.base_y=790,.phase=33};
        for(int j=1;j<10;j++){
            int x=j==1?203:37+(j*83)%175,y=790+j*60;
            a->pads[j]=(Platform){.active=true,.id=j+2,.x=x,.base=x,.w=43,.type=j%3?MOSS:DRIFT,
                .item=j%3?LETTER:RARE,.y=y,.base_y=y,.phase=j*17};
        }
        if(i==3||i==5||i==7){
            a->pads[0].foe=i==7?BIRD:JELLY;
            a->pads[0].foe_x=120;
            a->pads[0].foe_y=827;
            if(i==3){
                a->pads[0].foe=CLEAR;
                a->pads[1].foe=JELLY;a->pads[1].foe_x=120;a->pads[1].foe_y=888;
            }
        }
        if(i==4){a->zone=10;a->pads[2].x=48;a->pads[1].x=202;}
        if(i==6){a->chute=1;a->pads[0].item=EMPTY;a->pads[0].type=CRACK;a->pads[0].x=54;a->pads[1].x=120;a->pads[1].y=765;a->pads[1].item=EMPTY;}
    }
    bool deployed=false;
    for(int frame=0;frame<FRAMES;frame++)for(int k=0;k<LANES;k++){
        Game *a=games+k;screen(a,out);
        if(k==6&&a->chute>1)deployed=true;
        for(int tick=0;tick<2;tick++)game_tick(a,k<2&&frame>=17&&frame<24?DOWN:0,NULL);
    }
    assert(!fclose(out));
    for(int i=0;i<LANES;i++)assert(games[i].page==PLAY);
    assert(games[0].rocket&&games[1].rotor&&games[2].boots==2);
    assert(games[3].star&&games[3].kills&&games[4].x/Q==48);
    assert(games[5].kills&&deployed&&games[6].jumps&&games[7].slow);
    puts("PASS new effects reel, stomp, gate, canopy rescue and in-flight power graphics");
}
static void challenge_reel(void){
    FILE *out=fopen(".work/challenge.raw","wb");assert(out);
    for(int i=0;i<LANES;i++){
        Game *a=games+i;
        game_init(a,NULL,78);start_game(a,i==7?49:5*i);
        memset(a->pads,0,sizeof a->pads);
        int h=i==7?a->goal-853:1512;
        a->lasty=a->goal;a->y=(h+96)*Q;a->high=h+96;a->camera=h-35;a->vy=0;
        a->pads[0]=(Platform){.active=true,.id=-2,.x=120,.base=120,.w=38,
            .type=i==7?MOSS:BELT+i,.y=h,.phase=i==1?80:33};
        a->pads[1]=(Platform){.active=true,.id=3,.x=196,.y=h-44,.w=48,.type=MOSS};
        if(i==1)a->pads[1].x=120;
        if(i==2)a->x=138*Q;
        if(i==3)a->pads[0].charge=2;
        if(i==4){a->pads[1]=a->pads[0];a->pads[1].x=48;}
        if(i==6)a->x=91*Q;
        if(i==7){a->boss.age=30;a->spread=145;a->shield=1;}
    }
    for(int frame=0;frame<FRAMES;frame++)for(int k=0;k<LANES;k++){
        Game *a=games+k;screen(a,out);
        for(int tick=0;tick<2;tick++)game_tick(a,k==7&&frame>=18&&frame<25?DOWN:0,NULL);
    }
    assert(!fclose(out));
    for(int i=0;i<LANES;i++)assert(games[i].page==PLAY);
    assert(games[1].lastpad==3&&games[2].high>1650&&games[3].high>1700);
    assert(!games[4].pads[1].active&&games[5].jumps&&games[6].jumps);
    assert(games[7].shots>=3&&games[7].boss.hp<games[7].boss.max);
    puts("PASS all seven branch platforms, fan fire and guard pattern");
}
static void rewards(void){
    FILE *f=fopen(".work/rewards.raw","wb");assert(f);
    for(int k=0;k<LANES;k++){
        Game *a=games+k;
        game_init(a,NULL,78);start_game(a,0);
        memset(a->pads,0,sizeof a->pads);
        a->lasty=a->goal;a->high=600;a->camera=469;a->y=600*Q;a->vy=0;
        const int loot[]={LETTER,RARE,COIN_DROP,LETTER,WINGS,BUBBLE,STAR,BOOTS};
        a->pads[0]=(Platform){.active=true,.x=120,.y=528,.w=48,.type=MOSS,.id=1,.item=loot[k],.phase=17};
        if(k==0)a->stamps=99;
        if(k==3){a->pads[0].x=74;a->magnet=250;a->pads[1]=(Platform){.active=true,.id=2,.x=120,.y=508,.w=40};}
        if(k==5||k==6)a->pads[1]=(Platform){.active=true,.id=2,.x=148,.y=599,.w=33,.type=CRACK,.item=STORM,.phase=42};
        if(k==7){
            a->slow=180;a->shield=1;a->star=140;a->spread=300;a->magnet=99;
            a->bonus_time=210;a->chute=1;
        }
    }
    for(int i=0;i<FRAMES;i++)for(int k=0;k<LANES;k++){
        Game *a=games+k;screen(a,f);
        for(int step=0;step<2;step++)game_tick(a,0,NULL);
        assert(a->page==PLAY);
    }
    assert(!fclose(f));
    assert(games[0].stamps==100&&games[1].stamps==3&&games[1].spread);
    assert(games[2].stamps==1&&games[3].stamps==1&&games[4].high>700);
    assert(!games[5].shield&&!games[5].hits&&games[6].kills&&!games[6].hits);
    assert(games[7].boots==2&&games[7].slow&&games[7].chute&&games[7].shield);
    puts("PASS 100 stamps, gold fan, coin reward, magnet, wings, shield and star hits, stacked items");
}
static void clock_pair(void){
    FILE *f=fopen(".work/clock.raw","wb");assert(f);
    Game *a=games,*b=games+1;
    game_init(a,NULL,43);start_game(a,2);
    memset(a->pads,0,sizeof a->pads);
    a->lasty=a->goal;
    a->high=530;a->y=530*Q;a->camera=399;a->vy=0;
    a->pads[0]=(Platform){.active=true,.x=120,.y=448,.w=52,.id=1,.type=MOSS};
    a->pads[1]=(Platform){.active=true,.x=54,.base=54,.y=512,.w=42,.id=2,.type=DRIFT,.item=LETTER};
    a->pads[2]=(Platform){.active=true,.x=194,.base=194,.y=489,.w=40,.id=3,.type=LIFT,
        .base_y=489,.foe=BIRD,.foe_x=174,.foe_y=547,.phase=10};
    *b=*a;b->pads[0].item=SLOW;
    int start=-1;
    for(int tick=0;tick<406;tick++){
        if(tick%4==0){screen(a,f);screen(b,f);}
        game_tick(a,0,NULL);game_tick(b,0,NULL);
        assert(a->page==PLAY&&b->page==PLAY&&a->x==b->x&&a->y==b->y&&a->vy==b->vy);
        if(b->slow==SLOW_TICKS){assert(start<0);start=tick;}
        if(start>=0&&tick==start+SLOW_TICKS){
            assert(!b->slow&&a->world-b->world==SLOW_TICKS/2);
        }
    }
    assert(start>=0&&!b->slow&&a->world-b->world==180);
    assert(!fclose(f));
    puts("PASS clock 360 ticks, 180 world updates, identical courier jumps and normal expiry");
}
int main(void){
    FILE *out=fopen(".work/effects.raw","wb");assert(out);
    for(int k=0;k<LANES;k++)fixture(k);
    // Identical approach and collision. Only one courier collects the heart shield.
    games[5]=games[4];games[5].pads[0].item=EMPTY;
    int seen[LANES]={0};
    for(int frame=0;frame<FRAMES;frame++){
        for(int k=0;k<LANES;k++){
            Game *g=games+k;
            screen(g,out);
            for(int tick=0;tick<2;tick++){
                game_tick(g,0,NULL);
                for(int i=0;i<EFFECTS;i++)if(g->burst[i].life)
                    seen[k]|=1<<g->burst[i].kind;
            }
        }
    }
    assert(!fclose(out));
    assert((seen[0]>>BOING&1)&&games[0].high>games[0].pads[0].y+130);
    assert((seen[1]>>HOP&1)&&(seen[1]>>CRUMBLE&1)&&!games[1].pads[0].active&&games[1].jumps==1);
    assert((seen[2]>>COIN&1)&&(seen[2]>>HOP&1)&&games[2].stamps==games[2].mark);
    assert((seen[3]>>BOING&1)&&games[3].high>games[3].pads[0].y+130);
    assert((seen[4]>>POWER&1)&&(seen[4]>>DEFLECT&1)&&games[4].lives==2&&!games[4].shield);
    assert((seen[5]>>HIT&1)&&games[5].lives==1);
    assert(!games[4].hits&&games[5].hits==1&&games[4].invuln==games[5].invuln);
    puts("PASS matched storm impact: heart shield 2/2 vs uncovered 1/2");
    assert((seen[6]>>POWER&1)&&games[6].high>games[6].pads[0].y+185);
    assert(games[7].page==WON&&games[7].award==3);
    expansion();
    challenge_reel();
    clock_pair();
    rewards();
    puts("PASS eight interactions, deterministic strip rendering, unchanged game state");
}
