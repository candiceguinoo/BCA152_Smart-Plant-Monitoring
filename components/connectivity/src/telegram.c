
#include <ctype.h>
#include <stdio.h>
#include <string.h>

#include "esp_crt_bundle.h"
#include "esp_http_client.h"
#include "esp_log.h"
#include "json_text.h"
#include "telegram.h"

#define HTTP_TIMEOUT_MS  10000

static const char *TAG = "telegram";

static char s_token[64];
static char s_chat_json[48];
static bool s_configured;

/* Static work buffers keep the task stack small. */
static char s_url[128];
static char s_text[512];
static char s_body[640];

typedef struct {
    char buf[160];
    size_t len;
    int status;
} response_t;

static bool is_numeric_id(const char *s)
{
    if (*s == '-') {
        s++;
    }

    if (*s == '\0') {
        return false;
    }

    for (; *s != '\0'; s++) {
        if (!isdigit((unsigned char)*s)) {
            return false;
        }
    }

    return true;
}

void telegram_init(const char *bot_token, const char *chat_id)
{
    s_configured = false;

    if (bot_token == NULL || chat_id == NULL ||
        bot_token[0] == '\0' || chat_id[0] == '\0') {
        return;
    }

    if (strlen(bot_token) >= sizeof s_token) {
        return;
    }

    memcpy(s_token, bot_token, strlen(bot_token) + 1);

    if (is_numeric_id(chat_id)) {
        if (strlen(chat_id) >= sizeof s_chat_json) {
            return;
        }

        memcpy(s_chat_json, chat_id, strlen(chat_id) + 1);
    } else {
        char esc[32];

        if (json_escape(chat_id, esc, sizeof esc) < 0) {
            return;
        }

        snprintf(s_chat_json, sizeof s_chat_json, "\"%s\"", esc);
    }

    s_configured = true;
}

static esp_err_t http_event(esp_http_client_event_t *evt)
{
    if (evt == NULL || evt->user_data == NULL) {
        return ESP_OK;
    }

    response_t *r = (response_t *)evt->user_data;

    /* Capture the HTTP status as soon as the server sends it. */
    if (evt->event_id == HTTP_EVENT_ON_STATUS_CODE &&
        evt->data != NULL &&
        evt->data_len == sizeof(int)) {

        memcpy(&r->status, evt->data, sizeof(int));

        ESP_LOGI(TAG, "HTTP response status received: %d", r->status);
    }

    /* Capture the response body. */
    if (evt->event_id == HTTP_EVENT_ON_DATA &&
        evt->data != NULL &&
        evt->data_len > 0) {

        size_t room = sizeof r->buf - 1 - r->len;

        size_t n = (size_t)evt->data_len < room
                       ? (size_t)evt->data_len
                       : room;

        memcpy(r->buf + r->len, evt->data, n);

        r->len += n;
        r->buf[r->len] = '\0';
    }

    return ESP_OK;
}

notify_result_t telegram_send(const char *subject, const char *body)
{
    (void)subject;

    if (!s_configured) {
        return NOTIFY_ERR_NOT_CONFIGURED;
    }

    if (body == NULL) {
        return NOTIFY_ERR_BUFFER;
    }

    if (json_escape(body, s_text, sizeof s_text) < 0) {
        return NOTIFY_ERR_BUFFER;
    }

    int n = snprintf(
        s_body,
        sizeof s_body,
        "{\"chat_id\":%s,\"text\":\"%s\"}",
        s_chat_json,
        s_text
    );

    if (n < 0 || (size_t)n >= sizeof s_body) {
        return NOTIFY_ERR_BUFFER;
    }

    /* Never log the URL because it contains the bot token. */
    int url_len = snprintf(
        s_url,
        sizeof s_url,
        "https://api.telegram.org/bot%s/sendMessage",
        s_token
    );

    if (url_len < 0 || (size_t)url_len >= sizeof s_url) {
        return NOTIFY_ERR_BUFFER;
    }

    response_t resp = {0};

    esp_http_client_config_t cfg = {
        .url = s_url,
        .method = HTTP_METHOD_POST,
        .timeout_ms = HTTP_TIMEOUT_MS,
        .crt_bundle_attach = esp_crt_bundle_attach,
        .event_handler = http_event,
        .user_data = &resp,
    };

    esp_http_client_handle_t client = esp_http_client_init(&cfg);

    if (client == NULL) {
        return NOTIFY_ERR_TRANSPORT;
    }

    esp_http_client_set_header(
        client,
        "Content-Type",
        "application/json"
    );

    esp_http_client_set_post_field(client, s_body, n);

    esp_err_t err = esp_http_client_perform(client);

    /*
     * Prefer the status captured by HTTP_EVENT_ON_STATUS_CODE.
     * Fall back to the client's status getter if necessary.
     */
    int status = resp.status;

    if (status <= 0) {
        status = esp_http_client_get_status_code(client);
    }

    if (err != ESP_OK && status <= 0) {
        ESP_LOGW(
            TAG,
            "request failed without HTTP response: %s",
            esp_err_to_name(err)
        );

        esp_http_client_cleanup(client);
        return NOTIFY_ERR_TRANSPORT;
    }

    if (err != ESP_OK) {
        ESP_LOGW(
            TAG,
            "HTTP request returned status %d despite client error: %s",
            status,
            esp_err_to_name(err)
        );
    }

    esp_http_client_cleanup(client);

    notify_result_t result = notify_result_from_http(status);

    if (result != NOTIFY_OK) {
        ESP_LOGW(TAG, "HTTP %d: %s", status, resp.buf);
    }

    return result;
}
