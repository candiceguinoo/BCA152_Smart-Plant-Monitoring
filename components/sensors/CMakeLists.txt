idf_component_register(SRCS "src/sensor_hal.c" "src/adc_soil.c" "src/dht11.c"
                       INCLUDE_DIRS "include"
                       REQUIRES monitoring
                       PRIV_REQUIRES esp_timer esp_adc esp_driver_gpio)