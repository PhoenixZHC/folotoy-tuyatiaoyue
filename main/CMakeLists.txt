idf_component_register(SRCS "main.c" "game.c" "render.c" "sound.c" "control.c"
 INCLUDE_DIRS "." REQUIRES board nvs_flash esp_timer esp_adc esp_system)
