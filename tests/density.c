// Enumerate generated main ledges before any pickup. Use the actual generator.
#include "game.c"
#include <assert.h>
#include <stdio.h>
int main(void){
    puts("route,pads,letters,powers,empty,longestWithoutLetter,maxGapY,first1000");
    for(int r=0;r<ROUTES;r++){
        Game g;
        game_init(&g,NULL,43);
        start_game(&g,r);
        int letters=0,powers=0,empty=0,gap=0,last=0,run=0,longest=0,early=0;
        for(int id=1; ;id++){
            if(id>g.generated){
                g.camera+=160;
                for(int j=0;j<SLOTS;j++)if(g.pads[j].y<g.camera-80)g.pads[j].active=false;
                generate(&g);
            }
            Platform *p=NULL;
            for(int j=0;j<SLOTS;j++)if(g.pads[j].active&&g.pads[j].id==id)p=g.pads+j;
            assert(p);
            if(p->type==DOCK){
                assert(p->y==target(r)&&letters+empty+powers==id-1);
                if(!getenv("BASELINE")){
                    assert(!empty&&longest<=2);
                    if(!r)assert(letters==47&&powers==8&&early==16&&gap<=111);
                }
                printf("%d,%d,%d,%d,%d,%d,%d,%d\n",r+1,id-1,letters,powers,empty,longest,gap,early);
                break;
            }
            if(p->item==LETTER){
                letters++;early+=p->y<=1000;
                if(p->y-last>gap)gap=p->y-last;
                last=p->y;run=0;
            }else{
                if(p->item)powers++;else empty++;
                if(++run>longest)longest=run;
            }
        }
    }
}
