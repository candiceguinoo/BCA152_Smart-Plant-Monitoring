
#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include <stdint.h>
#include <sys/types.h>

#include "esp_log.h"
#include "esp_tls.h"
#include "esp_crt_bundle.h"
#include "mbedtls/base64.h"

#include "gmail.h"

#define SMTP_HOST                "smtp.gmail.com"
#define SMTP_PORT                465
#define SMTP_TIMEOUT_MS          15000

#define SMTP_LINE_SIZE           256
#define SMTP_MAX_RESPONSE_LINES  40
#define SMTP_USER_B64            512
#define SMTP_PASS_B64            128
#define SMTP_HEADER_SIZE         768

static const char *TAG = "gmail";

static const char *s_user;
static const char *s_password;
static const char *s_recipient;

void gmail_init(
    const char *smtp_user,
    const char *app_password,
    const char *recipient)
{
    s_user = smtp_user;
    s_password = app_password;
    s_recipient = recipient;
}

static bool configured(void)
{
    return s_user && s_password && s_recipient &&
           s_user[0] && s_password[0] && s_recipient[0];
}

static bool safe_header_value(const char *value)
{
    if (!value) {
        return false;
    }

    return strchr(value, '\r') == NULL &&
           strchr(value, '\n') == NULL;
}

static bool tls_write_all(
    esp_tls_t *tls,
    const char *data,
    size_t len)
{
    size_t sent = 0;

    while (sent < len) {
        ssize_t n = esp_tls_conn_write(
            tls, data + sent, len - sent);

        if (n <= 0) {
            return false;
        }

        sent += (size_t)n;
    }

    return true;
}

static bool tls_read_line(
    esp_tls_t *tls,
    char *out,
    size_t capacity)
{
    size_t used = 0;

    while (used + 1 < capacity) {
        char ch;

        ssize_t n = esp_tls_conn_read(tls, &ch, 1);

        if (n <= 0) {
            return false;
        }

        if (ch == '\n') {
            out[used] = '\0';
            return true;
        }

        if (ch != '\r') {
            out[used++] = ch;
        }
    }

    return false;
}

static bool smtp_read_response(
    esp_tls_t *tls,
    int *status)
{
    char line[SMTP_LINE_SIZE];
    int code = -1;

    for (int i = 0; i < SMTP_MAX_RESPONSE_LINES; i++) {
        if (!tls_read_line(tls, line, sizeof(line))) {
            return false;
        }

        if (strlen(line) < 3 ||
            line[0] < '0' || line[0] > '9' ||
            line[1] < '0' || line[1] > '9' ||
            line[2] < '0' || line[2] > '9') {
            return false;
        }

        int current =
            (line[0] - '0') * 100 +
            (line[1] - '0') * 10 +
            (line[2] - '0');

        if (code < 0) {
            code = current;
        }

        if (current != code) {
            return false;
        }

        if (line[3] != '-') {
            *status = code;
            return true;
        }
    }

    return false;
}

static notify_result_t smtp_map_error(int status)
{
    if (status == 535 || status == 534 || status == 530) {
        return NOTIFY_ERR_AUTH;
    }

    if (status >= 400 && status < 500) {
        return NOTIFY_ERR_SERVER;
    }

    if (status >= 500) {
        return NOTIFY_ERR_REJECTED;
    }

    return NOTIFY_ERR_REJECTED;
}

static notify_result_t smtp_expect(
    esp_tls_t *tls,
    int expected)
{
    int status = 0;

    if (!smtp_read_response(tls, &status)) {
        return NOTIFY_ERR_TRANSPORT;
    }

    if (status == expected) {
        return NOTIFY_OK;
    }

    ESP_LOGW(TAG, "SMTP server returned status %d", status);

    return smtp_map_error(status);
}

static notify_result_t smtp_command(
    esp_tls_t *tls,
    const char *command,
    int expected)
{
    char buffer[512];

    int n = snprintf(
        buffer, sizeof(buffer), "%s\r\n", command);

    if (n < 0 || (size_t)n >= sizeof(buffer)) {
        return NOTIFY_ERR_BUFFER;
    }

    if (!tls_write_all(tls, buffer, (size_t)n)) {
        return NOTIFY_ERR_TRANSPORT;
    }

    return smtp_expect(tls, expected);
}

static bool encode_base64(
    const char *input,
    char *output,
    size_t output_size)
{
    size_t written = 0;

    int result = mbedtls_base64_encode(
        (unsigned char *)output,
        output_size,
        &written,
        (const unsigned char *)input,
        strlen(input));

    if (result != 0 || written >= output_size) {
        return false;
    }

    output[written] = '\0';
    return true;
}

static bool send_body(
    esp_tls_t *tls,
    const char *body)
{
    char chunk[128];
    size_t used = 0;
    bool line_start = true;

    for (size_t i = 0; body[i] != '\0'; i++) {
        char ch = body[i];

        if (ch == '\r') {
            continue;
        }

        if (used >= sizeof(chunk) - 2) {
            if (!tls_write_all(tls, chunk, used)) {
                return false;
            }
            used = 0;
        }

        if (line_start && ch == '.') {
            chunk[used++] = '.';
        }

        if (ch == '\n') {
            chunk[used++] = '\r';
            chunk[used++] = '\n';
            line_start = true;
        } else {
            chunk[used++] = ch;
            line_start = false;
        }
    }

    if (!line_start) {
        if (used >= sizeof(chunk) - 2) {
            if (!tls_write_all(tls, chunk, used)) {
                return false;
            }
            used = 0;
        }

        chunk[used++] = '\r';
        chunk[used++] = '\n';
    }

    if (used > 0 && !tls_write_all(tls, chunk, used)) {
        return false;
    }

    return tls_write_all(tls, ".\r\n", 3);
}

