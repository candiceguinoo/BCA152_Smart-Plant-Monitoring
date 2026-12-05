
/*
 * Smart Plant Monitoring System
 * Board : ESP32 DevKit V1 (ESP-WROOM-32)
 *
 * sensor_task  (prio 5) -> sensor_queue -> monitor_task (prio 4)
 *                                              |
 *                                        notify_queue -> notify_task (prio 3)
 * status_store (mutex) holds the latest processed values.
 * wifi_manager runs in the background (event group, reconnect with backoff, SNTP).
 */

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"

#include "esp_log.h"

#include "sensor_hal.h"
#include "sensors_config.h"
#include "app_types.h"
#include "status_store.h"
#include "sensor_task.h"
#include "monitor_task.h"
#include "notify_task.h"

#include "wifi_manager.h"
#include "telegram.h"
#include "gmail.h"
#include "whatsapp.h"

/* Credentials live in src/secrets.h, which is git-ignored. */
#if __has_include("secrets.h")
#include "secrets.h"
#else
#warning "src/secrets.h not found: network notifications disabled. Copy config.example to src/secrets.h"

#define WIFI_SSID           ""
#define WIFI_PASSWORD       ""

#define TELEGRAM_BOT_TOKEN  ""
#define TELEGRAM_CHAT_ID    ""

#define SMTP_USER           ""
#define SMTP_APP_PASSWORD   ""
#define SMTP_TO             ""

#define WHATSAPP_TOKEN      ""
#define WHATSAPP_PHONE_ID   ""
#define WHATSAPP_TO         ""
#endif

#define SENSOR_QUEUE_LEN  8
#define NOTIFY_QUEUE_LEN  8

static const char *TAG = "main";

void app_main(void)
{
    ESP_LOGI(TAG, "boot ok");

    status_store_init();
    sensor_hal_init();

#if SENSOR_CALIBRATION_MODE
    sensor_hal_calibration_loop(); /* never returns */
#endif

    /* Initialize notification channels. */
    telegram_init(TELEGRAM_BOT_TOKEN, TELEGRAM_CHAT_ID);

    gmail_init(
        SMTP_USER,
        SMTP_APP_PASSWORD,
        SMTP_TO
    );

    whatsapp_init(
        WHATSAPP_TOKEN,
        WHATSAPP_PHONE_ID,
        WHATSAPP_TO
    );

    QueueHandle_t sensor_q =
        xQueueCreate(SENSOR_QUEUE_LEN, sizeof(sensor_sample_t));

    QueueHandle_t notify_q =
        xQueueCreate(NOTIFY_QUEUE_LEN, sizeof(event_msg_t));

    if (sensor_q == NULL || notify_q == NULL) {
        ESP_LOGE(TAG, "queue creation failed");
        return;
    }

    /* Consumers first, producer last. */
    if (!notify_task_start(notify_q) ||
        !monitor_task_start(sensor_q, notify_q) ||
        !sensor_task_start(sensor_q)) {
        ESP_LOGE(TAG, "task creation failed");
        return;
    }

    ESP_LOGI(TAG, "tasks started");

    /* Sensing is already running; Wi-Fi comes up in the background. */
    if (!wifi_manager_start(WIFI_SSID, WIFI_PASSWORD)) {
        ESP_LOGW(
            TAG,
            "Wi-Fi not started (not configured or init failed), monitoring continues offline"
        );
    }
}
