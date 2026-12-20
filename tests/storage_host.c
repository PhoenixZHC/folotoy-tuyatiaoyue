// Exercise the shipping persistence and read-only gauge functions at the driver boundary.
#include "game.h"
#include <assert.h>
#include <string.h>
#include <stdio.h>
#include <setjmp.h>
typedef int esp_err_t;
enum { ESP_OK=0, NVS_READWRITE=1, BSP_I2C_CW2017_ADDR=0x63 };
static Game game;
static Save legacy;
static Book album;
static Profile current,staged;
static int fail,store,commits,logs;
static bool have_store;
static char hex[569];
static unsigned esp_random(void){return 17;}
static int nvs_flash_init(void){return fail==1;}
static int nvs_open(const char *name,int access,int *handle){
    assert(!strcmp(name,"cloudpost")&&access==NVS_READWRITE);*handle=9;return 0;
}
static int nvs_get_blob(int h,const char *name,void *out,size_t *len){
    assert(h==9);
    if(!strcmp(name,"profile")){
        assert(*len==sizeof current);memcpy(out,&current,*len);
        if(fail==4)(*len)--;
    }else if(!strcmp(name,"save")){
        assert(*len==sizeof legacy);memcpy(out,&legacy,*len);
    }else{
        assert(!strcmp(name,"book")&&*len==sizeof album);memcpy(out,&album,*len);
    }
    return 0;
}
static int nvs_set_blob(int h,const char *name,const void *in,size_t len){
    assert(h==9&&!strcmp(name,"profile")&&len==sizeof staged);
    memcpy(&staged,in,len);return fail==2;
}
static int nvs_commit(int h){
    if(fail==3)return 1;
    current=staged;commits++;return 0;
}
static void message(unsigned offset,const char *line){
    assert(offset==logs*96u&&strlen(line)==(logs==2?184:192));
    memcpy(hex+2*offset,line,strlen(line));logs++;
}
#define ESP_LOGI(tag,format,offset,line) message(offset,line)
typedef void *i2c_master_bus_handle_t;
typedef void *i2c_master_dev_handle_t;
typedef struct {int device_address,scl_speed_hz;} i2c_device_config_t;
static int battery,reads;
static jmp_buf done;
static void *bsp_i2c_bus(void){return &reads;}
static int i2c_master_probe(void *bus,int addr,int timeout){assert(addr==0x63);return fail==5;}
static int i2c_master_bus_add_device(void *bus,i2c_device_config_t *cfg,void **dev){
    assert(cfg->device_address==0x63&&cfg->scl_speed_hz==100000);*dev=&reads;return 0;
}
static int i2c_master_transmit_receive(void *dev,uint8_t *reg,int n,uint8_t *data,int len,int ms){
    assert(dev==&reads&&n==1&&*reg==2&&len==10);
    unsigned char input[]={0x30,0,15,0,0,0,0,0,0,0x80};
    memcpy(data,input,10);
    switch(reads++){
        case 0:break;
        case 1:data[9]=0;break;
        case 2:data[6]=0xf0;break;
        case 3:data[2]=101;break;
        case 4:data[0]=0x10;break;
        case 5:return 1;
        case 6:data[2]=100;break;
        default:assert(0);
    }
    return 0;
}
static void vTaskDelete(void *task){longjmp(done,1);}
#define pdMS_TO_TICKS(x) (x)
static void vTaskDelay(int ms){
    assert(ms==30000&&battery==(reads==1?15:reads==7?100:-1));
    if(reads==7)longjmp(done,1);
}
#include "functions.inc"
int main(void){
    game_init(&game,NULL,4);
    legacy=game.save;legacy.stars[0]=3;legacy.unlocked=1;legacy.english=255;legacy.chain_best=65535;
    album=game.book;album.total=72;
    load_game();
    assert(!game.store_error&&game.save.unlocked==1&&game.book.total==72);
    assert(!game.save.english&&!game.save.chain_best);
    game.save.english=1;game.records.duel[4]=567;game.book.total=74;
    persist();assert(!game.store_error&&logs==3&&commits==1);
    for(int i=0;i<284;i++){
        unsigned v;assert(sscanf(hex+2*i,"%2x",&v)==1&&v==((unsigned char*)&current)[i]);
    }
    for(fail=2;fail<=3;fail++){
        game.book.total=99;persist();assert(game.store_error&&logs==3&&commits==1);
        load_game();assert(game.book.total==74&&game.records.duel[4]==567&&game.save.english==1);
    }
    load_game();assert(game.book.total==72);
    fail=0;current.records.rush=10000000;load_game();assert(game.book.total==72);
    fail=1;load_game();assert(game.store_error&&!game.save.unlocked);
    puts("PASS legacy save and book, profile hex, truncation, invalid fields, NVS init, write and commit failures");
    fail=5;battery=-1;
    if(!setjmp(done))fuel(NULL);
    assert(!reads&&battery==-1);
    fail=0;
    if(!setjmp(done))fuel(NULL);
    assert(reads==7&&battery==100);
    puts("PASS CW2017 absent, low, unconfigured, asleep, invalid SOC, invalid voltage, read error and recovery");
    return 0;
}
