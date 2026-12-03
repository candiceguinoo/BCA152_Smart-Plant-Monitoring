#pragma once

/* Exponential backoff: base_ms, 2*base_ms, 4*base_ms ... capped at max_ms.
 * attempt 0 is the first retry. Never overflows for any attempt count. */
int retry_backoff_ms(int attempt, int base_ms, int max_ms);