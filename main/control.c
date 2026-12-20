#include "game.h"

// One ADC resistor ladder, 4 ms per sample. Never interpret an ADC failure as UP.
int keys_sample(Keys *k,int mv){
    int raw=mv<0||mv>=1900?RELEASED:mv<150?UP:mv<447?DOWN:OK;
    if(raw==k->key){ k->count=0; return raw; }
    if(k->candidate!=raw){ k->candidate=raw; k->count=0; }
    int required=raw==RELEASED?5:k->key?6:4;
    if(++k->count>=required){ k->key=raw; k->count=0; }
    return k->key;
}
void tilt_age(Tilt *t,int ms){
    if(t->age<=400) t->age+=ms;
    if(t->age>400) *t=(Tilt){0};
}
void tilt_sample(Tilt *t,int x,int y,int z){
    int64_t a=(int64_t)x*x+(int64_t)y*y+(int64_t)z*z;
    if(a<6400LL*6400||a>10100LL*10100){
        if(!t->ready)t->n=0;
        return;
    }
    t->age=0;
    if(!t->ready){
        if(!t->n){ t->lo=t->hi=y; t->sum=0; }
        if(y<t->lo)t->lo=y;
        if(y>t->hi)t->hi=y;
        if(t->hi-t->lo>650){ t->n=0; return; }
        t->sum+=y;
        if(++t->n>=20){
            t->center=(t->sum-t->hi-t->lo)/18;
            t->ready=true;
        }
        return;
    }
    int d=t->center-y;
    d=d>350?d-350:d< -350?d+350:0;
    t->axis=(t->axis*2+d)/3;
}
