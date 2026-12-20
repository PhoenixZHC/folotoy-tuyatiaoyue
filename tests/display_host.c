// Draw through the shipping strip loop. The mock DMA completes only at drain().
#include "game.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

static _Alignas(4) uint16_t panel[W*H],snapshot[W*ROWS],pixels[2][W*ROWS];
static Game game;
static int slot,offset,length,row,submissions,fail;
static bool busy;
static uint16_t *pending;
static int late;
#define ESP_OK 0
static bool drain(void){
    if(!busy)return true;
    if(late){late--;return false;}
    assert(!memcmp(pending,snapshot,length*ROWS*2));
    for(int j=0;j<ROWS;j++)for(int i=0;i<length;i++)
        panel[(row+j)*W+offset+i]=__builtin_bswap16(pending[j*length+i]);
    busy=false;return true;
}
static int esp_lcd_panel_draw_bitmap(int display,int x,int y,int end,int bottom,uint16_t *data){
    assert(display==1&&!busy&&data==pixels[slot]);
    assert(x>=0&&x<end&&end<=W&&y>=0&&bottom-y==ROWS&&bottom<=H);
    if(fail)return -1;
    submissions++;pending=data;offset=x;row=y;length=end-x;
    memcpy(snapshot,data,length*ROWS*2);
    return 0;
}
#define bsp_display_panel() 1
static int allocation,fail_at=-1;
static void *strip_alloc(size_t bytes){
    if(allocation++==fail_at)return NULL;
    return malloc(bytes);
}
#define malloc strip_alloc
#include "draw.inc"
#undef malloc
static unsigned long bytes;
static int frames;
static void check(void){
    uint16_t buf[W*ROWS];
    bytes+=draw();frames++;
    assert(!busy);
    for(int j=0;j<H;j+=ROWS){
        render(&game,j,buf);
        assert(!memcmp(panel+W*j,buf,sizeof buf));
    }
    assert(!draw()&&!busy);
}
int main(void){
    game_init(&game,NULL,11);
    if(getenv("NO_HISTORY")){
        fail_at=H/ROWS-2;
        uint16_t expected[W*ROWS];
        for(int i=0;i<3;i++){
            if(i==1)start_game(&game,0);
            assert(draw()==W*H*2&&!busy);
            for(int y=0;y<H;y+=ROWS){
                render(&game,y,expected);
                assert(!memcmp(panel+W*y,expected,sizeof expected));
            }
        }
        assert(allocation==fail_at+1);
        puts("PASS partial history allocation failure, full-width fallback frames match");
        return 0;
    }
    check();
    const unsigned char steer[]={
#include "steer.inc"
    };
    for(int r=-1;r<60;r+=5){
        start_game(&game,r);
        for(int t=0;t<180;t++){
            game_tick(&game,(t/11)%3,NULL);
            if(t%7==0||t%7==4)check();
        }
    }
    start_game(&game,0);
    for(unsigned i=0;i<sizeof steer;i++){
        game_tick(&game,steer[i],NULL);
        if(i%2)check();
        if(i==310){
            game_tick(&game,OK,NULL);check();assert(game.page==PAUSE);
            for(int k=0;k<40;k++)game_tick(&game,0,NULL);
            check();game_tick(&game,OK,NULL);check();
        }
    }
    assert(game.high>900);
    start_game(&game,1);check();
    game.page=HOME;fail=1;
    int last=slot;
    assert(draw()==-1);
    assert(!busy&&slot==last);
    fail=0;check();
    game.page=CLUB;late=2;
    assert(draw()==-1&&busy);
    int active=slot;
    assert(draw()==-1&&busy&&active==slot);
    check();
    puts("PASS failed submission, two late DMA waits, ownership retained, full frame recovered");
    printf("PASS full vs dirty %d frames / %d delayed DMA sends / %lu bytes, no overwrite, skip, reverse, pause, restart, submission error trapped\n",frames,submissions,bytes);
}
