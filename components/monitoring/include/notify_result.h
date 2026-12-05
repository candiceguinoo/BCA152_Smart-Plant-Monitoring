#pragma once
#include <stdbool.h>

/* Outcome of one delivery attempt on any channel. */
typedef enum {
    NOTIFY_OK = 0,
    NOTIFY_ERR_NOT_CONFIGURED,   /* credentials missing */
    NOTIFY_ERR_NO_NETWORK,       /* Wi-Fi down or time not synchronised */
    NOTIFY_ERR_TRANSPORT,        /* DNS, TLS, connection, or timeout failure */
    NOTIFY_ERR_AUTH,             /* HTTP 401 / 403: bad or expired credentials */
    NOTIFY_ERR_RATE_LIMIT,       /* HTTP 429 */
    NOTIFY_ERR_SERVER,           /* HTTP 5xx */
    NOTIFY_ERR_REJECTED,         /* other 4xx or unexpected status: request itself is wrong */
    NOTIFY_ERR_BUFFER            /* message did not fit a buffer */
} notify_result_t;

/* Maps an HTTP status code (or <= 0 for "no response") to a result. */
notify_result_t notify_result_from_http(int status);

/* True if trying again later can succeed. Auth and rejected requests are never retried. */
bool notify_result_retryable(notify_result_t r);

const char *notify_result_name(notify_result_t r);

/* Delay before the next attempt: exponential backoff from 2 s up to 20 s,
 * and at least 10 s after a rate-limit response. attempt 0 = first retry. */
int notify_retry_delay_ms(notify_result_t r, int attempt);