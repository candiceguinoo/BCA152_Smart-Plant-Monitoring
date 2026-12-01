#include <stddef.h>
#include "esp_adc/adc_oneshot.h"
#include "adc_soil.h"

#define SOIL_ADC_UNIT     ADC_UNIT_1
#define SOIL_ADC_CHANNEL  ADC_CHANNEL_6   /* GPIO34 on the classic ESP32 */

static adc_oneshot_unit_handle_t s_adc;

bool adc_soil_init(void)
{
    adc_oneshot_unit_init_cfg_t unit_cfg = {
        .unit_id = SOIL_ADC_UNIT,
        .ulp_mode = ADC_ULP_MODE_DISABLE,
    };
    if (adc_oneshot_new_unit(&unit_cfg, &s_adc) != ESP_OK) {
        s_adc = NULL;
        return false;
    }

    adc_oneshot_chan_cfg_t chan_cfg = {
        .atten = ADC_ATTEN_DB_12,         /* full 0 - 3.3 V input range */
        .bitwidth = ADC_BITWIDTH_12,
    };
    return adc_oneshot_config_channel(s_adc, SOIL_ADC_CHANNEL, &chan_cfg) == ESP_OK;
}

bool adc_soil_read_avg(int *raw_out)
{
    if (s_adc == NULL || raw_out == NULL) {
        return false;
    }

    int sum = 0;
    for (int i = 0; i < ADC_SOIL_SAMPLES; i++) {
        int raw = 0;
        if (adc_oneshot_read(s_adc, SOIL_ADC_CHANNEL, &raw) != ESP_OK) {
            return false;
        }
        sum += raw;
    }
    *raw_out = sum / ADC_SOIL_SAMPLES;
    return true;
}