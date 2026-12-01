#include "sensor_hal.h"
#include "sensors_config.h"
#include "esp_timer.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "sensor_hal";

static int64_t uptime_now_s(void)
{
    return esp_timer_get_time() / 1000000;
}

#if SENSOR_USE_SIM

/* Scripted scenario, one step per sample (5 s). One cycle = 72 samples = 6 min:
 *   0-11  NORMAL      12-23 DRY       24-35 NORMAL (recovery)
 *   36-47 WET         48-59 NORMAL    60-63 ADC fault (raw = 0)
 *   64-67 DHT read failure            68-71 NORMAL
 * Raw values follow the calibration (dry 3001, wet 1020). */
#define SIM_CYCLE 72u

static uint32_t s_count;

void sensor_hal_init(void)
{
    s_count = 0;
}

void sensor_hal_read(sensor_sample_t *out)
{
    uint32_t n = s_count++ % SIM_CYCLE;
    int base;

    if (n >= 12u && n < 24u) {
        base = 2900;                       /* DRY */
    } else if (n >= 36u && n < 48u) {
        base = 1300;                       /* WET */
    } else {
        base = 2100;                       /* NORMAL */
    }

    int jitter = (int)((n * 37u) % 41u) - 20;
    out->raw_adc = base + jitter;
    if (n >= 60u && n < 64u) {
        out->raw_adc = 0;                  /* wiper disconnected */
    }
    out->dht_ok = !(n >= 64u && n < 68u);
    out->temp_c = 26 + (int)((n / 6u) % 4u);
    out->rh_pct = 55 + (int)(n % 7u);
    out->uptime_s = uptime_now_s();
}

void sensor_hal_calibration_loop(void)
{
    ESP_LOGE(TAG, "calibration needs real sensors: set SENSOR_USE_SIM to 0");
    for (;;) {
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

#else /* real hardware */

#include "adc_soil.h"
#include "dht11.h"

void sensor_hal_init(void)
{
    if (!adc_soil_init()) {
        ESP_LOGE(TAG, "ADC init failed");
    }
    if (dht11_init(DHT11_GPIO) != DHT11_OK) {
        ESP_LOGE(TAG, "DHT11 GPIO init failed");
    }
    vTaskDelay(pdMS_TO_TICKS(1000));       /* DHT11 needs about 1 s after power-up */
}

void sensor_hal_read(sensor_sample_t *out)
{
    int raw = 0;
    if (!adc_soil_read_avg(&raw)) {
        ESP_LOGE(TAG, "ADC read failed");
        raw = 0;                           /* 0 is rejected as invalid by the monitor */
    }
    out->raw_adc = raw;

    int temp = 0;
    int rh = 0;
    dht11_err_t err = dht11_read(&temp, &rh);
    out->dht_ok = (err == DHT11_OK);
    out->temp_c = out->dht_ok ? temp : 0;
    out->rh_pct = out->dht_ok ? rh : 0;
    if (!out->dht_ok) {
        ESP_LOGW(TAG, "DHT11 read failed: %s", dht11_err_name(err));
    }
    out->uptime_s = uptime_now_s();
}

void sensor_hal_calibration_loop(void)
{
    int min_raw = 4095;
    int max_raw = 0;
    unsigned loop = 0;

    ESP_LOGI(TAG, "CALIBRATION MODE: set the knob to each reference position and note the raw value");
    for (;;) {
        int raw;
        if (adc_soil_read_avg(&raw)) {
            if (raw < min_raw) {
                min_raw = raw;
            }
            if (raw > max_raw) {
                max_raw = raw;
            }
            ESP_LOGI(TAG, "raw=%d (avg of %d) min=%d max=%d", raw, ADC_SOIL_SAMPLES, min_raw, max_raw);
        } else {
            ESP_LOGE(TAG, "ADC read failed");
        }

        if (loop++ % 4u == 0u) {            /* every 2 s, well above the 1 s DHT11 limit */
            int temp = 0;
            int rh = 0;
            dht11_err_t err = dht11_read(&temp, &rh);
            if (err == DHT11_OK) {
                ESP_LOGI(TAG, "DHT11: temp=%d C humidity=%d %%RH", temp, rh);
            } else {
                ESP_LOGW(TAG, "DHT11 read failed: %s", dht11_err_name(err));
            }
        }
        vTaskDelay(pdMS_TO_TICKS(500));
    }
}

#endif