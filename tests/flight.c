#include "game.h"
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>

static int lead=3,threshold=5;
static const Platform *destination(const Game *g){
    // Predict the apex from current velocity and head for the highest reachable cloud.
    int y=g->y,v=g->vy;
    if(g->flying){y+=g->flying*90;v=90;}
    if(g->rocket){y+=g->rocket*112;v=112;}
    if(g->rotor){y+=g->rotor*46;v=46;}
    while(v>0){v-=gravity(g);if(v>0)y+=v;}
    const Platform *dest=NULL;
    for(int i=0;i<SLOTS;i++){
        const Platform *p=&g->pads[i];
        if(!p->active||p->timer<0||p->id<0||p->type==CRACK||p->y*Q>y)continue;
        if(!dest||p->y>dest->y)dest=p;
    }
    return dest;
}
static int pilot(const Game *g){
    const Platform *dest=destination(g);
    if(!dest)return 0;
    int dx=distance_x(dest->x,(g->x+g->vx*lead)/Q);
    return dx>threshold?DOWN:dx< -threshold?UP:RELEASED;
}
// Try bounded variations of the steering schedule, keeping the highest safe bounce.
// The selected directions are replayed through the normal public input path.
static int fly(Game *g){
    int chosen[120]={0},best=-100000,steps=0;
    for(int attempt=0;attempt<64;attempt++){
        int keys[120]={0};
        Game sim=*g;
        int n=0;
        unsigned seed=attempt;
        for(;n<120&&sim.page==PLAY;n++){
            if(n%3==0){
                seed=1664525*seed+1013904223;
                keys[n]=(n<attempt%10*3 && attempt)?1+(attempt/10)%2:
                     attempt>=20&&seed%5==0?(int)(seed%3):pilot(&sim);
            }else keys[n]=keys[n-1];
            int old=sim.vy;
            game_tick(&sim,keys[n],NULL);
            if(old<0&&sim.vy>0){n++;break;}
        }
        int value=(sim.page==LOST?-50000:0)-(sim.hits-g->hits)*10000+
           (sim.high-g->high)+(sim.y-g->y)/Q+(sim.stamps-g->stamps)*40+sim.shield*10;
        if(value>best){
            best=value;steps=n;
            for(int j=0;j<n;j++)chosen[j]=keys[j];
        }
        if(!attempt&&sim.page!=LOST&&sim.hits==g->hits&&
           (sim.page==WON||sim.y>g->y))break;
    }
    for(int i=0;i<steps;i++)game_tick(g,chosen[i],NULL);
    return steps;
}
int main(void){
    Game g;
    game_init(&g,NULL,43);
    game_tick(&g,OK,NULL);game_tick(&g,0,NULL);
    assert(g.page==SELECT);
    int cleared=0,full=0,steps=0;
    for(int r=0;r<ROUTES;r++){
        if((r%5==0||r==ROUTES-1) && getenv("EXPORT_PROGRESS")){
            char path[64];snprintf(path,sizeof path,".work/save%d.dat",r);
            FILE *f=fopen(path,"wb");assert(f&&fwrite(&g.save,sizeof g.save,1,f)==1);fclose(f);
        }
        game_tick(&g,OK,NULL);
        assert(g.page==PLAY&&g.route==r);
        for(int i=0;i<250&&g.page==PLAY;i++)steps+=fly(&g);
        // Optional replay uses the same buttons with a different steering lead.
        for(int t=0;getenv("REPLAY_STARS")&&(g.page!=WON||g.award!=3);t++){
            if(t>=42)break;
            for(int i=0;i<22;i++)game_tick(&g,0,NULL);
            if(g.page==WON){game_tick(&g,DOWN,NULL);game_tick(&g,0,NULL);}
            game_tick(&g,OK,NULL);
            assert(g.page==PLAY&&g.route==r);
            lead=1+t%6;threshold=2+t/6;
            for(int i=0;i<250&&g.page==PLAY;i++)steps+=fly(&g);
            printf("Retry %d attempt %d, award %d\n",r+1,t+1,g.award);
        }
        lead=3;threshold=5;
        if(g.page!=WON){
            printf("FAILED %d height %d hits %d x %d age %d\n",r+1,g.high,g.hits,g.x/Q,g.age);
            return 1;
        }
        printf("route=%d jumps=%d seconds=%.1f\n",r+1,g.jumps,g.clock/60.);
        assert(g.y/Q==target(r)&&g.jumps>=18);
        if(r%5==4)assert(g.boss.max&&!g.boss.hp&&g.shots&&g.plane_kills);
        else assert(!g.boss.max);
        cleared++;full+=g.award==3;
        if(g.award!=3)printf("partial %d stamps %d/%d hits %d\n",r+1,g.stamps,g.mark,g.hits);
        assert(g.save.stars[r]==g.award&&valid_save(&g.save));
        for(int i=0;i<22;i++)game_tick(&g,0,NULL);
    }
    if(getenv("EXPORT_PROGRESS")){
        FILE *f=fopen(".work/save60.dat","wb");assert(f&&fwrite(&g.save,sizeof g.save,1,f)==1);fclose(f);
    }
    printf("cleared=%d full=%d stars=%d steps=%d\n",cleared,full,stars_total(&g.save),steps);
    if(getenv("REPLAY_STARS"))assert(full==ROUTES&&stars_total(&g.save)==180);
    game_tick(&g,OK,NULL);
    assert(g.route==-1&&g.page==PLAY);
    for(int i=0;i<3000&&g.page==PLAY&&g.high<30000;i++)fly(&g);
    printf("endless=%d hits=%d\n",g.high,g.hits);
    return g.high<30000;
}
