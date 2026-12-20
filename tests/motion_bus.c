// Compiled only into build-motion. Emulate QMI8658A register reads without
// replacing the driver's identification, initialisation or sample validity logic.
#include "driver/i2c_master.h"
#include "esp_timer.h"
#include <string.h>
#include <assert.h>
static int fake;
static unsigned origin,attachments;
#define VIRTUAL ((i2c_master_dev_handle_t)&fake)
static esp_err_t test_probe(i2c_master_bus_handle_t bus,uint16_t address,int ms){
    // Fail three complete identification attempts before the bus recovers.
    static int probes;
    if(address==0x6b&&probes++<3)return ESP_ERR_NOT_FOUND;
    return address==0x6b?ESP_OK:ESP_ERR_NOT_FOUND;
}
static esp_err_t test_attach(i2c_master_bus_handle_t bus,const i2c_device_config_t *cfg,i2c_master_dev_handle_t *dev){
    assert(cfg->device_address==0x6b);
    *dev=VIRTUAL;origin=esp_timer_get_time()/1000;attachments++;return ESP_OK;
}
static esp_err_t test_remove(i2c_master_dev_handle_t handle){return ESP_OK;}
static esp_err_t test_write(i2c_master_dev_handle_t handle,const uint8_t *buf,size_t n,int ms){
    assert(n==2&&handle==VIRTUAL);
    return ESP_OK;
}
static esp_err_t test_read(i2c_master_dev_handle_t handle,const uint8_t *reg,size_t n,uint8_t *buf,size_t len,int ms){
    assert(n==1&&handle==VIRTUAL);
    unsigned elapsed=esp_timer_get_time()/1000-origin;
    if(*reg==0){*buf=5;return ESP_OK;}
    if(*reg==0x4d){*buf=0x80;return ESP_OK;}
    // Keep failing past the read timeout. A new attachment resets origin.
    if(attachments==1&&elapsed>=2350)return ESP_ERR_TIMEOUT;
    if(*reg==0x30&&len==3){
        uint32_t stamp=(elapsed/8+0xffffa0)&0xffffff;
        memcpy(buf,&stamp,3);return ESP_OK;
    }
    if(*reg==0x35&&len==6){
        int y=(elapsed>=1700&&elapsed<1930)?-2400:(elapsed>=1930&&elapsed<2140)?2400:0;
        if(attachments>1)y=0; // Keep steady for the repeated loss / settings flow.
        int16_t data[3]={0,y,-7900};
        memcpy(buf,data,len);return ESP_OK;
    }
    return ESP_ERR_INVALID_ARG;
}
#define i2c_master_probe test_probe
#define i2c_master_bus_add_device test_attach
#define i2c_master_bus_rm_device test_remove
#define i2c_master_transmit test_write
#define i2c_master_transmit_receive test_read
#include "../components/board/src/bsp_motion.c"
