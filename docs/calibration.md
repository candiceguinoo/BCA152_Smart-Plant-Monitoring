# Soil Moisture Calibration (potentiometer, GPIO34, ADC1_CH6)

Date: 2026-12-01
Board: ESP32 DevKit V1, attenuation 12 dB, 12-bit, average of 16 readings per value.
Raw log: docs/results/adc-calibration-log.txt

| Reference | Knob position | Steady raw ADC readings | Mean |
|---|---|---|---|
| DRY | marked position A | 3002, 2999, 3001, 3004, 3000, 3002, 3000 | 3001 |
| WET | marked position B | 1019, 1022, 1020, 1021, 1016, 1023, 1020, 1020, 1016, 1023 | 1020 |

Direction: raw value is HIGHER when drier (mirrors a capacitive soil sensor).
Moisture index = (raw - 3001) / (1020 - 3001) x 100, clamped to 0..100.

## Thresholds
| State | Moisture index | Approximate raw ADC |
|---|---|---|
| DRY | below 30 % | above 2407 |
| NORMAL | 30 % to 70 % | 1614 to 2407 |
| WET | above 70 % | below 1614 |

Hysteresis: 5 % (about 99 counts) before leaving DRY or WET.
Confirmation: 3 successive valid readings.

## Observations
- The ADC saturates at 0 and 4095 at the ends of the knob travel. The firmware rejects these
  two values as invalid, so the references were chosen in the middle of the range.
- The readings are stable to about +/-4 counts when the knob is held still.
- The potentiometer simulates a soil sensor. The thresholds are plant-specific, and for a real
  plant the references would be measured in dry and wet soil.