#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include <ctype.h>

#include "esp_crt_bundle.h"
#include "esp_http_client.h"
#include "esp_log.h"
#include "json_text.h"
#include "whatsapp.h"

#define HTTP_TIMEOUT_MS       10000
#define GRAPH_API_VERSION     "v27.0"

static const char *TAG = "whatsapp";

static char s_token[512];
static char s_phone_number_id[32];
static char s_recipient[32];
static char s_auth_header[520];
static bool s_configured;

/* Static work buffers keep the task stack small. */
static char s_url[128];
static char s_text[1024];
static char s_body[1200];

typedef struct {
    char buf[160];
    size_t len;
    int status;
} response_t;

static bool is_numeric_id(const char *s)
{
    if (s == NULL || *s == '\0') {
        return false;
    }

    for (; *s != '\0'; s++) {
        if (!isdigit((unsigned char)*s)) {
            return false;
        }
    }

    return true;
}

void whatsapp_init(
    const char *access_token,
    const char *phone_number_id,
    const char *recipient
)
{
    s_configured = false;

    if (access_token == NULL ||
        phone_number_id == NULL ||
        recipient == NULL ||
        access_token[0] == '\0') {
        return;
    }

    size_t token_len = strlen(access_token);
    size_t phone_id_len = strlen(phone_number_id);
    size_t recipient_len = strlen(recipient);

    if (token_len >= sizeof s_token ||
        phone_id_len >= sizeof s_phone_number_id ||
        recipient_len >= sizeof s_recipient) {
        return;
    }

    if (!is_numeric_id(phone_number_id) ||
        !is_numeric_id(recipient)) {
        return;
    }

    memcpy(s_token, access_token, token_len + 1);
    memcpy(s_phone_number_id, phone_number_id, phone_id_len + 1);
    memcpy(s_recipient, recipient, recipient_len + 1);

    int n = snprintf(
        s_auth_header,
        sizeof s_auth_header,
        "Bearer %s",
        s_token
    );

    if (n < 0 || (size_t)n >= sizeof s_auth_header) {
        return;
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

notify_result_t whatsapp_send(const char *subject, const char *body)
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

    int body_len = snprintf(
        s_body,
        sizeof s_body,
        "{"
            "\"messaging_product\":\"whatsapp\","
            "\"recipient_type\":\"individual\","
            "\"to\":\"%s\","
            "\"type\":\"text\","
            "\"text\":{"
                "\"preview_url\":false,"
                "\"body\":\"%s\""
            "}"
        "}",
        s_recipient,
        s_text
    );

    if (body_len < 0 || (size_t)body_len >= sizeof s_body) {
        return NOTIFY_ERR_BUFFER;
    }

    int url_len = snprintf(
        s_url,
        sizeof s_url,
        "https://graph.facebook.com/%s/%s/messages",
        GRAPH_API_VERSION,
        s_phone_number_id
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
        "Authorization",
        s_auth_header
    );

    esp_http_client_set_header(
        client,
        "Content-Type",
        "application/json"
    );

    esp_http_client_set_post_field(
        client,
        s_body,
        body_len
    );

    esp_err_t err = esp_http_client_perform(client);

    /* Prefer the status captured by the event handler. */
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
