idf_component_register(
 SRCS "esp_codec_dev.c" "codec_dev_mirror.c" "esp_codec_dev_vol.c" "esp_codec_dev_if.c"
      "audio_codec_sw_vol.c" "platform/audio_codec_gpio.c" "platform/audio_codec_ctrl_i2c.c"
      "platform/audio_codec_data_i2s.c" "platform/audio_codec_ctrl_spi.c" "platform/esp_codec_dev_os.c"
      "device/common/codec_ref_mgr.c" "device/es8311/es8311.c"
 INCLUDE_DIRS "include" "interface" "device/include"
 PRIV_INCLUDE_DIRS "device/priv_include"
 PRIV_REQUIRES freertos esp_ringbuf esp_hw_support esp_driver_gpio esp_driver_i2c esp_driver_i2s esp_driver_spi esp_adc)
target_compile_definitions(${COMPONENT_LIB} PUBLIC CONFIG_CODEC_ES8311_SUPPORT=1)
