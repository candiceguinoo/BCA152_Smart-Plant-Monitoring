#include "retry.h"

int retry_backoff_ms(int attempt, int base_ms, int max_ms)
{
    if (base_ms < 1) {
        base_ms = 1;
    }
    if (max_ms < base_ms) {
        max_ms = base_ms;
    }

    int delay = base_ms;
    for (int i = 0; i < attempt && delay < max_ms; i++) {
        delay = (delay > max_ms / 2) ? max_ms : delay * 2;
    }
    return delay > max_ms ? max_ms : delay;
}