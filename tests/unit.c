#include "game.h"
#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
static void key(Game *g,int k){game_tick(g,k,NULL);game_tick(g,0,NULL);}
static void tilt_key(Game *g,int key,const Tilt *t){
    game_tick(g,key,t);game_tick(g,0,t);
}
static void lose(Game *g,const Tilt *t){
    assert(g->page==PLAY);
    g->y=-90*Q;g->vy=-40;
    game_tick(g,0,t);
    assert(g->page==LOST);
    for(int i=0;i<20;i++)game_tick(g,0,t);
}
static void tilt_results(void){
    Tilt t={.ready=true,.axis=1800};
    Game g;game_init(&g,NULL,20);
    assert(g.save.sensitivity==2);
    Save old=g.save;
    for(int s=0;s<3;s++){
        old.sensitivity=s;game_init(&g,&old,20);
        assert(g.save.sensitivity==s);
    }
    game_tick(&g,0,&t);start_game(&g,0);
    lose(&g,&t);assert(!tilt_hint(&g)&&g.tilt_losses==1);
    tilt_key(&g,OK,&t);
    tilt_key(&g,OK,&t);assert(g.page==PAUSE);
    tilt_key(&g,DOWN,&t);tilt_key(&g,OK,&t);
    assert(g.page==PLAY&&g.tilt_losses==1);
    lose(&g,&t);assert(tilt_hint(&g)&&!g.choice);
    Book before=g.book;int count=g.changes;
    tilt_key(&g,UP,&t);assert(g.choice==2);
    tilt_key(&g,OK,&t);assert(g.page==OPTIONS&&g.choice==1&&g.tilt_settings);
    tilt_key(&g,OK,&t);assert(g.save.sensitivity==0&&g.changes==count+1);
    tilt_key(&g,UP,&t);tilt_key(&g,UP,&t);tilt_key(&g,OK,&t);
    assert(g.page==LOST&&!g.choice&&!tilt_hint(&g)&&!g.tilt_settings);
    assert(!memcmp(&before,&g.book,sizeof before)&&g.changes==count+1);
    tilt_key(&g,OK,&t);assert(g.page==PLAY&&g.route==0&&!g.manual);
    lose(&g,&t);assert(!tilt_hint(&g));
    challenge(&g,DUEL,3);
    g.lives=0;game_tick(&g,0,&t);assert(tilt_hint(&g));
    g.age=20;tilt_key(&g,UP,&t);assert(g.choice==3);
    tilt_key(&g,OK,&t);assert(g.page==OPTIONS&&g.choice==1);
    tilt_key(&g,UP,&t);tilt_key(&g,UP,&t);tilt_key(&g,OK,&t);
    assert(tilt_hint(&g)&&!g.choice);tilt_key(&g,OK,&t);
    assert(g.page==PLAY&&g.mode==DUEL&&g.zone==3);
    challenge(&g,SPRINT,0);g.high=SPRINT_GOAL;g.elapsed=SPRINT_TICKS-1;
    g.y=SPRINT_GOAL*Q;g.camera=SPRINT_GOAL-131;g.lasty=SPRINT_GOAL+500;
    game_tick(&g,0,&t);assert(g.page==WON&&!g.tilt_losses);
    t.axis=0;
    for(int n=0;n<3;n++){
        start_game(&g,-1);tilt_key(&g,DOWN,&t);lose(&g,&t);
        assert(!tilt_hint(&g)&&!g.tilt_losses);
    }
    t.axis=1600;start_game(&g,0);lose(&g,&t);
    start_game(&g,0);game_tick(&g,0,NULL);assert(g.dropped);
    tilt_key(&g,OK,&t);lose(&g,&t);assert(!tilt_hint(&g)&&!g.tilt_losses);
    game_tick(&g,0,NULL);
    for(int n=0;n<3;n++){start_game(&g,0);lose(&g,NULL);assert(!tilt_hint(&g));}
    puts("PASS high tilt default, existing preferences, two losses, results shortcut, retry, win, keys and fallback");
}
static void controls(void){
    Keys k={0};
    for(int i=0;i<3;i++)assert(!keys_sample(&k,10));
    assert(keys_sample(&k,10)==UP);
    for(int i=0;i<3;i++)assert(keys_sample(&k,3400)==UP);
    assert(keys_sample(&k,0)==UP);
    for(int i=0;i<6;i++)keys_sample(&k,274);
    assert(k.key==DOWN);
    for(int i=0;i<5;i++)keys_sample(&k,-1);
    assert(!k.key);
    for(int i=0;i<4;i++)keys_sample(&k,540);
    assert(k.key==OK);
    Tilt t={0};
    for(int i=0;i<24;i++)tilt_sample(&t,0,i%2?3000:-3000,-7800);
    assert(!t.ready);
    for(int i=0;i<24;i++)tilt_sample(&t,50,100,-8192);
    assert(t.ready&&t.center==100);
    for(int i=0;i<20;i++)tilt_sample(&t,50,200,-8192);
    assert(!t.axis);
    Game g;game_init(&g,NULL,0);
    game_tick(&g,0,&t);start_game(&g,-1);
    assert(!g.manual);
    for(int i=0;i<9;i++){tilt_sample(&t,0,-2200,-7800);game_tick(&g,0,&t);}
    assert(g.vx>0);
    for(int i=0;i<11;i++)game_tick(&g,UP,&t);
    assert(g.vx<0);
    tilt_age(&t,401);game_tick(&g,0,&t);
    assert(g.dropped&&g.page==PAUSE&&g.manual);
    int y=g.y;
    for(int i=0;i<60;i++)game_tick(&g,0,&t);
    assert(y==g.y);
    key(&g,OK);assert(g.page==PLAY&&g.manual);
}
static void prepare(Game *g,int type,int item){
    game_init(g,NULL,44);start_game(g,1);
    memset(g->pads,0,sizeof g->pads);
    g->pads[0]=(Platform){.active=true,.type=type,.item=item,.x=2,.w=48,.y=47};
    g->y=50*Q;g->x=238*Q;g->vy=-115;
}
static void physics(void){
    Game g;
    assert(wrap(-1)==239&&distance_x(2,238)==4&&distance_x(238,2)==-4);
    prepare(&g,MOSS,0);game_tick(&g,0,NULL);assert(g.vy==96&&g.y==47*Q);
    prepare(&g,MOSS,0);g.vy=80;g.y=46*Q;game_tick(&g,0,NULL);assert(g.vy==77);
    // A pink branch rebounds once, including across the screen seam.
    prepare(&g,CRACK,LETTER);g.pads[0].id=-3;g.lasty=g.goal;
    g.chain=1;game_tick(&g,0,NULL);
    assert(g.pads[0].active&&g.pads[0].timer==CRACK_DELAY);
    assert(g.y==47*Q&&g.vy==96&&g.jumps==1&&g.stamps==1&&g.chain==2);
    assert(!(g.cues&CUE(CRUMBLE)));
    key(&g,OK);assert(g.page==PAUSE);
    for(int i=0;i<15;i++)game_tick(&g,0,NULL);
    assert(g.pads[0].timer==CRACK_DELAY);
    game_tick(&g,OK,NULL);assert(g.page==PLAY);
    for(int i=1;i<CRACK_DELAY;i++){
        game_tick(&g,0,NULL);
        assert(g.pads[0].active&&g.vy>0&&!(g.cues&CUE(CRUMBLE)));
    }
    game_tick(&g,0,NULL);
    assert(!g.pads[0].active&&g.vy>0&&g.y>47*Q&&(g.cues&CUE(CRUMBLE)));
    for(int i=0;i<61;i++){game_tick(&g,0,NULL);assert(!(g.cues&CUE(CRUMBLE)));}
    assert(g.y<47*Q&&g.jumps==1&&!g.pads[0].active);
    prepare(&g,CRACK,0);g.y=46*Q;g.vy=80;game_tick(&g,0,NULL);
    assert(!g.pads[0].timer&&g.vy==77);
    prepare(&g,CRACK,0);g.pads[0].id=-2;g.boots=2;game_tick(&g,0,NULL);
    assert(g.vy==124&&g.boots==1);
    prepare(&g,CRACK,0);g.pads[0].id=-2;g.mode=CENTER;g.x=12*Q;game_tick(&g,0,NULL);
    assert(g.vy<0&&!g.pads[0].timer);
    prepare(&g,CRACK,0);g.pads[1]=g.pads[0];g.pads[1].type=MOSS;g.pads[1].y=49;
    game_tick(&g,0,NULL);assert(g.y==49*Q&&!g.pads[0].timer);
    puts("PASS pink ledge single rebound, delayed fracture, pause, seam, boots, center and overlapping pads");
    prepare(&g,SPRING,0);game_tick(&g,0,NULL);assert(g.vy>96);
    prepare(&g,BREEZE,0);game_tick(&g,0,NULL);assert(g.flying);
    prepare(&g,MOSS,LETTER);game_tick(&g,0,NULL);assert(g.stamps==1);
    prepare(&g,MOSS,WINGS);game_tick(&g,0,NULL);assert(g.flying==28&&g.vy==90);
    prepare(&g,MOSS,BUBBLE);game_tick(&g,0,NULL);assert(g.shield);
    for(int i=0;i<3;i++){
        g.pads[0].item=STORM;g.pads[0].phase=32-g.clock*2-2;
        g.invuln=0;g.y=50*Q;g.vy=-115;game_tick(&g,0,NULL);
        assert(g.lives==2-i&&!g.shield);
    }
    assert(g.page==LOST);
    prepare(&g,MOSS,0);g.vx=50;game_tick(&g,DOWN,NULL);assert(g.x/Q<3);
}
static void landing(void){
    Game g;game_init(&g,NULL,34);start_game(&g,0);
    for(int i=0;i<210;i++)game_tick(&g,0,NULL);
    assert(g.high==93&&g.y/Q<93&&g.page==PLAY);
    assert(g.jumps>=3);
    // Cross the station height from below. A fly-by cannot deliver a letter.
    memset(g.pads,0,sizeof g.pads);
    g.lasty=g.goal;g.x=32*Q;g.y=(g.goal-1)*Q;g.vy=37;
    g.pads[0]=(Platform){.active=true,.x=120,.type=DOCK,.y=g.goal,.w=78};
    game_tick(&g,0,NULL);assert(g.page==PLAY&&g.y/Q>g.goal);
    for(int i=0;i<32;i++)game_tick(&g,0,NULL);
    assert(g.y/Q<g.goal&&g.page==PLAY);
    g.x=120*Q;g.y=(g.goal+1)*Q;g.vy=-40;
    game_tick(&g,0,NULL);assert(g.page==WON&&g.y==g.goal*Q);
    start_game(&g,0);assert(g.high==0&&g.y==0&&g.camera==0&&g.stamps==0);
}
static void altitude_display(void){
    Game g;game_init(&g,NULL,8);
    uint16_t a[W*ROWS],b[W*ROWS];
    for(int zone=0;zone<ZONES;zone++){
        start_game(&g,zone*5);
        memset(g.pads,0,sizeof g.pads);
        // Hold peak, camera and clock fixed. A downward bounce must change the digits.
        g.high=93;g.y=84*Q;render(&g,20,a);
        g.y=16*Q;render(&g,20,b);
        int changed=0;
        for(int j=0;j<10;j++)for(int i=36;i<55;i++)changed+=a[j*W+i]!=b[j*W+i];
        assert(changed>5);
        g.high=120;render(&g,20,a);
        for(int j=0;j<10;j++)assert(!memcmp(a+j*W+36,b+j*W+36,19*sizeof(*a)));
        // Sample unobstructed scenery with the character at a fixed screen position.
        for(int i=0;i<=4;i++){
            g.camera=(g.goal-140)*i/4;g.y=(g.camera+131)*Q;
            render(&g,180,b);
            if(i){
                changed=0;
                for(int j=0;j<W*ROWS;j++)changed+=a[j]!=b[j];
                assert(changed>W*ROWS/2);
            }
            memcpy(a,b,sizeof b);
        }
    }
}
static void settle(Game *g,int h,int dx){
    memset(g->pads,0,sizeof g->pads);
    g->lasty=g->goal;g->y=(h+1)*Q;g->vy=-30;
    g->x=wrap(2+dx)*Q;g->vx=0;
    g->pads[0]=(Platform){.x=2,.base=2,.y=h,.w=46,.active=true,.id=h};
    game_tick(g,0,NULL);
    assert(g->page==PLAY&&g->vy==96&&g->y==h*Q);
}
static void streaks(void){
    Game g;game_init(&g,NULL,88);start_game(&g,0);
    settle(&g,48,-9);assert(g.chain==1);
    settle(&g,100,9);assert(g.chain==2);
    settle(&g,155,0);assert(g.chain==3&&g.magnet==300);
    key(&g,OK);int left=g.magnet;
    for(int k=0;k<420;k++)game_tick(&g,0,NULL);
    assert(g.page==PAUSE&&g.magnet==left&&g.chain==3);
    key(&g,OK);assert(g.page==PLAY);
    g.pads[1]=(Platform){.x=188,.y=163,.w=32,.item=LETTER,.active=true};
    g.pads[2]=(Platform){.x=188,.y=163,.w=32,.item=STORM,.phase=32-(g.clock+1)*2,.active=true};
    game_tick(&g,0,NULL);
    assert(g.stamps==1&&g.pads[2].item==STORM&&g.lives==2);
    settle(&g,197,2);settle(&g,245,3);settle(&g,302,-4);
    assert(g.chain==6&&g.shield&&g.magnet==MAGNET_TICKS);
    settle(&g,302,-1);assert(!g.chain&&g.longest==6&&g.magnet==299);
    settle(&g,245,0);settle(&g,302,0);assert(!g.chain);
    settle(&g,360,0);assert(g.chain==1);
    settle(&g,408,10);assert(!g.chain&&g.longest==6);
    g.magnet=1;
    g.pads[1]=(Platform){.x=195,.y=412,.w=32,.item=LETTER,.active=true};
    game_tick(&g,0,NULL);
    assert(!g.magnet&&g.stamps==1&&g.pads[1].item==LETTER);
    key(&g,OK);key(&g,DOWN);key(&g,OK);
    assert(g.page==PLAY&&g.save.chain_best==6&&!g.chain&&!g.longest&&!g.magnet&&!g.shield);
    settle(&g,48,0);g.shield=0;
    g.pads[1]=(Platform){.x=2,.y=50,.w=32,.item=STORM,.phase=32-(g.clock+1)*2,.active=true};
    game_tick(&g,0,NULL);assert(g.hits==1&&!g.chain&&g.lives==1);
}
static void languages(void){
    Game g;game_init(&g,NULL,85);
    Save old=g.save;old.best=41000;old.unlocked=14;old.stars[13]=3;old.music=0;
    unsigned char raw[76];memcpy(raw,&old,sizeof raw);
    memset(raw+73,0,3);memcpy(&old,raw,sizeof old);
    game_init(&g,&old,95);
    assert(!g.save.english&&!g.save.chain_best&&g.save.unlocked==14);
    key(&g,UP);
    for(int i=0;i<180;i++)game_tick(&g,OK,NULL);
    assert(g.save.english&&g.changes==1&&g.choice==5);
    game_tick(&g,0,NULL);
    Save en=g.save;game_init(&g,&en,91);
    assert(g.save.english&&!g.save.music&&g.save.best==41000&&g.save.stars[13]==3);
    key(&g,UP);key(&g,OK);
    assert(memcmp(&g.save,&old,sizeof old)==0);
    old.english=255;old.chain_best=65535;game_init(&g,&old,93);
    assert(!g.save.english&&!g.save.chain_best&&g.save.best==41000);
}
static void pages(void){
    Game g;game_init(&g,NULL,2);assert(valid_save(&g.save));
    Save corrupt=g.save;corrupt.unlocked=60;assert(!valid_save(&corrupt));
    corrupt=g.save;corrupt.stars[0]=4;assert(!valid_save(&corrupt));
    key(&g,UP);key(&g,OK);assert(g.page==HOME&&g.choice==5&&g.save.english);
    key(&g,UP);key(&g,UP);key(&g,OK);assert(g.page==OPTIONS);
    key(&g,OK);assert(!g.save.tilt);
    key(&g,UP);key(&g,OK);assert(g.page==HOME);
    key(&g,DOWN);key(&g,DOWN);key(&g,DOWN);key(&g,OK);key(&g,UP);key(&g,OK);assert(g.page==HOME);
    key(&g,DOWN);key(&g,OK);assert(g.route==-1&&g.page==PLAY);
    for(int i=0;i<80;i++)game_tick(&g,0,NULL);
    key(&g,OK);key(&g,UP);key(&g,OK);assert(g.page==HOME&&g.save.best>=93);
}
static void endurance(void){
    Game g;game_init(&g,NULL,27);
    uint16_t buf[ROWS*W];
    int keycode=0;
    srand(37);
    for(int j=0;j<500000;j++){
        if(j%6==0)keycode=rand()%4;
        if(g.page!=PLAY&&j%900==0)start_game(&g,rand()%61-1);
        game_tick(&g,keycode,NULL);
        assert(valid_save(&g.save)&&g.x>=0&&g.x<W*Q&&g.zone>=0&&g.zone<ZONES);
        if(j%31==0)render(&g,rand()%(H/ROWS)*ROWS,buf);
    }
    g.save.unlocked=59;g.save.stars[59]=3;
    for(int i=0;i<24;i++){
        challenge(&g,i<12?DUEL:1+i%7,i%12);
        for(int j=0;j<300;j++){
            game_tick(&g,(j/45)%3,NULL);
            if(j%5==0)for(int y=0;y<H;y+=ROWS)render(&g,y,buf);
        }
    }
    // Music gain doubled, retain at least 6 dB headroom at default levels.
    Synth s={0};int16_t block[240];
    for(int i=0;i<600;i++){
        music(&s,(Mix){1+i%15,8,7,8},CUE(i%(TICK+1)),block,240);
        for(int j=0;j<240;j++)assert(abs(block[j])<16000);
    }
    for(int track=1;track<TRACKS;track++){
        s=(Synth){0};
        for(int i=0;i<1050;i++){
            music(&s,(Mix){track,8,7,8},i%9?0:CUE(1+i/9%TICK),block,240);
            for(int j=0;j<240;j++)assert(abs(block[j])<16000);
        }
    }
    s=(Synth){0};music(&s,(Mix){0},0,block,240);
    for(int j=0;j<240;j++)assert(!block[j]);
}
int main(void){
    tilt_results();
    controls();physics();landing();altitude_display();languages();streaks();pages();endurance();
    puts("PASS old save migration, language toggle, streaks, repeat prevention, magnet, shield");
    puts("PASS basket landing, current altitude digits, 12 scrolling backgrounds");
    puts("PASS ADC, motion, fallback, pause, wrap, pads, pickups, damage, save, UI, audio, 500000 random ticks");
}
