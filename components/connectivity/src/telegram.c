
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
static char s_chat_json[48];      /* chat id as a JSON value: 12345 or "@name" */
static bool s_configured;

/* Static work buffers keep the task stack small; only one task calls telegram_send(). */
static char s_url[128];
static char s_text[512];
static char s_body[640];

typedef struct {
    char   buf[160];
    size_t len;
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
    if (evt->event_id == HTTP_EVENT_ON_DATA &&
        evt->user_data != NULL && evt->data_len > 0) {

        response_t *r = (response_t *)evt->user_data;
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

    /* The token is part of the URL: never log the URL. */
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
    int status = esp_http_client_get_status_code(client);

    /*
     * Some HTTP responses may still have a valid status code even when
     * esp_http_client_perform() reports an error while processing them.
     * Classify the HTTP response whenever a status code is available.
     */
    if (err != ESP_OK && status <= 0) {
        ESP_LOGW(TAG, "request failed: %s", esp_err_to_name(err));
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
