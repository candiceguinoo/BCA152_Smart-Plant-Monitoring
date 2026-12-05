
#include <stdio.h>
#include <time.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"

#include "esp_log.h"

#include "format.h"
#include "app_types.h"
#include "status_store.h"
#include "wifi_manager.h"
#include "notify_task.h"
#include "telegram.h"
#include "gmail.h"
#include "whatsapp.h"
#include "notify_result.h"

#define NOTIFY_MAX_ATTEMPTS 3
#define NETWORK_WAIT_MS     45000

static const char *TAG = "notify";
static QueueHandle_t s_in;

/* Wall-clock text once SNTP has set the time, otherwise an uptime fallback. */
static void make_timestamp(char *out, size_t len, int64_t uptime_s)
{
    time_t now = time(NULL);

    if (now > 1700000000) {
        struct tm tm_now;
        localtime_r(&now, &tm_now);
        strftime(out, len, "%Y-%m-%d %H:%M:%S", &tm_now);
    } else {
        snprintf(out, len, "uptime %llds", (long long)uptime_s);
    }
}

/* Wait for Wi-Fi and synchronized time. */
static bool wait_for_network(void)
{
    if (!wifi_manager_wait_connected(NETWORK_WAIT_MS)) {
        ESP_LOGW(TAG, "Wi-Fi is not connected");
        return false;
    }

    if (!wifi_manager_wait_time_synced(NETWORK_WAIT_MS)) {
        ESP_LOGW(TAG, "System time is not synchronized");
        return false;
    }

    return true;
}

/* Deliver one message through Telegram. */
static void deliver_telegram(const char *subject, const char *body)
{
    for (int attempt = 0; attempt < NOTIFY_MAX_ATTEMPTS; attempt++) {
        notify_result_t result;

        if (!wait_for_network()) {
            result = NOTIFY_ERR_NO_NETWORK;
        } else {
            result = telegram_send(subject, body);
        }

        if (result == NOTIFY_OK) {
            ESP_LOGI(TAG, "Telegram notification delivered successfully");
            return;
        }

        ESP_LOGE(TAG, "Telegram attempt %d/%d failed: %s",
                 attempt + 1,
                 NOTIFY_MAX_ATTEMPTS,
                 notify_result_name(result));

        if (!notify_result_retryable(result)) {
            ESP_LOGW(TAG, "Telegram error is not retryable");
            return;
        }

        if (attempt + 1 < NOTIFY_MAX_ATTEMPTS) {
            int delay_ms = notify_retry_delay_ms(result, attempt);
            ESP_LOGW(TAG, "Retrying Telegram in %d ms", delay_ms);
            vTaskDelay(pdMS_TO_TICKS(delay_ms));
        }
    }

    ESP_LOGE(TAG, "Telegram delivery failed after all attempts");
}

/* Deliver one message through Gmail. */
static void deliver_gmail(const char *subject, const char *body)
{
    for (int attempt = 0; attempt < NOTIFY_MAX_ATTEMPTS; attempt++) {
        notify_result_t result;

        if (!wait_for_network()) {
            result = NOTIFY_ERR_NO_NETWORK;
        } else {
            result = gmail_send(subject, body);
        }

        if (result == NOTIFY_OK) {
            ESP_LOGI(TAG, "Gmail notification delivered successfully");
            return;
        }

        ESP_LOGE(TAG, "Gmail attempt %d/%d failed: %s",
                 attempt + 1,
                 NOTIFY_MAX_ATTEMPTS,
                 notify_result_name(result));

        if (!notify_result_retryable(result)) {
            ESP_LOGW(TAG, "Gmail error is not retryable");
            return;
        }

        if (attempt + 1 < NOTIFY_MAX_ATTEMPTS) {
            int delay_ms = notify_retry_delay_ms(result, attempt);
            ESP_LOGW(TAG, "Retrying Gmail in %d ms", delay_ms);
            vTaskDelay(pdMS_TO_TICKS(delay_ms));
        }
    }

    ESP_LOGE(TAG, "Gmail delivery failed after all attempts");
}

/* Deliver one message through WhatsApp. */
static void deliver_whatsapp(const char *subject, const char *body)
{
    for (int attempt = 0; attempt < NOTIFY_MAX_ATTEMPTS; attempt++) {
        notify_result_t result;

        if (!wait_for_network()) {
            result = NOTIFY_ERR_NO_NETWORK;
        } else {
            result = whatsapp_send(subject, body);
        }

        if (result == NOTIFY_OK) {
            ESP_LOGI(TAG, "WhatsApp notification delivered successfully");
            return;
        }

        ESP_LOGE(TAG, "WhatsApp attempt %d/%d failed: %s",
                 attempt + 1,
                 NOTIFY_MAX_ATTEMPTS,
                 notify_result_name(result));

        if (!notify_result_retryable(result)) {
            ESP_LOGW(TAG, "WhatsApp error is not retryable");
            return;
        }

        if (attempt + 1 < NOTIFY_MAX_ATTEMPTS) {
            int delay_ms = notify_retry_delay_ms(result, attempt);
            ESP_LOGW(TAG, "Retrying WhatsApp in %d ms", delay_ms);
            vTaskDelay(pdMS_TO_TICKS(delay_ms));
        }
    }

    ESP_LOGE(TAG, "WhatsApp delivery failed after all attempts");
}

static void notify_task(void *arg)
{
    (void)arg;
    event_msg_t ev;

    for (;;) {
        if (xQueueReceive(s_in, &ev, portMAX_DELAY) != pdTRUE) {
            continue;
        }

        char ts[40];
        char subject[80];
        char body[256];

        make_timestamp(ts, sizeof ts, ev.uptime_s);

        message_data_t d = {
            .plant_id = APP_PLANT_ID,
            .temp_c = ev.temp_c,
            .temp_valid = ev.temp_valid,
            .rh_pct = ev.rh_pct,
            .rh_valid = ev.rh_valid,
            .soil = ev.soil,
            .moisture_pct = ev.moisture_pct,
            .timestamp = ts,
            .reason = ev.reason
        };

        if (format_subject(subject, sizeof subject, &d) < 0 ||
            format_message(body, sizeof body, &d) < 0) {
            ESP_LOGE(TAG, "Message formatting failed, event dropped");
            continue;
        }

        ESP_LOGI(TAG, "Notification event: %s", body);
        ESP_LOGI(TAG, "Network: Wi-Fi %s, time %s",
                 wifi_manager_is_connected() ? "up" : "down",
                 wifi_manager_is_time_synced() ? "synced" : "not synced");

        /* Each channel has its own retry process. */
        deliver_telegram(subject, body);
        deliver_gmail(subject, body);
        deliver_whatsapp(subject, body);

        latest_status_t latest;
        if (status_store_get(&latest)) {
            ESP_LOGI(TAG, "Latest shared status: soil=%s moisture=%d%%",
                     soil_state_name(latest.soil), latest.moisture_pct);
        }
    }
}

bool notify_task_start(QueueHandle_t in)
{
    s_in = in;

    return xTaskCreate(notify_task,
                       "notify_task",
                       NOTIFY_TASK_STACK,
                       NULL,
                       NOTIFY_TASK_PRIO,
                       NULL) == pdPASS;
}