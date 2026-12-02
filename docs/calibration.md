# Soil Moisture Calibration (potentiometer, GPIO34, ADC1_CH6)

Board: ESP32 DevKit V1, attenuation 12 dB, 12-bit, average of 16 readings per value.

## Current calibration (after moving the circuit to the powered side of the breadboard)
Raw logs: docs/results/adc-calibration-log2.txt

| Reference | Steady raw ADC readings | Mean |
|---|---|---|
| DRY | 3043, 3043, 3043, 3041, 3044 | 3043 |
| WET | 1067, 1070, 1071 | 1069 |

Direction: raw value is HIGHER when drier (mirrors a capacitive soil sensor).
Moisture index = (raw - 3043) / (1069 - 3043) x 100, clamped to 0..100.

| State | Moisture index | Approximate raw ADC |
|---|---|---|
| DRY | below 30 % | above 2451 |
| NORMAL | 30 % to 70 % | 1661 to 2451 |
| WET | above 70 % | below 1661 |

Hysteresis: 5 % (about 99 counts) before leaving DRY or WET.
Confirmation: 3 successive valid readings.

## First calibration (superseded)
Measured before the circuit was moved: DRY 3001, WET 1020 (docs/results/adc-calibration-log.txt).
After moving the circuit both references read about 45 counts higher, so the calibration was
repeated. Lesson: recalibrate whenever the wiring or supply path changes.

## Observations
- The ADC saturates at 0 and 4095 at the ends of the knob travel. The firmware rejects these
  two values as invalid, so the references were chosen in the middle of the range.
- Readings are stable to a few counts when the knob is held still.
- The potentiometer simulates a soil sensor. The thresholds are plant-specific, and for a real
  plant the references would be measured in dry and wet soil.