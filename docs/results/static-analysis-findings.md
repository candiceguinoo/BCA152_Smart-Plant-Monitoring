# Static Analysis Findings Classification

## Tool
PlatformIO Cppcheck

## Result
7 low-severity findings, 0 medium-severity findings, 0 high-severity findings.

## Classification

The seven `unusedFunction` findings are considered false positives in the PlatformIO analysis context.

| Function | Reason |
|---|---|
| app_main() | ESP-IDF framework entry point |
| monitor_task_start() | Called from main.c |
| notify_task_start() | Called from main.c |
| sensor_task_start() | Called from main.c |
| status_store_init() | Called from main.c |
| status_store_set() | Called from monitor_task.c |
| status_store_get() | Called from notify_task.c |

These functions have references in the project source files. The direct Cppcheck scan separately analyzed all 21 C source files across src/ and components/.

No source-code changes were made solely to suppress these findings.
