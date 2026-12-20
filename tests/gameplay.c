#include "game.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static Game g;
static Platform *reset(int pad,int item){
    game_init(&g,NULL,233);
    start_game(&g,18);
    memset(g.pads,0,sizeof g.pads);
    g.lasty=g.goal;
    g.high=248;g.camera=117;g.y=202*Q;g.x=120*Q;g.vy=-44;
    g.pads[0]=(Platform){.id=4,.w=40,.x=120,.base=120,.y=200,.base_y=200,.type=pad,
                        .item=item,.phase=30,.active=true};
    return g.pads;
}
static void tick(void){game_tick(&g,0,NULL);}
static void key(int k){game_tick(&g,k,NULL);tick();}
static void pads(void){
    Platform *p=reset(FADE,0);tick();assert(p->timer<0&&g.vy==96);
    p=reset(FUSE,0);p->id=-4;p->timer=1;tick();assert(!p->active&&g.vy<0);
    p=reset(FUSE,0);p->timer=1;tick();assert(p->timer<0&&g.vy<0);
    for(int n=0;n<56;n++){g.y=260*Q;g.vy=2;tick();}
    assert(p->timer==0&&p->type==MOSS);
    p=reset(LIFT,0);p->phase=50;g.y=220*Q;tick();assert(p->y==206);
    g.y=209*Q;g.vy=-70;tick();assert(g.chain==1);
    g.y=213*Q;g.vy=-105;p->phase=59;tick();assert(!g.chain);
    p=reset(PORTAL,0);p->id=-4;g.pads[1]=(Platform){.active=true,.x=195,.y=320,.w=42,.id=6};
    tick();assert(!p->active&&g.portal&&g.y==320*Q&&g.x==195*Q&&g.vy==96);
    reset(ICE,0);tick();game_tick(&g,DOWN,NULL);assert(g.ice&&g.vx==2);
    reset(TRAMP,0);tick();assert(g.flying==37&&g.vy==118);
    reset(PLANT,0);tick();assert(g.vy==130);
    p=reset(WIND,0);p->phase=1;tick();assert(g.wind==13);tick();assert(g.x==120*Q+13);
    reset(MOSS,0);g.x=151*Q;g.vx=-40;game_tick(&g,UP,NULL);
    assert(g.grace==2);game_tick(&g,UP,NULL);assert(g.vy==96&&!g.grace);
    reset(MOSS,0);g.x=150*Q;tick();tick();tick();assert(!g.grace);
    g.x=120*Q;tick();assert(g.vy<0);
    reset(MOSS,0);g.zone=5;assert(gravity(&g)==2);
    g.zone=11;assert(gravity(&g)==3);g.high=421;assert(gravity(&g)==2);
    g.high=g.goal-100;assert(gravity(&g)==3);
    puts("PASS eight new pads, lift replay, portal pair, gravity, 2-tick edge recovery");
}
static void powers(void){
    reset(MOSS,ROCKET);tick();assert(g.rocket==240);
    key(OK);for(int n=0;n<120;n++)tick();assert(g.rocket==240&&g.page==PAUSE);
    key(OK);for(int n=1;n<240;n++)tick();
    assert(!g.rocket&&g.y/Q>1800&&g.page==PLAY);
    reset(MOSS,ROTOR);tick();assert(g.rotor==112);game_tick(&g,UP,NULL);assert(g.vy==46&&g.x<120*Q);
    reset(MOSS,BOOTS);g.y=210*Q;tick();assert(g.boots==3);
    for(int i=0;i<=3;i++){
        g.y=202*Q;g.vy=-44;tick();assert(g.vy==(i<3?124:96));
    }
    reset(MOSS,SLOW);tick();assert(g.slow==360);
    int world=g.world;for(int i=0;i<20;i++)tick();assert(g.world==world+10&&g.slow==340);
    reset(MOSS,STAR);tick();assert(g.star==300);
    g.pads[0].phase=28;g.pads[0].item=STORM;tick();assert(g.kills==1&&g.lives==2);
    reset(MOSS,CHUTE);tick();assert(g.chute==1);
    g.y=(g.camera+48)*Q;g.vy=-80;tick();assert(g.chute>1&&g.vy==-15);
    g.pads[0].y=g.y/Q;tick();assert(g.chute==0&&g.vy==96);
    reset(MOSS,RARE);tick();assert(g.stamps==3&&g.gold==1&&g.book.album==(1u<<g.zone));
    assert(g.points==150);tick();assert(g.points==150);
    reset(MOSS,COIN_DROP);tick();assert(g.points==75&&g.stamps==1);
    g.chain=3;assert(multiplier(&g)==2);g.chain=99;assert(multiplier(&g)==5);
    puts("PASS rocket, rotor, boots, slow time, star, parachute, gold mail, coins and score");
}
static void overlaps(void){
    // Keep upgrades available if the courier cannot use them at this instant.
    Platform *p=reset(MOSS,WINGS);g.rotor=16;tick();
    assert(p->item==WINGS&&g.rotor==15&&!g.wings);
    g.rotor=0;tick();assert(!p->item&&g.wings==28);
    p=reset(MOSS,ROTOR);g.rocket=100;tick();assert(p->item==ROTOR&&!g.rotor);
    p=reset(MOSS,ROCKET);g.goal=400;tick();assert(p->item==ROCKET&&!g.rocket);
    p=reset(MOSS,BUBBLE);g.shield=1;tick();assert(g.shield&&p->item==BUBBLE&&!g.shield_fx);
    p=reset(MOSS,CHUTE);g.chute=1;tick();assert(g.chute==1&&p->item==CHUTE);
    reset(SPRING,0);g.boots=3;tick();assert(g.boots==3&&!g.boot_fx&&g.vy==126);
    reset(BREEZE,0);g.boots=3;tick();assert(g.boots==3&&g.flying);
    reset(MOSS,0);g.boots=1;tick();assert(!g.boots&&g.boot_fx&&g.vy==124);
    key(OK);int flash=g.boot_fx;
    for(int i=0;i<60;i++)tick();
    assert(g.page==PAUSE&&g.boot_fx==flash);
    start_game(&g,0);assert(!g.boot_fx&&!g.chute&&!g.boots);
    reset(MOSS,COIN_DROP);g.chain=6;g.bonus_time=42;tick();
    assert(g.burst[0].item==COIN_DROP&&g.burst[0].reward==450&&g.points==450&&g.stamps==1);
    reset(MOSS,RARE);tick();assert(g.burst[0].item==RARE&&g.stamps==3&&g.spread==360);
    reset(MOSS,LETTER);g.magnet=3;g.x+=44*Q;tick();
    assert(g.burst[0].item==LETTER&&g.burst[0].attracted&&g.stamps==1);
    reset(MOSS,STAR);tick();assert(g.star==300);
    for(int n=0;n<299;n++)tick();
    assert(g.star==1);tick();assert(!g.star);
    puts("PASS item priority, three real boosts, last impulse, pause, restart, actual coin reward and star expiry");
}
static void foes(void){
    Platform *p=reset(MOSS,STORM);g.y=229*Q;g.vy=-76;tick();
    assert(g.kills==1&&g.vy==112&&g.lives==2);
    p=reset(MOSS,0);p->foe=JELLY;p->foe_x=120;g.y=255*Q;g.vy=-65;tick();
    assert(!p->foe&&g.kills==1&&g.vy==112&&g.points>=120);
    p=reset(MOSS,0);p->foe=JELLY;p->foe_x=120;p->phase=99;g.y=239*Q;tick();assert(g.hits==1);
    p=reset(MOSS,0);p->foe=IMP;p->foe_x=161;p->foe_y=223;
    for(int i=0;i<73;i++)tick();
    assert(!p->foe&&p->foe_x<161);
    p=reset(MOSS,0);p->foe=VORTEX;p->foe_x=123;p->foe_y=215;tick();
    assert(g.wind<0&&!g.hits);
    p=reset(MOSS,0);p->foe=HOLE;p->foe_x=149;p->foe_y=215;tick();assert(g.vx>0);
    p=reset(MOSS,0);p->foe=BIRD;p->phase=58;tick();assert(p->foe_y==219&&p->foe_x==149);
    puts("PASS storm stomp, jelly pulse, imp timeout, vortex, attraction and diving bird");
}
static void stamp_goal(void){
    assert(quota(-1)==0&&quota(0)==10&&quota(4)==16&&quota(25)==23&&quota(59)==50);
    // Both edges, including a wrap. Re-landing never credits the same stamp.
    for(int side=-1;side<=1;side+=2){
        Platform *p=reset(MOSS,LETTER);
        p->x=4;p->w=54;g.x=wrap(p->x+side*33)*Q;
        p[1]=p[0];p[1].y=199;p[1].id=3;
        tick();assert(g.vy==96&&g.edge==side&&!g.chain&&g.stamps==1&&g.points==30);
        assert(!p->item&&p[1].item==LETTER&&(g.cues&CUE(COIN)));
        g.y=202*Q;g.vy=-44;tick();assert(g.stamps==1&&g.points==30);
    }
    Platform *p=reset(MOSS,LETTER);g.x+=27*Q;tick();assert(!g.stamps&&g.vy<0);
    g.x-=Q;tick();assert(g.stamps==1&&g.vy==96);
    p=reset(MOSS,RARE);g.x+=25*Q;tick();assert(!g.stamps&&p->item==RARE);
    p=reset(MOSS,BUBBLE);g.x+=25*Q;tick();assert(!g.shield&&p->item==BUBBLE);
    for(int mode=NORMAL;mode<MODES;mode++){
        p=reset(MOSS,LETTER);g.route=-1;g.mode=mode;g.x+=25*Q;
        tick();
        if(mode==PARTY)assert(g.magnet&&g.stamps==1&&!p->item);
        else assert(!g.stamps&&p->item==LETTER);
    }
    for(int r=4;r<=5;r++)for(int dx=21;dx<=22;dx++){
        reset(MOSS,LETTER);g.route=r;g.x+=dx*Q;g.vy=44;
        tick();assert(g.stamps==(r==4&&dx==21));
    }
    for(int hits=0;hits<=1;hits++)for(int n=9;n<=10;n++){
        reset(DOCK,EMPTY);g.route=0;g.mark=quota(0);g.hits=hits;g.stamps=n;
        tick();assert(g.page==WON&&g.award==1+(n==10)+!hits);
        assert(g.save.stars[0]==g.award&&g.save.unlocked==1);
        start_game(&g,0);assert(!g.stamps&&g.mark==10&&g.save.stars[0]==1+(n==10)+!hits);
    }
    puts("PASS stamp edge, late contact, single pickup, free modes, goal and independent stars");
}
static void collection(void){
    game_init(&g,NULL,57);assert(valid_book(&g.book));
    g.book.style[1]=STYLES;assert(!valid_book(&g.book));g.book.style[1]=0;
    key(UP);key(UP);key(OK);assert(g.page==CLUB);
    key(OK);
    int changes=g.changes;
    for(int i=1;i<STYLES;i++){
        key(DOWN);key(OK);
        assert(g.page==WARDROBE&&g.choice==i&&!g.slot&&!g.book.style[0]&&g.changes==changes);
    }
    key(DOWN);assert(g.choice==STYLES);key(OK);assert(g.page==CLUB&&g.changes==changes);
    key(OK);key(UP);assert(g.choice==STYLES);key(DOWN);key(DOWN);
    assert(g.choice==1&&!g.book.style[0]);
    g.book.total=15;g.book.kills=5;g.book.gold=10;g.save.chain_best=8;g.save.best=1800;
    for(int i=0;i<20;i++)g.save.stars[i]=3;
    for(int i=0;i<STYLES;i++)assert(unlocked(&g,i));
    key(OK);assert(g.slot==1&&g.book.style[0]==1);
    for(int i=1;i<PARTS;i++){key(DOWN);key(OK);}
    assert(g.page==CLUB);
    key(OK);assert(g.choice==1&&!g.slot);
    key(OK);assert(g.choice==1&&g.slot==1);
    key(UP);key(UP);key(OK);assert(g.page==CLUB&&g.book.style[1]==1);
    unsigned before=g.book.total;
    for(int i=1;i<=7;i++){
        start_game(&g,-1);g.high=1000;g.points=100*((i*3)%7+1);g.stamps=2;g.kills=1;
        key(OK);key(UP);key(OK);assert(g.page==HOME);
        for(int j=0;j<PARTS;j++)assert(g.book.style[j]==1);
    }
    assert(g.book.total==before+14&&g.book.kills==12);
    for(int j=0;j<TOP;j++)assert(g.book.top[j].points==700u-100u*j);
    start_game(&g,-1);g.high=999;g.y=999*Q;g.vy=96;g.old_best=1000;tick();
    assert(g.zone==1&&g.milestone==90&&g.record_flash==72);
    puts("PASS wardrobe locks, 6 unlocks, 5 selections, no double bank, local top five and record");
}
static void branches(void){
    Platform *p=reset(BELT,0);tick();assert(g.vx==-74);
    p=reset(FLIP,LETTER);g.world=69;tick();
    assert(flipped(&g,p)&&g.vy<0&&!g.stamps);
    p=reset(FLIP,LETTER);g.world=109;tick();
    assert(!flipped(&g,p)&&g.vy==96&&g.stamps==1);
    reset(LEVER,0);g.x+=17*Q;tick();assert(g.vy==130);
    p=reset(CHARGE,0);
    for(int n=1;n<=3;n++){
        g.y=202*Q;g.vy=-44;tick();assert(p->charge==n%3);
        assert(g.flying==(n==3?32:0));
    }
    p=reset(LINK,0);p[1]=p[2]=p[0];p[1].x=15;p[2].y=305;
    tick();assert(!p->active&&!p[1].active&&p[2].active&&g.vy>0);
    reset(VEIL,LETTER);tick();assert(g.vy>0&&g.stamps==1);
    p=reset(POLAR,0);g.x+=40*Q;tick();assert(g.wind==10);
    p->phase++;tick();assert(g.wind==-10);
    reset(MOSS,0);g.y=(g.camera-15)*Q;g.vy=-123;
    tick();assert(g.fall_save&&g.vy==-52&&g.landing_slow==11);
    for(int k=0;k<12;k++)tick();
    assert(g.vy< -52&&!g.landing_slow);
    puts("PASS belt, flip timing, lever, charge, linked pair, veil, polarity, single recovery");
}
static void battle(void){
    Platform *p=reset(MOSS,0);g.high=980;g.camera=849;g.y=955*Q;
    p->y=1040;p->item=STORM;p->phase=22;g.spread=100;
    tick();assert(g.shots==3&&g.reload);
    for(int k=0;k<10;k++)tick();
    assert(g.plane_kills==1&&g.kills==1&&!p->item);
    p=reset(DOCK,0);g.route=4;g.goal=200;g.zone=0;g.camera=145;
    tick();assert(g.boss.hp==7&&g.page==PLAY&&g.vy==96);
    key(OK);Game before=g;
    for(int i=0;i<72;i++)tick();
    assert(!memcmp(&g.boss,&before.boss,sizeof(Boss))&&!memcmp(g.planes,before.planes,sizeof(g.planes)));
    key(OK);g.boss.age=31;tick();assert(g.boss.phase==32&&g.boss.aim==120&&!g.hits);
    g.boss.age=78;tick();assert(!g.hits);
    tick();assert(g.hits==1);tick();assert(g.hits==1);
    g.boss.hp=1;g.boss.age=62;g.planes[0]=(Plane){120,g.camera+172,0,20,0};
    tick();assert(!g.boss.hp&&g.shield&&g.stamps==3&&g.plane_kills==1);
    g.y=202*Q;g.vy=-44;tick();assert(g.page==WON&&!g.boss.hp&&g.save.stars[4]);
    start_game(&g,4);assert(!g.boss.max&&!g.shots&&!g.spread);
    puts("PASS paper planes, fan, pause, locked basket, warning, damage, shield and delivery");
}
static void rhythm(void){
    Platform *p=reset(MOSS,0);
    for(int i=1;i<=50;i++){
        p->id=i;p->y=200+i;g.y=(p->y+2)*Q;g.vy=-44;tick();
        assert(g.chain==i&&g.perfect==24);
        if(i<9)assert(g.sound==NOTE1+i-1);
        if(i==3)assert(g.charge==1);
        if(i==10)assert(g.charge==2);
        if(i==15)assert(g.bonus_time==300);
        if(i==20)assert(g.rainbow==240);
        if(i==30)assert(g.frenzy==300);
    }
    assert(g.stamps==3&&g.longest==50);
    key(OK);int time=g.frenzy;
    for(int i=0;i<90;i++)tick();
    assert(g.frenzy==time&&g.page==PAUSE);
    key(OK);
    assert(g.page==PLAY&&g.frenzy==time-1);
    p=reset(MOSS,LETTER);g.bonus_time=2;tick();assert(g.points==60);
    p=reset(MOSS,0);g.x+=21*Q;tick();assert(g.edge==1&&!g.perfect);
    p=reset(MOSS,0);g.x-=21*Q;tick();assert(g.edge==-1);
    p=reset(MOSS,STORM);g.frenzy=3;tick();assert(!g.hits&&g.lives==2);
    p=reset(SHELL,0);
    for(int n=1;n<=5;n++){
        p->active=true;p->y=200+n;g.y=(p->y+2)*Q;g.vy=-44;tick();
        int combo=n<4?n:4;
        assert(g.stomp_chain==combo&&g.stomps==n&&g.jumps==n);
        assert(!p->active&&g.vy==112+5*(combo-1)&&g.stomp_time==135);
    }
    assert(g.stamps==14&&g.points==1680);
    g.stomp_time=1;tick();assert(!g.stomp_chain);
    p=reset(MOSS,STORM);g.y=950*Q;g.high=980;g.camera=849;
    p->y=1040;p->x=154;p->phase=30;tick();assert(!g.shots);
    p->x=120;g.charge=1;tick();assert(g.shots==1&&g.planes[0].power==2&&!g.charge);
    p[1]=p[0];p[1].y+=28;p[1].phase=8;p[0].phase=14;
    for(int i=0;i<15;i++)tick();
    assert(g.kills==2&&g.plane_kills==2&&!g.planes[0].life);
    start_game(&g,0);
    assert(!g.stomps&&!g.charge&&!g.frenzy&&!g.rainbow&&!g.bonus_time&&!g.stomp_time&&!g.impact);
    puts("PASS edge poses, eight notes, 50 streak, pause, multiplier, spring beetles, cone, piercing");
}
int main(void){rhythm();branches();battle();pads();powers();overlaps();foes();collection();stamp_goal();}
