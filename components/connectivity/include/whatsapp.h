#pragma once

#include "notify_result.h"

/* Configure WhatsApp Cloud API credentials.
 * Empty values leave WhatsApp unconfigured.
 */
void whatsapp_init(
    const char *access_token,
    const char *phone_number_id,
    const char *recipient
);

/* One WhatsApp message delivery attempt over verified HTTPS.
 * Retries are handled by the notification task.
 * subject is unused for WhatsApp.
 */
notify_result_t whatsapp_send(
    const char *subject,
    const char *body
);
