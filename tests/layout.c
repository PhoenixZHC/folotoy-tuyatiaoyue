#include <stdio.h>
#include <stddef.h>
#include "game.h"
#define entry(t,f) printf("\"%s\":%zu,",#f,offsetof(t,f))
int main(void){
    printf("{");
    entry(Game,page);entry(Game,route);entry(Game,ticks);entry(Game,choice);
    entry(Game,x);entry(Game,y);entry(Game,vx);entry(Game,vy);entry(Game,flying);
    entry(Game,high);entry(Game,pads);entry(Game,clock);entry(Game,age);
    entry(Game,jumps);entry(Game,mark);entry(Game,stamps);entry(Game,ready);entry(Game,manual);
    entry(Game,dropped);entry(Game,award);entry(Game,goal);entry(Game,hits);
    entry(Game,tilt_losses);entry(Game,tilt_settings);entry(Save,sensitivity);
    entry(Game,slow);entry(Game,boots);entry(Game,chute);entry(Game,star);entry(Game,portal);entry(Game,ice);entry(Game,zone);entry(Game,rocket);entry(Game,rotor);entry(Game,world);entry(Game,points);entry(Game,kills);entry(Game,lives);entry(Game,shield);entry(Game,key);
    entry(Game,stomps);entry(Game,stomp_chain);entry(Game,frenzy);entry(Game,rainbow);
    entry(Game,bonus_time);entry(Game,spread);entry(Game,charge);
    printf("\"shell\":%d,",SHELL);
    entry(Game,records);entry(Game,loaded);entry(Game,mode);entry(Game,elapsed);entry(Game,cleared);entry(Game,round_wait);entry(Game,lava);
    entry(Game,boss.x);entry(Game,boss.second);entry(Game,boss.weak);entry(Game,boss.round);entry(Game,boss.locked);
    entry(Game,boss);entry(Game,shots);entry(Game,plane_kills);
    printf("\"bossMax\":%zu,\"phase\":%zu,",offsetof(Game,boss.max),offsetof(Game,boss.phase));
    printf("\"aim\":%zu,",offsetof(Game,boss.aim));
    entry(Game,chain);entry(Game,longest);entry(Game,magnet);entry(Game,perfect);
    printf("\"p\":{");
    entry(Platform,x);entry(Platform,y);entry(Platform,type);entry(Platform,item);
    entry(Platform,id);entry(Platform,timer);entry(Platform,foe);entry(Platform,foe_x);entry(Platform,foe_y);entry(Platform,phase);entry(Platform,active);
    printf("\"size\":%zu},\"slots\":%d}",sizeof(Platform),SLOTS);
}
