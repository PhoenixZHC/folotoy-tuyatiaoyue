// Offline render and assertions use the same sequencer as the board.
#include "game.h"
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <string.h>
#include <stdint.h>
static Synth synth;
static int16_t buffer[16000];
static void tap(Game *g,int k){
    game_tick(g,k,NULL);game_tick(g,0,NULL);
}
static int64_t power(const int16_t *buf,int n){
    int64_t p=0;
    for(int i=0;i<n;i++)p+=(int)buf[i]*buf[i];
    return p;
}
static void settings(void){
    Game g;game_init(&g,NULL,12);
    Mix m=mix_for(&g,false);
    assert(m.track==TITLE&&m.master==8&&m.bgm==7&&m.fx==8);
    assert(!mix_for(&g,true).master);
    g.book.mix_tag=0xa5;g.book.master=0xce;g.book.channels=0xff;
    assert(volume(&g.book,MAIN_VOL)==8);
    for(int i=0;i<3;i++)tap(&g,UP);
    tap(&g,OK);assert(g.page==OPTIONS);
    for(int i=0;i<OPT_MASTER;i++)tap(&g,DOWN);
    for(int ch=0;ch<3;ch++){
        int changed=g.changes;
        tap(&g,OK);
        for(int i=0;i<15;i++)tap(&g,DOWN);
        assert(g.editing&&!volume(&g.book,ch)&&changed==g.changes);
        for(int i=0;i<15;i++)tap(&g,UP);
        assert(volume(&g.book,ch)==10);
        for(int i=0;i<ch;i++)tap(&g,DOWN);
        tap(&g,OK);
        assert(!g.editing&&g.changes==changed+1);
        tap(&g,DOWN);
    }
    assert(g.choice==OPT_PREVIEW);
    tap(&g,OK);
    for(int i=1;i<TRACKS;i++){
        assert(mix_for(&g,false).track==i);
        tap(&g,DOWN);
    }
    assert(g.preview==TITLE);
    tap(&g,UP);assert(g.preview==FINALE);
    tap(&g,OK);assert(mix_for(&g,false).track==TITLE);
    tap(&g,DOWN);tap(&g,OK);
    assert(g.page==HOME);
    for(int i=0;i<ZONES;i++){
        start_game(&g,i*5);m=mix_for(&g,false);
        assert(m.track==DAWN+i&&m.master==10&&m.bgm==9&&m.fx==8);
        tap(&g,OK);assert(mix_for(&g,false).bgm==3);
    }
    challenge(&g,DUEL,0);assert(mix_for(&g,false).track==GUARD);
    g.boss.second=1;assert(mix_for(&g,false).track==FINALE);
    puts("PASS settings, default and invalid legacy bytes, independent levels, save, preview and scene selection");
}
static void levels(void){
    for(int ch=0;ch<3;ch++){
        int64_t last=-1;
        for(int n=0;n<=10;n++){
            Mix m={TITLE,10,10,0};
            if(ch==MAIN_VOL)m.master=n;
            if(ch==MUSIC_VOL)m.bgm=n;
            if(ch==SFX_VOL){m.fx=n;m.bgm=0;}
            synth=(Synth){0};music(&synth,m,CUE(SUCCESS),buffer,16000);
            int64_t p=power(buffer,16000);
            assert((!p)==(!n)&&p>last);last=p;
        }
    }
    Mix full={FINALE,10,10,10};
    synth=(Synth){0};music(&synth,full,CUE(SUCCESS),buffer,500);
    music(&synth,(Mix){TITLE,10,0,0},0,buffer,500);
    assert(!power(buffer+256,244));
    music(&synth,(Mix){TITLE,10,0,10},0,buffer,500);
    assert(!power(buffer,500));
    synth=(Synth){0};music(&synth,full,CUE(COIN)|CUE(HOP)|CUE(THROW),buffer,250);
    music(&synth,full,CUE(WARNING)|CUE(POWER),buffer,250);
    int warning=0;
    for(int j=0;j<3;j++)warning+=synth.effect[j].id==WARNING;
    assert(warning==1&&synth.duck==128);
    int peak=0;
    for(unsigned k=0;k<5000;k++){
        music(&synth,full,CUE(1+k%TICK)|CUE(1+7*k%TICK)|CUE(1+13*k%TICK),buffer,240);
        for(int i=0;i<240;i++)if(abs(buffer[i])>peak)peak=abs(buffer[i]);
    }
    assert(peak<30000);
    printf("PASS all 33 fader positions, mute, voice priority and ducking, stress peak %d / 32767\n",peak);
}
static void render_clip(const char *name,int id){
    char path[100];snprintf(path,sizeof path,".work/soundtrack/%s%02d.pcm",name,id);
    FILE *file=fopen(path,"wb");assert(file);
    synth=(Synth){0};
    bool song=*name=='t';
    Mix m={song?id:0,8,7,8};
    int n=0,peak=0;
    int64_t sum=0;
    // Stop at the first full 128-step loop or after the complete effect.
    while(1){
        int count=song?(synth.span?synth.span:1):240;
        if(song&&synth.tick)count-=synth.tick;
        if(song&&!synth.tick)count=1;
        assert(count>0&&count<=16000);
        music(&synth,m,n||song?0:CUE(id),buffer,count);
        assert(fwrite(buffer,2,count,file)==(size_t)count);
        sum+=power(buffer,count);n+=count;
        for(int i=0;i<count;i++)if(abs(buffer[i])>peak)peak=abs(buffer[i]);
        if(song?!synth.step&&!synth.tick:
             !synth.effect[0].id&&!synth.effect[1].id&&!synth.effect[2].id)break;
        assert(n<900000);
    }
    assert(sum>0&&peak>200&&peak<(song?16000:8000));
    assert(!fclose(file));
    printf("%s %02d samples %d peak %d power %lld\n",name,id,n,peak,(long long)sum);
}
int main(void){
    settings();levels();
    for(int i=1;i<TRACKS;i++)render_clip("track",i);
    for(int i=1;i<=TICK;i++)render_clip("fx",i);
    puts("PASS 15 complete loops and 29 sound effects");
}
