# Test Plan

| ID | Test | Method | Pass criteria | Result |
|---|---|---|---|---|
| T1 | Startup and sensing | Reset board, watch serial log | Boots cleanly; both sensors read periodically with units and timestamps | PASS - docs/results/t1-startup.txt |
| T2 | Calibration, dry/wet | Turn pot to dry and wet positions | Expected state shown for each | PASS - docs/results/t2-dry-wet.txt |
| T3 | Invalid sensor reading | Unplug DHT11 DATA; disconnect pot wiper | Reading flagged invalid, no "normal" report | PASS - docs/results/t3-invalid-adc.txt, t3-dht-before-fix.txt, t3-dht-after-fix.txt |
| T4 | Notification policy | Force confirmed transition; repeat | Alert sent once; duplicates suppressed in cool-down | PASS with stub sender - docs/results/t4-cooldown.txt (real delivery re-tested in T7) |
| T5 | Loss of connectivity | Turn off router, then restore | Local monitoring continues; reconnects; outcome reported | PARTIAL - Wi-Fi outage detected; reconnect backoff and bounded Telegram retries verified; successful reconnection/local monitoring not shown in captured log - docs/results/t6-wifi-outage.txt |
| T6 | Service error / rate limit | Use a wrong token; trigger 429 if possible | Error logged; limited retries; no request loop | PASS - HTTP 401 rejected without retry; restored-token delivery and connection retry verified; HTTP 429 not reproduced live, covered by unit tests - docs/results/t6-service-error.txt |
| T7 | Three-channel delivery | Trigger one notification event | Gmail, WhatsApp, and Telegram each receive matching notification data | PASS |
| T8 | Restart and recovery | Power-cycle the ESP32 three times | ESP32 boots without crashing or hanging, reconnects to Wi-Fi, resumes sensor monitoring, and restores all three notification channels; no secrets visible in reviewed logs | PASS |

## Unit tests (host-native)
Moisture conversion, status classification, hysteresis/confirmation, cool-down, message formatting.

## Static analysis
Tool, version, findings, and fixes recorded in docs/results/.