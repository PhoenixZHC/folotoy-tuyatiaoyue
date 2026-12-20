#define main campaign_main
#include "flight.c"
#undef main
int main(void){
    Game a;
    game_init(&a,NULL,1);
    start_game(&a,0);
    for(int i=0;i<720;i++){
        int k=pilot(&a);
        printf("%d,",k);
        game_tick(&a,k,NULL);
    }
    assert(a.page==PLAY&&a.high>900);
    return 0;
}
