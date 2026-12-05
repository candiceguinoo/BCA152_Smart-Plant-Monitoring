# PlatformIO unusedFunction Findings Review

## Analysis result

PlatformIO Cppcheck reported 7 low-severity unusedFunction findings.
The source-reference search checked src/, components/, and test/.

## Individual review

| Function | Actual reference or justification | Classification |
|---|---|---|
| app_main() | ESP-IDF framework application entry point | Framework-related false positive |
| monitor_task_start() | Called from src/main.c, line 97 | Cross-file reference |
| notify_task_start() | Called from src/main.c, line 96 | Cross-file reference |
| sensor_task_start() | Called from src/main.c, line 98 | Cross-file reference |
| status_store_init() | Called from src/main.c, line 62 | Cross-file reference |
| status_store_set() | Called from src/monitor_task.c, line 77 | Cross-file reference |
| status_store_get() | Called from src/notify_task.c, line 213 | Cross-file reference |

## Conclusion

All six project functions have identifiable call sites in the application source.
app_main() is the ESP-IDF application entry point invoked by the framework.

The findings are therefore classified as analysis-context limitations rather
than evidence of unused application functions.

No source-code changes were made solely to suppress these findings.
