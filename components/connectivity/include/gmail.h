#pragma once

#include "notify_result.h"

/* Configure Gmail SMTP credentials.
 * Empty values leave Gmail unconfigured.
 */
void gmail_init(
    const char *smtp_user,
    const char *app_password,
    const char *recipient
);

/* One email delivery attempt over verified TLS.
 * Retries are handled by the notification task.
 * subject and body contain the formatted notification.
 */
notify_result_t gmail_send(
    const char *subject,
    const char *body
);