#include "game.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int pilot(const Game *g){
    const Boss *b=&g->boss;
    int target=b->x;
    if(b->phase>=51&&b->phase<105){
        int side=g->zone==7?(b->round%2?1:-1):-1;
        target=wrap(b->aim+side*40);
    }
    int d=distance_x(target,(g->x+g->vx*3)/Q);
    return d>5?DOWN:d< -5?UP:0;
}
static void fight(Game *g,int mode,int z){
    challenge(g,mode,z);
    int last=0,frames=0;
    while(g->page==PLAY&&frames++<30000){
        game_tick(g,pilot(g),NULL);
        if(g->cleared!=last){
            printf("mode %d guard %d elapsed %d hits %d\n",mode,g->zone,g->elapsed,g->hits);
            last=g->cleared;
        }
    }
    if(g->page!=WON)fprintf(stderr,"FAILED zone %d hp %d y %d hits %d\n",g->zone,g->boss.hp,g->y/Q,g->hits);
    assert(g->page==WON&&g->cleared==(mode==RUSH?12:1));
    assert(g->stamps==g->cleared*3&&g->kills==g->cleared);
    assert(!g->book.deliveries&&!g->save.best&&!g->book.top[0].points);
}
static void key(Game *g,int k){game_tick(g,k,NULL);game_tick(g,0,NULL);}
static void boundaries(void){
    for(int z=0;z<ZONES;z++)for(int outside=0;outside<=1;outside++){
        Game g;game_init(&g,NULL,141);challenge(&g,DUEL,z);
        g.boss.age=89;g.boss.phase=90;g.boss.aim=2;
        Strike s=strike(&g,0);
        int v=(s.top+s.bottom)/2;
        g.y=(249-v)*Q+3;g.vy=0;
        g.x=wrap(s.x-s.radius-outside)*Q;
        game_tick(&g,0,NULL);
        assert(g.boss.phase==90&&g.shield==outside&&g.lives==2);
    }
    puts("PASS all 12 attack edges, wrapped border and one pixel outside");
}
static void tilt_rush(void){
    for(int sens=0;sens<3;sens++){
        Game g;Tilt t={0};game_init(&g,NULL,324);
        for(int i=0;i<25;i++)tilt_sample(&t,10,400,-8100);
        game_tick(&g,0,&t);g.save.sensitivity=sens;
        g.save.unlocked=59;g.save.stars[59]=1;
        challenge(&g,RUSH,0);
        for(int n=0;n<30000&&g.page==PLAY;n++){
            int key=pilot(&g);
            int dir=key==UP?-1:key==DOWN?1:0;
            tilt_age(&t,17);
            tilt_sample(&t,n%61-30,400-dir*3650+(n*19%101)-50,-7500);
            game_tick(&g,0,&t);
            assert(!g.manual&&t.ready);
        }
        printf("Tilt rush sensitivity=%d cleared=%d hits=%d elapsed=%d\n",sens,g.cleared,g.hits,g.elapsed);
        assert(g.page==WON&&g.cleared==12);
    }
}
static void mechanics(void){
    Game g;game_init(&g,NULL,501);
    for(int z=0;z<12;z++){
        challenge(&g,DUEL,z);
        for(int i=0;i<32;i++)game_tick(&g,0,NULL);
        assert(g.boss.phase==32&&g.boss.aim==120);
        int n=boss_count(&g);
        g.boss.second=1;
        assert(n==boss_count(&g));
        g.boss.age=144+31;game_tick(&g,0,NULL);
        assert(g.boss.locked&&boss_count(&g)>=n);
        for(int k=0;k<boss_count(&g);k++){
            g.boss.phase=80;
            Strike start=strike(&g,k);
            g.boss.phase=95;
            Strike end=strike(&g,k);
            assert(start.radius>0&&end.top<=end.bottom&&end.x>=0&&end.x<W);
            if(z==1||z==2||z==4||z==8||z==9)assert(start.top!=end.top);
            if(z==3||z==10||z==11)assert(start.radius!=end.radius);
            if(z==7)assert(start.x!=end.x);
        }
        g.boss.age=105;g.boss.phase=105;g.boss.hp=5;
        memset(g.planes,0,sizeof g.planes);g.reload=20;
        game_tick(&g,0,NULL);
        assert(g.boss.weak);
        g.planes[0]=(Plane){g.boss.x,g.boss.y-10,0,22,0};
        game_tick(&g,0,NULL);
        assert(g.boss.hp==3);
        key(&g,OK);assert(g.page==PAUSE);
        Game snap=g;
        for(int i=0;i<300;i++)game_tick(&g,0,NULL);
        assert(!memcmp(&g.boss,&snap.boss,sizeof g.boss)&&snap.elapsed==g.elapsed);
        key(&g,DOWN);key(&g,OK);assert(g.mode==DUEL&&g.zone==z&&g.elapsed==1);
    }
    challenge(&g,SPRINT,0);g.elapsed=3598;g.high=SPRINT_GOAL;g.y=SPRINT_GOAL*Q;g.camera=SPRINT_GOAL-131;g.lasty=SPRINT_GOAL+500;
    game_tick(&g,0,NULL);assert(g.page==PLAY);
    game_tick(&g,0,NULL);assert(g.page==WON&&g.elapsed==3600&&!g.book.deliveries);
    for(int i=0;i<120;i++)game_tick(&g,0,NULL);
    key(&g,DOWN);key(&g,OK);assert(g.page==CHALLENGES&&g.choice==2);
    challenge(&g,LAVA,0);g.lava=6*Q;
    game_tick(&g,0,NULL);assert(g.page==LOST);
    challenge(&g,HARD,0);assert(g.lives==1);
    for(int offset=9;offset<=10;offset++){
        challenge(&g,CENTER,0);
        g.x=(160+offset)*Q;g.y=49*Q;g.vy=-40;
        game_tick(&g,0,NULL);assert((g.vy>0)==(offset==9));
    }
    for(int i=0;i<5;i++){
        challenge(&g,PARTY,0);g.elapsed=i*360;
        game_tick(&g,0,NULL);
        assert(((int[]){g.magnet,g.boots,g.star,g.rainbow,g.frenzy})[i]>0);
    }
    assert(!g.save.best&&!g.book.top[0].points&&!stars_total(&g.save));
    start_game(&g,0);assert(g.mode==NORMAL&&!g.elapsed&&!g.cleared&&!g.lava);
    puts("PASS 12 locks, geometry, double damage, restart, pause, timer, lava, one heart, precision, party, isolation");
}
static void fairness(void){
    Game g;
    for(int z=0;z<ZONES;z++){
        game_init(&g,NULL,57);challenge(&g,DUEL,z);
        for(int lock=0;lock<2;lock++)for(int round=0;round<2;round++)
        for(int x=0;x<W;x++){
            g.boss.locked=lock;g.boss.round=round;g.boss.aim=x;
            for(int i=0;i<boss_count(&g);i++){
                Strike area=forecast(&g,i);
                for(int p=80;p<104;p++){
                    g.boss.phase=p;
                    Strike a=strike(&g,i);
                    assert(abs(distance_x(a.x,area.x))+a.radius<=area.radius);
                    assert(a.top>=area.top&&a.bottom<=area.bottom);
                }
            }
        }
        for(int key=UP;key<=DOWN;key++)for(int at=0;at<=144;at+=6){
            game_init(&g,NULL,57);challenge(&g,DUEL,z);
            for(int i=0;i<3000&&g.page==PLAY;i++)game_tick(&g,i<at?0:key,NULL);
            assert((g.page==LOST||g.page==PLAY)&&!g.cleared&&g.shots<=1&&!trial_best(&g,DUEL,z));
        }
        for(int s=-100;s<=100;s++)for(int at=0;at<=24;at+=24){
            Tilt t={.ready=true,.axis=s*25};
            game_init(&g,NULL,57);g.ready=true;challenge(&g,DUEL,z);
            for(int i=0;i<3000&&g.page==PLAY;i++)game_tick(&g,0,i<at?&(Tilt){.ready=true}:&t);
            assert((g.page==LOST||g.page==PLAY)&&!g.cleared&&g.shots<=1&&!trial_best(&g,DUEL,z));
        }
    }
    int seeds=getenv("LONG_SPRINT")?5000:100;
    for(int seed=1;seed<=seeds;seed++){
        game_init(&g,NULL,seed);challenge(&g,SPRINT,0);
        for(int i=0;i<SPRINT_TICKS&&g.page==PLAY;i++)game_tick(&g,0,NULL);
        assert(g.page==LOST&&g.high==93&&!trial_best(&g,SPRINT,0));
    }
    printf("PASS warning geometry, 600 holds, 4824 fixed tilts, %d idle sprints\n",seeds);
    for(int reach=0;reach<2;reach++){
        game_init(&g,NULL,20);challenge(&g,SPRINT,0);
        g.high=SPRINT_GOAL-1;g.y=g.high*Q;g.vy=reach?Q+3:Q+2;
        g.camera=g.high-131;g.lasty=SPRINT_GOAL+500;g.elapsed=SPRINT_TICKS-1;
        game_tick(&g,0,NULL);
        assert(g.high==SPRINT_GOAL-1+reach&&g.page==(reach?WON:LOST));
    }
    puts("PASS sprint last tick 1799 vs 1800");
}
static void records(void){
    Game g;game_init(&g,NULL,57);
    for(int mode=SPRINT;mode<MODES;mode++){
        challenge(&g,mode,0);g.points=750;
        key(&g,OK);key(&g,UP);key(&g,OK);
        assert(g.page==HOME&&!trial_best(&g,mode,0));
        for(int i=1;i<=3;i++){
            challenge(&g,mode,0);g.points=i==3?50:i*100;
            if(mode==SPRINT){
                g.high=SPRINT_GOAL;g.y=SPRINT_GOAL*Q;g.camera=SPRINT_GOAL-131;g.lasty=SPRINT_GOAL+500;g.vy=0;g.elapsed=SPRINT_TICKS-1;
            }else g.lives=0;
            game_tick(&g,0,NULL);
            assert(g.page==(mode==SPRINT?WON:LOST));
            assert(trial_best(&g,mode,0)==(i==1?100:200));
        }
    }
    for(int i=0;i<ZONES;i++)assert(!trial_best(&g,DUEL,i));
    Profile p={PROFILE_ID,g.save,g.book,g.records};assert(valid_profile(&p));
    p.records.duel[11]=10000000;assert(!valid_profile(&p));
    p.records.duel[11]=1;p.records.points[4]=1000000000;assert(!valid_profile(&p));
    p.records.points[4]=0;p.magic=0;assert(!valid_profile(&p));
    puts("PASS profile validity, abandoned runs and personal best isolation");
}
int main(void){
    records();fairness();
    mechanics();boundaries();tilt_rush();
    Game g;game_init(&g,NULL,37);
    challenge(&g,RUSH,0);assert(g.page==HOME);
    for(int z=0;z<ZONES;z++){
        challenge(&g,DUEL,z);
        for(int j=0;j<3200&&g.page==PLAY;j++)game_tick(&g,0,NULL);
        assert(g.page==LOST&&!g.cleared);
    }
    puts("PASS no unattended wins in 12 neutral-input duels");
    for(int z=0;z<12;z++)fight(&g,DUEL,z);
    for(int z=0;z<12;z++)assert(trial_best(&g,DUEL,z));
    Records saved=g.records;
    g.save.unlocked=59;
    challenge(&g,RUSH,0);assert(g.page==WON);
    g.save.stars[59]=1;
    fight(&g,RUSH,0);
    assert(g.records.rush==(unsigned)g.elapsed&&!memcmp(saved.duel,g.records.duel,sizeof saved.duel));
    puts("PASS 12 duels and 12 consecutive guardians");
    return 0;
}
