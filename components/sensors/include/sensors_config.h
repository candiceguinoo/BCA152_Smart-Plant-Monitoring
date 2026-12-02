#pragma once

/* 1 = scripted simulated sensors (development aid only, not used for final results)
 * 0 = real hardware: DHT11 + potentiometer on ADC1 */
#define SENSOR_USE_SIM 0

/* 1 = boot into calibration mode: logs raw ADC values twice a second and never
 * starts the monitoring tasks. Use it to record the dry and wet reference values. */
#define SENSOR_CALIBRATION_MODE 0

/* DHT11 data pin */
#define DHT11_GPIO 13