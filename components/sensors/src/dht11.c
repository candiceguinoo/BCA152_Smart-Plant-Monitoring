#include <stdbool.h>
#include <stddef.h>
#include "driver/gpio.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "dht11.h"

#define START_LOW_MS         25          /* datasheet: at least 18 ms */
#define MIN_INTERVAL_US      1100000     /* datasheet: at least 1 s between reads */
#define RESPONSE_TIMEOUT_US  100
#define EDGE_TIMEOUT_US      120

static gpio_num_t s_pin;
static bool       s_ready;
static bool       s_has_read;
static int64_t    s_last_read_us;
static portMUX_TYPE s_mux = portMUX_INITIALIZER_UNLOCKED;

/* Waits for the pin to reach 'level'. Returns false on timeout.
 * *elapsed_us receives how long the wait took. */
static bool wait_level(int level, uint32_t timeout_us, uint32_t *elapsed_us)
{
    int64_t start = esp_timer_get_time();
    while (gpio_get_level(s_pin) != level) {
        if ((esp_timer_get_time() - start) > (int64_t)timeout_us) {
            return false;
        }
    }
    if (elapsed_us != NULL) {
        *elapsed_us = (uint32_t)(esp_timer_get_time() - start);
    }
    return true;
}

dht11_err_t dht11_init(int gpio)
{
    gpio_config_t cfg = {
        .pin_bit_mask = 1ULL << gpio,
        .mode = GPIO_MODE_INPUT_OUTPUT_OD,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    if (gpio_config(&cfg) != ESP_OK) {
        return DHT11_ERR_GPIO;
    }
    s_pin = (gpio_num_t)gpio;
    gpio_set_level(s_pin, 1);       /* release the line */
    s_has_read = false;
    s_ready = true;
    return DHT11_OK;
}

dht11_err_t dht11_read(int *temp_c, int *rh_pct)
{
    if (!s_ready || temp_c == NULL || rh_pct == NULL) {
        return DHT11_ERR_ARG;
    }
    if (s_has_read && (esp_timer_get_time() - s_last_read_us) < MIN_INTERVAL_US) {
        return DHT11_ERR_TOO_SOON;
    }

    /* start signal: pull the line low for at least 18 ms (scheduler still running) */
    gpio_set_level(s_pin, 0);
    vTaskDelay(pdMS_TO_TICKS(START_LOW_MS));

    uint8_t bytes[5] = { 0 };
    dht11_err_t err = DHT11_OK;

    /* The 40-bit answer is timed in microseconds, so keep interrupts off for about 5 ms. */
    portENTER_CRITICAL(&s_mux);
    gpio_set_level(s_pin, 1);                                  /* release the line */
    if (!wait_level(0, RESPONSE_TIMEOUT_US, NULL) ||           /* sensor pulls low */
        !wait_level(1, EDGE_TIMEOUT_US, NULL) ||               /* about 80 us low */
        !wait_level(0, EDGE_TIMEOUT_US, NULL)) {               /* about 80 us high */
        err = DHT11_ERR_NO_RESPONSE;
    } else {
        for (int i = 0; i < 40 && err == DHT11_OK; i++) {
            uint32_t high_us = 0;
            if (!wait_level(1, EDGE_TIMEOUT_US, NULL) ||       /* about 50 us low gap */
                !wait_level(0, EDGE_TIMEOUT_US, &high_us)) {   /* data pulse */
                err = DHT11_ERR_TIMEOUT;
            } else {
                bytes[i / 8] = (uint8_t)((bytes[i / 8] << 1) | dht11_bit_from_high_us(high_us));
            }
        }
    }
    portEXIT_CRITICAL(&s_mux);

    s_last_read_us = esp_timer_get_time();
    s_has_read = true;

    if (err != DHT11_OK) {
        return err;
    }
    return dht11_decode_frame(bytes, temp_c, rh_pct);
}