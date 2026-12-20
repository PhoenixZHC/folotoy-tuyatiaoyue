#include "game.h"
#include <string.h>

// 16 kHz mono. The sequencer, echoes and mixer run entirely on the audio task.
typedef struct {const uint8_t *notes;int length,lead,groove;} Score;
typedef struct {const int16_t *pcm;int length;} Clip;
enum { KICK=TICK+1,SNARE,HAT };
#include "score.inc"
_Static_assert(sizeof score/sizeof *score==TRACKS,"music library");
_Static_assert(TICK<32,"event bitmask");

Mix mix_for(const Game *g,bool dim){
    Mix m={TITLE,volume(&g->book,MAIN_VOL),g->save.music?volume(&g->book,MUSIC_VOL):0,
           g->save.sound?volume(&g->book,SFX_VOL):0};
    if(g->page==OPTIONS&&g->editing&&g->choice==OPT_PREVIEW)m.track=g->preview;
    if(g->page==PLAY||g->page==PAUSE){
        m.track=g->boss.hp?GUARD+g->boss.second:DAWN+g->zone;
        if(g->page==PAUSE)m.bgm=(m.bgm+2)/3;
    }
    if(g->page==WON||g->page==LOST)m.bgm=m.bgm*2/3;
    if(dim)m.master=0;
    return m;
}
static inline int read_clip(Voice *v){
    if(!v->id)return 0;
    const Clip *c=clips+v->id;
    int n=c->pcm[v->pos++];
    if(v->pos==c->length)v->id=0;
    return n;
}
static void sequence(Synth *s,const Score *song){
    int k=s->step;
    const uint8_t *p=song->notes+6*k;
    const int level[]={19,14,8,5,5};
    const int decay[]={10,9,18,3,4};
    for(int j=0;j<5;j++){
        if(!p[j])continue;
        s->rate[j]=pitch[p[j]];
        s->age[j]=0;
        s->gain[j]=(level[j]+(j==0&&!(k%4)?3:0))*4096;
        s->decay[j]=decay[j]+(j==0&&song->lead==3?-4:0);
    }
    if(p[5]&1)s->kit[0]=(Voice){KICK,0};
    if(p[5]&6)s->kit[1]=(Voice){(p[5]&2)?SNARE:HAT,0};
    s->span=song->length;
    if(song->groove==2)s->span+=((k&1)?-1:1)*song->length/7;
    s->step=(k+1)%128;
}
static inline int backing(Synth *s){
    const Score *song=score+s->track;
    if(!s->tick)sequence(s,song);
    int sum=0;
    for(int j=0;j<5;j++){
        if(s->gain[j]<=0)continue;
        int env=s->gain[j]>>8;
        if(s->age[j]<128)env=env*s->age[j]++/128;
        if(s->span-s->tick<100&&song->notes[s->step*6+j])env=env*(s->span-s->tick)/100;
        s->phase[j]+=s->rate[j];
        const int8_t *wave=tones[j==0?song->lead:j==1?6:j==2?7:8];
        sum+=wave[s->phase[j]>>24]*env/16;
        s->gain[j]-=s->decay[j];
    }
    if(++s->tick==s->span)s->tick=0;
    int delay=s->echo[s->echo_at];
    s->echo[s->echo_at]=(sum+delay)/4;
    if(++s->echo_at==4800)s->echo_at=0;
    return sum+delay+read_clip(&s->kit[0])+read_clip(&s->kit[1]);
}
static int priority(int id){
    switch(id){
        case NONE:return 0;
        case SUCCESS:case FALL:return 6;
        case HIT:case WARNING:case POP:case BREAKER:return 5;
        case ARMOR:case POWER:case LAUNCH:case CHIME:case WARP:return 4;
        case NAV:case TICK:case STOMP:case IMPACT:return 3;
        case HOP:case THROW:return 1;
        default:return 2;
    }
}
static void trigger(Synth *s,int id){
    int slot=0;
    for(int j=0;j<3;j++){
        Voice *a=s->effect+j,*b=s->effect+slot;
        if(a->id==id&&a->pos<640)return;
        if(priority(a->id)<priority(b->id)||(priority(a->id)==priority(b->id)&&a->pos>b->pos))slot=j;
    }
    Voice *v=s->effect+slot;
    if(priority(v->id)>priority(id))return;
    if(v->id)s->fx_tail+=clips[v->id].pcm[v->pos];
    *v=(Voice){id,0};
}
static inline int slide(int n,int target){
    return n+(n<target)-(n>target);
}
void music(Synth *s,Mix m,unsigned cues,int16_t *out,int count){
    // Perceptual steps. Full scale never changes the board codec gain.
    static const int gain[]={0,10,18,30,46,66,92,124,162,206,256};
    if(s->track!=m.track){
        s->tail=s->last;s->fade=256;
        s->step=s->tick=s->echo_at=0;s->track=m.track;
        memset(s->gain,0,sizeof s->gain);
        memset(s->echo,0,sizeof s->echo);
        memset(s->kit,0,sizeof s->kit);
    }
    if(cues&CUE(ARMOR))cues&=~CUE(POWER);
    if(cues&CUE(STOMP))cues&=~CUE(COIN);
    if(m.fx&&m.master){
        for(int j=1;j<=TICK;j++)if(cues&CUE(j))trigger(s,j);
    }
    for(int i=0;i<count;i++){
        s->master=slide(s->master,gain[m.master]);
        s->bgm=slide(s->bgm,gain[m.bgm]);
        s->fx=slide(s->fx,gain[m.fx]);
        int bed=s->track&&s->master&&s->bgm?backing(s):0;
        if(s->fade){
            bed=(bed*(256-s->fade)+s->tail*s->fade)/256;
            s->fade--;
        }
        s->last=bed;
        int f=s->fx_tail,duck=0;
        if(f)s->fx_tail=f*30/32;
        for(int j=0;j<3;j++){
            Voice *v=s->effect+j;
            if(!v->id)continue;
            int amount=priority(v->id)>=5?128:32;
            if(amount>duck)duck=amount;
            f+=read_clip(v);
        }
        if(!s->fx||!s->master){
            duck=0;
            if(f||s->effect[0].id||s->effect[1].id||s->effect[2].id){
                memset(s->effect,0,sizeof s->effect);s->fx_tail=0;
            }
        }
        if(++s->release==12)s->release=0;
        if(s->duck<duck||!s->release)s->duck=slide(s->duck,duck);
        // +6.02 dB on music only. Keep alerts above the backing by ducking it.
        int n=bed*s->bgm/128*(256-s->duck)/256+f*s->fx/256;
        // Compress only the peaks of stacked transients before the master fader.
        if(n>8000)n=8000+(n-8000)/6;
        if(n< -8000)n=-8000+(n+8000)/6;
        n=n*s->master*5/512;
        out[i]=n>31000?31000:n< -31000?-31000:n;
    }
}
