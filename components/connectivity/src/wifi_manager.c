#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <sys/time.h>
#include "esp_event.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_sntp.h"
#include "esp_timer.h"
#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "nvs_flash.h"
#include "retry.h"
#include "wifi_manager.h"

#define RECONNECT_BASE_MS  1000
#define RECONNECT_MAX_MS   30000
#define NTP_SERVER         "pool.ntp.org"
#define LOCAL_TZ           "PHT-8"          /* Philippines, UTC+8 */

static const char *TAG = "wifi";

static EventGroupHandle_t s_events;
static esp_timer_handle_t s_retry_timer;
static int  s_attempt;
static bool s_sntp_started;

static void retry_timer_cb(void *arg)
{
    (void)arg;
    esp_err_t err = esp_wifi_connect();
    if (err != ESP_OK) {
        ESP_LOGW(TAG, "reconnect call failed: %s", esp_err_to_name(err));
    }
}

static void time_sync_cb(struct timeval *tv)
{
    (void)tv;
    xEventGroupSetBits(s_events, WIFI_TIME_SYNCED_BIT);
    ESP_LOGI(TAG, "time synchronised");
}

static void start_sntp(void)
{
    if (s_sntp_started) {
        return;
    }
    s_sntp_started = true;
    esp_sntp_setoperatingmode(ESP_SNTP_OPMODE_POLL);
    esp_sntp_setservername(0, NTP_SERVER);
    sntp_set_time_sync_notification_cb(time_sync_cb);
    esp_sntp_init();
}

static void event_handler(void *arg, esp_event_base_t base, int32_t id, void *data)
{
    (void)arg;

    if (base == WIFI_EVENT && id == WIFI_EVENT_STA_START) {
        esp_wifi_connect();
    } else if (base == WIFI_EVENT && id == WIFI_EVENT_STA_DISCONNECTED) {
        const wifi_event_sta_disconnected_t *d = (const wifi_event_sta_disconnected_t *)data;
        xEventGroupClearBits(s_events, WIFI_CONNECTED_BIT);

        int delay_ms = retry_backoff_ms(s_attempt, RECONNECT_BASE_MS, RECONNECT_MAX_MS);
        s_attempt++;
        ESP_LOGW(TAG, "disconnected (reason %d), retry %d in %d ms", (int)d->reason, s_attempt, delay_ms);
        if (!esp_timer_is_active(s_retry_timer)) {
            esp_timer_start_once(s_retry_timer, (uint64_t)delay_ms * 1000u);
        }
    } else if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP) {
        const ip_event_got_ip_t *ev = (const ip_event_got_ip_t *)data;
        ESP_LOGI(TAG, "connected, got IP " IPSTR, IP2STR(&ev->ip_info.ip));
        s_attempt = 0;
        xEventGroupSetBits(s_events, WIFI_CONNECTED_BIT);
        start_sntp();
    }
}

#define CHECK(call)                                                        \
    do {                                                                   \
        err = (call);                                                      \
        if (err != ESP_OK) {                                               \
            ESP_LOGE(TAG, "%s failed: %s", #call, esp_err_to_name(err));   \
            return false;                                                  \
        }                                                                  \
    } while (0)

bool wifi_manager_start(const char *ssid, const char *password)
{
    esp_err_t err;

    if (ssid == NULL || ssid[0] == '\0') {
        return false;
    }

    s_events = xEventGroupCreate();
    if (s_events == NULL) {
        return false;
    }

    setenv("TZ", LOCAL_TZ, 1);
    tzset();

    err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        CHECK(nvs_flash_erase());
        err = nvs_flash_init();
    }
    CHECK(err);

    CHECK(esp_netif_init());
    CHECK(esp_event_loop_create_default());
    esp_netif_create_default_wifi_sta();

    const esp_timer_create_args_t timer_args = {
        .callback = retry_timer_cb,
        .name = "wifi_retry",
    };
    CHECK(esp_timer_create(&timer_args, &s_retry_timer));

    wifi_init_config_t init_cfg = WIFI_INIT_CONFIG_DEFAULT();
    CHECK(esp_wifi_init(&init_cfg));
    CHECK(esp_event_handler_instance_register(WIFI_EVENT, ESP_EVENT_ANY_ID, &event_handler, NULL, NULL));
    CHECK(esp_event_handler_instance_register(IP_EVENT, IP_EVENT_STA_GOT_IP, &event_handler, NULL, NULL));

    wifi_config_t cfg;
    memset(&cfg, 0, sizeof cfg);
    size_t n = strnlen(ssid, sizeof cfg.sta.ssid);
    memcpy(cfg.sta.ssid, ssid, n);
    bool secured = (password != NULL && password[0] != '\0');
    if (secured) {
        n = strnlen(password, sizeof cfg.sta.password);
        memcpy(cfg.sta.password, password, n);
    }
    cfg.sta.threshold.authmode = secured ? WIFI_AUTH_WPA2_PSK : WIFI_AUTH_OPEN;
    cfg.sta.pmf_cfg.capable = true;
    cfg.sta.pmf_cfg.required = false;

    CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    CHECK(esp_wifi_set_config(WIFI_IF_STA, &cfg));
    CHECK(esp_wifi_start());

    ESP_LOGI(TAG, "Wi-Fi started, connecting to the configured network");   /* never log the password */
    return true;
}

bool wifi_manager_is_connected(void)
{
    return s_events != NULL && (xEventGroupGetBits(s_events) & WIFI_CONNECTED_BIT) != 0;
}

bool wifi_manager_is_time_synced(void)
{
    return s_events != NULL && (xEventGroupGetBits(s_events) & WIFI_TIME_SYNCED_BIT) != 0;
}

static bool wait_bit(EventBits_t bit, uint32_t timeout_ms)
{
    if (s_events == NULL) {
        return false;
    }
    EventBits_t got = xEventGroupWaitBits(s_events, bit, pdFALSE, pdTRUE, pdMS_TO_TICKS(timeout_ms));
    return (got & bit) != 0;
}

bool wifi_manager_wait_connected(uint32_t timeout_ms)
{
    return wait_bit(WIFI_CONNECTED_BIT, timeout_ms);
}

bool wifi_manager_wait_time_synced(uint32_t timeout_ms)
{
    return wait_bit(WIFI_TIME_SYNCED_BIT, timeout_ms);
}