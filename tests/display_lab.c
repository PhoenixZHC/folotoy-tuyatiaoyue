// Used in an isolated build after the normal display and audio initialization.
static const unsigned char keys[]={
#include "steer.inc"
};
enum { N_FRAMES=360 };
static int durations[N_FRAMES];
start_game(&game,0);
Mix mix=mix_for(&game,false);
xQueueOverwrite(mixer,&mix);
int bytes=0;
int64_t due=esp_timer_get_time();
for(int i=0;i<N_FRAMES;i++){
    while(esp_timer_get_time()<due)vTaskDelay(1);
    for(int t=0;t<2;t++){
        game_tick(&game,keys[i*2+t],NULL);
        unsigned cues=game.cues|(game.sound?CUE(game.sound):0);
        if(cues)xQueueSend(effects,&cues,0);
    }
    int64_t begin=esp_timer_get_time();
    bytes+=draw();
    durations[i]=esp_timer_get_time()-begin;
    due+=33333;
}
mix=(Mix){0};xQueueOverwrite(mixer,&mix);
for(int i=0;i<N_FRAMES;i+=10){
    char batch[128];
    int at=0;
    for(int j=0;j<10;j++)at+=snprintf(batch+at,sizeof batch-at," %d",durations[i+j]);
    ESP_LOGI(TAG,"samples%s",batch);
}
ESP_LOGI(TAG,"BENCH bytes=%d high=%d minheap=%u dma=%u",bytes,game.high,
         (unsigned)esp_get_minimum_free_heap_size(),(unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_DMA));
while(1)vTaskDelay(1000);
