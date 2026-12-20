#include "game.h"
#include <stdlib.h>
#include <string.h>

#define MAGIC 0x43500101u
static int clamp(int x,int lo,int hi){return x<lo?lo:x>hi?hi:x;}
static uint32_t next(uint32_t *s){
    uint32_t x=*s;
    x^=x<<13; x^=x>>17; x^=x<<5;
    return *s=x;
}
int wrap(int x){return (x%W+W)%W;}
int distance_x(int a,int b){return wrap(a-b+W/2)-W/2;}
int target(int route){return route<0?0:2850+(route/5==5?780:0)+route/5*300+(route/5)*(route/5)*12+route%5*190;}
int quota(int route){
    if(route<0)return 0;
    static const uint8_t first[]={10,12,14,15,16};
    if(route<5)return first[route];
    // Low gravity skips ledges on Moon Island, despite the extra altitude.
    int z=route/5;
    return (z==5?23:13+3*z)+route%5;
}
int stars_total(const Save *s){
    int n=0;
    for(int i=0;i<ROUTES;i++) n+=s->stars[i];
    return n;
}
bool valid_save(const Save *s){
    if(!s||s->magic!=MAGIC||s->unlocked>=ROUTES||s->music>1||s->sound>1||
       s->tilt>1||s->sensitivity>2||s->best>100000000)return false;
    for(int i=0;i<ROUTES;i++) if(s->stars[i]>3)return false;
    return true;
}
int volume(const Book *b,int channel){
    if(b->mix_tag!=0xa5||(b->master&0xf0)!=0xc0||(b->master&15)>10||
       (b->channels>>4)>10||(b->channels&15)>10)return channel==MUSIC_VOL?7:8;
    return channel==MAIN_VOL?(b->master&15):channel==MUSIC_VOL?(b->channels>>4):(b->channels&15);
}
void set_volume(Book *b,int channel,int level){
    int levels[VOLUMES];
    for(int k=0;k<VOLUMES;k++)levels[k]=volume(b,k);
    levels[channel]=clamp(level,0,10);
    b->mix_tag=0xa5;b->master=0xc0|levels[MAIN_VOL];
    b->channels=(levels[MUSIC_VOL]<<4)|levels[SFX_VOL];
}
void game_init(Game *g,const Save *s,uint32_t seed){
    *g=(Game){.book={.magic=BOOK_ID},.battery=-1,.seed=seed?seed:97,.route=-1,.face=1};
    g->save=valid_save(s)?*s:(Save){.magic=MAGIC,.music=1,.sound=1,.tilt=1,.sensitivity=2};
    // Older saves left these three bytes unused. Never discard route progress for them.
    if(g->save.english>1)g->save.english=0;
    if(g->save.chain_best>999)g->save.chain_best=0;
}
static void page(Game *g,enum Page p){
    g->page=p;g->choice=0;g->age=0;g->pagekey=g->key;
}
static void add(Game *g,Platform p){
    for(int i=0;i<SLOTS;i++)if(!g->pads[i].active){
        p.active=true; g->pads[i]=p; return;
    }
}
// The main route always has a landable centre. Negative IDs are optional shortcuts.
static void generate(Game *g){
    while(g->lasty < g->camera+425){
        if(g->goal&&g->lasty>=g->goal)break;
        int id=++g->generated;
        bool freeplay=g->route<0;
        int z=freeplay?g->lasty/1000%12:g->route/5;
        int diff=freeplay?clamp(g->lasty/680,0,11):z;
        int pattern=freeplay?g->lasty/400%5:g->route%5;
        uint32_t r=next(&g->rng);
        int side=(r&1)?1:-1;
        if(pattern==1)side=(id%4<2)?1:-1;
        if(pattern==3)side=(id&1)?1:-1;
        int step=34+diff+((r>>6)%(23+diff));
        int rise=42+diff+((r>>12)%17)+(pattern==4?5:0);
        if(id==1){side=1;step=40;rise=48;}
        // The starting bounce peaks at 93. Never skip the first lateral landing.
        if(freeplay&&id==2&&rise<48)rise=48;
        int left=g->goal-g->lasty;
        if(g->goal&&left<=80){
            g->dock_x=clamp(wrap(g->lastx+side*40),48,W-48);
            if(abs(distance_x(g->dock_x,g->lastx))>68)g->dock_x=clamp(g->lastx,48,W-48);
            g->lasty=g->goal;
            add(g,(Platform){.x=g->dock_x,.base=g->dock_x,.y=g->goal,.type=DOCK,.w=78,.id=id});
            break;
        }
        if(g->goal&&left-rise<42)rise=left-42;
        g->lastx=wrap(g->lastx+side*step);g->lasty+=rise;
        Platform p={.x=g->lastx,.base=g->lastx,.y=g->lasty,.w=54-diff*2,
            .id=id,.phase=(int)(r%128),.base_y=g->lasty};
        if(id>2&&id%(pattern==2?3:6)==0)p.type=DRIFT;
        if(id%9==4)p.type=SPRING;
        if(id%13==8)p.type=BREEZE;
        if(id%3!=0)p.item=LETTER;
        if(id%11==6)p.item=BUBBLE;
        if(id%23==11)p.item=WINGS;
        bool intro=g->route==0&&p.y<1720;
        bool final=g->goal&&g->goal-p.y<370;
        int special=0;
        if(!intro&&!final&&id>2){
            // Each region teaches a mechanic, then mixes it with earlier ones.
            static const int focus[]={SPRING,DRIFT,BREEZE,FADE,WIND,TRAMP,ICE,WIND,DRIFT,PLANT,LIFT,LIFT};
            int interval=pattern==4?2:pattern==0?5:4;
            if(z==5)interval=9;
            if(id%interval==1)p.type=focus[z];
            if(z==5&&id%7==0)p.type=LIFT;
            if(z==2&&id%5==2)p.type=LIFT;
            if(z==3&&id%5==3)p.type=FUSE;
            if(pattern>=2&&id%7==5)p.type=focus[(z+11)%12];
            if(freeplay&&id%(8-diff/2)==2)p.type=(int[]){FADE,FUSE,ICE,LIFT,DRIFT}[r%5];
            if(p.type==LIFT&&rise>65)p.type=DRIFT;
            if(id%17==9)p.item=(int[]){CHUTE,BOOTS,SLOW,STAR,ROTOR}[(z+pattern+id/17)%5];
            if(id%11==6&&z>1)p.item=id%22==6?BUBBLE:LETTER;
            if(id%8==7&&p.item==EMPTY)p.item=LETTER;
            if(freeplay){
                int sector=p.y/1000;
                if(sector!=g->section){
                    g->section=sector;g->bonus=1+(int)(r>>15)%4;
                }
                if(sector&&p.y%1000<340){
                    special=g->bonus;
                    if(special==1)p.item=RARE;
                    if(special==2)p.item=COIN_DROP;
                    if(special==3)p.type=TRAMP;
                    if(special==4&&p.y%1000<85)p.item=ROCKET;
                }
            }
        }
        if(final){
            if(p.type!=DRIFT||g->goal-p.y<120)p.type=MOSS;
            if(p.item==WINGS)p.item=LETTER;
        }
        // A campaign main ledge always carries either a stamp or its original power-up.
        if(!freeplay&&p.item==EMPTY)p.item=LETTER;
        // Keep a corridor around the next landing, even when the path doubles back.
        for(int k=0;k<SLOTS;k++){
            Platform *branch=g->pads+k;
            if(id<4||!branch->active||branch->id!=1-id||(!branch->foe&&branch->item!=STORM))continue;
            int gap=distance_x(branch->x,p.x);
            if(abs(gap)<60){
                int u=wrap(p.x+(gap<0?-65:65));
                for(int j=0;j<SLOTS;j++)if(g->pads[j].active&&g->pads[j].id==id-1&&
                    abs(distance_x(u,g->pads[j].x))<65)u=wrap(p.x+(gap<0?65:-65));
                branch->x=branch->base=branch->foe_x=u;
            }
        }
        add(g,p);
        if(id<=2||(g->goal&&g->goal-p.y<=140))continue;
        int x=wrap(p.x+side*99);
        Platform b={.x=x,.base=x,.y=p.y-16,.base_y=p.y-16,.type=CRACK,.w=33,.id=-id,.phase=p.phase};
        if(intro){
            if(id%3==0){b.item=id>=6&&id%6==0?STORM:LETTER;add(g,b);}
            continue;
        }
        if(final)continue;
        if(special){
            b.type=special==3?TRAMP:MOSS;
            b.item=special==2?COIN_DROP:RARE;
            if(special==4)b.item=ROCKET;
            add(g,b);continue;
        }
        // A pair of spring beetles to one side of the route, 2 ledges apart.
        // At the same height as each main pad so steering past is always possible.
        if((id%18==5||id%18==7)&&(!g->goal||g->goal-p.y>580)){
            b.type=SHELL;b.w=24;b.y=p.y;
            b.x=b.base=wrap(p.x-side*67);
            add(g,b);continue;
        }
        int span=pattern==4||diff>=8?6:8;
        int at=(id-3)%span;
        if(at==0||at==1){
            // A two-step branch starts near the previous launch point.
            b.x=b.base=at==0?wrap(p.x-side*89):wrap(p.x+side*84);
            if(at==1)for(int k=0;k<SLOTS;k++){
                Platform *prev=g->pads+k;
                if(prev->active&&prev->id==1-id){
                    int a=wrap(prev->x+35),b2=wrap(prev->x-35);
                    b.x=b.base=abs(distance_x(p.x,a))>abs(distance_x(p.x,b2))?a:b2;
                }
            }
            b.type=at==0?FUSE:FADE;
            b.item=at==0?RARE:(int[]){ROCKET,ROTOR,BOOTS,SLOW,STAR,CHUTE,RARE}[(id/span+pattern+z)%7];
            if(at==1&&(!g->goal||g->goal-p.y>540)&&(z==10||z==11||(id%23==4&&z>=3))){b.type=PORTAL;b.item=EMPTY;}
            if(at==1&&z==0&&pattern==1){b.type=TRAMP;b.item=RARE;}
            if(at==1&&z==9)b.type=PLANT;
            if(at==0){
                int enemy=(int[]){CLEAR,CLEAR,JELLY,CLEAR,BIRD,VORTEX,BIRD,VORTEX,JELLY,IMP,IMP,HOLE}[z];
                if(pattern>=2&&id/span%2)enemy=1+(id/span+z)%5;
                b.foe=enemy;
                if(!enemy&&id>3)b.item=STORM;
            }
        }else if(at==3||((diff>4||pattern==3)&&at==5)){
            b.item=at==3?RARE:STORM;
            if(at==3)b.type=id%2?FADE:TRAMP;
        }else continue;
        if(at==3&&p.y>460){
            b.type=BELT+(id/span+pattern+z*2)%7;
            if(b.type==LINK){
                Platform twin=b;
                twin.item=EMPTY;
                twin.x=twin.base=wrap(p.x-side*80);
                add(g,twin);
            }
        }
        if(b.item==ROCKET&&g->goal&&g->goal-b.y<2000)b.item=STAR;
        b.foe_x=b.x;b.foe_y=b.y+41;
        add(g,b);
    }
}
void start_game(Game *g,int route){
    Save s=g->save;Book book=g->book;
    uint32_t seed=next(&g->seed);
    int key=g->key,changes=g->changes;
    bool use=g->ready&&s.tilt;
    *g=(Game){.save=s,.book=book,.records=g->records,.battery=g->battery,.old_best=s.best,.seed=seed,.key=key,.route=route,.goal=target(route),
       .zone=route<0?0:route/5,.lastx=120,.x=120*Q,.vy=96,.face=1,
       .lives=2,.ready=g->ready,.manual=!use,.changes=changes,
       .tilt_losses=use?g->tilt_losses:0,
       .store_error=g->store_error,.audio_error=g->audio_error,
       .rng=route<0?seed:(0x51F4D23u+(uint32_t)route*786433u)};
    g->mark=quota(route);
    page(g,PLAY);
    add(g,(Platform){.x=120,.base=120,.y=0,.w=75});
    generate(g);
    g->sound=HOP;
}
bool arena(const Game *g){return g->mode==RUSH||g->mode==DUEL;}
bool rush_open(const Game *g){return g->save.unlocked==ROUTES-1&&g->save.stars[ROUTES-1]>0;}
static void protect(Game *g){
    g->shield=1;g->shield_fx=28;g->cues|=CUE(ARMOR);
}
static void next_guard(Game *g,int z){
    g->zone=z;protect(g);g->aim_dir=0;g->loaded=1;g->ice=g->wind=g->reload=0;
    g->boss=(Boss){.x=24,.y=g->camera+182,.max=7+z/2,.hp=7+z/2};
    memset(g->planes,0,sizeof g->planes);
    g->sound=WARNING;
}
void challenge(Game *g,int mode,int z){
    if(mode<=NORMAL||mode>=MODES||z<0||z>=ZONES||(mode==RUSH&&!rush_open(g)))return;
    start_game(g,-1);
    g->mode=mode;g->old_best=0;
    if(arena(g)){
        memset(g->pads,0,sizeof g->pads);
        for(int j=0;j<3;j++)add(g,(Platform){.id=-1-j,.x=40+80*j,.base=40+80*j,.w=76});
        next_guard(g,mode==RUSH?0:z);
    }
    if(mode==LAVA)g->lava=-95*Q;
    if(mode==HARD)g->lives=1;
}
static void retry(Game *g){
    if(g->mode)challenge(g,g->mode,g->zone);
    else start_game(g,g->route);
}
bool valid_book(const Book *b){
    if(!b||b->magic!=BOOK_ID||b->album>>ZONES)return false;
    for(int i=0;i<TOP;i++)if(b->top[i].points>999999999||b->top[i].height>99999999||
        b->top[i].chain>999||(i&&b->top[i].points>b->top[i-1].points))return false;
    for(int i=0;i<PARTS;i++)if(b->style[i]>=STYLES)return false;
    return true;
}
bool valid_profile(const Profile *p){
    if(p->magic!=PROFILE_ID||!valid_save(&p->save)||!valid_book(&p->book)||
       p->save.english>1||p->save.chain_best>999||p->records.rush>9999999)return false;
    for(int i=0;i<ZONES;i++)if(p->records.duel[i]>9999999)return false;
    for(int i=0;i<MODES-SPRINT;i++)if(p->records.points[i]>999999999)return false;
    return true;
}
static uint32_t *trial_slot(Records *r,int mode,int z){
    return mode==RUSH?&r->rush:mode==DUEL?&r->duel[z]:&r->points[mode-SPRINT];
}
uint32_t trial_best(const Game *g,int mode,int zone){
    if(mode==RUSH)return g->records.rush;
    if(mode==DUEL)return (unsigned)zone<ZONES?g->records.duel[zone]:0;
    return mode>=SPRINT&&mode<MODES?g->records.points[mode-SPRINT]:0;
}
int multiplier(const Game *g){return 1+clamp(g->chain/3,0,4);}
int gravity(const Game *g){
    if(arena(g))return 3;
    if(g->goal&&g->goal-g->high<320)return 3;
    if(g->zone==5)return 2;
    if(g->zone==11&&(g->high/320)%2)return 2;
    return 3;
}
bool unlocked(const Game *g,int n){
    switch(n){
        case 0:return true;
        case 1:return g->book.total>=15;
        case 2:return g->save.best>=1800;
        case 3:return g->book.kills>=5;
        case 4:return g->save.chain_best>=8;
        case 5:return g->book.gold>=10;
        case 6:return stars_total(&g->save)>=60;
        default:return false;
    }
}
static uint32_t plus(uint32_t v,uint32_t amount){
    return v>=999999999u||amount>=999999999u-v?999999999u:v+amount;
}
static void points(Game *g,int value){g->points=plus(g->points,value*multiplier(g)*(g->bonus_time?2:1));}
static void record(Game *g){
    if(g->banked)return;
    g->banked=true;
    Book *b=&g->book;
    if(g->stamps||g->kills){
        b->total=plus(b->total,g->stamps);b->kills=plus(b->kills,g->kills);b->gold=plus(b->gold,g->gold);
        g->changes++;
    }
    if(g->longest>g->save.chain_best){
        g->save.chain_best=g->longest;g->changes++;
    }
    if(g->mode)return;
    if(g->route<0&&(uint32_t)g->high>g->save.best){
        g->save.best=g->high;g->record=true;g->changes++;
    }
    if(g->route<0&&g->high>0){
        for(int i=0;i<TOP;i++)if(g->points>b->top[i].points){
            for(int j=TOP-1;j>i;j--)b->top[j]=b->top[j-1];
            b->top[i]=(Result){g->points,g->high,g->longest,g->stamps,g->kills};
            g->rank=i+1;g->changes++;break;
        }
    }
}
static void finish(Game *g,bool win){
    // Count completed flights only. A key-only run on a Motion board also breaks the streak.
    if(win||g->manual||(g->used_keys&&!g->used_tilt))g->tilt_losses=0;
    else if(g->tilt_losses<2)g->tilt_losses++;
    // An abandoned run never ranks. Timed and arena records require a clear.
    if(g->mode&&(win||g->mode>SPRINT)){
        uint32_t *best=trial_slot(&g->records,g->mode,g->zone);
        uint32_t value=arena(g)?(uint32_t)g->elapsed:g->points;
        if(!*best||(arena(g)?value<*best:value>*best)){
            *best=value;g->changes++;g->record=true;
        }
    }
    record(g);
    page(g,win?WON:LOST);
    g->sound=win?SUCCESS:FALL;g->cues=0;
    if(win&&!g->mode){
        g->book.deliveries=plus(g->book.deliveries,1);
        int i=g->route;
        g->award=1+(g->stamps>=g->mark)+(g->hits==0);
        if(g->award>g->save.stars[i])g->save.stars[i]=g->award;
        if(i==g->save.unlocked&&i+1<ROUTES)g->save.unlocked++;
        g->changes++;
    }
}
static Burst *burst(Game *g,int x,int y,int effect){
    Burst *b=g->burst+g->next_burst;
    *b=(Burst){.x=x,.y=y,.screen=263+g->camera-y,.kind=effect,.life=LIFE};
    g->next_burst=(g->next_burst+1)%EFFECTS;
    if(effect==DEFLECT||effect==HIT||effect==BREAKER||effect==COIN||effect==CRUMBLE)
        g->cues|=CUE(effect==DEFLECT?POP:effect);
    if(effect!=HOP||!g->sound)g->sound=effect==DEFLECT?POP:effect;
    return b;
}
static void precision(Game *g,const Platform *land,int x){
    // Repeating a safe ledge or alternating two ledges cannot farm rewards.
    bool higher=land->y>g->highest_pad&&abs(land->id)>g->highest_id;
    if(higher)g->highest_id=abs(land->id);
    if(higher)g->highest_pad=land->y;
    if(!higher||abs(distance_x(x,land->x))>CENTER_RADIUS){
        g->chain=0;return;
    }
    g->chain++;
    if(g->chain>g->longest)g->longest=clamp(g->chain,0,999);
    g->perfect=24;
    if(g->chain%3==0){
        if(!g->charge)g->charge=1;
        g->magnet=MAGNET_TICKS;
        if(g->chain%6==0)protect(g);
        g->sound=POWER;
    }
    if(g->chain%10==0)g->charge=2;
    if(g->chain%15==0)g->bonus_time=300;
    if(g->chain%20==0)g->rainbow=240;
    if(g->chain%30==0)g->frenzy=300;
    if(g->chain%50==0){
        g->stamps+=3;
        burst(g,x,land->y+22,COIN);
    }
    if(g->sound==HOP||g->sound==POWER||g->sound==BOING)g->sound=NOTE1+(g->chain-1)%8;
}
static int tri(int t){
    int k=t&127;
    return (k<64?k:128-k)-32;
}
int item_y(const Platform *p,int clock){
    return p->y+(p->item==COIN_DROP?32-((clock/2+p->phase)%40):0);
}
int item_x(const Platform *p,int clock){
    return p->item==STORM?wrap(p->x+tri(p->phase+clock*2)):p->x;
}
int hazard_phase(const Game *g,const Platform *p){return (g->world+p->phase)%120;}
static void hit(Game *g,int x,int y){
    if(g->invuln||g->star||g->rocket||g->frenzy)return;
    burst(g,x,y+14,g->shield?DEFLECT:HIT);
    if(g->shield){g->shield=0;g->shield_fx=28;}
    else{g->heart_fx=24;g->lives--;g->hits++;g->stomp_chain=g->stomp_time=0;g->chain=0;g->perfect=0;}
    g->invuln=90;
}
static void stomp_bounce(Game *g,int x,int top){
    g->stomps++;g->kills++;g->jumps++;
    g->stomp_chain=clamp(g->stomp_chain+1,1,4);
    g->stomp_time=135;
    g->y=top*Q;g->vy=112+5*(g->stomp_chain-1);
    g->landing_slow=g->fall_save=g->edge=g->grace=0;
    if(g->chute>1)g->chute=0;
    g->impact=8;g->recoil=12;g->lastpad=-9999999;
    points(g,120*g->stomp_chain);burst(g,x,top,STOMP);
}
static bool foe(Game *g,Platform *p,int x,int y,int prev,bool tick){
    if(!p->foe)return false;
    if(tick){
        int t=hazard_phase(g,p);
        if(p->foe==BIRD){
            p->foe_x=wrap(p->base+(t<60?t:120-t)-30);
            p->foe_y=p->y+66-((t<60?t:120-t)*4/5);
        }else if(p->foe==IMP){
            if(!p->life&&abs(p->y-y)<110)p->life=72;
            if(p->life){
                if(g->world%2==0){
                    p->foe_x=wrap(p->foe_x+clamp(distance_x(x,p->foe_x),-1,1));
                    p->foe_y+=clamp(y+10-p->foe_y,-1,1);
                }
                if(!--p->life){p->foe=CLEAR;return false;}
            }
        }else if(p->foe==JELLY)p->foe_y=p->y+45+tri(g->world+p->phase)/4;
    }
    int dx=distance_x(p->foe_x,x),dy=p->foe_y-y-14;
    bool pulse=p->foe==JELLY&&hazard_phase(g,p)>=92;
    if(p->foe==HOLE&&abs(dx)<43&&abs(dy)<43&&!g->star&&!g->rocket){
        g->vx=clamp(g->vx+clamp(dx,-7,7),-55,55);
        g->vy=clamp(g->vy+clamp(dy,-1,1),-135,150);
    }
    if(p->foe==VORTEX){
        if(abs(dx)<30&&abs(dy)<44&&!g->rocket&&!g->star)g->wind=tri(g->world)<0?-30:30;
        return false;
    }
    bool stomp=p->foe!=HOLE&&!pulse&&g->vy<0&&prev>=(p->foe_y+8)*Q&&y<=p->foe_y+8&&abs(dx)<=17;
    if(!stomp&&(abs(dx)>(pulse?31:16)||abs(dy)>(pulse?31:17)))return false;
    if(stomp||g->star||g->rocket){
        p->foe=CLEAR;
        if(stomp){stomp_bounce(g,x,p->foe_y+9);return true;}
        g->kills++;points(g,120);burst(g,x,y,STOMP);
    }else hit(g,x,y);
    return false;
}
static void collect_stamp(Game *g,Platform *p){
    int kind=p->item;
    int y=item_y(p,g->world)+17;
    uint32_t before=g->points;
    p->item=EMPTY;
    if(kind==RARE){g->gold++;g->spread=360;}
    g->stamps+=kind==RARE?3:1;
    points(g,kind==RARE?150:kind==COIN_DROP?75:30);
    g->book.album|=1u<<g->zone;
    Burst *b=burst(g,p->x,y,COIN);
    b->item=kind;
    b->reward=g->points-before;
    b->attracted=kind==LETTER&&(g->magnet||g->rainbow);
}
static void pickup(Game *g,Platform *p,int x,int y,int prev){
    int kind=p->item;
    int dx=abs(distance_x(x,item_x(p,g->world)));
    bool attract=(g->magnet||g->rainbow)&&kind==LETTER;
    if(kind==STORM&&dx<=16&&g->vy<0&&prev>=(p->y+27)*Q&&y<=p->y+27){
        p->item=EMPTY;stomp_bounce(g,x,p->y+27);return;
    }
    bool intro=kind==LETTER&&g->route>=0&&g->route<5;
    int reach=attract?(g->rainbow?91:59):(intro?21:15);
    if(dx>reach||abs(y-(item_y(p,g->world)+5))>(attract?36:17))return;
    if(kind==LETTER||kind==RARE||kind==COIN_DROP){
        collect_stamp(g,p);return;
    }
    // Keep an unusable boost on its ledge instead of signalling a false pickup.
    if((kind==CHUTE&&g->chute)||(kind==BUBBLE&&g->shield)||
       (kind==WINGS&&(g->rotor||g->rocket))||
       ((kind==ROTOR||kind==ROCKET)&&(g->rocket||(g->goal&&g->goal-y<290))))return;
    p->item=EMPTY;
    if(kind==STORM){
        if(g->star||g->rocket){g->kills++;points(g,120);burst(g,x,y,STOMP);}
        else hit(g,x,y);
        return;
    }
    if(kind==BUBBLE)protect(g);
    if(kind==WINGS){g->wings=g->flying=28;g->vy=90;}
    if(kind==ROCKET){g->rocket=240;g->rotor=g->flying=g->wings=0;g->vy=112;}
    if(kind==ROTOR){g->flying=g->wings=0;g->rotor=112;g->vy=46;}
    if(kind==BOOTS)g->boots=3;
    if(kind==SLOW)g->slow=SLOW_TICKS;
    if(kind==STAR)g->star=300;
    if(kind==CHUTE)g->chute=1;
    burst(g,x,y+14,kind==ROCKET?LAUNCH:POWER)->item=kind;
}
static void land_on(Game *g,Platform *p,int x){
    // Only the winning campaign contact gets the remaining ordinary stamp.
    if(g->route>=0&&p->item==LETTER)collect_stamp(g,p);
    g->y=p->y*Q;
    g->fall_save=g->landing_slow=0;
    int offset=distance_x(x,p->x);
    g->edge=abs(offset)>=p->w/2-2?(offset<0?-1:1):0;
    if(p->type==SHELL){
        p->active=false;
        stomp_bounce(g,x,p->y);
        g->stamps+=g->stomp_chain;
        g->book.album|=1u<<g->zone;
        burst(g,x,p->y+18,COIN);g->sound=STOMP;
        return;
    }
    g->jumps++;
    if(p->type==DOCK){
        if(g->boss.hp){g->vy=96;g->sound=BOING;return;}
        g->vy=0;finish(g,true);return;
    }
    g->vy=p->type==SPRING?126:p->type==PLANT?130:96;
    if(p->type==BREEZE)g->flying=13;
    if(p->type==TRAMP){g->vy=118;g->flying=gravity(g)==2?21:37;}
    if(p->type==ICE)g->ice=42;
    // Reserve the spent ledge for its recoil. Only the winning contact consumes it.
    if(p->type==CRACK){
        p->timer=CRACK_DELAY;
        p->item=EMPTY;p->foe=CLEAR;
    }
    if(g->zone==6&&g->boss.hp&&g->boss.phase>=80&&g->boss.phase<104)
        for(int i=0;i<boss_count(g);i++)
            if(abs(distance_x(p->x,boss_lane(g,i)))<=boss_width(g))g->ice=38;
    if(p->type==BELT)g->vx=p->phase%2?74:-74;
    if(p->type==LEVER)g->vy=96+clamp(abs(distance_x(x,p->x))*2,0,39);
    if(p->type==CHARGE&&++p->charge==3){p->charge=0;g->vy=130;g->flying=32;}
    if(p->type==LINK){
        for(int i=0;i<SLOTS;i++){
            Platform *q=g->pads+i;
            if(q->active&&q->type==LINK&&q!=p&&q->y==p->y){
                q->active=false;burst(g,q->x,q->y,CRUMBLE);
            }
        }
        p->active=false;
    }
    if(p->type==FADE||p->type==FUSE){
        if(p->id>0)p->timer=-100;else p->active=false;
        burst(g,p->x,p->y,CRUMBLE);}
    if(g->boots&&g->vy<124&&!g->flying&&(!g->goal||g->goal-p->y>300)){
        g->boots--;g->vy=124;g->boot_fx=18;
    }
    g->lastpad=p->id;g->recoil=14;
    burst(g,x,p->y,g->vy>96||g->flying?BOING:HOP);
    if(g->vy>115||g->flying)g->impact=7;
    precision(g,p,x);
    if(p->type==PORTAL){
        for(int i=0;i<SLOTS;i++){
            Platform *out=g->pads+i;
            if(!out->active||out->timer<0||out->id!=2-p->id||out->type==DOCK)continue;
            g->x=out->x*Q;g->y=out->y*Q;g->portal=25;g->vx=0;
            burst(g,out->x,out->y,WARP);p->active=false;break;
        }
    }
}
bool flipped(const Game *g,const Platform *p){
    return p->type==FLIP&&(g->world+p->phase)%140>=100;
}
// The volley is committed at lock-on, even if health crosses half mid-warning.
int boss_count(const Game *g){
    static const int easy[]={1,2,1,1,1,1,1,1,2,1,1,2};
    static const int hard[]={2,3,2,2,1,2,2,2,3,2,2,3};
    return (g->boss.locked?hard:easy)[g->zone];
}
int boss_width(const Game *g){
    static const int radii[]={15,11,18,24,17,16,15,21,11,17,14,13};
    return radii[g->zone]+(g->zone==4&&g->boss.locked?6:0);
}
int boss_lane(const Game *g,int i){
    int total=boss_count(g);
    int gap=total==3?80:g->zone==10?90:120;
    return wrap(g->boss.aim+i*gap);
}
static Strike attack_at(const Game *g,int i,int t){
    const Boss *b=&g->boss;
    Strike s={boss_lane(g,i),boss_width(g),50,320};
    switch(g->zone){
        case 1: s.top=62+t*10;s.bottom=s.top+42;break;  // petals
        case 2: s.top=clamp(290-t*22,85,300);break;     // tentacles
        case 3: s.radius=12+clamp(t*2,0,14);s.top=133;break;
        case 4: s.top=62+t*11;s.bottom=s.top+36;break;
        case 6: s.top=105;break;
        case 7: s.x=wrap(s.x+(b->round%2?-1:1)*t*2);break;
        case 8: s.top=58+t*10;s.bottom=s.top+40;
                s.x=wrap(s.x+(i%2?-1:1)*tri(t*4)/2);break;
        case 9: s.top=clamp(285-t*10,112,290);s.bottom=s.top+72;break;
        case 10: s.radius=12+t/3;break;
        case 11: s.radius=12+t/4;break;
        default:break;
    }
    return s;
}
Strike strike(const Game *g,int i){
    return attack_at(g,i,clamp(g->boss.phase-80,0,23));
}
// Bound the entire volley relative to its lock point before wrapping the edges.
// Endpoints suffice for monotone sweeps. The bat arc turns at step 16.
Strike forecast(const Game *g,int i){
    int base=boss_lane(g,i),lo=240,hi=-240,top=400,bottom=0;
    const int phases[]={0,23,16};
    for(int k=0;k<(g->zone==8?3:2);k++){
        Strike a=attack_at(g,i,phases[k]);
        int d=distance_x(a.x,base);
        if(d-a.radius<lo)lo=d-a.radius;
        if(d+a.radius>hi)hi=d+a.radius;
        if(a.top<top)top=a.top;
        if(a.bottom>bottom)bottom=a.bottom;
    }
    return (Strike){wrap(base+(lo+hi)/2),(hi-lo+1)/2,top,bottom};
}
static void guard_tick(Game *g,int x,int y,bool tick){
    Boss *b=&g->boss;
    if(tick){
        b->age++;
        if(g->zone==10&&b->phase>32&&b->phase<66&&b->age%2==0)b->age++;
    }
    b->phase=b->age%144;b->round=b->age/144;
    int p=b->phase;
    b->x=120+tri(b->age/(g->zone==4?1:2))*3;
    b->y=g->camera+182+tri(b->age+23)/5;
    if(g->zone==5&&b->round%2)b->x=W-b->x;
    if(tick&&p==32){
        b->aim=x;b->locked=b->second;g->sound=WARNING;g->cues|=CUE(WARNING);
        if(g->zone==2||g->zone==6){
            int closest=150;
            for(int j=0;j<SLOTS;j++){
                const Platform *a=g->pads+j;
                if(!a->active||a->id<=0||a->type==DOCK)continue;
                int dy=a->y-y;
                if(dy>=0&&dy<closest&&abs(distance_x(a->x,x))<74){closest=dy;b->aim=a->x;}
            }
        }
    }
    b->weak=p>=106&&p<136;
    if(p>=32&&p<104&&g->zone==11&&!g->star&&!g->rocket)
        g->wind+=clamp(distance_x(b->aim,x),-7,7);
    if(g->zone==4&&p>=80&&p<104){
        b->x=b->aim;
        b->y=g->camera+263-strike(g,0).top-18;
    }
    if(p<80||p>=(g->zone==0||g->zone==5?92:104))return;
    int v=263+g->camera-y-14;
    for(int j=0;j<boss_count(g);j++){
        Strike s=strike(g,j);
        if(abs(distance_x(x,s.x))>s.radius||v<s.top||v>s.bottom)continue;
        if(!g->invuln&&!g->rocket&&!g->star&&!g->shield&&!g->frenzy){
            if(g->zone==6)g->ice=38;
            if(g->zone==7)g->wind=b->round%2?-70:70;
        }
        hit(g,x,y);break;
    }
}
static bool vulnerable(int kind){return kind==JELLY||kind==IMP||kind==BIRD;}
bool aimed(const Game *g){
    // Fast crossings evade attacks. Slow down under a guard to release a plane.
    return g->loaded&&abs(distance_x(g->x/Q,g->boss.x))<=ARENA_AIM&&
           g->boss.y>=g->y/Q+18&&abs(g->vx)<=40;
}
static void fire(Game *g,int x,int y){
    int best=180,dx=0;
    if(g->boss.hp){
        dx=distance_x(g->boss.x,x);
        // A full-width floor makes a wider firing cone win unattended duels.
        if(arena(g)?!aimed(g):(abs(dx)>78||g->boss.y<y+18))return;
        best=g->boss.y-y;
    }else{
        for(int i=0;i<SLOTS;i++){
            Platform *p=g->pads+i;
            if(!p->active||p->timer<0||(!vulnerable(p->foe)&&p->item!=STORM))continue;
            int d=distance_x(p->foe?p->foe_x:item_x(p,g->world),x);
            int h=(p->foe?p->foe_y:p->y+18)-y;
            if(h<42||h>=best)continue;
            // A narrow cone leaves room to go around a target and stomp it.
            if(abs(d)>(g->spread||g->frenzy?40:clamp(h/5,12,26)))continue;
            best=h;dx=d;
        }
        if(best==180)return;
    }
    int fan=g->spread||g->frenzy?1:0;
    for(int j=-fan;j<=fan;j++)for(int i=0;i<PLANES;i++){
        if(g->planes[i].life)continue;
        g->planes[i]=(Plane){x,y+19,clamp(dx*10/clamp(best-19,10,180),-5,5)+j*3,22,!j&&g->charge?2:fan};
        g->shots++;break;
    }
    if(arena(g))g->loaded=0;
    if(g->charge)g->charge--;
    g->reload=g->frenzy?16:g->chain>=3?30:43;
    if(!g->sound)g->sound=THROW;
}
static void combat(Game *g,int x,int y,bool tick){
    Boss *b=&g->boss;
    if(!b->max&&g->route%5==4&&g->high>=g->goal-980-g->zone*28){
        b->hp=b->max=7+g->zone/2;
        g->sound=WARNING;
    }
    if(b->hp)guard_tick(g,x,y,tick);
    if(!g->reload&&(g->high>900||b->hp||g->spread||g->frenzy))fire(g,x,y);
    for(int i=0;i<PLANES;i++){
        Plane *a=g->planes+i;
        if(!a->life)continue;
        a->life--;a->y+=10;a->x=wrap(a->x+a->vx);
        if(b->hp&&abs(distance_x(a->x,b->x))<=22&&abs(a->y-b->y)<=16){
            a->life=0;b->flash=7;
            b->hp=clamp(b->hp-(b->weak?2:1),0,b->max);
            if(!b->second&&b->hp*2<=b->max){
                b->second=1;g->impact=6;
            }
            if(!b->hp){
                b->defeated=32;g->cleared++;
                if(arena(g))g->round_wait=55;
                g->impact=10;burst(g,b->x,b->y,BREAKER);g->kills++;g->plane_kills++;
                points(g,500);protect(g);g->stamps+=3;
            }else g->sound=IMPACT;
            continue;
        }
        for(int k=0;k<SLOTS;k++){
            Platform *p=g->pads+k;
            if(!p->active||p->timer<0)continue;
            if(vulnerable(p->foe)&&abs(a->y-p->foe_y)<=14&&abs(distance_x(a->x,p->foe_x))<=15)p->foe=CLEAR;
            else if(p->item==STORM&&abs(a->y-p->y-18)<=14&&abs(distance_x(a->x,item_x(p,g->world)))<=15)p->item=EMPTY;
            else continue;
            if(a->power==2)a->power=1;else a->life=0;
            g->plane_kills++;g->kills++;points(g,100);burst(g,a->x,a->y,STOMP);break;
        }
    }
}
static void flight(Game *g,int axis){
    g->clock=(g->clock+1)%1000000;
    if(g->mode&&g->elapsed<9999999)g->elapsed++;
    if(g->round_wait&&!--g->round_wait){
        if(g->mode==DUEL||g->cleared==ZONES){finish(g,true);return;}
        next_guard(g,g->cleared);
    }
    if(g->mode==PARTY&&g->elapsed%360==1){
        switch(g->elapsed/360%5){
            case 0:g->spread=360;g->magnet=MAGNET_TICKS;break;
            case 1:g->boots=3;break;
            case 2:g->star=300;break;
            case 3:g->rainbow=240;break;
            case 4:g->frenzy=300;break;
        }
        g->sound=POWER;
    }
    bool tick=!g->slow||g->clock%2==0;
    if(tick)g->world=(g->world+1)%960000;
    for(int i=0;i<EFFECTS;i++)if(g->burst[i].life)g->burst[i].life--;
    int *timers[]={&g->shield_fx,&g->heart_fx,&g->recoil,&g->wings,&g->magnet,&g->perfect,&g->invuln,&g->star,
        &g->ice,&g->portal,&g->milestone,&g->slow,&g->record_flash,&g->reload,&g->spread,&g->boss.flash,&g->boss.defeated,
        &g->impact,&g->stomp_time,&g->frenzy,&g->rainbow,&g->bonus_time,&g->boot_fx};
    for(unsigned i=0;i<sizeof timers/sizeof(*timers);i++)if(*timers[i])(*timers[i])--;
    if(!g->stomp_time)g->stomp_chain=0;
    if(arena(g)){
        // Cock one plane by easing off or reversing. Hysteresis ignores tilt noise.
        if(g->aim_dir&&axis*g->aim_dir<30){g->loaded=1;g->aim_dir=0;}
        if(abs(axis)>=45)g->aim_dir=axis>0?1:-1;
    }
    if(axis)g->face=axis>0?1:-1;
    int speed=axis*52/100,acc=g->ice?2:(!axis||speed*g->vx<0)?16:9;
    g->vx+=clamp(speed-g->vx,-acc,acc);
    if((g->zone==6||g->zone==7)&&g->high>300&&g->high%810<236)g->wind=tri(g->world/2)>0?7:-7;
    if(g->goal&&g->goal-g->high<250)g->wind=0;
    g->x=(g->x+g->vx+g->wind+W*Q)%(W*Q);g->wind=0;
    int prev=g->y;
    if(g->goal&&g->goal-prev/Q<290){g->rocket=g->rotor=0;}
    if(g->rocket){g->vy=112;g->rocket--;}
    else if(g->rotor){g->vy=46;g->rotor--;}
    else if(g->flying){g->vy=90;g->flying--;}
    else g->vy=clamp(g->vy-gravity(g),-139,150);
    if(g->chute==1&&g->vy<0&&prev/Q<g->camera+56){
        g->chute=92;g->sound=GLIDE;
    }
    if(g->chute>1){
        if(g->vy< -15)g->vy=-15;
        if(--g->chute==1)g->chute=0;
    }
    // One short recovery window per jump, only below the last visible landing.
    if(!g->chute&&g->vy<0&&prev/Q<g->camera-9&&!g->fall_save){
        g->fall_save=1;g->landing_slow=12;
    }
    if(g->landing_slow){
        g->landing_slow--;
        if(g->vy< -52)g->vy=-52;
    }
    g->y+=g->vy;
    int x=g->x/Q,y=g->y/Q;
    combat(g,x,y,tick);
    if(g->lives<=0){finish(g,false);return;}
    Platform *land=NULL;
    int high=-100000,grace=g->grace;
    if(grace)g->grace--;
    for(int i=0;i<SLOTS;i++){
        Platform *p=&g->pads[i];
        if(!p->active)continue;
        if(p->type==CRACK&&p->timer>0){
            if(!--p->timer){
                p->active=false;
                burst(g,p->x,p->y,CRUMBLE);
            }
            continue;
        }
        int old=p->y;
        if(p->type==DRIFT)p->x=wrap(p->base+tri(g->world+p->phase)/2);
        if(p->type==LIFT)p->y=p->base_y+tri(g->world+p->phase)/3;
        int dx=abs(distance_x(x,p->x));
        if(p->timer<0){
            if(tick&&++p->timer==0)p->type=MOSS;
            else continue;
        }
        if(p->type==FUSE){
            if(!p->timer&&abs(p->y-y)<91)p->timer=162;
            if(p->timer&&tick&&!--p->timer){if(p->id>0)p->timer=-55;else p->active=false;burst(g,p->x,p->y,CRUMBLE);continue;}
        }
        if(p->type==POLAR&&dx<60&&abs(y-p->y)<43&&!g->rocket){
            int pull=clamp(distance_x(p->x,x),-10,10);
            g->wind=p->phase%2?pull:-pull;
        }
        if(flipped(g,p))continue;
        if(p->type==WIND&&dx<62&&abs(y-p->y)<50)g->wind=p->phase%2?13:-13;
        if(p->foe&&foe(g,p,x,y,prev,tick))land=NULL;
        if(p->item)pickup(g,p,x,y,prev);
        if(!g->lives){finish(g,false);return;}
        if(g->vy>=0)continue;
        bool crossed=prev>=old*Q&&g->y<=p->y*Q;
        bool late=grace&&p->id==g->grace_id&&abs(p->y-g->grace_y)<=2&&p->y-y<=18;
        if(!crossed&&!late)continue;
        if(dx>p->w/2+6){
            if(crossed&&dx<=p->w/2+13&&p->type!=DOCK){
                g->grace=2;g->grace_id=p->id;g->grace_y=p->y;
            }
            continue;
        }
        if(g->mode==CENTER&&p->id!=0&&p->type!=SHELL&&dx>CENTER_RADIUS)continue;
        if(p->y>high){land=p;high=p->y;}
    }
    if(land&&g->vy<0){
        if(g->chute>1)g->chute=0;
        g->grace=0;land_on(g,land,x);
        if(g->page!=PLAY)return;
    }
    y=g->y/Q;
    if(y>g->high){
        points(g,y-g->high);
        if(g->route<0&&y/1000>g->high/1000){g->milestone=90;g->sound=CHIME;}
        if(g->route<0&&g->old_best&&g->high<=(int)g->old_best&&y>(int)g->old_best)g->record_flash=72;
        g->high=y;
    }
    int goal_camera=g->high-131;
    if(g->rocket||g->flying||g->rotor)goal_camera+=28;
    if(g->boss.hp)goal_camera+=30;
    if(g->goal&&goal_camera>g->goal-55)goal_camera=g->goal-55;
    if(goal_camera>g->camera){
        int gap=goal_camera-g->camera;
        g->camera+=gap>34?gap-24:(gap+3)/4;
    }
    if(arena(g))return;
    if(g->mode==LAVA){
        g->lava+=12+clamp(g->elapsed/540,0,15);
        if(g->lava<(g->camera-48)*Q)g->lava=(g->camera-48)*Q;
        if(g->y<=g->lava){finish(g,false);return;}
    }
    if(g->route<0&&g->high>=99999999){g->high=99999999;finish(g,false);return;}
    if(g->route<0)g->zone=g->high/1000%ZONES;
    else if(g->camera>g->goal-55)g->camera=g->goal-55;
    if(y<g->camera-68){finish(g,false);return;}
    if(g->mode==SPRINT&&g->elapsed>=SPRINT_TICKS-180&&g->elapsed%60==0)g->cues|=CUE(TICK);
    if(g->mode==SPRINT&&g->elapsed>=SPRINT_TICKS){
        finish(g,g->high>=SPRINT_GOAL);return;
    }
    for(int i=0;i<SLOTS;i++)if(g->pads[i].y<g->camera-65)g->pads[i].active=false;
    generate(g);
}
void game_tick(Game *g,int key,const Tilt *t){
    g->ticks=(g->ticks+1)%360000;
    if(g->age<60000)g->age++;
    g->sound=NONE;g->cues=0;
    g->ready=t&&t->ready;
    int press=key!=g->key?key:0;
    g->key=key;
    if(!key||press)g->held=0;
    else if(g->held<36000)g->held++;
    if(key!=g->pagekey)g->pagekey=0;
    if(g->page==PLAY){
        if(!g->manual&&!g->ready){
            g->manual=true;g->dropped=true;page(g,PAUSE);return;
        }
        if(press==OK){page(g,PAUSE);g->sound=NAV;return;}
        int axis=key==UP?-100:key==DOWN?100:0;
        if(axis)g->used_keys=true;
        else if(!g->manual&&g->ready){
            axis=clamp(t->axis*100/(3200-700*g->save.sensitivity),-100,100);
            if(axis)g->used_tilt=true;
        }
        flight(g,axis);return;
    }
    if(g->pagekey)return;
    if((g->page==WON||g->page==LOST)&&g->age<18)return;
    if(!press&&g->held>=25&&g->held%8==1&&(key==UP||key==DOWN))press=key;
    if(!press)return;
    if(g->page==OPTIONS&&g->editing){
        if(press==OK){
            g->editing=0;
            if(g->choice!=OPT_PREVIEW)g->changes++;
            g->sound=NAV;
        }else if(g->choice==OPT_PREVIEW){
            g->preview=1+(g->preview-1+(press==DOWN?1:TRACKS-2))%(TRACKS-1);
        }else{
            int channel=g->choice-OPT_MASTER;
            int old=volume(&g->book,channel),new_level=clamp(old+(press==UP?1:-1),0,10);
            if(old!=new_level){
                set_volume(&g->book,channel,new_level);
                if(channel!=MUSIC_VOL)g->sound=TICK;
            }
        }
        return;
    }
    g->sound=NAV;
    int count=g->page==HOME?6:g->page==OPTIONS?OPT_BACK+1:g->page==CLUB?6:
        g->page==CHALLENGES?MODES:g->page==PRACTICE?ZONES+1:g->page==SELECT?g->save.unlocked+2:
        g->page==GUIDE?GUIDE_PAGES:g->page==LOST&&!g->mode?2:g->page==WARDROBE?STYLES+1:
        g->page==ALBUM?ZONES:g->page==RANK?TOP:g->page==AWARDS?STYLES-1:3;
    if(tilt_hint(g))count++;
    if(press!=OK){
        g->choice=(g->choice+count+(press==UP?-1:1))%count;
        return;
    }
    int c=g->choice;
    switch(g->page){
    case HOME:
        if(c==0)page(g,SELECT),g->choice=g->save.unlocked;
        if(c==1)start_game(g,-1);
        if(c==2)page(g,GUIDE);
        if(c==3)page(g,OPTIONS);
        if(c==4)page(g,CLUB);
        if(c==5){g->save.english^=1;g->changes++;}
        break;
    case CHALLENGES:
        if(c==MODES-1){page(g,CLUB);g->choice=4;}
        else if(c+1==DUEL)page(g,PRACTICE);
        else challenge(g,c+1,0);
        break;
    case PRACTICE:
        if(c==ZONES){page(g,CHALLENGES);g->choice=DUEL-1;}
        else challenge(g,DUEL,c);
        break;
    case CLUB:
        if(c==4){page(g,CHALLENGES);g->choice=rush_open(g)?0:1;break;}
        if(c==5){page(g,HOME);g->choice=4;break;}
        page(g,((enum Page[]){WARDROBE,ALBUM,RANK,AWARDS})[c]);
        g->slot=0;
        if(c==0)g->choice=g->book.style[0];
        break;
    case WARDROBE:
        if(c==STYLES){page(g,CLUB);break;}
        if(unlocked(g,c)){
            g->book.style[g->slot]=c;g->changes++;
            if(++g->slot>=PARTS)page(g,CLUB);
            else g->choice=g->book.style[g->slot];
        }
        break;
    case ALBUM:case RANK:case AWARDS:{
        int index=g->page-ALBUM+1;page(g,CLUB);g->choice=index;break;
    }
    case SELECT:
        if(c>g->save.unlocked)page(g,HOME);
        else start_game(g,c);
        break;
    case GUIDE:page(g,HOME);g->choice=2;break;
    case OPTIONS:
        if(c==OPT_BACK){
            if(g->tilt_settings){
                g->tilt_settings=false;page(g,LOST);g->age=18;
            }else{page(g,HOME);g->choice=3;}
            break;
        }
        if(c>=OPT_MASTER){
            g->editing=1;
            if(!g->preview)g->preview=TITLE;
            if(c==OPT_PREVIEW)g->sound=NONE;
            break;
        }
        if(c<=1)g->tilt_losses=0;
        if(c==0)g->save.tilt^=1;
        if(c==1)g->save.sensitivity=(g->save.sensitivity+1)%3;
        if(c==2)g->save.music^=1;
        if(c==3){g->save.sound^=1;if(g->save.sound)g->sound=TICK;}
        g->changes++;break;
    case PAUSE:
        if(!c){page(g,PLAY);g->dropped=false;}
        if(c==1){record(g);retry(g);}
        if(c==2){record(g);page(g,HOME);}
        break;
    case LOST:
        if(tilt_hint(g)&&c==count-1){
            g->tilt_settings=true;page(g,OPTIONS);g->choice=1;
        }else if(!c)retry(g);
        else if(g->mode&&c==1){page(g,CHALLENGES);g->choice=g->mode-1;}
        else page(g,HOME);
        break;
    case WON:
        if(g->mode){
            if(!c)retry(g);
            else if(c==1){page(g,CHALLENGES);g->choice=g->mode-1;}
            else page(g,HOME);
            break;
        }
        if(!c)start_game(g,g->route+1<ROUTES?g->route+1:-1);
        if(c==1)retry(g);
        if(c==2)page(g,HOME);
        break;
    default:break;
    }
}