notify_result_t gmail_send(
    const char *subject,
    const char *body)
{
    if (!configured()) {
        ESP_LOGW(TAG, "Gmail is not configured");
        return NOTIFY_ERR_NOT_CONFIGURED;
    }

    if (!subject || !body ||
        !safe_header_value(subject) ||
        !safe_header_value(s_user) ||
        !safe_header_value(s_recipient)) {
        return NOTIFY_ERR_BUFFER;
    }

    char user_b64[SMTP_USER_B64];
    char password_b64[SMTP_PASS_B64];

    if (!encode_base64(
            s_user, user_b64, sizeof(user_b64)) ||
        !encode_base64(
            s_password, password_b64, sizeof(password_b64))) {
        return NOTIFY_ERR_BUFFER;
    }

    esp_tls_t *tls = esp_tls_init();

    if (!tls) {
        return NOTIFY_ERR_TRANSPORT;
    }

    esp_tls_cfg_t cfg = {
        .crt_bundle_attach = esp_crt_bundle_attach,
        .timeout_ms = SMTP_TIMEOUT_MS,
        .common_name = SMTP_HOST
    };

    ESP_LOGI(TAG, "Connecting to Gmail SMTP");

    int connected = esp_tls_conn_new_sync(
        SMTP_HOST,
        (int)strlen(SMTP_HOST),
        SMTP_PORT,
        &cfg,
        tls);

    if (connected != 1) {
        esp_tls_error_handle_t error_handle = NULL;
        int tls_error = 0;
        int tls_flags = 0;

        if (esp_tls_get_error_handle(tls, &error_handle) == ESP_OK &&
            error_handle != NULL) {

            esp_err_t error_result =
                esp_tls_get_and_clear_last_error(
                    error_handle,
                    &tls_error,
                    &tls_flags);

            ESP_LOGE(
                TAG,
                "TLS diagnostics: result=%s, mbedtls_error=0x%x, verify_flags=0x%x",
                esp_err_to_name(error_result),
                tls_error,
                tls_flags);
        } else {
            ESP_LOGE(TAG, "Could not retrieve TLS error details");
        }

        ESP_LOGE(TAG, "TLS connection failed");

        esp_tls_conn_destroy(tls);
        return NOTIFY_ERR_TRANSPORT;
    }

    notify_result_t result;

    result = smtp_expect(tls, 220);
    if (result != NOTIFY_OK) {
        goto cleanup;
    }

    result = smtp_command(
        tls, "EHLO esp32-plant-monitor", 250);
    if (result != NOTIFY_OK) {
        goto cleanup;
    }

    result = smtp_command(tls, "AUTH LOGIN", 334);
    if (result != NOTIFY_OK) {
        goto cleanup;
    }

    result = smtp_command(tls, user_b64, 334);
    if (result != NOTIFY_OK) {
        goto cleanup;
    }

    result = smtp_command(tls, password_b64, 235);
    if (result != NOTIFY_OK) {
        goto cleanup;
    }

    char command[512];

    int n = snprintf(
        command, sizeof(command),
        "MAIL FROM:<%s>", s_user);

    if (n < 0 || (size_t)n >= sizeof(command)) {
        result = NOTIFY_ERR_BUFFER;
        goto cleanup;
    }

    result = smtp_command(tls, command, 250);
    if (result != NOTIFY_OK) {
        goto cleanup;
    }

    n = snprintf(
        command, sizeof(command),
        "RCPT TO:<%s>", s_recipient);

    if (n < 0 || (size_t)n >= sizeof(command)) {
        result = NOTIFY_ERR_BUFFER;
        goto cleanup;
    }

    result = smtp_command(tls, command, 250);
    if (result != NOTIFY_OK) {
        goto cleanup;
    }

    result = smtp_command(tls, "DATA", 354);
    if (result != NOTIFY_OK) {
        goto cleanup;
    }

    char headers[SMTP_HEADER_SIZE];

    n = snprintf(
        headers,
        sizeof(headers),
        "From: <%s>\r\n"
        "To: <%s>\r\n"
        "Subject: %s\r\n"
        "MIME-Version: 1.0\r\n"
        "Content-Type: text/plain; charset=UTF-8\r\n"
        "Content-Transfer-Encoding: 8bit\r\n"
        "\r\n",
        s_user,
        s_recipient,
        subject);

    if (n < 0 || (size_t)n >= sizeof(headers)) {
        result = NOTIFY_ERR_BUFFER;
        goto cleanup;
    }

    if (!tls_write_all(tls, headers, (size_t)n) ||
        !send_body(tls, body)) {
        result = NOTIFY_ERR_TRANSPORT;
        goto cleanup;
    }

    result = smtp_expect(tls, 250);
    if (result != NOTIFY_OK) {
        goto cleanup;
    }

    ESP_LOGI(TAG, "Gmail email accepted by SMTP server");

    tls_write_all(tls, "QUIT\r\n", 6);

cleanup:
    esp_tls_conn_destroy(tls);
    return result;
}
