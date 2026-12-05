
idf_component_register(
    SRCS
        "src/wifi_manager.c"
        "src/telegram.c"
    INCLUDE_DIRS "include"
    REQUIRES monitoring
    PRIV_REQUIRES
        esp_wifi
        esp_event
        esp_netif
        nvs_flash
        esp_timer
        lwip
        esp_http_client
        mbedtls
)
