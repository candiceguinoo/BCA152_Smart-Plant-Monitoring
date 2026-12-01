#pragma once
#include <stdbool.h>

/* Soil input: potentiometer wiper on GPIO34 = ADC1 channel 6 (ADC1 only,
 * because ADC2 conflicts with Wi-Fi). */
#define ADC_SOIL_SAMPLES 16   /* readings averaged per measurement */

bool adc_soil_init(void);

/* Averages ADC_SOIL_SAMPLES readings into *raw_out (0..4095).
 * Returns false if any underlying read fails. */
bool adc_soil_read_avg(int *raw_out);