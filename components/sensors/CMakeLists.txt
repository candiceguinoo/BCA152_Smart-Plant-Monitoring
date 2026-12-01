idf_component_register(SRCS "src/sensor_hal.c" "src/adc_soil.c"
                       INCLUDE_DIRS "include"
                       PRIV_REQUIRES esp_timer esp_adc)