# Hardware Troubleshooting Log

## 1. DHT11: "no response from sensor"
- Symptom: `DHT11 read failed: no response from sensor` on every read.
- Fix: <what you changed, for example: moved the power wire, added the pull-up, re-seated the data wire>
- Result: temperature and humidity read correctly (23 C, 52-74 %RH; humidity rose when breathed on).

## 2. Potentiometer stuck at raw = 4095
- Symptom: `raw=4095` for every knob position after rewiring for the DHT11.
- Diagnosis: with the wiper wire detached and touched to the rails, the blue rail gave raw 0
  but the red rail never reached 4095, so the + rail on that side of the breadboard was not at 3.3 V.
  The pot therefore had no stable supply.
- Fix: moved the components to the other side of the breadboard, where the rails are powered.
- Result: raw sweeps smoothly from 4095 down to 0 as the knob is turned.
- Lesson: long breadboards often have power rails that are split in the middle or not connected
  on one side; check the rails before debugging software.