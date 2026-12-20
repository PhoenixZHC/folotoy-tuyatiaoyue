#define main campaign_main
#include "flight.c"
#undef main
static unsigned state=1337;
static int jitter(int max){
    state=state*1664525u+1013904223u;
    return (int)((state>>8)%(2*max+1))-max;
}
static void ladder(void){
    const int mv[]={3000,55,274,620};
    Keys k={0};
    for(int i=0;i<500;i++){
        for(int target=0;target<4;target++){
            int previous=k.key;
            for(int j=0;j<3;j++)assert(keys_sample(&k,mv[(target+2)%4])==previous);
            for(int j=0;j<6;j++)keys_sample(&k,mv[target]+jitter(52));
            assert(k.key==target);
            for(int j=0;j<250;j++)assert(keys_sample(&k,j==32?-1:mv[target]+jitter(52))==target);
        }
    }
    puts("PASS ADC 2000 holds, noisy edges, brief read errors and direct reversal");
}
static void flight_with_tilt(void){
    for(int sens=0;sens<3;sens++)for(int r=0;r<ROUTES;r++){
        Tilt t={0};Game g;game_init(&g,NULL,87);
        for(int i=0;i<40;i++)tilt_sample(&t,0,400+jitter(65),-8130);
        game_tick(&g,0,&t);assert(t.ready);
        g.save.sensitivity=sens;
        start_game(&g,r);assert(!g.manual);
        for(int i=0;i<10000&&g.page==PLAY;i++){
            int d=pilot(&g);
            int target=d==UP?-1:d==DOWN?1:0;
            tilt_age(&t,17);
            tilt_sample(&t,jitter(160),400-target*3600+jitter(55),-7500);
            game_tick(&g,0,&t);
            assert(t.ready&&!g.manual);
        }
        printf("Motion route=%d sensitivity=%d peak=%d jumps=%d stars=%d\n",r+1,sens,g.high,g.jumps,g.award);
        assert(g.page==WON&&g.y==g.goal*Q);
        if(r%5==4)assert(g.boss.max&&!g.boss.hp&&g.plane_kills);
    }
}
int main(void){
    ladder();flight_with_tilt();
    Tilt t={0};
    for(int n=0;n<1000;n++){
        for(int i=0;i<23;i++)tilt_sample(&t,0,jitter(73),-7990);
        assert(t.ready&&!t.axis);tilt_age(&t,400);
        assert(t.ready);tilt_age(&t,1);assert(!t.ready);
    }
    puts("PASS 1000 calibration / timeout / recovery cycles");
    return 0;
}
