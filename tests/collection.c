// React at ~100 ms intervals, aim off-center and never rewind or search for stamps.
#define main campaign_main
#include "flight.c"
#undef main

int main(void){
    puts("route,mark,runs,delivered,earned,noMagnetWins,noMagnetEarned,meanStamps,meanHeightAtMark,jumpsWithStamp,platformJumps,longestDryRun");
    for(int r=0;r<ROUTES;r++){
        int runs=r==0?200:32,won=0,earned=0,plain=0,plainEarned=0,sum=0,height=0;
        int withStamp=0,allJumps=0,longest=0;
        for(int i=1;i<=runs;i++){
            uint32_t rng=i;
            Game g;
            game_init(&g,NULL,i);
            start_game(&g,r);
            int key=0,offset=0,jumps=-1,first=-1;
            int last=0,dry=0,maxDry=0,paid=0,count=0;
            for(int t=0;t<15000 && g.page==PLAY;t++){
                if(jumps!=g.jumps){
                    jumps=g.jumps;
                    rng=1664525u*rng+1013904223u;
                    offset=(int)((rng>>8)%45)-22;
                }
                if(t%6==0){
                    const Platform *dest=destination(&g);
                    int dx=dest?distance_x(dest->x+offset,(g.x+g.vx*3)/Q):0;
                    key=dx>6?DOWN:dx< -6?UP:RELEASED;
                }
                int before=g.jumps;
                game_tick(&g,key,NULL);
                // Include airborne pickups up to this bounce. Exclude the delivery basket.
                if(g.page==PLAY&&g.jumps>before){
                    count++;
                    if(g.stamps>last){paid++;dry=0;}
                    else if(++dry>maxDry)maxDry=dry;
                    last=g.stamps;
                }
                if(first<0&&g.stamps>=g.mark)first=g.high;
            }
            if(g.page!=WON)continue;
            won++;sum+=g.stamps;
            withStamp+=paid;allJumps+=count;
            if(maxDry>longest)longest=maxDry;
            plain+=g.longest<3;
            assert(g.award==1+(first>=0)+(!g.hits));
            if(first>=0){
                earned++;height+=first;
                plainEarned+=g.longest<3;
            }
        }
        if(!getenv("BASELINE")&&r==0){
            assert(won>=190&&earned>=won*95/100);
            assert(plain>=20&&plainEarned>=plain*9/10);
        }
        printf("%d,%d,%d,%d,%d,%d,%d,%.1f,%.1f,%d,%d,%d\n",r+1,quota(r),runs,won,earned,plain,plainEarned,
               won?(double)sum/won:0,earned?(double)height/earned:0,withStamp,allJumps,longest);
    }
    return 0;
}
