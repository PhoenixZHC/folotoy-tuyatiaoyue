#include "game.h"
#include <string.h>
#include "bsp_display.h"
#include "bsp_audio.h"
#include "bsp_motion.h"
#include "bsp_pins.h"
#include "bsp_i2c.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_adc/adc_cali_scheme.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_ops.h"
#include "esp_timer.h"
#include "esp_random.h"
#include "esp_log.h"
#include <stdlib.h>
#include "esp_heap_caps.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/queue.h"
#include "nvs_flash.h"
#include "nvs.h"

static const char *TAG="POST";
static Game game;
static DMA_ATTR uint16_t pixels[2][ROWS*W];
static SemaphoreHandle_t sent;
static QueueHandle_t directions,orientation,effects,mixer;
static adc_oneshot_unit_handle_t adc;
static adc_cali_handle_t calibration;
static nvs_handle_t store;
static bool have_store;
static bool busy;
static int slot;
static Synth synth;
static volatile bool recalibrate;
static volatile bool audio_fault;
static volatile int battery=-1;

static bool finished(esp_lcd_panel_io_handle_t io,esp_lcd_panel_io_event_data_t *ev,void *ctx){
    BaseType_t wake=pdFALSE;
    xSemaphoreGiveFromISR(sent,&wake);
    return wake==pdTRUE;
}
static bool drain(void){
    if(busy&&xSemaphoreTake(sent,pdMS_TO_TICKS(350))!=pdTRUE){
        ESP_LOGW(TAG,"LCD DMA late, retaining its buffer");return false;
    }
    busy=false;return true;
}
// Allocate history in strips so it can span separate heap regions. It is never
// a DMA source. Without enough RAM, fall back to streaming whole strips.
// The current buffer is exclusively owned by the CPU until submitted below.
static int draw(void){
    typedef uint32_t Pair __attribute__((may_alias));
    static Pair *history[H/ROWS];
    static bool initialized;
    if(!initialized){
        initialized=true;
        for(int n=0;n<H/ROWS;n++){
            history[n]=malloc(ROWS*W*sizeof(uint16_t));
            if(history[n])continue;
            while(n){--n;free(history[n]);history[n]=NULL;}
            break;
        }
    }
    static bool first=true;
    if(!drain())return -1;
    int bytes=0;
    for(int top=0;top<H;top+=ROWS){
        uint16_t *buf=pixels[slot];
        render(&game,top,buf);
        int left=0,right=W;
        Pair *prev=history[top/ROWS];
        if(prev&&!first){
            // A four-pixel margin is the smallest copy unit. As the span
            // widens, skip interior pixels that will be sent anyway.
            int lo=W/2,hi=0;
            for(int j=0;j<ROWS&&(lo||hi<W/2);j++){
                Pair *a=(Pair*)buf+j*W/2,*b=prev+j*W/2;
                for(int k=0;k<lo;k+=2){
                    if(a[k]!=b[k]||a[k+1]!=b[k+1]){lo=k;break;}
                }
                if(lo==W/2)continue;
                for(int k=W/2;k>hi;k-=2){
                    if(a[k-1]!=b[k-1]||a[k-2]!=b[k-2]){hi=k;break;}
                }
            }
            left=lo*2;right=hi*2;
            if(left>=right)continue;
        }
        int width=right-left;
        for(int j=0;j<ROWS;j++){
            int start=(j*W+left)/2;
            Pair *src=(Pair*)buf+start,*dst=(Pair*)buf+j*width/2;
            Pair *old=prev?prev+start:NULL;
            for(int i=0;i<width/2;i+=2){
                Pair a=src[i],b=src[i+1];
                if(old){old[i]=a;old[i+1]=b;}
                dst[i]=((a&0x00ff00ffu)<<8)|((a>>8)&0x00ff00ffu);
                dst[i+1]=((b&0x00ff00ffu)<<8)|((b>>8)&0x00ff00ffu);
            }
        }
        if(!drain()||esp_lcd_panel_draw_bitmap(bsp_display_panel(),left,top,right,top+ROWS,buf)!=ESP_OK){
            first=true;return -1;
        }
        busy=true;slot^=1;bytes+=width*ROWS*2;
    }
    if(!drain()){first=true;return -1;}
    first=false;
    return bytes;
}
static void adc_start(void){
    adc_oneshot_unit_init_cfg_t unit={.unit_id=BSP_BTN_ADC_UNIT};
    adc_oneshot_chan_cfg_t ch={.atten=ADC_ATTEN_DB_12,.bitwidth=ADC_BITWIDTH_DEFAULT};
    adc_cali_curve_fitting_config_t cfg={.unit_id=BSP_BTN_ADC_UNIT,.chan=BSP_BTN_ADC_CHANNEL,
        .atten=ADC_ATTEN_DB_12,.bitwidth=ADC_BITWIDTH_DEFAULT};
    ESP_ERROR_CHECK(adc_oneshot_new_unit(&unit,&adc));
    ESP_ERROR_CHECK(adc_oneshot_config_channel(adc,BSP_BTN_ADC_CHANNEL,&ch));
    ESP_ERROR_CHECK(adc_cali_create_scheme_curve_fitting(&cfg,&calibration));
}
static void buttons(void *arg){
    Keys k={0};int old=0;
    TickType_t t=xTaskGetTickCount();
    while(1){
        int sum=0,raw,mv=-1;
        for(int i=0;i<3;i++){
            if(adc_oneshot_read(adc,BSP_BTN_ADC_CHANNEL,&raw)!=ESP_OK){sum=-1;break;}
            sum+=raw;
        }
        if(sum>=0&&adc_cali_raw_to_voltage(calibration,sum/3,&mv)!=ESP_OK)mv=-1;
        int key=keys_sample(&k,mv);
        if(key!=old&&xQueueSend(directions,&key,0)==pdTRUE)old=key;
        xTaskDelayUntil(&t,pdMS_TO_TICKS(4));
    }
}
static void motion(void *arg){
    Tilt t={0};
    esp_err_t err=bsp_motion_init(BSP_MOTION_ACCEL);
    ESP_LOGI(TAG,"motion %s",esp_err_to_name(err));
    int64_t last=esp_timer_get_time(),good=last;
    unsigned delay=250;
    while(1){
        while(err!=ESP_OK){
            vTaskDelay(pdMS_TO_TICKS(delay));
            if(delay<8000)delay*=2;
            if(bsp_motion_deinit()==ESP_OK)err=bsp_motion_init(BSP_MOTION_ACCEL);
            if(err==ESP_OK){
                ESP_LOGI(TAG,"motion recovered");
                t=(Tilt){0};good=last=esp_timer_get_time();
            }
        }
        if(recalibrate){t=(Tilt){0};recalibrate=false;}
        bsp_motion_sample_t s;
        err=bsp_motion_read(&s);
        int64_t now=esp_timer_get_time();
        tilt_age(&t,(now-last)/1000);last=now;
        if(err==ESP_OK){tilt_sample(&t,s.accel[0],s.accel[1],s.accel[2]);good=now;delay=250;}
        else if(now-good<1500000)err=ESP_OK;
        xQueueOverwrite(orientation,&t);
        vTaskDelay(pdMS_TO_TICKS(12));
    }
}
// Read an already configured CW2017. Never write a cell profile or power mode.
static void fuel(void *arg){
    i2c_master_bus_handle_t bus=bsp_i2c_bus();
    i2c_master_dev_handle_t dev=NULL;
    i2c_device_config_t cfg={.device_address=BSP_I2C_CW2017_ADDR,.scl_speed_hz=100000};
    if(!bus||i2c_master_probe(bus,cfg.device_address,60)!=ESP_OK||
       i2c_master_bus_add_device(bus,&cfg,&dev)!=ESP_OK){vTaskDelete(NULL);return;}
    while(1){
        uint8_t reg=2,data[10];
        int soc=-1;
        if(i2c_master_transmit_receive(dev,&reg,1,data,sizeof data,70)==ESP_OK){
            int mv=(data[0]*256+data[1])*5/16;
            if(mv>=2500&&mv<=4500&&data[2]<=100&&(data[9]&0x80)&&!(data[6]&0xf0))soc=data[2];
        }
        battery=soc;
        vTaskDelay(pdMS_TO_TICKS(30000));
    }
}
static void audio(void *arg){
    Mix mix={0};int16_t samples[240];
    while(1){
        unsigned event=0,next;
        xQueueReceive(mixer,&mix,0);
        while(xQueueReceive(effects,&next,0))event|=next;
        music(&synth,mix,event,samples,240);
        if(bsp_audio_write(samples,sizeof samples)!=ESP_OK){audio_fault=true;break;}
        vTaskDelay(1);
    }
    vTaskDelete(NULL);
}
static void load_game(void){
    Save saved={0};size_t n=sizeof saved;
    have_store=nvs_flash_init()==ESP_OK&&nvs_open("cloudpost",NVS_READWRITE,&store)==ESP_OK;
    if(have_store){
        Profile p;size_t len=sizeof p;
        if(nvs_get_blob(store,"profile",&p,&len)==ESP_OK&&len==sizeof p&&valid_profile(&p)){
            game_init(&game,&p.save,esp_random());game.book=p.book;game.records=p.records;
            return;
        }
        esp_err_t e=nvs_get_blob(store,"save",&saved,&n);
        if(e!=ESP_OK||n!=sizeof saved||!valid_save(&saved))memset(&saved,0,sizeof saved);
    }
    game_init(&game,&saved,esp_random());
    if(have_store){
        Book b={0};n=sizeof b;
        if(nvs_get_blob(store,"book",&b,&n)==ESP_OK&&n==sizeof b&&valid_book(&b))game.book=b;
    }
    game.store_error=!have_store;
}
static void persist(void){
    // One NVS blob keeps unlocks, the stamp book and the challenge results together.
    Profile p={PROFILE_ID,game.save,game.book,game.records};
    game.store_error=!have_store||!valid_profile(&p)||
        nvs_set_blob(store,"profile",&p,sizeof p)!=ESP_OK||nvs_commit(store)!=ESP_OK;
    if(game.store_error)return;
    // Portable copy for the offline player, independent of the emulator snapshot.
    const uint8_t *bytes=(const uint8_t*)&p;
    static const char digits[]="0123456789abcdef";
    for(unsigned off=0;off<sizeof p;off+=96){
        char line[193];int n=0;
        for(unsigned i=off;i<off+96&&i<sizeof p;i++){
            line[n++]=digits[bytes[i]>>4];line[n++]=digits[bytes[i]&15];
        }
        line[n]=0;ESP_LOGI(TAG,"profile %u %s",off,line);
    }
}
void app_main(void){
    load_game();
    ESP_ERROR_CHECK(bsp_display_init());
    sent=xSemaphoreCreateBinary();
    directions=xQueueCreate(12,sizeof(int));orientation=xQueueCreate(1,sizeof(Tilt));
    effects=xQueueCreate(8,sizeof(unsigned));mixer=xQueueCreate(1,sizeof(Mix));
    if(!sent||!directions||!orientation||!effects||!mixer)abort();
    const esp_lcd_panel_io_callbacks_t cb={.on_color_trans_done=finished};
    ESP_ERROR_CHECK(esp_lcd_panel_io_register_event_callbacks(bsp_display_io(),&cb,NULL));
    adc_start();
    if(xTaskCreate(buttons,"buttons",3072,NULL,5,NULL)!=pdPASS)abort();
    if(bsp_audio_init()==ESP_OK&&bsp_audio_set_format(16000,16,1)==ESP_OK){
        bsp_audio_set_volume(55);
        if(xTaskCreate(audio,"music",4096,NULL,4,NULL)!=pdPASS)audio_fault=true;
    }else audio_fault=true;
    if(bsp_i2c_init()==ESP_OK)xTaskCreate(fuel,"fuel",3072,NULL,2,NULL);
    if(xTaskCreate(motion,"tilt",4096,NULL,3,NULL)!=pdPASS)ESP_LOGW(TAG,"keys only");
    while(draw()<0)vTaskDelay(pdMS_TO_TICKS(100));
    bsp_display_backlight(75);
    ESP_LOGI(TAG,"boot heap=%u dma=%u",esp_get_free_heap_size(),
          (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_DMA));
    ESP_LOGI(TAG,"tilt preference=%d sensitivity=%d",game.save.tilt,game.save.sensitivity);
    int key=0,changes=0,lastpage=-1,lastchoice=-1,idle=0;
    Tilt t={0};
    int64_t due=esp_timer_get_time(),last=due,read_at=due;
    int frames=0,peak=0,traffic=0,late=0;
    Mix previous={0};
    int lastedit=-1,lastpreview=-1;
    uint8_t master=0,channels=0;
    bool dim=false;
    int reported_changes=-1;
    unsigned histogram[42]={0};
    int count=0,over=0;
    while(1){
        int64_t now=esp_timer_get_time();
        if(now<due){vTaskDelay(pdMS_TO_TICKS((due-now)/1000+1));continue;}
        int steps=0;
        while(now>=due&&steps<4){
            due+=16667;steps++;
            xQueueReceive(directions,&key,0);
            bool was_ready=t.ready;
            if(xQueueReceive(orientation,&t,0))read_at=now;
            if(now-read_at>400000)t.ready=false;
            if(was_ready!=t.ready)ESP_LOGI(TAG,"tilt ready=%d",t.ready);
            if(key||game.page==PLAY)idle=0;
            else if(idle<18001)idle++;
            bool wake=dim&&key;
            if(dim&&idle==0){dim=false;bsp_display_backlight(75);}
            if(idle>=3600&&!dim){dim=true;bsp_display_backlight(12);}
            if(idle==18000)bsp_display_backlight(0);
            if(wake){game.key=key;game.pagekey=key;}
            bool pre_tilt=game.save.tilt;
            game_tick(&game,key,&t);
            if(!pre_tilt&&game.save.tilt){
                recalibrate=true;t=(Tilt){0};
            }
            Mix mix=mix_for(&game,dim);
            if(memcmp(&previous,&mix,sizeof mix)){
                xQueueOverwrite(mixer,&mix);previous=mix;
                ESP_LOGI(TAG,"mix track=%u master=%u bgm=%u fx=%u",mix.track,mix.master,mix.bgm,mix.fx);
            }
            unsigned cues=game.cues|(game.sound?CUE(game.sound):0);
            if(cues&&mix.fx&&mix.master)xQueueSend(effects,&cues,0);
            if(changes!=game.changes){persist();changes=game.changes;}
        }
        if(now>=due){late++;due=now+16667;}
        game.audio_error=audio_fault;
        game.battery=battery;
        bool changed=lastpage!=(int)game.page||lastchoice!=game.choice||reported_changes!=changes;
        changed|=lastedit!=game.editing||lastpreview!=game.preview||
            master!=game.book.master||channels!=game.book.channels;
        master=game.book.master;channels=game.book.channels;
        lastedit=game.editing;lastpreview=game.preview;
        reported_changes=changes;
        if(changed){
            lastpage=game.page;lastchoice=game.choice;
            ESP_LOGI(TAG,"ui=%d sel=%d route=%d height=%d stamps=%d best=%u stars=%d tilt=%d music=%d lang=%d chain=%d score=%u kills=%d total=%u skin=%d",
               lastpage,lastchoice,game.route,game.high,game.stamps,(unsigned)game.save.best,
               stars_total(&game.save),game.ready,game.save.music,game.save.english,game.save.chain_best,(unsigned)game.points,game.kills,(unsigned)game.book.total,game.book.style[0]);
        }
        if(changed||game.ticks%2<steps){
            if(changed||(game.page==PLAY)||(game.page==WON&&game.age<100)||(!dim&&(game.page==HOME||game.page==WARDROBE)&&game.ticks%4<steps)||
               (game.page==OPTIONS&&game.ticks%30<steps)){
                int64_t begin=esp_timer_get_time();
                int sent_bytes=draw();
                if(sent_bytes<0){
                    // Do not advance gameplay while the panel is unavailable.
                    if(game.page==PLAY){game.page=PAUSE;game.choice=0;game.pagekey=key;game.age=0;}
                    previous=(Mix){0};xQueueOverwrite(mixer,&previous);
                    do{
                        vTaskDelay(pdMS_TO_TICKS(100));sent_bytes=draw();
                    }while(sent_bytes<0);
                    due=esp_timer_get_time()+16667;
                    lastpage=-1;
                    continue;
                }
                traffic+=sent_bytes;frames++;
                int us=esp_timer_get_time()-begin;
                if(us>peak)peak=us;
                if(game.page==PLAY){
                    int bucket=(us+999)/1000;
                    histogram[bucket>41?41:bucket]++;
                    if(us>33333)over++;
                    if(++count==120){
                        int sum=0,p99=0;
                        while(p99<41&&sum+(int)histogram[p99]<119)sum+=histogram[p99++];
                        ESP_LOGI(TAG,"play120 p99_ms_bucket=%d over=%d",p99,over);
                        count=over=0;memset(histogram,0,sizeof histogram);
                    }
                }
            }
        }
        if(now-last>=2000000){
            ESP_LOGI(TAG,"frames=%d span_ms=%d peak_us=%d bytes=%d lag=%d x=%d h=%d stack=%u",
              frames,(int)((now-last)/1000),peak,traffic,late,game.x/Q,game.high,
              (unsigned)uxTaskGetStackHighWaterMark(NULL));
            last=now;peak=frames=traffic=late=0;
        }
        vTaskDelay(1);
    }
}
