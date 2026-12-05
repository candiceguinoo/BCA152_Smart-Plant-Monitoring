#include "notify_result.h"
#include "retry.h"

#define RETRY_BASE_MS        2000
#define RETRY_MAX_MS         20000
#define RATE_LIMIT_MIN_MS    10000

notify_result_t notify_result_from_http(int status)
{
    if (status <= 0) {
        return NOTIFY_ERR_TRANSPORT;
    }
    if (status >= 200 && status < 300) {
        return NOTIFY_OK;
    }
    if (status == 401 || status == 403) {
        return NOTIFY_ERR_AUTH;
    }
    if (status == 429) {
        return NOTIFY_ERR_RATE_LIMIT;
    }
    if (status >= 500) {
        return NOTIFY_ERR_SERVER;
    }
    return NOTIFY_ERR_REJECTED;      /* 1xx, 3xx and other 4xx */
}

bool notify_result_retryable(notify_result_t r)
{
    switch (r) {
    case NOTIFY_ERR_NO_NETWORK:
    case NOTIFY_ERR_TRANSPORT:
    case NOTIFY_ERR_RATE_LIMIT:
    case NOTIFY_ERR_SERVER:
        return true;
    default:
        return false;
    }
}

const char *notify_result_name(notify_result_t r)
{
    switch (r) {
    case NOTIFY_OK:                 return "ok";
    case NOTIFY_ERR_NOT_CONFIGURED: return "not configured";
    case NOTIFY_ERR_NO_NETWORK:     return "no network or time not synced";
    case NOTIFY_ERR_TRANSPORT:      return "transport error (connection, TLS or timeout)";
    case NOTIFY_ERR_AUTH:           return "authentication rejected (check the token)";
    case NOTIFY_ERR_RATE_LIMIT:     return "rate limited";
    case NOTIFY_ERR_SERVER:         return "server error";
    case NOTIFY_ERR_REJECTED:       return "request rejected";
    case NOTIFY_ERR_BUFFER:         return "message too long for buffer";
    default:                        return "unknown";
    }
}

int notify_retry_delay_ms(notify_result_t r, int attempt)
{
    int delay = retry_backoff_ms(attempt, RETRY_BASE_MS, RETRY_MAX_MS);
    if (r == NOTIFY_ERR_RATE_LIMIT && delay < RATE_LIMIT_MIN_MS) {
        delay = RATE_LIMIT_MIN_MS;
    }
    return delay;
}